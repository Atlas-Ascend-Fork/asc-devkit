/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCU_DATAPLANE_HCOMM
#define CCU_DATAPLANE_HCOMM
#endif
#include "ccu_kernel_alg_base.h"
#include "ccu_kernel_kfc_reduce_scatter_nhr1d_2die_mem2mem_a6.h"
#include "mc2_type.h"

namespace mc2_ops_hccl {
namespace {
// XN 槽位与 CKE 信号位定义，与 A5 版保持一致。
constexpr uint16_t INPUT_XN_ID = 0;
constexpr uint16_t TOKEN_XN_ID = 2;
constexpr uint16_t POST_SYNC_ID = 3;
constexpr uint16_t STEP_PRE_SYNC_ID = 4;
constexpr uint16_t STEP_POST_SYNC_ID = 5;

constexpr uint16_t CKE_IDX_0 = 0;

// 步内流水在途 slice 数超出单 event 16 位预算时回退逐 slice 串行等待
constexpr uint32_t RS_NHR_2DIE_EVENT_BIT_BUDGET = 16U;

struct KfcReduceScatterNhr2DieContext : CcuKernelCtxBase {
    const ChannelHandle* channels = nullptr;
    uint32_t channelCount = 0;
    uint32_t rankSize = 0;
    uint32_t rankId = 0; // 子通信域虚拟 rankid
    uint32_t axisId = 0; // die 维编号：0=die0, 1=die1
    uint32_t axisSize = 0;
    HcclDataType dataType = HcclDataType::HCCL_DATA_TYPE_RESERVED;
    HcclDataType outputDataType = HcclDataType::HCCL_DATA_TYPE_RESERVED;
    HcclReduceOp reduceOp = HcclReduceOp::HCCL_REDUCE_SUM;
    const std::vector<KfcNhrStepInfo>* stepInfoVector = nullptr;
    const std::map<uint32_t, uint32_t>* rank2ChannelIdx = nullptr;

    std::vector<ccu::Variable> input;
    ccu::Variable output;
    std::vector<ccu::Variable> token;
    ccu::Variable die0Size;
    ccu::Variable die1Size;
    ccu::Variable die0LastSliceSize;
    ccu::Variable die1LastSliceSize;
    ccu::Variable inputSliceStride;
    ccu::Variable currentRankSliceOutputOffset;
    ccu::Variable inputRepeatStride;
    ccu::Variable outputRepeatStride;
    ccu::Variable repeatNumVar;
    ccu::Variable repeatNumVarTemp;
    ccu::Variable isInputOutputEqual;
    GroupOpSizeVars goSizeNormal;
    GroupOpSizeVars goSizeLast;
    GroupOpSizeVars die1GoSizeNormal;
    GroupOpSizeVars die1GoSizeLast;
    ccu::Variable isRepeatIter;
    ccu::Variable sliceSize;

    ccu::Event event;
    ccu::LocalAddr localSrc_;
    ccu::LocalAddr localDst_;
    ccu::RemoteAddr remoteDst_;
};

CcuResult InitResource(KfcReduceScatterNhr2DieContext& ctx)
{
    if (ctx.channelCount == 0U || ctx.rank2ChannelIdx == nullptr || ctx.rank2ChannelIdx->size() != ctx.channelCount ||
        ctx.axisId >= ctx.axisSize || ctx.axisSize == 0U) {
        HCCL_ERROR(
            "[CcuKfcReduceScatterNHR1D2Die] invalid resource, channels[%u], axisId[%u], axisSize[%u]", ctx.channelCount,
            ctx.axisId, ctx.axisSize);
        return CCU_E_INTERNAL;
    }
    for (uint32_t channelIdx = 0; channelIdx < ctx.channelCount; ++channelIdx) {
        // 拷贝构造保存句柄共享的通道绑定变量，operator= 会在 PreSync 握手前快照旧槽位值
        ctx.input.push_back(ccu::GetResByChannel<ccu::Variable>(ctx.channels[channelIdx], INPUT_XN_ID));
        ctx.token.push_back(ccu::GetResByChannel<ccu::Variable>(ctx.channels[channelIdx], TOKEN_XN_ID));
    }
    // 本地槽 [channelCount]：值来自本轮参数帧，LoadNhr2DieArgs 值赋值无竞争
    ctx.input.push_back(ccu::Variable());
    ctx.token.push_back(ccu::Variable());
    ctx.resourceAllocated = false;
    return CCU_SUCCESS;
}

CcuResult PreSync(KfcReduceScatterNhr2DieContext& ctx)
{
    const uint32_t localIdx = ctx.channelCount;
    for (uint32_t i = 0; i < ctx.channelCount; i++) {
        CCU_CHK_RET(ccu::WriteVariableWithNotify(
            ctx.channels[i], ctx.input[localIdx], INPUT_XN_ID, CKE_IDX_0, 1U << INPUT_XN_ID));
        CCU_CHK_RET(ccu::WriteVariableWithNotify(
            ctx.channels[i], ctx.token[localIdx], TOKEN_XN_ID, CKE_IDX_0, 1U << TOKEN_XN_ID));
    }
    uint32_t allBit = 1U << INPUT_XN_ID | 1U << TOKEN_XN_ID;
    for (uint32_t i = 0; i < ctx.channelCount; i++) {
        CCU_CHK_RET(ccu::NotifyWait(ctx.channels[i], CKE_IDX_0, allBit));
    }
    return CCU_SUCCESS;
}

CcuResult PostSync(KfcReduceScatterNhr2DieContext& ctx)
{
    for (uint32_t i = 0; i < ctx.channelCount; i++) {
        CCU_CHK_RET(ccu::NotifyRecord(ctx.channels[i], CKE_IDX_0, 1U << POST_SYNC_ID));
    }
    for (uint32_t i = 0; i < ctx.channelCount; i++) {
        CCU_CHK_RET(ccu::NotifyWait(ctx.channels[i], CKE_IDX_0, 1U << POST_SYNC_ID));
    }
    return CCU_SUCCESS;
}

CcuResult DoRepeatWriteReduceSlices(
    KfcReduceScatterNhr2DieContext& ctx, const u32& toRank, ccu::LocalAddr& src, ccu::RemoteAddr& dst,
    const bool islastSlice)
{
    ccu::Variable repeatNumAdd;
    repeatNumAdd = 1;
    ctx.isRepeatIter = 0;

    auto toRankIt = ctx.rank2ChannelIdx->find(toRank);
    if (toRankIt == ctx.rank2ChannelIdx->end()) {
        HCCL_ERROR("[CcuKfcReduceScatterNHR1D2Die] rank2ChannelIdx not find toRank key [%u]", toRank);
        return CCU_E_PARA;
    }
    const u32& toRankIdx = toRankIt->second;
    ChannelHandle sendChannel = ctx.channels[toRankIdx];

    ctx.repeatNumVarTemp = ctx.repeatNumVar;
    CCU_WHILE(ctx.repeatNumVarTemp != UINT64_MAX)
    {
        CCU_IF(ctx.repeatNumVarTemp != UINT64_MAX) { ctx.repeatNumVarTemp += repeatNumAdd; }

        CCU_IF(ctx.isRepeatIter == 1)
        {
            src.addr += ctx.inputRepeatStride;
            dst.addr += ctx.inputRepeatStride;
        }
        CCU_IF(ctx.isRepeatIter == 0)
        {
            if (ctx.axisId == 1) {
                // die1起始偏移须与长度选择一致：last slice的die0份额为die0LastSliceSize而非die0Size（对齐hccl
                // 3bdd4a03修复）
                src.addr += (islastSlice ? ctx.die0LastSliceSize : ctx.die0Size);
                dst.addr += (islastSlice ? ctx.die0LastSliceSize : ctx.die0Size);
            }
        }
        ctx.sliceSize = (ctx.axisId == 0) ? (islastSlice ? ctx.die0LastSliceSize : ctx.die0Size) :
                                            (islastSlice ? ctx.die1LastSliceSize : ctx.die1Size);

        CCU_IF(ctx.sliceSize != 0)
        {
            CCU_CHK_RET(
                ccu::WriteReduce(sendChannel, dst, src, ctx.sliceSize, ctx.dataType, ctx.reduceOp, ctx.event, 1));
        }
        CCU_IF(ctx.sliceSize == 0) { CCU_CHK_RET(ccu::EventRecord(ctx.event, 1)); }
        CCU_CHK_RET(ccu::EventWait(ctx.event, 1));
        ctx.isRepeatIter = 1;
    }
    ctx.isRepeatIter = 0;
    return CCU_SUCCESS;
}

// 只发射单个 slice 的 WriteReduce/占位 EventRecord，不等待；事件位 = 1 << sliceSeq
CcuResult IssueReduceSlice2Die(
    KfcReduceScatterNhr2DieContext& ctx, const ChannelHandle& sendChannel, ccu::LocalAddr& src, ccu::RemoteAddr& dst,
    ccu::Variable& sliceSize, uint32_t sliceSeq)
{
    CCU_IF(sliceSize != 0)
    {
        CCU_CHK_RET(
            ccu::WriteReduce(sendChannel, dst, src, sliceSize, ctx.dataType, ctx.reduceOp, ctx.event, 1U << sliceSeq));
    }
    CCU_IF(sliceSize == 0) { CCU_CHK_RET(ccu::EventRecord(ctx.event, 1U << sliceSeq)); }
    return CCU_SUCCESS;
}

// 步内流水：本轮所有 slice 先全部发射（各占独立事件位），轮末一次 EventWait 批量等待
CcuResult DoPipelinedReduceSlices(
    KfcReduceScatterNhr2DieContext& ctx, const KfcNhrStepInfo& nhrStepInfo,
    const std::vector<ccu::Variable>& inputSliceOffset, const u32& toRankIdx)
{
    const uint32_t sliceNum = static_cast<uint32_t>(nhrStepInfo.txSliceIdxs.size());
    const uint16_t waitMask = static_cast<uint16_t>((1U << sliceNum) - 1U);
    // turnOffset 仅累计 repeat 轮次间的步进；die1 起始偏移须逐 slice 按长度档位选择
    // （对齐 hccl 3bdd4a03 修复：last slice 的 die0 份额为 die0LastSliceSize 而非 die0Size）
    ccu::Variable turnOffset;
    ccu::Variable repeatNumAdd;
    turnOffset = 0;
    repeatNumAdd = 1;
    ctx.repeatNumVarTemp = ctx.repeatNumVar;
    CCU_WHILE(ctx.repeatNumVarTemp != UINT64_MAX)
    {
        ctx.repeatNumVarTemp += repeatNumAdd;
        for (uint32_t sliceSeq = 0; sliceSeq < sliceNum; ++sliceSeq) {
            const uint32_t sendSliceIdx = nhrStepInfo.txSliceIdxs[sliceSeq];
            const bool islastSlice = (sendSliceIdx + 1 == ctx.rankSize);
            ctx.remoteDst_.addr = ctx.input[toRankIdx];
            ctx.remoteDst_.addr += inputSliceOffset[sendSliceIdx];
            ctx.remoteDst_.addr += turnOffset;
            ctx.localSrc_.addr = ctx.input[ctx.channelCount];
            ctx.localSrc_.addr += inputSliceOffset[sendSliceIdx];
            ctx.localSrc_.addr += turnOffset;
            if (ctx.axisId == 1) {
                ctx.remoteDst_.addr += (islastSlice ? ctx.die0LastSliceSize : ctx.die0Size);
                ctx.localSrc_.addr += (islastSlice ? ctx.die0LastSliceSize : ctx.die0Size);
            }
            ccu::Variable& sliceSizeVar = (ctx.axisId == 0) ? (islastSlice ? ctx.die0LastSliceSize : ctx.die0Size) :
                                                              (islastSlice ? ctx.die1LastSliceSize : ctx.die1Size);
            CCU_CHK_RET(IssueReduceSlice2Die(
                ctx, ctx.channels[toRankIdx], ctx.localSrc_, ctx.remoteDst_, sliceSizeVar, sliceSeq));
        }
        CCU_CHK_RET(ccu::EventWait(ctx.event, waitMask));
        turnOffset += ctx.inputRepeatStride;
    }
    return CCU_SUCCESS;
}

// 串行回退（slice 超 16 位预算或空步）：发一个等一个
CcuResult DoSerialReduceSlices(
    KfcReduceScatterNhr2DieContext& ctx, const KfcNhrStepInfo& nhrStepInfo,
    const std::vector<ccu::Variable>& inputSliceOffset, const u32& toRankIdx)
{
    for (const u32& sendSliceIdx : nhrStepInfo.txSliceIdxs) {
        ctx.remoteDst_.addr = ctx.input[toRankIdx];
        ctx.remoteDst_.addr += inputSliceOffset[sendSliceIdx];
        ctx.localSrc_.addr = ctx.input[ctx.channelCount];
        ctx.localSrc_.addr += inputSliceOffset[sendSliceIdx];

        // die1 段起始偏移须按 slice 长度档位选择（对齐 hccl 3bdd4a03 修复）
        const bool islastSlice = (sendSliceIdx + 1 == ctx.rankSize);
        CCU_CHK_RET(DoRepeatWriteReduceSlices(ctx, nhrStepInfo.toRank, ctx.localSrc_, ctx.remoteDst_, islastSlice));
    }
    return CCU_SUCCESS;
}

CcuResult DoRepeatReduceScatterNHRSingleStep(
    KfcReduceScatterNhr2DieContext& ctx, const KfcNhrStepInfo& nhrStepInfo,
    const std::vector<ccu::Variable>& inputSliceOffset)
{
    auto toRankIt = ctx.rank2ChannelIdx->find(nhrStepInfo.toRank);
    if (toRankIt == ctx.rank2ChannelIdx->end()) {
        HCCL_ERROR("[CcuKfcReduceScatterNHR1D2Die] rank2ChannelIdx not find toRank key [%u]", nhrStepInfo.toRank);
        return CCU_E_PARA;
    }
    const u32& toRankIdx = toRankIt->second;

    auto fromRankIt = ctx.rank2ChannelIdx->find(nhrStepInfo.fromRank);
    if (fromRankIt == ctx.rank2ChannelIdx->end()) {
        HCCL_ERROR("[CcuKfcReduceScatterNHR1D2Die] rank2ChannelIdx not find fromRank key [%u]", nhrStepInfo.fromRank);
        return CCU_E_PARA;
    }
    const u32& fromRankIdx = fromRankIt->second;

    const uint32_t localIdx = ctx.channelCount;
    ctx.remoteDst_.token = ctx.token[toRankIdx];
    ctx.localSrc_.token = ctx.token[localIdx];

    // step 非 0 时先做步间就绪同步，保证对端上一轮读取已完成
    if (nhrStepInfo.step != 0U) {
        CCU_CHK_RET(ccu::NotifyRecord(ctx.channels[fromRankIdx], CKE_IDX_0, 1U << STEP_PRE_SYNC_ID));
        CCU_CHK_RET(ccu::NotifyWait(ctx.channels[toRankIdx], CKE_IDX_0, 1U << STEP_PRE_SYNC_ID));
    }
    // 发射期分流（宿主期值必须用普通 if）：slice 数不超 16 位预算时走步内流水
    const uint32_t sliceNum = static_cast<uint32_t>(nhrStepInfo.txSliceIdxs.size());
    HCCL_INFO(
        "[CcuKfcReduceScatterNHR1D2Die] step begin, step[%u], fromRank[%u], toRank[%u], sliceNum[%u]", nhrStepInfo.step,
        nhrStepInfo.fromRank, nhrStepInfo.toRank, sliceNum);
    if (sliceNum != 0U && sliceNum <= RS_NHR_2DIE_EVENT_BIT_BUDGET) {
        CCU_CHK_RET(DoPipelinedReduceSlices(ctx, nhrStepInfo, inputSliceOffset, toRankIdx));
    } else {
        CCU_CHK_RET(DoSerialReduceSlices(ctx, nhrStepInfo, inputSliceOffset, toRankIdx));
    }
    HCCL_INFO("[CcuKfcReduceScatterNHR1D2Die] step data done, step[%u]", nhrStepInfo.step);

    CCU_CHK_RET(ccu::NotifyRecord(ctx.channels[toRankIdx], CKE_IDX_0, 1U << STEP_POST_SYNC_ID));
    CCU_CHK_RET(ccu::NotifyWait(ctx.channels[fromRankIdx], CKE_IDX_0, 1U << STEP_POST_SYNC_ID));
    HCCL_INFO("[CcuKfcReduceScatterNHR1D2Die] step end, step[%u]", nhrStepInfo.step);

    return CCU_SUCCESS;
}

// 所有修改都在 input 上进行，最后把本 rank 分片从 input 搬到 output
CcuResult DoCopyInputToOutput(KfcReduceScatterNhr2DieContext& ctx, const std::vector<ccu::Variable>& inputSliceOffset)
{
    const uint32_t localIdx = ctx.channelCount;
    ctx.localSrc_.addr = ctx.input[localIdx];
    ctx.localSrc_.addr += inputSliceOffset[ctx.rankId];
    ctx.localSrc_.token = ctx.token[localIdx];
    ctx.localDst_.addr = ctx.output;
    ctx.localDst_.addr += ctx.currentRankSliceOutputOffset;
    ctx.localDst_.token = ctx.token[localIdx];

    ccu::Variable repeatNumAdd;
    repeatNumAdd = 1;
    ctx.isRepeatIter = 0;
    const bool islastSlice = (ctx.rankId + 1 == ctx.rankSize);
    CCU_WHILE(ctx.repeatNumVar != UINT64_MAX)
    {
        ctx.repeatNumVar += repeatNumAdd;
        CCU_IF(ctx.isRepeatIter == 1)
        {
            ctx.localSrc_.addr += ctx.inputRepeatStride;
            ctx.localDst_.addr += ctx.outputRepeatStride;
        }
        CCU_IF(ctx.isRepeatIter == 0)
        {
            if (ctx.axisId == 1) {
                // die1起始偏移须与长度档位一致（对齐 hccl 3bdd4a03 修复）
                ctx.localSrc_.addr += (islastSlice ? ctx.die0LastSliceSize : ctx.die0Size);
                ctx.localDst_.addr += (islastSlice ? ctx.die0LastSliceSize : ctx.die0Size);
            }
        }
        ccu::Variable& localSliceSize = (ctx.axisId == 0) ? (islastSlice ? ctx.die0LastSliceSize : ctx.die0Size) :
                                                            (islastSlice ? ctx.die1LastSliceSize : ctx.die1Size);
        GroupOpSizeVars& goSize = (ctx.axisId == 0) ? (islastSlice ? ctx.goSizeLast : ctx.goSizeNormal) :
                                                      (islastSlice ? ctx.die1GoSizeLast : ctx.die1GoSizeNormal);
        CCU_IF(localSliceSize != 0)
        {
            CCU_IF(ctx.isInputOutputEqual == 0)
            {
                ccu::LocalAddr localDst;
                localDst.addr = ctx.localDst_.addr;
                localDst.token = ctx.localDst_.token;
                ccu::LocalAddr localSrc;
                localSrc.addr = ctx.localSrc_.addr;
                localSrc.token = ctx.localSrc_.token;
                // A6 必须显式传 GetCcuVersion() 才会走 GroupCopyV2
                CCU_CHK_RET(GroupCopy(ctx, localDst, localSrc, goSize, GetCcuVersion()));
            }
        }
        ctx.isRepeatIter = 1;
    }
    return CCU_SUCCESS;
}

CcuResult DoRepeatReduceScatterNHR(KfcReduceScatterNhr2DieContext& ctx)
{
    ccu::Variable tmpSliceOffset;
    tmpSliceOffset = 0;
    // 每个 rank 读取的 sliceIdx 偏移：inputAddr 加上该偏移得到各 slice 地址
    std::vector<ccu::Variable> inputSliceOffset;
    for (u64 i = 0; i < ctx.rankSize; i++) {
        inputSliceOffset.push_back(ccu::Variable{});
        inputSliceOffset[i] = tmpSliceOffset;
        tmpSliceOffset += ctx.inputSliceStride;
    }

    for (const auto& nhrStepInfo : *ctx.stepInfoVector) {
        CCU_CHK_RET(DoRepeatReduceScatterNHRSingleStep(ctx, nhrStepInfo, inputSliceOffset));
    }
    HCCL_INFO("[CcuKfcReduceScatterNHR1D2Die] all steps done, begin copy input to output");
    return DoCopyInputToOutput(ctx, inputSliceOffset);
}
} // namespace

void LoadGoSizeVars(
    GroupOpSizeVars& go, ccu::Variable addrOffset, ccu::Variable loopParam, ccu::Variable parallelParam,
    ccu::Variable residual)
{
    go.addrOffset = addrOffset;
    go.loopParam = loopParam;
    go.parallelParam = parallelParam;
    go.residual = residual;
}

void LoadNhr2DieArgs(
    KfcReduceScatterNhr2DieContext& ctx, ccu::Variable inputAddr, ccu::Variable outputAddr, ccu::Variable tokenInfo,
    ccu::Variable die0Size, ccu::Variable die1Size, ccu::Variable die0LastSliceSize, ccu::Variable die1LastSliceSize,
    ccu::Variable inputSliceStride, ccu::Variable currentRankSliceOutputOffset, ccu::Variable inputRepeatStride,
    ccu::Variable outputRepeatStride, ccu::Variable repeatNumVar, ccu::Variable isInputOutputEqual,
    ccu::Variable goSizeNormalAddrOffset, ccu::Variable goSizeNormalLoopParam, ccu::Variable goSizeNormalParallelParam,
    ccu::Variable goSizeNormalResidual, ccu::Variable goSizeLastAddrOffset, ccu::Variable goSizeLastLoopParam,
    ccu::Variable goSizeLastParallelParam, ccu::Variable goSizeLastResidual, ccu::Variable die1GoSizeNormalAddrOffset,
    ccu::Variable die1GoSizeNormalLoopParam, ccu::Variable die1GoSizeNormalParallelParam,
    ccu::Variable die1GoSizeNormalResidual, ccu::Variable die1GoSizeLastAddrOffset,
    ccu::Variable die1GoSizeLastLoopParam, ccu::Variable die1GoSizeLastParallelParam,
    ccu::Variable die1GoSizeLastResidual)
{
    const uint32_t localIdx = ctx.channelCount;
    ctx.input[localIdx] = inputAddr;
    ctx.output = outputAddr;
    ctx.token[localIdx] = tokenInfo;
    ctx.die0Size = die0Size;
    ctx.die1Size = die1Size;
    ctx.die0LastSliceSize = die0LastSliceSize;
    ctx.die1LastSliceSize = die1LastSliceSize;
    ctx.inputSliceStride = inputSliceStride;
    ctx.currentRankSliceOutputOffset = currentRankSliceOutputOffset;
    ctx.inputRepeatStride = inputRepeatStride;
    ctx.outputRepeatStride = outputRepeatStride;
    ctx.repeatNumVar = repeatNumVar;
    ctx.isInputOutputEqual = isInputOutputEqual;
    LoadGoSizeVars(
        ctx.goSizeNormal, goSizeNormalAddrOffset, goSizeNormalLoopParam, goSizeNormalParallelParam,
        goSizeNormalResidual);
    LoadGoSizeVars(
        ctx.goSizeLast, goSizeLastAddrOffset, goSizeLastLoopParam, goSizeLastParallelParam, goSizeLastResidual);
    LoadGoSizeVars(
        ctx.die1GoSizeNormal, die1GoSizeNormalAddrOffset, die1GoSizeNormalLoopParam, die1GoSizeNormalParallelParam,
        die1GoSizeNormalResidual);
    LoadGoSizeVars(
        ctx.die1GoSizeLast, die1GoSizeLastAddrOffset, die1GoSizeLastLoopParam, die1GoSizeLastParallelParam,
        die1GoSizeLastResidual);
}

CcuResult CcuKfcReduceScatterNHR1D2DieMem2MemKernel(
    ccu::Variable inputAddr, ccu::Variable outputAddr, ccu::Variable tokenInfo, ccu::Variable die0Size,
    ccu::Variable die1Size, ccu::Variable die0LastSliceSize, ccu::Variable die1LastSliceSize,
    ccu::Variable inputSliceStride, ccu::Variable currentRankSliceOutputOffset, ccu::Variable inputRepeatStride,
    ccu::Variable outputRepeatStride, ccu::Variable repeatNumVar, ccu::Variable isInputOutputEqual,
    ccu::Variable goSizeNormalAddrOffset, ccu::Variable goSizeNormalLoopParam, ccu::Variable goSizeNormalParallelParam,
    ccu::Variable goSizeNormalResidual, ccu::Variable goSizeLastAddrOffset, ccu::Variable goSizeLastLoopParam,
    ccu::Variable goSizeLastParallelParam, ccu::Variable goSizeLastResidual, ccu::Variable die1GoSizeNormalAddrOffset,
    ccu::Variable die1GoSizeNormalLoopParam, ccu::Variable die1GoSizeNormalParallelParam,
    ccu::Variable die1GoSizeNormalResidual, ccu::Variable die1GoSizeLastAddrOffset,
    ccu::Variable die1GoSizeLastLoopParam, ccu::Variable die1GoSizeLastParallelParam,
    ccu::Variable die1GoSizeLastResidual, const ChannelHandle channels[], uint32_t channelCount, uint32_t rankSize,
    uint32_t rankId, uint32_t axisId, uint32_t axisSize, const HcclDataType& dataType, const HcclDataType& outputType,
    const HcclReduceOp& reduceType, const std::vector<KfcNhrStepInfo>& stepInfoVector,
    const std::map<uint32_t, uint32_t>& rank2ChannelIdx)
{
    KfcReduceScatterNhr2DieContext ctx;
    ctx.channels = channels;
    ctx.channelCount = channelCount;
    ctx.rankSize = rankSize;
    ctx.rankId = rankId;
    ctx.axisId = axisId;
    ctx.axisSize = axisSize;
    ctx.dataType = dataType;
    ctx.outputDataType = outputType;
    if (ctx.outputDataType == HcclDataType::HCCL_DATA_TYPE_RESERVED) {
        ctx.outputDataType = dataType;
    }
    ctx.reduceOp = reduceType;
    ctx.stepInfoVector = &stepInfoVector;
    ctx.rank2ChannelIdx = &rank2ChannelIdx;
    InitCcuKernelCtxBase(ctx);
    CCU_CHK_RET(InitResource(ctx));

    LoadNhr2DieArgs(
        ctx, inputAddr, outputAddr, tokenInfo, die0Size, die1Size, die0LastSliceSize, die1LastSliceSize,
        inputSliceStride, currentRankSliceOutputOffset, inputRepeatStride, outputRepeatStride, repeatNumVar,
        isInputOutputEqual, goSizeNormalAddrOffset, goSizeNormalLoopParam, goSizeNormalParallelParam,
        goSizeNormalResidual, goSizeLastAddrOffset, goSizeLastLoopParam, goSizeLastParallelParam, goSizeLastResidual,
        die1GoSizeNormalAddrOffset, die1GoSizeNormalLoopParam, die1GoSizeNormalParallelParam, die1GoSizeNormalResidual,
        die1GoSizeLastAddrOffset, die1GoSizeLastLoopParam, die1GoSizeLastParallelParam, die1GoSizeLastResidual);

    HCCL_INFO(
        "[CcuKfcReduceScatterNHR1D2Die] run, rankId[%u], rankSize[%u], axisId[%u], axisSize[%u], dataType[%d]",
        ctx.rankId, ctx.rankSize, ctx.axisId, ctx.axisSize, ctx.dataType);
    HCCL_INFO("[CcuKfcReduceScatterNHR1D2Die] pre-sync begin");
    CCU_CHK_RET(PreSync(ctx));
    HCCL_INFO("[CcuKfcReduceScatterNHR1D2Die] pre-sync done, begin reduce scatter steps");
    CCU_CHK_RET(DoRepeatReduceScatterNHR(ctx));
    HCCL_INFO("[CcuKfcReduceScatterNHR1D2Die] reduce scatter steps done, begin post-sync");
    CCU_CHK_RET(PostSync(ctx));
    HCCL_INFO("[CcuKfcReduceScatterNHR1D2Die] end.");

    return CCU_SUCCESS;
}

} // namespace mc2_ops_hccl
