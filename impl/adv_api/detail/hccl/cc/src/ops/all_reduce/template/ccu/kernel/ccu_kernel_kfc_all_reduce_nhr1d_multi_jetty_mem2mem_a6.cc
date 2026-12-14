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
#include "ccu_kernel_kfc_all_reduce_nhr1d_multi_jetty_mem2mem_a6.h"

namespace mc2_ops_hccl {
namespace {
// XN 槽位与 CKE 信号位定义
// （本 kernel 远端 XN 只挂 OUTPUT/TOKEN 两个槽，PreSync 广播本端地址后对端 GetResByChannel 读取）。
constexpr uint16_t AR_ML_OUTPUT_XN_ID = 0;
constexpr uint16_t AR_ML_TOKEN_XN_ID = 1;
constexpr uint16_t AR_ML_CKE_IDX_0 = 0;
// PreSync 完成位：bit0 = 本端 output 地址已广播，bit1 = 本端 token 已广播
constexpr uint16_t AR_ML_OUTPUT_BIT = 1U << 0;
constexpr uint16_t AR_ML_TOKEN_BIT = 1U << 1;
// 步间握手位：bit2 = RS 步就绪（step!=0 先行通知），bit4 = RS 步完成，bit5 = AG 步完成
constexpr uint16_t AR_ML_STEP_PRE_SYNC_BIT = 1U << 2;
constexpr uint16_t AR_ML_STEP0_POST_SYNC_BIT = 1U << 4;
constexpr uint16_t AR_ML_STEP1_POST_SYNC_BIT = 1U << 5;
// 单个 event 对象可用地标数（16 位一个 CKE），步内在途 slice 数超预算时回退逐 slice 等待
constexpr uint32_t AR_ML_EVENT_BIT_BUDGET = 16U;

constexpr uint32_t NHR_NUM_2 = 2;

struct KfcAllReduceNhrMultiLinkContext : CcuKernelCtxBase {
    const ChannelHandle* channels = nullptr;
    uint32_t channelCount = 0;
    uint32_t rankSize = 0;
    uint32_t rankId = 0; // 子通信域虚拟 rankid
    uint32_t jettyNum = 1;
    HcclDataType dataType = HcclDataType::HCCL_DATA_TYPE_RESERVED;
    HcclDataType outputDataType = HcclDataType::HCCL_DATA_TYPE_RESERVED;
    HcclReduceOp reduceOp = HcclReduceOp::HCCL_REDUCE_SUM;
    const std::vector<KfcNhrStepInfo>* stepInfoVector = nullptr;
    const std::map<uint32_t, uint32_t>* rank2ChannelIdx = nullptr;

    // 由 dispatch 显式传入的参数（[对端]=远端 GetResByChannel，[rankId]=本端参数/ctx.token）
    ccu::Variable input;
    std::vector<ccu::Variable> output;
    std::vector<ccu::Variable> token;
    ccu::Variable isInputOutputEqual;
    ccu::Variable dataSizePerRank;
    ccu::Variable dataSizePerPort;
    ccu::Variable lastRankSliceSize;
    ccu::Variable lastPortSliceSize;

    ccu::Event localEvent;
    std::vector<ccu::Variable> sliceOffset;

    ccu::LocalAddr localSrc;
    ccu::LocalAddr localDst;
    ccu::RemoteAddr remoteDst;
};

CcuResult InitResource(KfcAllReduceNhrMultiLinkContext& ctx)
{
    if (ctx.channelCount == 0U || ctx.rankSize == 0U || ctx.rankId >= ctx.rankSize || ctx.rank2ChannelIdx == nullptr ||
        ctx.stepInfoVector == nullptr || ctx.jettyNum == 0U || ctx.jettyNum > AR_ML_EVENT_BIT_BUDGET) {
        HCCL_ERROR(
            "[CcuKernelKfcAllReduceNHR1DMultiJettyMem2Mem] invalid resource, rankSize[%u], rankId[%u], "
            "channelCount[%u], rank2ChannelIdx[%s], rank2ChannelIdxSize[%zu], stepInfoVector[%s], "
            "jettyNum[%u] (valid range [1, %u])",
            ctx.rankSize, ctx.rankId, ctx.channelCount, ctx.rank2ChannelIdx == nullptr ? "null" : "valid",
            ctx.rank2ChannelIdx == nullptr ? static_cast<size_t>(0) : ctx.rank2ChannelIdx->size(),
            ctx.stepInfoVector == nullptr ? "null" : "valid", ctx.jettyNum, AR_ML_EVENT_BIT_BUDGET);
        return CCU_E_INTERNAL;
    }
    // 本 rank 的 output/token 占用 [rankId] 槽（dispatch 传参/ctx.token），
    // 各对端从其通道的 OUTPUT/TOKEN XN 槽位取远端地址与 token。
    ctx.output.resize(ctx.rankSize);
    ctx.token.resize(ctx.rankSize);
    for (uint32_t peerRankId = 0; peerRankId < ctx.rankSize; peerRankId++) {
        if (peerRankId == ctx.rankId) {
            continue; // 本 rank
        }
        const auto it = ctx.rank2ChannelIdx->find(peerRankId);
        if (it == ctx.rank2ChannelIdx->end()) {
            continue;
        }
        const uint32_t channelIdx = it->second;
        HCCL_DEBUG(
            "[CcuKernelKfcAllReduceNHR1DMultiJettyMem2Mem] MyRank[%u], peerRankId[%u], ChannelId[%u]", ctx.rankId,
            peerRankId, channelIdx);
        ctx.output[peerRankId] = ccu::GetResByChannel<ccu::Variable>(ctx.channels[channelIdx], AR_ML_OUTPUT_XN_ID);
        ctx.token[peerRankId] = ccu::GetResByChannel<ccu::Variable>(ctx.channels[channelIdx], AR_ML_TOKEN_XN_ID);
    }
    ctx.resourceAllocated = false;
    return CCU_SUCCESS;
}

// 先向所有通道广播本端 output 地址与 token（携带 CKE 置位），
// 再等所有通道的两位置齐——保证后续 WriteReduce/Write 的目的地址与 token 均已就绪。
CcuResult PreSync(KfcAllReduceNhrMultiLinkContext& ctx)
{
    for (uint32_t i = 0; i < ctx.channelCount; i++) {
        CCU_CHK_RET(ccu::WriteVariableWithNotify(
            ctx.channels[i], ctx.output[ctx.rankId], AR_ML_OUTPUT_XN_ID, AR_ML_CKE_IDX_0, AR_ML_OUTPUT_BIT));
        CCU_CHK_RET(ccu::WriteVariableWithNotify(
            ctx.channels[i], ctx.token[ctx.rankId], AR_ML_TOKEN_XN_ID, AR_ML_CKE_IDX_0, AR_ML_TOKEN_BIT));
    }
    const uint16_t waitMask = AR_ML_OUTPUT_BIT | AR_ML_TOKEN_BIT;
    for (uint32_t i = 0; i < ctx.channelCount; i++) {
        CCU_CHK_RET(ccu::NotifyWait(ctx.channels[i], AR_ML_CKE_IDX_0, waitMask));
    }
    return CCU_SUCCESS;
}

std::vector<u32> GetNonTxSliceIdxs(const std::vector<u32>& txSliceIdxs, uint32_t rankSize)
{
    // step0 未参与发送的 slice 需本地搬到 output。
    std::vector<bool> isTx(rankSize, false);
    for (u32 idx : txSliceIdxs) {
        if (idx < rankSize) {
            isTx[idx] = true;
        }
    }

    std::vector<u32> nonTxSliceIdxs;
    for (u32 idx = 0; idx < rankSize; ++idx) {
        if (!isTx[idx]) {
            nonTxSliceIdxs.push_back(idx);
        }
    }
    return nonTxSliceIdxs;
}

// 本地整 rank 分片拷贝（末 rank 分片尺寸可能不同）。
CcuResult DoLocalCopySlice(
    KfcAllReduceNhrMultiLinkContext& ctx, ccu::LocalAddr& src, ccu::LocalAddr& dst, const u32& copySliceIdx,
    u32 signalIndex)
{
    const bool islastSlice = (copySliceIdx + 1 == ctx.rankSize);
    ccu::Variable& sliceSize = islastSlice ? ctx.lastRankSliceSize : ctx.dataSizePerRank;
    CCU_IF(sliceSize != 0) { ccu::LocalCopy(dst, src, sliceSize, ctx.localEvent, 1U << signalIndex); }
    CCU_ELSE { ccu::EventRecord(ctx.localEvent, 1U << signalIndex); }
    return CCU_SUCCESS;
}

// 非 in-place 时把 step0 不发送的 slice 从 input 拷到本端 output。
CcuResult LocalCopySlices(KfcAllReduceNhrMultiLinkContext& ctx)
{
    // 空 step 序列（退化通信域）：无步可走，本地无需补份，跳过 [0] 访问避免越界
    if (ctx.stepInfoVector->empty()) {
        return CCU_SUCCESS;
    }
    ccu::Variable tmpSliceOffset;
    tmpSliceOffset = 0;
    for (u64 i = 0; i < ctx.rankSize; i++) {
        ctx.sliceOffset.push_back(ccu::Variable());
        ctx.sliceOffset[i] = tmpSliceOffset;
        tmpSliceOffset += ctx.dataSizePerRank;
    }

    CCU_IF(ctx.isInputOutputEqual == 0)
    {
        const KfcNhrStepInfo& nhrStepInfo = (*ctx.stepInfoVector)[0];
        const std::vector<u32> nonTxSliceIdxList = GetNonTxSliceIdxs(nhrStepInfo.txSliceIdxs, ctx.rankSize);
        for (u32 i = 0; i < nonTxSliceIdxList.size(); i++) {
            const u32 nonTxSliceIdx = nonTxSliceIdxList[i];

            if (i != 0) {
                if (i % AR_ML_EVENT_BIT_BUDGET == 0) {
                    CCU_CHK_RET(ccu::EventWait(ctx.localEvent, (1U << AR_ML_EVENT_BIT_BUDGET) - 1U));
                }
            }

            ctx.localSrc.addr = ctx.input;
            ctx.localSrc.addr += ctx.sliceOffset[nonTxSliceIdx];
            ctx.localSrc.token = ctx.token[ctx.rankId];

            ctx.localDst.addr = ctx.output[ctx.rankId];
            ctx.localDst.addr += ctx.sliceOffset[nonTxSliceIdx];
            ctx.localDst.token = ctx.token[ctx.rankId];

            CCU_CHK_RET(DoLocalCopySlice(ctx, ctx.localSrc, ctx.localDst, nonTxSliceIdx, i % AR_ML_EVENT_BIT_BUDGET));
        }
        // 最后一组 slice 可能不足 16 个，也可能正好 16 个；size%16 为 0 时需等待满 16 个 bit。
        // 空列表场景下未进入循环，不产生任何 event bit，跳过 EventWait 避免死锁。
        if (!nonTxSliceIdxList.empty()) {
            const u32 lastGroupSize = ((nonTxSliceIdxList.size() - 1U) % AR_ML_EVENT_BIT_BUDGET) + 1U;
            CCU_CHK_RET(ccu::EventWait(ctx.localEvent, (1U << lastGroupSize) - 1U));
        }
    }
    return CCU_SUCCESS;
}

// 单个 rank 分片按 jetty 拆段 WriteReduce 到对端 output
// （非末 jetty 段用 dataSizePerPort，末段用 lastPortSliceSize）。
CcuResult DoWriteReduceSlice(
    KfcAllReduceNhrMultiLinkContext& ctx, const u32& toRank, ccu::LocalAddr& src, ccu::RemoteAddr& dst,
    const u32& sendSliceIdx, u32 signalIndex)
{
    const ChannelHandle sendChannel = ctx.channels[ctx.rank2ChannelIdx->at(toRank)];
    const bool islastSlice = (sendSliceIdx + 1 == ctx.rankSize);
    ccu::Variable& lastSliceSize = islastSlice ? ctx.lastPortSliceSize : ctx.dataSizePerPort;

    // 事件位按 (slice 基位 + jetty 序) 分配
    CCU_IF(ctx.dataSizePerPort != 0)
    {
        for (uint32_t jettyId = 0; jettyId + 1U < ctx.jettyNum; ++jettyId) {
            ccu::WriteReduce(
                sendChannel, dst, src, ctx.dataSizePerPort, ctx.dataType, ctx.reduceOp, ctx.localEvent,
                1U << (signalIndex + jettyId));
            src.addr += ctx.dataSizePerPort;
            dst.addr += ctx.dataSizePerPort;
        }
    }
    CCU_ELSE
    {
        for (uint32_t jettyId = 0; jettyId + 1U < ctx.jettyNum; ++jettyId) {
            ccu::EventRecord(ctx.localEvent, 1U << (signalIndex + jettyId));
        }
    }
    const uint32_t lastJettyId = ctx.jettyNum - 1U;
    const uint16_t lastMask = static_cast<uint16_t>(1U << (signalIndex + lastJettyId));
    CCU_IF(lastSliceSize != 0)
    {
        ccu::WriteReduce(sendChannel, dst, src, lastSliceSize, ctx.dataType, ctx.reduceOp, ctx.localEvent, lastMask);
    }
    CCU_ELSE { ccu::EventRecord(ctx.localEvent, lastMask); }
    return CCU_SUCCESS;
}

// step!=0 先做步间就绪握手；step0 源为 input，
// 其余步源为本端 output（上一步 WriteReduce 的落点）；步末完成握手（bit4）。
CcuResult DoReduceScatterNHRSingleStep(KfcAllReduceNhrMultiLinkContext& ctx, const KfcNhrStepInfo& nhrStepInfo)
{
    const u32& toRankIdx = ctx.rank2ChannelIdx->at(nhrStepInfo.toRank);
    const u32& fromRankIdx = ctx.rank2ChannelIdx->at(nhrStepInfo.fromRank);
    const ChannelHandle sendChannel = ctx.channels[toRankIdx];
    const ChannelHandle recvChannel = ctx.channels[fromRankIdx];
    const std::vector<u32>& sendSliceIdxList = nhrStepInfo.txSliceIdxs;

    ctx.localSrc.token = ctx.token[ctx.rankId];
    ctx.remoteDst.token = ctx.token[nhrStepInfo.toRank];

    if (nhrStepInfo.step != 0U) {
        // 通知 fromRank 可以写入；等待 toRank 通知其可以写入
        CCU_CHK_RET(ccu::NotifyRecord(recvChannel, AR_ML_CKE_IDX_0, AR_ML_STEP_PRE_SYNC_BIT));
        CCU_CHK_RET(ccu::NotifyWait(sendChannel, AR_ML_CKE_IDX_0, AR_ML_STEP_PRE_SYNC_BIT));
    }

    // 事件位预算按 jetty 均分：每 slice 占 jettyNum 位（jetty=1 时即 16 slice/组）。jettyNum 不整除
    // 位预算时组内实际占位 slicePerGroup*jettyNum < 16，组边界等待掩码须按实际位宽计算，否则等待
    // 永不置位的高位导致挂死
    const uint32_t slicePerGroup = AR_ML_EVENT_BIT_BUDGET / ctx.jettyNum;
    for (u32 i = 0; i < sendSliceIdxList.size(); i++) {
        const u32 sendSliceIdx = sendSliceIdxList[i];

        if (i != 0) {
            if (i % slicePerGroup == 0) {
                CCU_CHK_RET(ccu::EventWait(ctx.localEvent, (1U << (slicePerGroup * ctx.jettyNum)) - 1U));
            }
        }

        if (nhrStepInfo.step == 0) {
            ctx.localSrc.addr = ctx.input;
            ctx.localSrc.addr += ctx.sliceOffset[sendSliceIdx];
        } else {
            ctx.localSrc.addr = ctx.output[ctx.rankId];
            ctx.localSrc.addr += ctx.sliceOffset[sendSliceIdx];
        }

        ctx.remoteDst.addr = ctx.output[nhrStepInfo.toRank];
        ctx.remoteDst.addr += ctx.sliceOffset[sendSliceIdx];

        CCU_CHK_RET(DoWriteReduceSlice(
            ctx, nhrStepInfo.toRank, ctx.localSrc, ctx.remoteDst, sendSliceIdx, (i % slicePerGroup) * ctx.jettyNum));
    }
    if (!sendSliceIdxList.empty()) {
        const u32 lastGroupSlices = ((sendSliceIdxList.size() - 1U) % slicePerGroup) + 1U;
        const u32 lastGroupBits = lastGroupSlices * ctx.jettyNum;
        CCU_CHK_RET(ccu::EventWait(ctx.localEvent, (1U << lastGroupBits) - 1U));
    }

    // 通知 toRank 数据写入完毕；等待 fromRank 通知写入完毕
    CCU_CHK_RET(ccu::NotifyRecord(sendChannel, AR_ML_CKE_IDX_0, AR_ML_STEP0_POST_SYNC_BIT));
    CCU_CHK_RET(ccu::NotifyWait(recvChannel, AR_ML_CKE_IDX_0, AR_ML_STEP0_POST_SYNC_BIT));

    HCCL_DEBUG(
        "[CcuKernelKfcAllReduceNHR1DMultiJettyMem2Mem][DoReduceScatterNHRSingleStep] rank %u step %u, toRank=%u, "
        "fromRank=%u, nSlice=%zu",
        ctx.rankId, nhrStepInfo.step, nhrStepInfo.toRank, nhrStepInfo.fromRank, sendSliceIdxList.size());
    return CCU_SUCCESS;
}

// step 序列前一半为 reduce-scatter 段。
CcuResult DoReduceScatterNHR(KfcAllReduceNhrMultiLinkContext& ctx)
{
    for (u64 i = 0; i < ctx.stepInfoVector->size() / NHR_NUM_2; i++) {
        const KfcNhrStepInfo& nhrStepInfo = (*ctx.stepInfoVector)[i];
        CCU_CHK_RET(DoReduceScatterNHRSingleStep(ctx, nhrStepInfo));
    }
    return CCU_SUCCESS;
}

// AG 段为纯远端 Write（不 reduce），分片口径同 RS 段。
CcuResult DoSendRecvSlice(
    KfcAllReduceNhrMultiLinkContext& ctx, const u32& toRank, ccu::LocalAddr& src, ccu::RemoteAddr& dst,
    const u32& sendSliceIdx, u32 signalIndex)
{
    const ChannelHandle sendChannel = ctx.channels[ctx.rank2ChannelIdx->at(toRank)];
    const bool islastSlice = (sendSliceIdx + 1 == ctx.rankSize);
    ccu::Variable& lastSliceSize = islastSlice ? ctx.lastPortSliceSize : ctx.dataSizePerPort;

    // 事件位按 (slice 基位 + jetty 序) 分配
    CCU_IF(ctx.dataSizePerPort != 0)
    {
        for (uint32_t jettyId = 0; jettyId + 1U < ctx.jettyNum; ++jettyId) {
            ccu::Write(sendChannel, dst, src, ctx.dataSizePerPort, ctx.localEvent, 1U << (signalIndex + jettyId));
            src.addr += ctx.dataSizePerPort;
            dst.addr += ctx.dataSizePerPort;
        }
    }
    CCU_ELSE
    {
        for (uint32_t jettyId = 0; jettyId + 1U < ctx.jettyNum; ++jettyId) {
            ccu::EventRecord(ctx.localEvent, 1U << (signalIndex + jettyId));
        }
    }
    const uint32_t lastJettyId = ctx.jettyNum - 1U;
    const uint16_t lastMask = static_cast<uint16_t>(1U << (signalIndex + lastJettyId));
    CCU_IF(lastSliceSize != 0) { ccu::Write(sendChannel, dst, src, lastSliceSize, ctx.localEvent, lastMask); }
    CCU_ELSE { ccu::EventRecord(ctx.localEvent, lastMask); }
    return CCU_SUCCESS;
}

// 无步间就绪握手（数据由对端 RS 段完成后才发出），
// 源恒为本端 output；步末完成握手（bit5）。
CcuResult DoAllGatherNHRSingleStep(KfcAllReduceNhrMultiLinkContext& ctx, const KfcNhrStepInfo& nhrStepInfo)
{
    const u32& toRankIdx = ctx.rank2ChannelIdx->at(nhrStepInfo.toRank);
    const u32& fromRankIdx = ctx.rank2ChannelIdx->at(nhrStepInfo.fromRank);
    const ChannelHandle sendChannel = ctx.channels[toRankIdx];
    const ChannelHandle recvChannel = ctx.channels[fromRankIdx];
    const std::vector<u32>& sendSliceIdxList = nhrStepInfo.txSliceIdxs;

    ctx.localSrc.token = ctx.token[ctx.rankId];
    ctx.remoteDst.token = ctx.token[nhrStepInfo.toRank];

    // 事件位预算按 jetty 均分：每 slice 占 jettyNum 位（jetty=1 时即 16 slice/组）。组边界等待
    // 掩码按实际位宽计算（jettyNum 不整除位预算时组占位 < 16 位）
    const uint32_t slicePerGroup = AR_ML_EVENT_BIT_BUDGET / ctx.jettyNum;
    for (u32 i = 0; i < sendSliceIdxList.size(); i++) {
        const u32 sendSliceIdx = sendSliceIdxList[i];

        if (i != 0) {
            if (i % slicePerGroup == 0) {
                CCU_CHK_RET(ccu::EventWait(ctx.localEvent, (1U << (slicePerGroup * ctx.jettyNum)) - 1U));
            }
        }

        ctx.localSrc.addr = ctx.output[ctx.rankId];
        ctx.localSrc.addr += ctx.sliceOffset[sendSliceIdx];

        ctx.remoteDst.addr = ctx.output[nhrStepInfo.toRank];
        ctx.remoteDst.addr += ctx.sliceOffset[sendSliceIdx];

        CCU_CHK_RET(DoSendRecvSlice(
            ctx, nhrStepInfo.toRank, ctx.localSrc, ctx.remoteDst, sendSliceIdx, (i % slicePerGroup) * ctx.jettyNum));
    }
    if (!sendSliceIdxList.empty()) {
        const u32 lastGroupSlices = ((sendSliceIdxList.size() - 1U) % slicePerGroup) + 1U;
        const u32 lastGroupBits = lastGroupSlices * ctx.jettyNum;
        CCU_CHK_RET(ccu::EventWait(ctx.localEvent, (1U << lastGroupBits) - 1U));
    }

    // 通知 toRank 数据写入完毕；等待 fromRank 通知写入完毕
    CCU_CHK_RET(ccu::NotifyRecord(sendChannel, AR_ML_CKE_IDX_0, AR_ML_STEP1_POST_SYNC_BIT));
    CCU_CHK_RET(ccu::NotifyWait(recvChannel, AR_ML_CKE_IDX_0, AR_ML_STEP1_POST_SYNC_BIT));

    HCCL_DEBUG(
        "[CcuKernelKfcAllReduceNHR1DMultiJettyMem2Mem][DoAllGatherNHRSingleStep] rank %u step %u, toRank=%u, "
        "fromRank=%u, nSlice=%zu",
        ctx.rankId, nhrStepInfo.step, nhrStepInfo.toRank, nhrStepInfo.fromRank, sendSliceIdxList.size());
    return CCU_SUCCESS;
}

// step 序列后一半为 all-gather 段。
CcuResult DoAllGatherNHR(KfcAllReduceNhrMultiLinkContext& ctx)
{
    for (u64 i = ctx.stepInfoVector->size() / NHR_NUM_2; i < ctx.stepInfoVector->size(); i++) {
        const KfcNhrStepInfo& nhrStepInfo = (*ctx.stepInfoVector)[i];
        CCU_CHK_RET(DoAllGatherNHRSingleStep(ctx, nhrStepInfo));
    }
    return CCU_SUCCESS;
}
} // namespace

CcuResult CcuKernelKfcAllReduceNHR1DMultiJettyMem2MemKernel(
    ccu::Variable inputAddr, ccu::Variable outputAddr, ccu::Variable tokenInfo, ccu::Variable isInputOutputEqual,
    ccu::Variable dataSizePerRank, ccu::Variable dataSizePerPort, ccu::Variable lastRankSliceSize,
    ccu::Variable lastPortSliceSize, const ChannelHandle channels[], uint32_t channelCount, uint32_t rankSize,
    uint32_t rankId, uint32_t jettyNum, const HcclDataType& dataType, const HcclDataType& outputType,
    const HcclReduceOp& reduceType, const std::vector<KfcNhrStepInfo>& stepInfoVector,
    const std::map<uint32_t, uint32_t>& rank2ChannelIdx)
{
    KfcAllReduceNhrMultiLinkContext ctx;
    ctx.channels = channels;
    ctx.channelCount = channelCount;
    ctx.rankSize = rankSize;
    ctx.rankId = rankId;
    ctx.jettyNum = jettyNum;
    ctx.dataType = dataType;
    ctx.outputDataType = outputType;
    if (ctx.outputDataType == HcclDataType::HCCL_DATA_TYPE_RESERVED) {
        ctx.outputDataType = ctx.dataType;
        HCCL_DEBUG(
            "[CcuKernelKfcAllReduceNHR1DMultiJettyMem2Mem] outputDataType is [INVALID], set outputDataType to[%d]",
            ctx.dataType);
    }
    // NHR 远端原地 reduce（WriteReduce）只携带单一类型，无法表达「输入类型 != 输出类型」的规约语义；
    // 此类场景由 mesh 路径承担
    if (ctx.outputDataType != ctx.dataType) {
        HCCL_ERROR(
            "[CcuKernelKfcAllReduceNHR1DMultiJettyMem2Mem] outputDataType[%d] differs from dataType[%d], "
            "homogeneous reduce type is required by NHR remote reduce.",
            ctx.outputDataType, ctx.dataType);
        return CCU_E_NOT_SUPPORT;
    }
    ctx.reduceOp = reduceType;
    ctx.stepInfoVector = &stepInfoVector;
    ctx.rank2ChannelIdx = &rank2ChannelIdx;
    InitCcuKernelCtxBase(ctx);

    HCCL_INFO(
        "[CcuKernelKfcAllReduceNHR1DMultiJettyMem2Mem] run, rankId[%u], rankSize[%u], jettyNum[%u], dataType[%d], "
        "outputDataType[%d], reduceOp[%d]",
        ctx.rankId, ctx.rankSize, ctx.jettyNum, ctx.dataType, ctx.outputDataType, ctx.reduceOp);
    CCU_CHK_RET(InitResource(ctx));

    ctx.input = inputAddr;
    ctx.output[ctx.rankId] = outputAddr;
    ctx.token[ctx.rankId] = tokenInfo;
    ctx.isInputOutputEqual = isInputOutputEqual;
    ctx.dataSizePerRank = dataSizePerRank;
    ctx.dataSizePerPort = dataSizePerPort;
    ctx.lastRankSliceSize = lastRankSliceSize;
    ctx.lastPortSliceSize = lastPortSliceSize;

    CCU_CHK_RET(LocalCopySlices(ctx));
    CCU_CHK_RET(PreSync(ctx));
    CCU_CHK_RET(DoReduceScatterNHR(ctx));
    CCU_CHK_RET(DoAllGatherNHR(ctx));

    HCCL_INFO("[CcuKernelKfcAllReduceNHR1DMultiJettyMem2Mem] end.");
    return CCU_SUCCESS;
}

} // namespace mc2_ops_hccl
