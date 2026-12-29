/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_kernel_kfc_reduce_scatter_mesh1d_2die_mem2mem.h"

namespace mc2_ops_hccl {
namespace {
constexpr uint16_t INPUT_XN_ID = 0;
constexpr uint16_t SCRATCH_XN_ID = 1;
constexpr uint16_t TOKEN_XN_ID = 2;
constexpr uint16_t POST_SYNC_ID = 3;

constexpr uint16_t CKE_IDX_0 = 0;

// GroupLocalReduce 内 ccu::loop_group 的重复次数，须与 CcuPrepareForReduceScatterMesh1D2DieM2M 里
// CalcGoSize(sliceSize, loopCount, CCU_MEMSLICE_SIZE, ...) 的 loopCount（hccl_inner_def.h，16）一致，
// 否则 goSize 与 LoopGroup 步进错位；本 TU 不 include 该头，故本地定义
constexpr uint64_t LOOP_COUNT_M2M_RE = 16;

struct KfcReduceScatterMesh2DieContext : CcuKernelCtxBase {
    const ChannelHandle* channels = nullptr;
    uint32_t channelCount = 0;
    uint32_t rankSize = 0; // 全通信域规模，scratch 槽号与中段槽（rankSize/2）按全局 rank 编号
    uint32_t rankId = 0;   // 本卡全局 rank
    const uint32_t* subRankGroup = nullptr; // 本 die 组成员表（全局 rank 号，meshDie 组含自己）
    uint32_t subRankGroupSize = 0;
    bool isReduceToOutput = false; // true 部分和写 output，false 写 scratch 中段槽
    bool isMerger = false; // true 等置位侧事件后合并（meshDie 一侧），false 产物落盘后 record 事件
    HcclDataType dataType = HcclDataType::HCCL_DATA_TYPE_RESERVED;
    HcclDataType outputDataType = HcclDataType::HCCL_DATA_TYPE_RESERVED;
    HcclReduceOp reduceOp = HcclReduceOp::HCCL_REDUCE_SUM;

    std::vector<ccu::variable> peerInput; // 组内对端 input 基址（按成员下标）
    std::vector<ccu::variable> peerToken;
    std::vector<ccu::remote_addr> remoteInput;
    std::vector<ccu::local_addr> scratchMem; // 各成员 scratch 槽

    ccu::variable input;
    ccu::variable output;
    ccu::variable outputBase; // 合并基址：主循环后的并槽取未推进的 output
    ccu::variable scratch;
    ccu::variable token;
    ccu::variable currentRankSliceInputOffset;
    ccu::variable sliceSize;
    ccu::variable inputRepeatStride;
    ccu::variable outputRepeatStride;
    ccu::variable repeatNumVar;
    ccu::variable repeatNumVarTemp; // 防串轮：server 循环队列多轮复用时不改写帧槽装载值
    ccu::variable isRepeatIter;
    GroupOpSizeVars goSizeNormal;

    ccu::local_addr myInput;   // 自己分量：本地 sendBuf + 本 rank 段偏移（零拷贝重定向）
    ccu::local_addr outputTmp; // scratch 中段槽（rankSize/2），中段槽侧部分和落点
    ccu::event event;
};

CcuResult InitResource(KfcReduceScatterMesh2DieContext& ctx)
{
    if (ctx.channelCount == 0U || ctx.subRankGroup == nullptr || ctx.subRankGroupSize == 0U ||
        ctx.subRankGroupSize > RS_MESH_2DIE_MAX_REDUCE_PIECE_NUM) {
        HCCL_ERROR(
            "[CcuKfcReduceScatterMesh1D2Die] invalid resource, channels[%u], subRankGroupSize[%u]", ctx.channelCount,
            ctx.subRankGroupSize);
        return CCU_E_INTERNAL;
    }
    // 成员 rank 用作 scratch 槽下标，必须在通信域内
    for (uint32_t memberIdx = 0; memberIdx < ctx.subRankGroupSize; memberIdx++) {
        if (ctx.subRankGroup[memberIdx] >= ctx.rankSize) {
            HCCL_ERROR(
                "[CcuKfcReduceScatterMesh1D2Die] member rank[%u] out of range[0, %u), memberIdx[%u]",
                ctx.subRankGroup[memberIdx], ctx.rankSize, memberIdx);
            return CCU_E_PARA;
        }
    }
    // 输出类型更宽时归约会扩宽，部分和槽按 sliceSize 分配装不下
    if (ctx.outputDataType != ctx.dataType) {
        HCCL_ERROR(
            "[CcuKfcReduceScatterMesh1D2Die] outputDataType[%d] must equal dataType[%d]",
            static_cast<int32_t>(ctx.outputDataType), static_cast<int32_t>(ctx.dataType));
        return CCU_E_PARA;
    }
    uint32_t nonSelfCount = 0;
    for (uint32_t memberIdx = 0; memberIdx < ctx.subRankGroupSize; memberIdx++) {
        if (ctx.subRankGroup[memberIdx] != ctx.rankId) {
            nonSelfCount++;
        }
    }
    // 组内非自身成员与 channel 一一按序配对（模板 CalcRes 分桶保证）
    if (nonSelfCount != ctx.channelCount) {
        HCCL_ERROR(
            "[CcuKfcReduceScatterMesh1D2Die] channel mismatch, channels[%u], nonSelfMembers[%u]", ctx.channelCount,
            nonSelfCount);
        return CCU_E_PARA;
    }

    ctx.peerInput.resize(ctx.subRankGroupSize);
    ctx.peerToken.resize(ctx.subRankGroupSize);
    ctx.remoteInput.resize(ctx.subRankGroupSize);
    ctx.scratchMem.resize(ctx.subRankGroupSize);
    uint32_t channelIdx = 0;
    for (uint32_t memberIdx = 0; memberIdx < ctx.subRankGroupSize; memberIdx++) {
        if (ctx.subRankGroup[memberIdx] == ctx.rankId) {
            continue; // 自己分量零拷贝重定向，不占 channel
        }
        ctx.peerInput[memberIdx] = ccu::get_res_by_channel<ccu::variable>(ctx.channels[channelIdx], INPUT_XN_ID);
        ctx.peerToken[memberIdx] = ccu::get_res_by_channel<ccu::variable>(ctx.channels[channelIdx], TOKEN_XN_ID);
        channelIdx++;
    }
    return CCU_SUCCESS;
}

CcuResult PreSync(KfcReduceScatterMesh2DieContext& ctx)
{
    for (uint32_t i = 0; i < ctx.channelCount; i++) {
        CCU_CHK_RET(
            ccu::write_variable_with_notify(ctx.channels[i], ctx.input, INPUT_XN_ID, CKE_IDX_0, 1 << INPUT_XN_ID));
        CCU_CHK_RET(ccu::write_variable_with_notify(
            ctx.channels[i], ctx.scratch, SCRATCH_XN_ID, CKE_IDX_0, 1 << SCRATCH_XN_ID));
        CCU_CHK_RET(
            ccu::write_variable_with_notify(ctx.channels[i], ctx.token, TOKEN_XN_ID, CKE_IDX_0, 1 << TOKEN_XN_ID));
    }
    uint32_t allBit = 1 << INPUT_XN_ID | 1 << SCRATCH_XN_ID | 1 << TOKEN_XN_ID;
    for (uint32_t i = 0; i < ctx.channelCount; i++) {
        CCU_CHK_RET(ccu::notify_wait(ctx.channels[i], CKE_IDX_0, allBit));
    }
    return CCU_SUCCESS;
}

CcuResult PostSync(KfcReduceScatterMesh2DieContext& ctx)
{
    for (uint32_t i = 0; i < ctx.channelCount; i++) {
        CCU_CHK_RET(ccu::notify_record(ctx.channels[i], CKE_IDX_0, 1 << POST_SYNC_ID));
    }
    for (uint32_t i = 0; i < ctx.channelCount; i++) {
        CCU_CHK_RET(ccu::notify_wait(ctx.channels[i], CKE_IDX_0, 1 << POST_SYNC_ID));
    }
    return CCU_SUCCESS;
}

CcuResult DoReduceScatter(KfcReduceScatterMesh2DieContext& ctx)
{
    // 部分和落点：output 侧逐轮写 output；中段槽侧写 scratch 中段槽
    ccu::local_addr myOutput;
    myOutput.addr = ctx.output;
    myOutput.token = ctx.token;
    if (!ctx.isReduceToOutput) {
        myOutput.addr = ctx.outputTmp.addr;
    }

    uint32_t channelIdx = 0;
    for (uint32_t memberIdx = 0; memberIdx < ctx.subRankGroupSize; memberIdx++) {
        uint16_t memberMask = static_cast<uint16_t>(1U << memberIdx);
        if (ctx.subRankGroup[memberIdx] == ctx.rankId) {
            // 自己分量零拷贝：占位信号对齐全组 event 位，归约源替换为本地 sendBuf 直读
            CCU_CHK_RET(ccu::event_record(ctx.event, memberMask));
        } else {
            CCU_CHK_RET(ccu::read(
                ctx.channels[channelIdx], ctx.scratchMem[memberIdx], ctx.remoteInput[memberIdx], ctx.sliceSize,
                ctx.event, memberMask));
            channelIdx++;
        }
    }

    // 等全组读完成
    CCU_CHK_RET(ccu::event_wait(ctx.event, static_cast<uint16_t>((1U << ctx.subRankGroupSize) - 1U)));

    // 片上多路归一（三段流水 + m/n/p 调度）
    std::vector<ccu::local_addr> scratchVec = ctx.scratchMem;
    for (uint32_t memberIdx = 0; memberIdx < ctx.subRankGroupSize; memberIdx++) {
        if (ctx.subRankGroup[memberIdx] == ctx.rankId) {
            scratchVec[memberIdx] = ctx.myInput;
        }
    }
    CCU_CHK_RET(GroupLocalReduce(
        ctx, myOutput, scratchVec, ctx.goSizeNormal, ctx.dataType, ctx.outputDataType, ctx.reduceOp, GetCcuVersion()));
    return CCU_SUCCESS;
}

// 合并侧收尾（meshDie 一侧）：等置位侧的事件，把中段槽部分和就地并入 output（对齐 hccl host 合并形态）
CcuResult MergeDiePartial(KfcReduceScatterMesh2DieContext& ctx)
{
    CCU_CHK_RET(ccu::event_wait(RS_2DIE_SET_DONE_TAG, 1U << 0));
    CCU_IF(ctx.sliceSize != 0)
    {
        ccu::local_addr outDst;
        outDst.addr = ctx.outputBase;
        outDst.token = ctx.token;
        CCU_CHK_RET(ccu::local_reduce(outDst, ctx.outputTmp, ctx.sliceSize, ctx.dataType, ctx.reduceOp, ctx.event, 1));
        CCU_CHK_RET(ccu::event_wait(ctx.event, 1));
    }
    // 合并完成即放行置位侧，不等本 kernel 的远程 PostSync
    CCU_CHK_RET(ccu::event_record(RS_2DIE_MERGE_DONE_TAG, 1U << 0));
    return CCU_SUCCESS;
}

CcuResult RmtReduce(KfcReduceScatterMesh2DieContext& ctx)
{
    // scratch 槽布局：槽号 = 全局 rank 号（rankSize 个槽，每槽 sliceSize）
    ccu::variable scratchOffset;
    scratchOffset = 0;
    std::vector<ccu::variable> scratchOffsetVec;
    for (uint32_t gRankIdx = 0; gRankIdx < ctx.rankSize; gRankIdx++) {
        ccu::variable scratchOffTmp;
        scratchOffTmp = scratchOffset;
        scratchOffsetVec.push_back(scratchOffTmp);
        scratchOffset += ctx.sliceSize;
    }

    // 中段槽（中段槽侧部分和落点）与合并基址
    ctx.outputTmp.addr = ctx.scratch;
    ctx.outputTmp.addr += scratchOffsetVec[ctx.rankSize / RS_MESH_2DIE_DIE_NUM];
    ctx.outputTmp.token = ctx.token;
    ctx.outputBase = ctx.output;

    for (uint32_t memberIdx = 0; memberIdx < ctx.subRankGroupSize; memberIdx++) {
        if (ctx.subRankGroup[memberIdx] != ctx.rankId) {
            ctx.remoteInput[memberIdx].addr = ctx.peerInput[memberIdx];
            ctx.remoteInput[memberIdx].addr += ctx.currentRankSliceInputOffset;
            ctx.remoteInput[memberIdx].token = ctx.peerToken[memberIdx];
        }
        ctx.scratchMem[memberIdx].addr = ctx.scratch;
        ctx.scratchMem[memberIdx].addr += scratchOffsetVec[ctx.subRankGroup[memberIdx]];
        ctx.scratchMem[memberIdx].token = ctx.token;
    }
    ctx.myInput.addr = ctx.input;
    ctx.myInput.addr += ctx.currentRankSliceInputOffset;
    ctx.myInput.token = ctx.token;

    ccu::variable repeatNumAdd;
    repeatNumAdd = 1;
    ctx.isRepeatIter = 0;
    ctx.repeatNumVarTemp = ctx.repeatNumVar;
    CCU_WHILE(ctx.repeatNumVarTemp != UINT64_MAX)
    {
        ctx.repeatNumVarTemp += repeatNumAdd;
        CCU_IF(ctx.isRepeatIter == 1)
        {
            for (uint32_t memberIdx = 0; memberIdx < ctx.subRankGroupSize; memberIdx++) {
                if (ctx.subRankGroup[memberIdx] == ctx.rankId) {
                    ctx.myInput.addr += ctx.inputRepeatStride;
                } else {
                    ctx.remoteInput[memberIdx].addr += ctx.inputRepeatStride;
                }
            }
            ctx.output += ctx.outputRepeatStride;
        }
        CCU_IF(ctx.sliceSize != 0) { CCU_CHK_RET(DoReduceScatter(ctx)); }
        ctx.isRepeatIter = 1;
    }
    return CCU_SUCCESS;
}
} // namespace

CcuResult CcuKfcReduceScatterMesh1D2DieMem2MemKernel(
    ccu::variable inputAddr, ccu::variable outputAddr, ccu::variable tokenInfo, ccu::variable scratchAddr,
    ccu::variable currentRankSliceInputOffset, ccu::variable inputSliceStride, ccu::variable sliceSize,
    ccu::variable inputRepeatStride, ccu::variable outputRepeatStride, ccu::variable repeatNumVar,
    ccu::variable isInputOutputEqual, const ccu::variable (&goSizeNormal)[4], const ccu::variable (&goSizeLast)[4],
    const ChannelHandle channels[], uint32_t channelCount, uint32_t rankSize, uint32_t rankId,
    const HcclDataType& dataType, const HcclDataType& outputType, const HcclReduceOp& reduceType,
    const uint32_t* subRankGroup, uint32_t subRankGroupSize, bool isReduceToOutput, bool isMerger)
{
    // 段偏移由 prepare 预计算并经 currentRankSliceInputOffset 下发；单轮语义（repeatNumVar=UINT64_MAX-1）下
    // 尾块 goSize 与 normal 相同。三个形参不消费，保留以对齐参数帧槽位
    (void)inputSliceStride;
    (void)isInputOutputEqual;
    (void)goSizeLast;

    KfcReduceScatterMesh2DieContext ctx;
    ctx.channels = channels;
    ctx.channelCount = channelCount;
    ctx.rankSize = rankSize;
    ctx.rankId = rankId;
    ctx.subRankGroup = subRankGroup;
    ctx.subRankGroupSize = subRankGroupSize;
    ctx.isReduceToOutput = isReduceToOutput;
    ctx.isMerger = isMerger;
    ctx.dataType = dataType;
    ctx.outputDataType = outputType;
    if (ctx.outputDataType == HcclDataType::HCCL_DATA_TYPE_RESERVED) {
        ctx.outputDataType = dataType;
    }
    ctx.reduceOp = reduceType;
    InitCcuKernelCtxBase(ctx);
    ctx.moConfig.msInterleave = CCU_MS_INTERLEAVE;
    ctx.moConfig.loopCount = LOOP_COUNT_M2M_RE;
    ctx.moConfig.memSlice = CCU_MS_SIZE;
    CCU_CHK_RET(InitResource(ctx));

    ctx.input = inputAddr;
    ctx.output = outputAddr;
    ctx.scratch = scratchAddr;
    ctx.token = tokenInfo;
    ctx.currentRankSliceInputOffset = currentRankSliceInputOffset;
    ctx.sliceSize = sliceSize;
    ctx.inputRepeatStride = inputRepeatStride;
    ctx.outputRepeatStride = outputRepeatStride;
    ctx.repeatNumVar = repeatNumVar;
    ctx.goSizeNormal.addr_offset = goSizeNormal[0];
    ctx.goSizeNormal.loop_param = goSizeNormal[1];
    ctx.goSizeNormal.parallel_param = goSizeNormal[2];
    ctx.goSizeNormal.residual = goSizeNormal[3];

    HCCL_INFO(
        "[CcuKfcReduceScatterMesh1D2Die] run, rankId[%u], rankSize[%u], subRankGroupSize[%u], "
        "isReduceToOutput[%d], isMerger[%d], dataType[%d]",
        ctx.rankId, ctx.rankSize, ctx.subRankGroupSize, ctx.isReduceToOutput, ctx.isMerger, ctx.dataType);
    CCU_CHK_RET(PreSync(ctx));
    CCU_CHK_RET(RmtReduce(ctx));
    if (ctx.isMerger) {
        // 合并侧：等置位侧的事件后把中段槽部分和并入 output
        CCU_CHK_RET(MergeDiePartial(ctx));
    } else {
        // 置位侧：产物（中段槽或 output）落盘后 record 事件
        CCU_CHK_RET(ccu::event_record(RS_2DIE_SET_DONE_TAG, 1U << 0));
    }
    CCU_CHK_RET(PostSync(ctx));
    HCCL_INFO("[CcuKfcReduceScatterMesh1D2Die] end.");

    return CCU_SUCCESS;
}

} // namespace mc2_ops_hccl
