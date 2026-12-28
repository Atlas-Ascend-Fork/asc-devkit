/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_kernel_alg_base.h"
#include "ccu_kernel_all_to_all_v_mesh1d_2die.h"

namespace mc2_ops_hccl {

// 交换内核逻辑迁自 hccl ccu_kernel_all_to_all_v_mesh1d_2die.cc（现役 A2AV plain kernel 的
// 扩展版：per-peer 变长信息交换 + UB 分批收发，扩展点为 rankGroup 子集/withMyRank/
// peerBatch 分批）。入口适配为 KFC dispatch 的参数列表形态；hccl 的 (CcuKernelArg arg)
// 单参入口与 host 直发链不迁。
// 参数面适配（对拍基线的两处等价改造）：
// 1. per-peer 变长信息从 hccl 的 taskArgs 直排（63 peer×5 参，超 KFC 单帧 64 槽）改为
//    msgExt 设备内存间接寻址——AIV prepare 的 AssembleHcclMsgExtForCCU 写全 rank 表
//    （CCUMsgExt{tailSize,loopNum,sendOffset,recvOffset} 32B/条），kernel 按
//    rankGroup 子集直址 ccu::load 取数；
// 2. withMyRank 自拷贝的 goSize 不再由 host 排入 taskArgs，kernel 内按尾块尺寸现算
//    （现役 V2 A2AV kernel 同款：LocalCopy 直拷，不依赖 GroupOpSizeVars）。
constexpr int A2AV2D_OUTPUT_XN_ID = 1;
constexpr int A2AV2D_TOKEN_XN_ID = 2;
constexpr int A2AV2D_CKE_IDX_0 = 0;
constexpr int A2AV2D_POST_SYNC_ID = 3;
// CCUMsgExt 定长 32B（hccl_inner_def.h；本 TU 未 include 该头，本地同值定义，
// 与 prepare 侧 AssembleHcclMsgExtForCCU 的写入布局逐字段一致）
constexpr uint64_t A2AV2D_MSG_EXT_ENTRY_SIZE = 32;
constexpr uint32_t A2AV2D_BITS_PER_EVENT = 16; // 单个 ccu::event 的 mask 宽度（uint16_t）

// event 分组：槽位 peerIdx 落在 events[peerIdx/16] 的第 (peerIdx%16) 位
static uint16_t RankMaskOf(uint32_t peerIdx) { return static_cast<uint16_t>(1U << (peerIdx % A2AV2D_BITS_PER_EVENT)); }

static uint32_t EventIdxOf(uint32_t peerIdx) { return peerIdx / A2AV2D_BITS_PER_EVENT; }

// 等待 [start,end) 槽位的完成信号（逐 event 聚合 mask）
static CcuResult WaitRange(const std::vector<ccu::event>& events, uint32_t start, uint32_t end)
{
    for (uint32_t eventIdx = EventIdxOf(start); eventIdx <= EventIdxOf(end - 1); eventIdx++) {
        const uint32_t lo = eventIdx * A2AV2D_BITS_PER_EVENT;
        const uint32_t hi = lo + A2AV2D_BITS_PER_EVENT;
        const uint32_t s = (start > lo) ? start : lo;
        const uint32_t e = (end < hi) ? end : hi;
        const uint16_t mask = static_cast<uint16_t>(((1U << (e - s)) - 1U) << (s - lo));
        CCU_CHK_RET(ccu::event_wait(events[eventIdx], mask));
    }
    return CCU_SUCCESS;
}

static CcuResult WaitRangeExcept(uint32_t start, uint32_t end, const std::vector<ccu::event>& events, uint32_t skipIdx)
{
    for (uint32_t eventIdx = EventIdxOf(start); eventIdx <= EventIdxOf(end - 1); eventIdx++) {
        const uint32_t lo = eventIdx * A2AV2D_BITS_PER_EVENT;
        const uint32_t hi = lo + A2AV2D_BITS_PER_EVENT;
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

static CcuResult ParseKernelArg(AllToAllVMesh1D2DieContext& ctx, uint32_t channelCount)
{
    ctx.peerSize = channelCount + (ctx.withMyRank ? 1 : 0);
    ctx.localId = channelCount; // 表示本卡的序号

    HCCL_INFO(
        "[CcuKernelAllToAllVMesh1D2Die] rankId, peerSize[%u], withMyRank[%u]", ctx.peerSize,
        static_cast<uint32_t>(ctx.withMyRank));

    return CCU_SUCCESS;
}

static CcuResult InitResource(AllToAllVMesh1D2DieContext& ctx, const ChannelHandle channels[], uint32_t channelCount)
{
    if (channelCount == 0 && !(ctx.withMyRank)) {
        HCCL_ERROR("[CcuKernelAllToAllVMesh1D2Die] channels is empty!");
        return CcuResult::CCU_E_INTERNAL;
    }

    // resize默认构造会真实分配寄存器且无释放接口, handle被channel绑定值覆盖后成为孤儿寄存器;
    // 改用reserve+push_back(prvalue move构造只拷handle, 不占寄存器), 仅localId槽真实分配
    ctx.output.reserve(channelCount + 1);
    ctx.token.reserve(channelCount + 1);
    for (uint32_t peerId = 0; peerId < channelCount; peerId++) {
        ctx.output.push_back(ccu::get_res_by_channel<ccu::variable>(channels[peerId], A2AV2D_OUTPUT_XN_ID));
        ctx.token.push_back(ccu::get_res_by_channel<ccu::variable>(channels[peerId], A2AV2D_TOKEN_XN_ID));
    }
    ctx.output.push_back(ccu::variable{});
    ctx.token.push_back(ccu::variable{});

    ctx.sendRecvInfo.resize(ctx.peerSize);

    ctx.src.resize(channelCount);
    ctx.dst.resize(channelCount);

    ctx.events.resize((ctx.peerSize + A2AV2D_BITS_PER_EVENT - 1) / A2AV2D_BITS_PER_EVENT);

    return CCU_SUCCESS;
}

// 按 rankGroup 子集直址从 msgExt 读 per-peer 变长信息（plain 件顺序游标走全表，
// 2Die 件 kernel 只服务子集，直址避免为 peer 遍历无关节点）
static CcuResult LoadArgs(AllToAllVMesh1D2DieContext& ctx, ccu::variable extAddr)
{
    ccu::variable entryOffset;
    for (uint64_t peerId = 0; peerId < ctx.peerSize; peerId++) {
        // rankGroup 与 peerSize 逐槽对应（FULLMESH 组末位为 myRank；CLOS 组不含本 rank），按槽取
        // 目的 rank 号后直址 msgExt 全 rank 表——与 hccl host 侧 FillRankGroupTaskArgs
        // “for (peerId : rankGroup) 取 sendLength[peerId]”同式，myRank 亦按其 rank 号取数
        if (peerId >= ctx.rankGroup->size()) {
            HCCL_ERROR(
                "[CcuKernelAllToAllVMesh1D2Die][LoadArgs] peerId[%llu] out of rankGroup range(size[%zu]), "
                "withMyRank[%u]",
                static_cast<unsigned long long>(peerId), ctx.rankGroup->size(), static_cast<uint32_t>(ctx.withMyRank));
            return CCU_E_INTERNAL;
        }
        const uint32_t rankIdx = (*ctx.rankGroup)[peerId];
        // 游标须先默认构造（真实分配寄存器）再赋值：variable 的拷贝构造只拷 handle
        // （"ccu::variable a = b" 与 b 共享同一寄存器），直接拷贝后 += 会把 extAddr 本身
        // 逐字段推偏，第二个字段起读错地址。
        ccu::variable entryAddr;
        entryAddr = extAddr;
        entryOffset = static_cast<uint16_t>(rankIdx * A2AV2D_MSG_EXT_ENTRY_SIZE);
        entryAddr += entryOffset;
        // CCUMsgExt 布局：tailSize | loopNum | sendOffset | recvOffset（32B/条，
        // 与 prepare 侧 AssembleHcclMsgExtForCCU 的写入布局逐字段一致）；
        // loopNum 字段 = UINT64_MAX-1-fullBlockCount，正是 hccl FillRankGroupTaskArgs
        // 写入 taskArgs 的 sendLoopNum 初值，直读等价（无需 host 侧逐帧重算）
        ccu::load(entryAddr, ctx.sendRecvInfo[peerId].sendTailSize);
        entryOffset = sizeof(uint64_t);
        entryAddr += entryOffset;
        ccu::load(entryAddr, ctx.sendRecvInfo[peerId].sendLoopNum);
        entryAddr += entryOffset;
        ccu::load(entryAddr, ctx.sendRecvInfo[peerId].sendOffset);
        entryAddr += entryOffset;
        ccu::load(entryAddr, ctx.sendRecvInfo[peerId].recvOffset);
    }
    return CCU_SUCCESS;
}

static CcuResult FillEqualSplitSendRecvInfo(AllToAllVMesh1D2DieContext& ctx)
{
    for (u32 peerId = 0; peerId < ctx.peerSize; peerId++) {
        if (peerId >= ctx.rankGroup->size()) {
            HCCL_ERROR(
                "[CcuKernelAllToAllVMesh1D2Die][EqualSplit] peerId[%llu] out of rankGroup range(size[%zu]), "
                "withMyRank[%u]",
                static_cast<unsigned long long>(peerId), ctx.rankGroup->size(), static_cast<uint32_t>(ctx.withMyRank));
            return CCU_E_INTERNAL;
        }
        const uint32_t rankIdx = (*ctx.rankGroup)[peerId];
        ccu::variable offset;
        offset = 0;
        for (uint32_t i = 0; i < rankIdx; ++i) {
            offset += ctx.equalSliceBytes;
        }
        ctx.sendRecvInfo[peerId].sendTailSize = ctx.equalSliceBytes;
        ctx.sendRecvInfo[peerId].sendLoopNum = UINT64_MAX - 1;
        ctx.sendRecvInfo[peerId].sendOffset = offset;
        ctx.sendRecvInfo[peerId].recvOffset = offset;
    }
    return CCU_SUCCESS;
}

static CcuResult ExchangeInfoSync(
    AllToAllVMesh1D2DieContext& ctx, const ChannelHandle channels[], uint32_t channelCount)
{
    ccu::variable tempDst;
    for (u32 peerId = 0; peerId < channelCount; peerId++) {
        tempDst = ctx.output[ctx.localId];
        tempDst += ctx.sendRecvInfo[peerId].recvOffset;
        ccu::write_variable_with_notify(
            channels[peerId], tempDst, A2AV2D_OUTPUT_XN_ID, A2AV2D_CKE_IDX_0, 1 << A2AV2D_OUTPUT_XN_ID);
        ccu::write_variable_with_notify(
            channels[peerId], ctx.token[ctx.localId], A2AV2D_TOKEN_XN_ID, A2AV2D_CKE_IDX_0, 1 << A2AV2D_TOKEN_XN_ID);
    }
    uint32_t waitBits = (1 << A2AV2D_OUTPUT_XN_ID) | (1 << A2AV2D_TOKEN_XN_ID);
    for (u32 peerId = 0; peerId < channelCount; peerId++) {
        ccu::notify_wait(channels[peerId], A2AV2D_CKE_IDX_0, waitBits);
    }
    return CCU_SUCCESS;
}

static CcuResult PostSync(AllToAllVMesh1D2DieContext& ctx, const ChannelHandle channels[], uint32_t channelCount)
{
    for (uint32_t peerId = 0; peerId < channelCount; peerId++) {
        ccu::notify_record(channels[peerId], A2AV2D_CKE_IDX_0, 1 << A2AV2D_POST_SYNC_ID);
    }
    for (u32 peerId = 0; peerId < channelCount; peerId++) {
        ccu::notify_wait(channels[peerId], A2AV2D_CKE_IDX_0, 1 << A2AV2D_POST_SYNC_ID);
    }
    return CCU_SUCCESS;
}

static void CalcGroupSrcDst(AllToAllVMesh1D2DieContext& ctx, uint32_t channelCount)
{
    for (uint32_t peerId = 0; peerId < channelCount; peerId++) {
        ctx.src[peerId].addr = ctx.input;
        ctx.src[peerId].addr += ctx.sendRecvInfo[peerId].sendOffset;
        ctx.src[peerId].token = ctx.token[peerId];
        ctx.dst[peerId].addr = ctx.output[peerId];
        ctx.dst[peerId].token = ctx.token[peerId];
    }

    if (ctx.withMyRank) {
        ctx.localSrc.addr = ctx.input;
        ctx.localSrc.addr += ctx.sendRecvInfo[ctx.localId].sendOffset;
        ctx.localSrc.token = ctx.token[ctx.localId];
        ctx.localDst.addr = ctx.output[ctx.localId];
        ctx.localDst.addr += ctx.sendRecvInfo[ctx.localId].recvOffset;
        ctx.localDst.token = ctx.token[ctx.localId];
    }
}

static CcuResult ProcessPeerStep(AllToAllVMesh1D2DieContext& ctx, const ChannelHandle channels[], uint32_t peerId)
{
    CCU_IF(ctx.sendRecvInfo[peerId].sendLoopNum == UINT64_MAX)
    {
        CCU_CHK_RET(ccu::event_record(ctx.events[EventIdxOf(peerId)], RankMaskOf(peerId)));
    }
    CCU_ELSE
    {
        CCU_IF(ctx.sendRecvInfo[peerId].sendLoopNum == UINT64_MAX - 1)
        {
            CCU_IF(ctx.sendRecvInfo[peerId].sendTailSize == 0)
            {
                CCU_CHK_RET(ccu::event_record(ctx.events[EventIdxOf(peerId)], RankMaskOf(peerId)));
            }
            CCU_ELSE
            {
                if (ctx.withMyRank && peerId == ctx.localId) {
                    // 自拷贝尾块：local_copy 直拷（现役 V2 A2AV 同款，goSize 不经 host 排参）
                    ccu::local_copy(
                        ctx.localDst, ctx.localSrc, ctx.sendRecvInfo[peerId].sendTailSize,
                        ctx.events[EventIdxOf(peerId)], RankMaskOf(peerId));
                } else {
                    ccu::write(
                        channels[peerId], ctx.dst[peerId], ctx.src[peerId], ctx.sendRecvInfo[peerId].sendTailSize,
                        ctx.events[EventIdxOf(peerId)], RankMaskOf(peerId));
                }
            }
            ctx.completedRankCount += ctx.xnConst1;
        }
        CCU_ELSE
        {
            if (ctx.withMyRank && peerId == ctx.localId) {
                ccu::local_copy(
                    ctx.localDst, ctx.localSrc, ctx.xnMaxTransportSize, ctx.events[EventIdxOf(peerId)],
                    RankMaskOf(peerId));
                ctx.localDst.addr += ctx.xnMaxTransportSize;
                ctx.localSrc.addr += ctx.xnMaxTransportSize;
            } else {
                ccu::write(
                    channels[peerId], ctx.dst[peerId], ctx.src[peerId], ctx.xnMaxTransportSize,
                    ctx.events[EventIdxOf(peerId)], RankMaskOf(peerId));
                ctx.dst[peerId].addr += ctx.xnMaxTransportSize;
                ctx.src[peerId].addr += ctx.xnMaxTransportSize;
            }
        }
        ctx.sendRecvInfo[peerId].sendLoopNum += ctx.xnConst1;
    }
    return CCU_SUCCESS;
}

static CcuResult LoopStep(AllToAllVMesh1D2DieContext& ctx, const ChannelHandle channels[])
{
    const uint32_t peerBatchSize = ctx.peerBatchSize;
    uint32_t numBatches = (ctx.peerSize + peerBatchSize - 1) / peerBatchSize;

    for (uint32_t batch = 0; batch < numBatches; batch++) {
        uint32_t start = batch * peerBatchSize;
        uint32_t end = start + peerBatchSize;
        if (end > ctx.peerSize) {
            end = ctx.peerSize;
        }

        for (uint32_t peerId = start; peerId < end; peerId++) {
            CCU_CHK_RET(ProcessPeerStep(ctx, channels, peerId));
        }

        CCU_CHK_RET(WaitRange(ctx.events, start, end));
    }
    return CCU_SUCCESS;
}

static CcuResult DoAll2AllVMultiLoop(AllToAllVMesh1D2DieContext& ctx, const ChannelHandle channels[])
{
    ctx.xnMaxTransportSize = ctx.MAX_TRANSPORT_SIZE;
    ctx.completedRankCount = 0;
    ctx.xnConst1 = 1;
    CCU_WHILE(ctx.completedRankCount != ctx.peerSize)
    {
        HCCL_DEBUG("[CcuKernelAllToAllVMesh1D2Die] Algorithm loops[%u].", ctx.peerSize);
        CCU_CHK_RET(LoopStep(ctx, channels));
    }

    return CCU_SUCCESS;
}

static CcuResult DoEqualSplitAllToAll(AllToAllVMesh1D2DieContext& ctx, const ChannelHandle channels[])
{
    const uint32_t peerBatchSize = ctx.peerBatchSize;
    const uint32_t numBatches = (ctx.peerSize + peerBatchSize - 1) / peerBatchSize;
    for (uint32_t batch = 0; batch < numBatches; batch++) {
        uint32_t start = batch * peerBatchSize;
        uint32_t end = start + peerBatchSize;
        if (end > ctx.peerSize) {
            end = ctx.peerSize;
        }
        for (uint32_t peerId = start; peerId < end; peerId++) {
            if (ctx.withMyRank && peerId == ctx.localId) {
                GroupCopy(ctx, ctx.localDst, ctx.localSrc, ctx.groupOpSize, GetCcuVersion());
            } else {
                ccu::write(
                    channels[peerId], ctx.dst[peerId], ctx.src[peerId], ctx.equalSliceBytes,
                    ctx.events[EventIdxOf(peerId)], RankMaskOf(peerId));
            }
        }
        if (ctx.withMyRank && (ctx.peerSize - 1) >= start && (ctx.peerSize - 1) < end) {
            CCU_CHK_RET(WaitRangeExcept(start, end, ctx.events, ctx.peerSize - 1));
        } else {
            CCU_CHK_RET(WaitRangeExcept(start, end, ctx.events, ctx.peerSize));
        }
    }
    return CCU_SUCCESS;
}

CcuResult CcuAlltoAllVMesh1D2DieKernel(
    ccu::variable inputAddr, ccu::variable outputAddr, ccu::variable tokenInfo, ccu::variable extAddr,
    ccu::variable equalSliceBytes, ccu::variable goSize1, ccu::variable goSize2, ccu::variable goSize3,
    ccu::variable goSize4, const ChannelHandle channels[], uint32_t channelCount, uint32_t rankId, bool withMyRank,
    uint32_t peerBatchSize, const std::vector<RankId>& rankGroup)
{
    AllToAllVMesh1D2DieContext ctx;
    ctx.withMyRank = withMyRank;
    ctx.peerBatchSize = peerBatchSize;
    ctx.equalSliceBytes = equalSliceBytes;
    ctx.groupOpSize.addr_offset = goSize1;
    ctx.groupOpSize.loop_param = goSize2;
    ctx.groupOpSize.parallel_param = goSize3;
    ctx.groupOpSize.residual = goSize4;
    ctx.rankGroup = &rankGroup;
    InitCcuKernelCtxBase(ctx);

    HCCL_INFO("[CcuKernelAllToAllVMesh1D2Die] Algorithm Init Begins. RankId[%u]", rankId);
    CCU_CHK_RET(ParseKernelArg(ctx, channelCount));
    CCU_CHK_RET(InitResource(ctx, channels, channelCount));
    ctx.input = inputAddr;
    ctx.output[ctx.localId] = outputAddr;
    ctx.token[ctx.localId] = tokenInfo;
    CCU_IF(ctx.equalSliceBytes == 0) { CCU_CHK_RET(LoadArgs(ctx, extAddr)); }
    CCU_ELSE { CCU_CHK_RET(FillEqualSplitSendRecvInfo(ctx)); }

    HCCL_INFO("[CcuKernelAllToAllVMesh1D2Die] Algorithm Begins. RankId[%u]", rankId);

    CCU_CHK_RET(ExchangeInfoSync(ctx, channels, channelCount));
    CalcGroupSrcDst(ctx, channelCount);
    CCU_IF(ctx.equalSliceBytes == 0) { CCU_CHK_RET(DoAll2AllVMultiLoop(ctx, channels)); }
    CCU_ELSE { CCU_CHK_RET(DoEqualSplitAllToAll(ctx, channels)); }
    CCU_CHK_RET(PostSync(ctx, channels, channelCount));

    HCCL_INFO("[CcuKernelAllToAllVMesh1D2Die] Algorithm Ends. RankId[%u]", rankId);

    return CCU_SUCCESS;
}

} // namespace mc2_ops_hccl
