/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_kernel_all_to_all_mesh2die.h"
#include "ccu_kernel_alg_base.h"

namespace mc2_ops_hccl {

// 交换内核逻辑迁自 hccl ccu_kernel_all_to_all_mesh2die.cc（现役 plain kernel 的扩展版：
// Write-per-peer 动作与 plain 件同构，扩展点为 rankGroup/withMyRank/peerBatch 分批）。
// 入口适配为 KFC dispatch 的参数列表形态（每帧动态参数经 xnData 由 AIV prepare 写入，
// channels/rankGroup/withMyRank/peerBatchSize 由 dispatch 从 kernelArg 转发）；
// hccl 的 (CcuKernelArg arg) 单参入口与 LaunchKernels 直发链不迁（MC2 的 CCU 走
// KFC server 常驻模型）。
constexpr int OUTPUT_XN_ID = 1;
constexpr int TOKEN_XN_ID = 2;
constexpr int CKE_IDX_0 = 0;
constexpr int POST_SYNC_ID = 3;

// asc 数据面（asc::ccu）无 CcuEventGroup：按 16 rank 一组拆 event（uint16 mask 上限），
// 批内 [start,end) 逐 event 聚合 mask 等待，可跳过指定槽（自拷贝位 GroupCopy 同步完成，无需等）
constexpr uint32_t A2A2D_BITS_PER_EVENT = 16;

static CcuResult InitResource(
    AllToAllMesh2DieContext& ctx, const ChannelHandle channels[], uint32_t channelCount, uint32_t rankId)
{
    if (channelCount == 0 && !(ctx.withMyRank)) {
        HCCL_ERROR("[CcuKernelAllToAllMesh2Die] RankId[%u] channels is empty", rankId);
        return CCU_E_INTERNAL;
    }
    ctx.virRankSize = channelCount + 1;

    // resize默认构造会真实分配寄存器且无释放接口, handle被channel绑定值覆盖后成为孤儿寄存器;
    // 改用reserve+push_back(prvalue move构造只拷handle, 不占寄存器), 仅末槽(localId)真实分配
    ctx.output.reserve(ctx.virRankSize);
    ctx.token.reserve(ctx.virRankSize);
    for (u64 id = 0; id < channelCount; id++) {
        ctx.output.push_back(ccu::get_res_by_channel<ccu::variable>(channels[id], OUTPUT_XN_ID));
        ctx.token.push_back(ccu::get_res_by_channel<ccu::variable>(channels[id], TOKEN_XN_ID));
    }
    ctx.output.push_back(ccu::variable{});
    ctx.token.push_back(ccu::variable{});

    ctx.logicRankSize = ctx.withMyRank ? channelCount + 1 : channelCount;

    return CCU_SUCCESS;
}

static void PreSync(AllToAllMesh2DieContext& ctx, const ChannelHandle channels[], uint32_t channelCount)
{
    for (uint32_t i = 0; i < channelCount; i++) {
        ccu::write_variable_with_notify(
            channels[i], ctx.output[ctx.virRankSize - 1], OUTPUT_XN_ID, CKE_IDX_0, 1 << OUTPUT_XN_ID);
        ccu::write_variable_with_notify(
            channels[i], ctx.token[ctx.virRankSize - 1], TOKEN_XN_ID, CKE_IDX_0, 1 << TOKEN_XN_ID);
    }
    uint32_t waitBits = (1 << OUTPUT_XN_ID) | (1 << TOKEN_XN_ID);
    for (uint32_t i = 0; i < channelCount; i++) {
        ccu::notify_wait(channels[i], CKE_IDX_0, waitBits);
    }
}

static void PostSync(AllToAllMesh2DieContext& ctx, const ChannelHandle channels[], uint32_t channelCount)
{
    for (uint32_t i = 0; i < channelCount; i++) {
        ccu::notify_record(channels[i], CKE_IDX_0, 1 << POST_SYNC_ID);
    }
    for (uint32_t i = 0; i < channelCount; i++) {
        ccu::notify_wait(channels[i], CKE_IDX_0, 1 << POST_SYNC_ID);
    }
}

// rankGroup 槽位 → 目的 rank。越界属 kernelArg 契约破坏（rankGroup 长度须为
// channelCount (+1，withMyRank 时末位为 myRank)），硬失败而非回落取值：
// 垃圾 dstRank 会让源地址按错误 rank 偏移，属静默数据错误
static CcuResult CalcDstRank(AllToAllMesh2DieContext& ctx, uint32_t peerId, u32& dstRank)
{
    if (peerId >= ctx.rankGroup->size()) {
        HCCL_ERROR(
            "[CcuKernelAllToAllMesh2Die][CalcDstRank] peerId[%u] out of rankGroup range(size[%zu]), "
            "withMyRank[%u]",
            peerId, ctx.rankGroup->size(), static_cast<uint32_t>(ctx.withMyRank));
        return CCU_E_INTERNAL;
    }
    dstRank = (*ctx.rankGroup)[peerId];
    return CCU_SUCCESS;
}

static CcuResult CalcSrcDstAddrs(
    AllToAllMesh2DieContext& ctx, std::vector<ccu::local_addr>& src, std::vector<ccu::remote_addr>& dst,
    ccu::local_addr& localSrc, ccu::local_addr& localDst)
{
    for (uint64_t r = 0; r < ctx.logicRankSize; r++) {
        u32 dstRank = 0;
        CCU_CHK_RET(CalcDstRank(ctx, r, dstRank));
        src[r].token = ctx.token[r];
        dst[r].token = ctx.token[r];

        // 与 plain A2A 同序：输入基址先加 srcOffset（A2A 场景 prepare 恒写 0），再按目的 rank 累加 stride
        src[r].addr = ctx.input;
        src[r].addr += ctx.srcOffset;

        dst[r].addr = ctx.output[r];
        dst[r].addr += ctx.outputOffset;
        for (uint64_t i = 0; i < dstRank; i++) {
            src[r].addr += ctx.inputSliceStride;
        }
    }
    if (ctx.withMyRank) {
        u32 withDstRank = 0;
        CCU_CHK_RET(CalcDstRank(ctx, ctx.logicRankSize - 1, withDstRank));

        localSrc.token = ctx.token[ctx.logicRankSize - 1];
        localSrc.addr = ctx.input;
        localSrc.addr += ctx.srcOffset;

        localDst.token = ctx.token[ctx.logicRankSize - 1];
        localDst.addr = ctx.output[ctx.logicRankSize - 1];
        localDst.addr += ctx.outputOffset;
        for (uint64_t i = 0; i < withDstRank; i++) {
            localSrc.addr += ctx.inputSliceStride;
        }
    }
    return CCU_SUCCESS;
}

static uint16_t RankMaskOf(uint32_t slotIdx) { return static_cast<uint16_t>(1U << (slotIdx % A2A2D_BITS_PER_EVENT)); }

static uint32_t EventIdxOf(uint32_t slotIdx) { return slotIdx / A2A2D_BITS_PER_EVENT; }

// 等待 [start,end) 槽位的完成信号，跳过 skipIdx（>=end 表示不跳过）
static CcuResult WaitRangeExcept(uint32_t start, uint32_t end, const std::vector<ccu::event>& events, uint32_t skipIdx)
{
    for (uint32_t eventIdx = EventIdxOf(start); eventIdx <= EventIdxOf(end - 1); eventIdx++) {
        const uint32_t lo = eventIdx * A2A2D_BITS_PER_EVENT;
        const uint32_t hi = lo + A2A2D_BITS_PER_EVENT;
        const uint32_t s = (start > lo) ? start : lo;
        const uint32_t e = (end < hi) ? end : hi;
        uint16_t mask = static_cast<uint16_t>(((1U << (e - s)) - 1U) << (s - lo));
        if (skipIdx >= s && skipIdx < e) {
            mask &= static_cast<uint16_t>(~RankMaskOf(skipIdx));
        }
        if (mask != 0) {
            CCU_CHK_RET(ccu::event_wait(events[eventIdx], mask));
        }
    }
    return CCU_SUCCESS;
}

static CcuResult DoRepeatAllToAll(AllToAllMesh2DieContext& ctx, const ChannelHandle channels[], uint32_t channelCount)
{
    std::vector<ccu::local_addr> src(ctx.logicRankSize);
    std::vector<ccu::remote_addr> dst(ctx.logicRankSize);
    ccu::local_addr localSrc;
    ccu::local_addr localDst;

    CCU_CHK_RET(CalcSrcDstAddrs(ctx, src, dst, localSrc, localDst));

    const uint32_t logicSize = static_cast<uint32_t>(ctx.logicRankSize);
    std::vector<ccu::event> events((logicSize + A2A2D_BITS_PER_EVENT - 1) / A2A2D_BITS_PER_EVENT);

    // 单 kernel 同时通信对端数超过阈值时，分批 Write+Wait 以避免 UB 拥塞
    const uint32_t peerBatchSize = ctx.peerBatchSize;
    const uint32_t numBatches = (logicSize + peerBatchSize - 1) / peerBatchSize;

    u32 channelsIdx = 0;
    for (uint32_t batch = 0; batch < numBatches; batch++) {
        uint32_t start = batch * peerBatchSize;
        uint32_t end = start + peerBatchSize;
        if (end > logicSize) {
            end = logicSize;
        }

        for (uint32_t r = start; r < end; r++) {
            if (ctx.withMyRank && r == logicSize - 1) {
                CCU_IF(ctx.sliceSize != 0)
                {
                    CCU_CHK_RET(GroupCopy(ctx, localDst, localSrc, ctx.groupOpSize, GetCcuVersion()));
                }
                continue;
            }
            CCU_IF(ctx.sliceSize != 0)
            {
                CCU_CHK_RET(ccu::write(
                    channels[channelsIdx], dst[r], src[r], ctx.sliceSize, events[EventIdxOf(r)], RankMaskOf(r)));
            }
            CCU_ELSE { CCU_CHK_RET(ccu::event_record(events[EventIdxOf(r)], RankMaskOf(r))); }
            channelsIdx++;
        }

        // 自拷贝位（末槽）由 GroupCopy 同步完成、不占 event 位；末槽落在本批时跳过该位等待
        if (ctx.withMyRank && (logicSize - 1) >= start && (logicSize - 1) < end) {
            CCU_CHK_RET(WaitRangeExcept(start, end, events, logicSize - 1));
        } else {
            CCU_CHK_RET(WaitRangeExcept(start, end, events, logicSize));
        }
    }
    return CCU_SUCCESS;
}

CcuResult CcuAllToAllMesh2DieKernel(
    ccu::variable inputAddr, ccu::variable outputAddr, ccu::variable tokenInfo, ccu::variable sliceSize,
    ccu::variable sliceStride, ccu::variable srcOffset, ccu::variable outputOffset, ccu::variable goSize1,
    ccu::variable goSize2, ccu::variable goSize3, ccu::variable goSize4, const ChannelHandle channels[],
    ccu::variable die0SliceSize, ccu::variable die1SliceSize, ccu::variable die0SrcOffset, ccu::variable die1SrcOffset,
    ccu::variable die0DstOffset, ccu::variable die1DstOffset, ccu::variable die0GoSize1, ccu::variable die0GoSize2,
    ccu::variable die0GoSize3, ccu::variable die0GoSize4, ccu::variable die1GoSize1, ccu::variable die1GoSize2,
    ccu::variable die1GoSize3, ccu::variable die1GoSize4, uint32_t channelCount, uint32_t rankId, bool withMyRank,
    bool splitByDie, uint32_t dieId, uint32_t peerBatchSize, const std::vector<RankId>& rankGroup)
{
    AllToAllMesh2DieContext ctx;
    ctx.withMyRank = withMyRank;
    ctx.splitByDie = splitByDie;
    ctx.dieId = dieId;
    ctx.peerBatchSize = peerBatchSize;
    ctx.rankGroup = &rankGroup;
    InitCcuKernelCtxBase(ctx);

    HCCL_INFO("[ccuAllToAllMesh2Die_kernel] AllToAllMesh2Die run.");
    CCU_CHK_RET(InitResource(ctx, channels, channelCount, rankId));
    // hccl 版为 LoadArg 逐槽从 taskArgs 取值（host 直发形态）；KFC dispatch 以参数
    // 列表直接喂形参，与 devkit plain A2A kernel 的 LoadArgs 同款直赋
    ctx.input = inputAddr;
    ctx.output[ctx.virRankSize - 1] = outputAddr;
    ctx.token[ctx.virRankSize - 1] = tokenInfo;
    ctx.sliceSize = sliceSize;
    ctx.inputSliceStride = sliceStride;
    ctx.srcOffset = srcOffset;
    ctx.outputOffset = outputOffset;
    ctx.groupOpSize.addr_offset = goSize1;
    ctx.groupOpSize.loop_param = goSize2;
    ctx.groupOpSize.parallel_param = goSize3;
    ctx.groupOpSize.residual = goSize4;
    if (splitByDie) {
        if (dieId == 0U) {
            ctx.sliceSize = die0SliceSize;
            ctx.srcOffset = die0SrcOffset;
            ctx.outputOffset = die0DstOffset;
            ctx.groupOpSize.addr_offset = die0GoSize1;
            ctx.groupOpSize.loop_param = die0GoSize2;
            ctx.groupOpSize.parallel_param = die0GoSize3;
            ctx.groupOpSize.residual = die0GoSize4;
        } else {
            ctx.sliceSize = die1SliceSize;
            ctx.srcOffset = die1SrcOffset;
            ctx.outputOffset = die1DstOffset;
            ctx.groupOpSize.addr_offset = die1GoSize1;
            ctx.groupOpSize.loop_param = die1GoSize2;
            ctx.groupOpSize.parallel_param = die1GoSize3;
            ctx.groupOpSize.residual = die1GoSize4;
        }
    }

    PreSync(ctx, channels, channelCount);
    CCU_CHK_RET(DoRepeatAllToAll(ctx, channels, channelCount));
    PostSync(ctx, channels, channelCount);
    HCCL_INFO("[ccuAllToAllMesh2Die_kernel] AllToAllMesh2Die end.");
    return CCU_SUCCESS;
}

} // namespace mc2_ops_hccl
