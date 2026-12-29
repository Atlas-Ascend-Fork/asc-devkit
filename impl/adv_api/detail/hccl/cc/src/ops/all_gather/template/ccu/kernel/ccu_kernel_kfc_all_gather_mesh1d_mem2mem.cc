/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "ccu_kernel_kfc_all_gather_mesh1d_mem2mem.h"

namespace mc2_ops_hccl {

constexpr int AG_M2M_OUTPUT_XN_ID = 1;
constexpr int AG_M2M_TOKEN_XN_ID = 2;
constexpr int AG_M2M_CKE_IDX = 0;
constexpr int AG_M2M_POST_SYNC_ID = 3;
constexpr uint32_t AG_M2M_BITS_PER_EVENT = 16;
constexpr uint16_t AG_M2M_FULL_EVENT_MASK = static_cast<uint16_t>(0xFFFFU);

struct KfcAllGatherMesh1DMem2MemContext : CcuKernelCtxBase {
    const ChannelHandle* channels{nullptr};
    uint32_t channelCount{0};
    uint32_t rankSize{0};
    uint32_t rankId{0};

    ccu::variable input;
    std::vector<ccu::variable> output;
    std::vector<ccu::variable> token;
    ccu::variable currentRankSliceInputOffset;
    ccu::variable currentRankSliceOutputOffset;
    ccu::variable tmpRepeatNum;
    ccu::variable inputRepeatStride;
    ccu::variable outputRepeatStride;
    ccu::variable normalSliceSize;
    ccu::variable lastSliceSize;
    ccu::variable isInputOutputEqual;
    // GroupCopy uses goSize to describe its chunk loop. LocalCopy ignores
    // these four variables.
    GroupOpSizeVars goSize;
    ccu::local_addr srcLocCopy;
    ccu::local_addr localDst;
    std::vector<ccu::event> events;
    ccu::event localCopyEvent;

    ccu::variable constVar1;
    ccu::variable repeatTimeFlag;
    ccu::variable remoteRepeatTimeFlag;
    ccu::variable waitRepeatNum;
    ccu::variable localCopyRepeatNum;
    ccu::variable sliceSize;
    ccu::local_addr src;
    std::vector<ccu::remote_addr> dst;
};

static CcuResult InitResource(KfcAllGatherMesh1DMem2MemContext& ctx)
{
    if (ctx.rankSize == 0 || ctx.rankId >= ctx.rankSize || ctx.channelCount + 1 != ctx.rankSize) {
        HCCL_ERROR(
            "[CcuKfcAllGatherMesh1DMem2Mem] invalid rank/channel, rankSize[%u], rankId[%u], channelCount[%u]",
            ctx.rankSize, ctx.rankId, ctx.channelCount);
        return CcuResult::CCU_E_INTERNAL;
    }

    ctx.output.resize(ctx.rankSize);
    ctx.token.resize(ctx.rankSize);
    uint32_t channelIdx = 0;
    for (uint32_t peerId = 0; peerId < ctx.rankSize; ++peerId) {
        if (peerId == ctx.rankId) {
            continue;
        }
        ctx.output[peerId] = ccu::get_res_by_channel<ccu::variable>(ctx.channels[channelIdx], AG_M2M_OUTPUT_XN_ID);
        ctx.token[peerId] = ccu::get_res_by_channel<ccu::variable>(ctx.channels[channelIdx], AG_M2M_TOKEN_XN_ID);
        ++channelIdx;
    }

    const uint32_t eventNumPerIter = (ctx.rankSize + AG_M2M_BITS_PER_EVENT - 1) / AG_M2M_BITS_PER_EVENT;
    ctx.events.resize(AG_M2M_UNROLL_NUM * eventNumPerIter);
    ctx.constVar1 = 1;
    ctx.repeatTimeFlag = 0;
    ctx.remoteRepeatTimeFlag = 0;
    ctx.resourceAllocated = false;
    return CCU_SUCCESS;
}

static CcuResult LoadArgs(
    KfcAllGatherMesh1DMem2MemContext& ctx, ccu::variable inputAddr, ccu::variable outputAddr, ccu::variable tokenInfo,
    ccu::variable outputOffset, ccu::variable sliceSize, ccu::variable goSize0, ccu::variable goSize1,
    ccu::variable goSize2, ccu::variable goSize3, ccu::variable currentRankSliceInputOffset, ccu::variable tmpRepeatNum,
    ccu::variable inputRepeatStride, ccu::variable outputRepeatStride, ccu::variable lastSliceSize,
    ccu::variable isInputOutputEqual)
{
    ctx.input = inputAddr;
    ctx.output[ctx.rankId] = outputAddr;
    ctx.token[ctx.rankId] = tokenInfo;
    ctx.currentRankSliceOutputOffset = outputOffset;
    ctx.currentRankSliceInputOffset = currentRankSliceInputOffset;
    ctx.normalSliceSize = sliceSize;
    ctx.lastSliceSize = lastSliceSize;
    ctx.tmpRepeatNum = tmpRepeatNum;
    ctx.inputRepeatStride = inputRepeatStride;
    ctx.outputRepeatStride = outputRepeatStride;
    ctx.isInputOutputEqual = isInputOutputEqual;
    ctx.goSize.addr_offset = goSize0;
    ctx.goSize.loop_param = goSize1;
    ctx.goSize.parallel_param = goSize2;
    ctx.goSize.residual = goSize3;
    return CCU_SUCCESS;
}

static CcuResult PreSync(KfcAllGatherMesh1DMem2MemContext& ctx)
{
    constexpr uint16_t outputBit = static_cast<uint16_t>(1U << AG_M2M_OUTPUT_XN_ID);
    constexpr uint16_t tokenBit = static_cast<uint16_t>(1U << AG_M2M_TOKEN_XN_ID);
    constexpr uint16_t allBits = static_cast<uint16_t>(outputBit | tokenBit);
    for (uint32_t i = 0; i < ctx.channelCount; ++i) {
        CCU_CHK_RET(ccu::write_variable_with_notify(
            ctx.channels[i], ctx.output[ctx.rankId], AG_M2M_OUTPUT_XN_ID, AG_M2M_CKE_IDX, outputBit));
        CCU_CHK_RET(ccu::write_variable_with_notify(
            ctx.channels[i], ctx.token[ctx.rankId], AG_M2M_TOKEN_XN_ID, AG_M2M_CKE_IDX, tokenBit));
    }
    for (uint32_t i = 0; i < ctx.channelCount; ++i) {
        CCU_CHK_RET(ccu::notify_wait(ctx.channels[i], AG_M2M_CKE_IDX, allBits));
    }
    return CCU_SUCCESS;
}

static CcuResult PostSync(KfcAllGatherMesh1DMem2MemContext& ctx)
{
    constexpr uint16_t postSyncBit = static_cast<uint16_t>(1U << AG_M2M_POST_SYNC_ID);
    for (uint32_t i = 0; i < ctx.channelCount; ++i) {
        CCU_CHK_RET(ccu::notify_record(ctx.channels[i], AG_M2M_CKE_IDX, postSyncBit));
    }
    for (uint32_t i = 0; i < ctx.channelCount; ++i) {
        CCU_CHK_RET(ccu::notify_wait(ctx.channels[i], AG_M2M_CKE_IDX, postSyncBit));
    }
    return CCU_SUCCESS;
}

static CcuResult InitAllGatherAddr(KfcAllGatherMesh1DMem2MemContext& ctx)
{
    ctx.src.addr = ctx.input;
    ctx.src.addr += ctx.currentRankSliceInputOffset;
    ctx.src.token = ctx.token[ctx.rankId];

    ctx.srcLocCopy.addr = ctx.input;
    ctx.srcLocCopy.addr += ctx.currentRankSliceInputOffset;
    ctx.srcLocCopy.token = ctx.token[ctx.rankId];

    ctx.dst.resize(ctx.rankSize);
    for (uint32_t rankIdx = 0; rankIdx < ctx.rankSize; ++rankIdx) {
        if (rankIdx == ctx.rankId) {
            ctx.localDst.addr = ctx.output[ctx.rankId];
            ctx.localDst.addr += ctx.currentRankSliceOutputOffset;
            ctx.localDst.token = ctx.token[ctx.rankId];
        } else {
            ctx.dst[rankIdx].addr = ctx.output[rankIdx];
            ctx.dst[rankIdx].addr += ctx.currentRankSliceOutputOffset;
            ctx.dst[rankIdx].token = ctx.token[rankIdx];
        }
    }
    return CCU_SUCCESS;
}

// 位段聚批：rankSize 整除 16 且小于 16（1/2/4/8）时返回每事件组可承载的 unroll 轮数
// （组内段宽 = rankSize，段 k 承载第 k 轮的写完成位）；其余形态返回 1，保持逐轮事件组
// 与逐轮等待基线，行为与旧版完全一致。
static uint32_t GetUnrollsPerEvent(uint32_t rankSize)
{
    if (rankSize == 0U || rankSize >= AG_M2M_BITS_PER_EVENT || AG_M2M_BITS_PER_EVENT % rankSize != 0U) {
        return 1U;
    }
    return AG_M2M_BITS_PER_EVENT / rankSize;
}

static CcuResult DoAllGatherWrite(
    KfcAllGatherMesh1DMem2MemContext& ctx, const ccu::local_addr& src, const std::vector<ccu::remote_addr>& dst,
    const ccu::variable& sliceSize, uint32_t unrollIdx)
{
    const uint32_t eventNumPerIter = (ctx.rankSize + AG_M2M_BITS_PER_EVENT - 1) / AG_M2M_BITS_PER_EVENT;
    // 位段聚批：同一事件组按段承载 unrollsPerEvent 个轮的写完成位，Phase 3 每组合一次
    // 前缀掩码等待；unrollsPerEvent == 1 时下述公式退化为旧版逐轮形态。
    const uint32_t unrollsPerEvent = GetUnrollsPerEvent(ctx.rankSize);
    const uint32_t segShift = (unrollIdx % unrollsPerEvent) * ctx.rankSize;
    uint32_t channelIdx = 0;
    for (uint32_t rankIdx = 0; rankIdx < ctx.rankSize; ++rankIdx) {
        const uint32_t eventIdx = (unrollIdx / unrollsPerEvent) * eventNumPerIter + rankIdx / AG_M2M_BITS_PER_EVENT;
        const uint16_t rankMask = static_cast<uint16_t>(1U << (rankIdx % AG_M2M_BITS_PER_EVENT + segShift));
        if (rankIdx == ctx.rankId) {
            CCU_CHK_RET(ccu::event_record(ctx.events[eventIdx], rankMask));
        } else {
            CCU_CHK_RET(
                ccu::write(ctx.channels[channelIdx], dst[rankIdx], src, sliceSize, ctx.events[eventIdx], rankMask));
            ++channelIdx;
        }
    }
    return CCU_SUCCESS;
}

static CcuResult DoAllGatherWait(KfcAllGatherMesh1DMem2MemContext& ctx, uint32_t unrollIdx)
{
    const uint32_t eventNumPerIter = (ctx.rankSize + AG_M2M_BITS_PER_EVENT - 1) / AG_M2M_BITS_PER_EVENT;
    for (uint32_t eventOffset = 0; eventOffset < eventNumPerIter; ++eventOffset) {
        const uint32_t eventIdx = unrollIdx * eventNumPerIter + eventOffset;
        const uint32_t remainingRanks = ctx.rankSize - eventOffset * AG_M2M_BITS_PER_EVENT;
        const uint16_t eventMask = remainingRanks >= AG_M2M_BITS_PER_EVENT ?
                                       AG_M2M_FULL_EVENT_MASK :
                                       static_cast<uint16_t>((1U << remainingRanks) - 1U);
        CCU_CHK_RET(ccu::event_wait(ctx.events[eventIdx], eventMask));
    }
    return CCU_SUCCESS;
}

// 位段聚批前缀等待：一次 event_wait 覆盖 unrollIdx 所在组自组首至本轮的全部位段。
// 组内活跃轮恒为前缀（waitRepeatNum 顺序递增至耗尽），掩码内所有位均会被本批的 write
// 完成/本地 record 置位——无死等；未发射段位保持 0 且不在掩码内。等待即清位（与
// DoAllGatherWait 同语义），批间事件组复用安全不变。
static CcuResult DoAllGatherWaitPrefix(KfcAllGatherMesh1DMem2MemContext& ctx, uint32_t unrollIdx)
{
    const uint32_t eventNumPerIter = (ctx.rankSize + AG_M2M_BITS_PER_EVENT - 1) / AG_M2M_BITS_PER_EVENT;
    const uint32_t unrollsPerEvent = GetUnrollsPerEvent(ctx.rankSize);
    const uint32_t groupStart = (unrollIdx / unrollsPerEvent) * unrollsPerEvent;
    const uint32_t segCount = unrollIdx - groupStart + 1U;
    const uint16_t prefixMask = static_cast<uint16_t>((1U << (segCount * ctx.rankSize)) - 1U);
    for (uint32_t eventOffset = 0; eventOffset < eventNumPerIter; ++eventOffset) {
        const uint32_t eventIdx = (unrollIdx / unrollsPerEvent) * eventNumPerIter + eventOffset;
        CCU_CHK_RET(ccu::event_wait(ctx.events[eventIdx], prefixMask));
    }
    return CCU_SUCCESS;
}

static CcuResult DoAllGatherGroupCopy(KfcAllGatherMesh1DMem2MemContext& ctx, bool useGroupCopy)
{
    CCU_IF(ctx.isInputOutputEqual == 0)
    {
        for (uint32_t unrollIdx = 0; unrollIdx < AG_M2M_UNROLL_NUM; ++unrollIdx) {
            CCU_IF(ctx.localCopyRepeatNum != UINT64_MAX)
            {
                ctx.localCopyRepeatNum += ctx.constVar1;
                CCU_IF(ctx.repeatTimeFlag != 0)
                {
                    ctx.localDst.addr += ctx.outputRepeatStride;
                    ctx.srcLocCopy.addr += ctx.inputRepeatStride;
                }
                if (useGroupCopy) {
                    HCCL_INFO("[KFC][AllGather][Kernel]Run groupCopy for allgather.");
                    CCU_CHK_RET(GroupCopy(ctx, ctx.localDst, ctx.srcLocCopy, ctx.goSize, GetCcuVersion()));
                } else {
                    CCU_CHK_RET(ccu::local_copy(ctx.localDst, ctx.srcLocCopy, ctx.sliceSize, ctx.localCopyEvent, 1));
                    CCU_CHK_RET(ccu::event_wait(ctx.localCopyEvent, 1));
                }
                ctx.repeatTimeFlag = 1;
            }
        }
    }
    return CCU_SUCCESS;
}

static CcuResult DoRepeatAllGather(KfcAllGatherMesh1DMem2MemContext& ctx, bool useGroupCopy)
{
    CCU_CHK_RET(InitAllGatherAddr(ctx));
    ctx.repeatTimeFlag = 0;
    ctx.remoteRepeatTimeFlag = 0;

    // One event set contains AG_M2M_UNROLL_NUM groups.  A queue entry may
    // carry more repeats, so consume it in batches and reuse the event set
    // only after every group in the current batch has been waited on.
    CCU_WHILE(ctx.tmpRepeatNum != UINT64_MAX)
    {
        ctx.waitRepeatNum = ctx.tmpRepeatNum;
        ctx.localCopyRepeatNum = ctx.tmpRepeatNum;

        // Phase 1: issue at most one event group per unrolled repeat.
        for (uint32_t unrollIdx = 0; unrollIdx < AG_M2M_UNROLL_NUM; ++unrollIdx) {
            CCU_IF(ctx.tmpRepeatNum != UINT64_MAX)
            {
                CCU_IF(ctx.remoteRepeatTimeFlag != 0)
                {
                    ctx.src.addr += ctx.inputRepeatStride;
                    for (uint32_t rankIdx = 0; rankIdx < ctx.rankSize; ++rankIdx) {
                        if (rankIdx != ctx.rankId) {
                            ctx.dst[rankIdx].addr += ctx.outputRepeatStride;
                        }
                    }
                }
                ctx.tmpRepeatNum += ctx.constVar1;
                CCU_CHK_RET(DoAllGatherWrite(ctx, ctx.src, ctx.dst, ctx.normalSliceSize, unrollIdx));
                ctx.remoteRepeatTimeFlag = 1;
            }
        }

        // Phase 2: copy this rank's slice locally while remote writes are in flight.
        CCU_CHK_RET(DoAllGatherGroupCopy(ctx, useGroupCopy));

        // Phase 3: wait before the corresponding event group is reused by
        // the next batch. 位段聚批（unrollsPerEvent > 1）：组尾活跃轮一次前缀等待收割整组、
        // 组未满时在耗尽轮提前收割前缀——消除“先等前轮全落盘才开始等后轮”的逐轮串行链。
        // unrollsPerEvent == 1 保持逐轮等待基线。
        const uint32_t unrollsPerEvent = GetUnrollsPerEvent(ctx.rankSize);
        if (unrollsPerEvent == 1U) {
            for (uint32_t unrollIdx = 0; unrollIdx < AG_M2M_UNROLL_NUM; ++unrollIdx) {
                CCU_IF(ctx.waitRepeatNum != UINT64_MAX)
                {
                    ctx.waitRepeatNum += ctx.constVar1;
                    CCU_CHK_RET(DoAllGatherWait(ctx, unrollIdx));
                }
            }
        } else {
            for (uint32_t unrollIdx = 0; unrollIdx < AG_M2M_UNROLL_NUM; ++unrollIdx) {
                CCU_IF(ctx.waitRepeatNum != UINT64_MAX)
                {
                    ctx.waitRepeatNum += ctx.constVar1;
                    if ((unrollIdx % unrollsPerEvent == unrollsPerEvent - 1U) ||
                        (unrollIdx == AG_M2M_UNROLL_NUM - 1U)) {
                        CCU_CHK_RET(DoAllGatherWaitPrefix(ctx, unrollIdx));
                    } else {
                        CCU_IF(ctx.waitRepeatNum == UINT64_MAX) { CCU_CHK_RET(DoAllGatherWaitPrefix(ctx, unrollIdx)); }
                    }
                }
            }
        }
    }

    return CCU_SUCCESS;
}

static CcuResult DoParallelAllGatherGroupCopy(KfcAllGatherMesh1DMem2MemContext& ctx)
{
    CCU_IF(ctx.isInputOutputEqual == 0)
    {
        CCU_IF(ctx.localCopyRepeatNum != UINT64_MAX)
        {
            ctx.repeatTimeFlag = 0;
            CCU_WHILE(ctx.localCopyRepeatNum != UINT64_MAX)
            {
                ctx.localCopyRepeatNum += ctx.constVar1;
                CCU_IF(ctx.repeatTimeFlag != 0)
                {
                    ctx.localDst.addr += ctx.outputRepeatStride;
                    ctx.srcLocCopy.addr += ctx.inputRepeatStride;
                }
                CCU_CHK_RET(GroupCopy(ctx, ctx.localDst, ctx.srcLocCopy, ctx.goSize, GetCcuVersion()));
                ctx.repeatTimeFlag = 1;
            }
        }
    }
    return CCU_SUCCESS;
}

static CcuResult DoParallelRepeatAllGather(KfcAllGatherMesh1DMem2MemContext& ctx)
{
    CCU_CHK_RET(InitAllGatherAddr(ctx));
    ctx.waitRepeatNum = ctx.tmpRepeatNum;
    ctx.localCopyRepeatNum = ctx.tmpRepeatNum;

    // Phase 1: 先下发所有WriteNb（非阻塞，event错开），不包含GroupCopy
    CCU_IF(ctx.tmpRepeatNum != UINT64_MAX)
    {
        ctx.tmpRepeatNum += ctx.constVar1;
        CCU_CHK_RET(DoAllGatherWrite(ctx, ctx.src, ctx.dst, ctx.normalSliceSize, 0));
    }

    for (uint32_t i = 1; i < AG_M2M_UNROLL_NUM; i++) {
        CCU_IF(ctx.tmpRepeatNum != UINT64_MAX)
        {
            ctx.tmpRepeatNum += ctx.constVar1;
            ctx.src.addr += ctx.inputRepeatStride;
            for (uint32_t rankIdx = 0; rankIdx < ctx.rankSize; rankIdx++) {
                if (rankIdx != ctx.rankId) {
                    ctx.dst[rankIdx].addr += ctx.outputRepeatStride;
                }
            }
            CCU_CHK_RET(DoAllGatherWrite(ctx, ctx.src, ctx.dst, ctx.normalSliceSize, i));
        }
    }

    // Phase 2: GroupCopy使用CCU_WHILE
    CCU_CHK_RET(DoParallelAllGatherGroupCopy(ctx));

    // Phase 3: 批量WaitEvent。位段聚批（unrollsPerEvent > 1）同 DoRepeatAllGather：
    // 组尾活跃轮收割整组、耗尽轮提前收割前缀；unrollsPerEvent == 1 保持逐轮基线。
    const uint32_t unrollsPerEvent = GetUnrollsPerEvent(ctx.rankSize);
    if (unrollsPerEvent == 1U) {
        for (uint32_t i = 0; i < AG_M2M_UNROLL_NUM; i++) {
            CCU_IF(ctx.waitRepeatNum != UINT64_MAX)
            {
                ctx.waitRepeatNum += ctx.constVar1;
                CCU_CHK_RET(DoAllGatherWait(ctx, i));
            }
        }
    } else {
        for (uint32_t i = 0; i < AG_M2M_UNROLL_NUM; i++) {
            CCU_IF(ctx.waitRepeatNum != UINT64_MAX)
            {
                ctx.waitRepeatNum += ctx.constVar1;
                if ((i % unrollsPerEvent == unrollsPerEvent - 1U) || (i == AG_M2M_UNROLL_NUM - 1U)) {
                    CCU_CHK_RET(DoAllGatherWaitPrefix(ctx, i));
                } else {
                    CCU_IF(ctx.waitRepeatNum == UINT64_MAX) { CCU_CHK_RET(DoAllGatherWaitPrefix(ctx, i)); }
                }
            }
        }
    }

    return CCU_SUCCESS;
}

static void AddVariableNTimes(ccu::variable& result, const ccu::variable& value, uint32_t times)
{
    result = 0U;
    for (uint32_t i = 0; i < times; ++i) {
        result += value;
    }
}

CcuResult CcuKfcAllGatherMesh1DMem2MemKernel(
    ccu::variable inputAddr, ccu::variable outputAddr, ccu::variable tokenInfo, ccu::variable outputOffset,
    ccu::variable sliceSize, ccu::variable goSize0, ccu::variable goSize1, ccu::variable goSize2, ccu::variable goSize3,
    ccu::variable currentRankSliceInputOffset, ccu::variable tmpRepeatNum, ccu::variable inputRepeatStride,
    ccu::variable outputRepeatStride, ccu::variable lastSliceSize, ccu::variable isInputOutputEqual,
    const ChannelHandle channels[], uint32_t channelCount, uint32_t rankSize, uint32_t rankId)
{
    KfcAllGatherMesh1DMem2MemContext ctx;
    ctx.channels = channels;
    ctx.channelCount = channelCount;
    ctx.rankSize = rankSize;
    ctx.rankId = rankId;
    InitCcuKernelCtxBase(ctx);

    CCU_CHK_RET(InitResource(ctx));
    CCU_CHK_RET(LoadArgs(
        ctx, inputAddr, outputAddr, tokenInfo, outputOffset, sliceSize, goSize0, goSize1, goSize2, goSize3,
        currentRankSliceInputOffset, tmpRepeatNum, inputRepeatStride, outputRepeatStride, lastSliceSize,
        isInputOutputEqual));
    HCCL_INFO(
        "[KFC][AllGather][Kernel][asccomm] rankId[%u], rankSize[%u], channelCount[%u], repeatBatch[%u], "
        "localCopy[groupCopy]",
        rankId, rankSize, channelCount, AG_M2M_UNROLL_NUM);

    CCU_CHK_RET(PreSync(ctx));
    ctx.sliceSize = (ctx.rankId == ctx.rankSize - 1) ? ctx.lastSliceSize : ctx.normalSliceSize;
    // 按芯片版本选择本卡数据拷贝方式：Ascend950(CCU_V1)与Ascend960(CCU_V2)均使用 GroupCopy
    CCU_IF(ctx.sliceSize != 0) { CCU_CHK_RET(DoRepeatAllGather(ctx, true)); }
    CCU_CHK_RET(PostSync(ctx));
    return CCU_SUCCESS;
}

CcuResult CcuKfcArSeqAllGatherMesh1DMem2MemKernel(
    ccu::variable inputAddr, ccu::variable outputAddr, ccu::variable tokenInfo, ccu::variable outputOffset,
    ccu::variable sliceSize, ccu::variable goSize0, ccu::variable goSize1, ccu::variable goSize2, ccu::variable goSize3,
    ccu::variable currentRankSliceInputOffset, ccu::variable tmpRepeatNum, ccu::variable inputRepeatStride,
    ccu::variable outputRepeatStride, ccu::variable lastSliceSize, ccu::variable isInputOutputEqual,
    ccu::variable nhrDoneFlagAddr, const ChannelHandle channels[], uint32_t channelCount, uint32_t rankSize,
    uint32_t rankId)
{
    KfcAllGatherMesh1DMem2MemContext ctx;
    ctx.channels = channels;
    ctx.channelCount = channelCount;
    ctx.rankSize = rankSize;
    ctx.rankId = rankId;
    InitCcuKernelCtxBase(ctx);
    CCU_CHK_RET(InitResource(ctx));
    CCU_CHK_RET(LoadArgs(
        ctx, inputAddr, outputAddr, tokenInfo, outputOffset, sliceSize, goSize0, goSize1, goSize2, goSize3,
        currentRankSliceInputOffset, tmpRepeatNum, inputRepeatStride, outputRepeatStride, lastSliceSize,
        isInputOutputEqual));
    CCU_CHK_RET(PreSync(ctx));
    ccu::variable done;
    done = 0U;
    CCU_WHILE(done != 1U) { CCU_CHK_RET(ccu::load(nhrDoneFlagAddr, done)); }
    ctx.sliceSize = (ctx.rankId == ctx.rankSize - 1) ? ctx.lastSliceSize : ctx.normalSliceSize;
    CCU_IF(ctx.sliceSize != 0) { CCU_CHK_RET(DoRepeatAllGather(ctx, true)); }
    CCU_CHK_RET(PostSync(ctx));
    return CCU_SUCCESS;
}

CcuResult CcuKfcParallelAllGatherMesh1DMem2MemKernel(
    ccu::variable inputBase, ccu::variable outputBase, ccu::variable tokenInfo, ccu::variable outputStride,
    ccu::variable part0Size, ccu::variable part1Size, ccu::variable part1Offset, ccu::variable meshPhaseDoneAddr,
    ccu::variable nhrPhaseDoneAddr, ccu::variable part0GoSize0, ccu::variable part0GoSize1, ccu::variable part0GoSize2,
    ccu::variable part0GoSize3, ccu::variable part1GoSize0, ccu::variable part1GoSize1, ccu::variable part1GoSize2,
    ccu::variable part1GoSize3, const ChannelHandle channels[], uint32_t channelCount, uint32_t rankSizeLevel0,
    uint32_t rankIdxLevel0, uint32_t rankSizeLevel1, uint32_t rankIdxLevel1)
{
    // The HCCL sequence emits at most AG_M2M_UNROLL_NUM repeats.
    // Parallel Mesh stage 1 repeats once per level-1 rank.
    if (rankSizeLevel1 > AG_M2M_UNROLL_NUM) {
        HCCL_ERROR("Parallel Mesh level-1 size[%u] exceeds unroll[%u]", rankSizeLevel1, AG_M2M_UNROLL_NUM);
        return CcuResult::CCU_E_PARA;
    }
    KfcAllGatherMesh1DMem2MemContext ctx;
    ctx.channels = channels;
    ctx.channelCount = channelCount;
    ctx.rankSize = rankSizeLevel0;
    ctx.rankId = rankIdxLevel0;
    InitCcuKernelCtxBase(ctx);
    CCU_CHK_RET(InitResource(ctx));

    ccu::variable zero;
    ccu::variable one;
    ccu::variable phase0Output;
    ccu::variable phase0OutputOffset;
    ccu::variable phase1Buffer;
    ccu::variable phase1RankOffset;
    ccu::variable phase1RepeatNumInv;
    ccu::variable phase1RepeatStride;
    ccu::variable phase0GroupOffset;
    ccu::variable phase0RepeatNumInv;
    zero = 0U;
    one = 1U;
    AddVariableNTimes(phase0GroupOffset, outputStride, rankIdxLevel1 * rankSizeLevel0);
    phase0Output = outputBase + phase0GroupOffset;
    AddVariableNTimes(phase0OutputOffset, outputStride, rankIdxLevel0);
    phase1Buffer = outputBase + part1Offset;
    AddVariableNTimes(phase1RankOffset, outputStride, rankIdxLevel0);
    phase1RepeatNumInv = UINT64_MAX - rankSizeLevel1;
    phase0RepeatNumInv = UINT64_MAX - 1U;
    AddVariableNTimes(phase1RepeatStride, outputStride, rankSizeLevel0);

    // Stage 0: Mesh gathers part0 inside each level-0 group.
    CCU_CHK_RET(LoadArgs(
        ctx, inputBase, phase0Output, tokenInfo, phase0OutputOffset, part0Size, part0GoSize0, part0GoSize1,
        part0GoSize2, part0GoSize3, zero, phase0RepeatNumInv, zero, zero, part0Size, zero));
    CCU_CHK_RET(PreSync(ctx));
    ctx.sliceSize = part0Size;
    CCU_IF(part0Size != 0) { CCU_CHK_RET(DoParallelRepeatAllGather(ctx)); }
    CCU_CHK_RET(PostSync(ctx));

    // Both missions must finish stage 0 before either reads its stage-0 output.
    CCU_CHK_RET(ccu::store(meshPhaseDoneAddr, one));
    ccu::variable nhrDone;
    nhrDone = 0U;
    CCU_WHILE(nhrDone != 1U) { CCU_CHK_RET(ccu::load(nhrPhaseDoneAddr, nhrDone)); }

    // Stage 1: Mesh propagates part1 (already gathered by NHR) across all
    // level-1 groups. Input and output are the same gathered output buffer.
    CCU_CHK_RET(LoadArgs(
        ctx, phase1Buffer, phase1Buffer, tokenInfo, phase1RankOffset, part1Size, part1GoSize0, part1GoSize1,
        part1GoSize2, part1GoSize3, phase1RankOffset, phase1RepeatNumInv, phase1RepeatStride, phase1RepeatStride,
        part1Size, one));
    CCU_CHK_RET(PreSync(ctx));
    ctx.sliceSize = part1Size;
    CCU_IF(part1Size != 0) { CCU_CHK_RET(DoParallelRepeatAllGather(ctx)); }
    CCU_CHK_RET(PostSync(ctx));
    return CCU_SUCCESS;
}

CcuResult CcuKfcSequenceAllGatherMeshKernel(
    ccu::variable inputBase, ccu::variable outputBase, ccu::variable tokenInfo, ccu::variable chunkSize,
    ccu::variable rankStride, ccu::variable nhrPhaseDoneAddr, const ChannelHandle channels[], uint32_t channelCount,
    uint32_t rankSizeLevel0, uint32_t rankIdxLevel0, uint32_t rankSizeLevel1)
{
    (void)inputBase;
    // intra 段参数换算（宿主常量在构图期展开）：
    //   level0Offset = r0*rankStride（本 lane 行首槽位）
    //   level0Stride = d0*rankStride（帧槽位步进，input/output 双 stride 同值）
    //   repeatNumInv = UINT64_MAX - d1（散布 repeat = 帧数，kernel 侧按 4 次一批复用事件组）
    ccu::variable level0Offset;
    ccu::variable level0Stride;
    AddVariableNTimes(level0Offset, rankStride, rankIdxLevel0);
    AddVariableNTimes(level0Stride, rankStride, rankSizeLevel0);
    ccu::variable repeatNumInv;
    repeatNumInv = UINT64_MAX - static_cast<uint64_t>(rankSizeLevel1);
    ccu::variable one;
    ccu::variable zero;
    one = 1U;
    zero = 0U;

    // 性能：PreSync 地址交换提前到段序旗标轮询之前（原为 旗标→PreSync 串行链）。交换仅
    // 触及框内通道（与 inter 段 lane 域通道不相交），值均为帧参数（output 基址/token），
    // 不依赖 inter 写入的数据——可与 inter 段数据面并发执行，把框内 d0-1 轮 notify 握手
    // 挪进 inter 传输窗口内，缩短旗标置位到 intra 首笔写之间的关键路径。
    KfcAllGatherMesh1DMem2MemContext ctx;
    ctx.channels = channels;
    ctx.channelCount = channelCount;
    ctx.rankSize = rankSizeLevel0;
    ctx.rankId = rankIdxLevel0;
    InitCcuKernelCtxBase(ctx);
    CCU_CHK_RET(InitResource(ctx));
    // input=output 中转（读 inter 结果）、goSize 全零（isInputOutputEqual=1，本地 GroupCopy
    // 整段跳过，仅远程 Write + 批量 EventWait）
    CCU_CHK_RET(LoadArgs(
        ctx, outputBase, outputBase, tokenInfo, level0Offset, chunkSize, zero, zero, zero, zero, level0Offset,
        repeatNumInv, level0Stride, level0Stride, chunkSize, one));

    CCU_CHK_RET(PreSync(ctx));

    // 段序等待：inter mission（lane NHR 聚合）置位后才开跑——本段读取的正是 inter 写入的
    // output 中转区。旗标存于本帧 xn 队列记录（GM 会合，同 turn 信号机制），每轮 prepare 复位。
    ccu::variable nhrDone;
    nhrDone = 0U;
    CCU_WHILE(nhrDone != 1U) { CCU_CHK_RET(ccu::load(nhrPhaseDoneAddr, nhrDone)); }

    ctx.sliceSize = (ctx.rankId == ctx.rankSize - 1) ? ctx.lastSliceSize : ctx.normalSliceSize;
    CCU_IF(ctx.sliceSize != 0) { CCU_CHK_RET(DoRepeatAllGather(ctx, true)); }
    CCU_CHK_RET(PostSync(ctx));
    return CCU_SUCCESS;
}

} // namespace mc2_ops_hccl
