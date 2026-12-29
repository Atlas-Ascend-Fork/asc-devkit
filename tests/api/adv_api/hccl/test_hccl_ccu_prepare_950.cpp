/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <array>
#include <cstddef>
#include <gtest/gtest.h>
#include <mockcpp/mockcpp.hpp>
#include <vector>
#define private public
#include "include/adv_api/hccl/hccl.h"
#include "include/adv_api/hccl/internal/hcomm/types/mc2_type.h"
#undef private

using namespace AscendC;
using namespace HcclApi;

namespace {
class PeerOnlyPrepareTest : public ::testing::Test {
protected:
    using Impl = HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, DEFAULT_CFG>;
    Impl impl;
    CommonPrepareParamCcu handles[2]{};
    HcclCombineOpParam context{};
    Mc2CcTilingInner tiling{};
    void SetUp() override
    {
        context.rankNum = 2;
        context.rankId = 1;
        impl.newCcuFlag_ = false;
        impl.hcclContext_ = &context;
        impl.handleParamGM_ = handles;
        impl.curVersion_ = HcclTilingVersion::NEW_TILING_VERSION;
        tiling.opType = static_cast<uint32_t>(HcclCMDType::HCCL_CMD_REDUCE_SCATTER);
        tiling.srcDataType = static_cast<uint8_t>(HCCL_DATA_TYPE_INT8);
        tiling.dstDataType = tiling.srcDataType;
        tiling.reduceType = static_cast<uint32_t>(HCCL_REDUCE_MAX);
        impl.ccOpTilingDataTable_[tiling.opType] = reinterpret_cast<uint64_t>(&tiling);
        for (auto& handle : handles) {
            handle.commType.prepareType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
            handle.sendBuf = reinterpret_cast<GM_ADDR>(0x100000);
            handle.recvBuf = reinterpret_cast<GM_ADDR>(0x200000);
            handle.count = 257;
            handle.strideCount = 1024;
        }
    }
};

TEST_F(PeerOnlyPrepareTest, SnapshotSurvivesTilingChangeAndRepeat)
{
    tiling.skipLocalRankCopy = 1;
    impl.InitCcuParam(0);
    tiling.skipLocalRankCopy = 0;
    impl.InitCcuParam(1);
    EXPECT_EQ(handles[0].skipLocalRankCopy, 1);
    EXPECT_EQ(handles[1].skipLocalRankCopy, 0);
    for (uint32_t repeat = 0; repeat < 3; ++repeat) {
        impl.ccuParam_.repeatIndex = repeat;
        for (uint32_t handle = 0; handle < 2; ++handle) {
            impl.CcuPrepareForReduceScatterPeerOnlyM2M(&handles[handle]);
            EXPECT_EQ(impl.xnData_[1], 0x100000U + repeat * 257U);
            EXPECT_EQ(impl.xnData_[2], 0x200000U + repeat * 257U);
            EXPECT_EQ(impl.xnData_[4], 1024U);
            EXPECT_EQ(impl.xnData_[5], handle == 0 ? 1U : 0U);
            EXPECT_EQ(impl.xnData_[7], 257U);
            EXPECT_EQ(impl.xnData_[8], UINT64_MAX - 1);
        }
    }
}

TEST_F(PeerOnlyPrepareTest, MissingTilingResetsToSafeDefault)
{
    handles[0].skipLocalRankCopy = 1;
    impl.curVersion_ = HcclTilingVersion::DEPRECATED_TILING_VERSION;
    impl.InitCcuParam(0);
    EXPECT_EQ(handles[0].skipLocalRankCopy, 0);
}

TEST_F(PeerOnlyPrepareTest, OnlineTilingUsesRelativeOffset)
{
    struct TilingBlock {
        Mc2InitTilingInner init{};
        Mc2CcTilingInner cc{};
    } block;
    block.cc = tiling;
    block.cc.skipLocalRankCopy = 1;
    impl.curVersion_ = HcclTilingVersion::ONLINE_COMPILATION_TILING_VERSION;
    impl.tilingBaseAddr_ = reinterpret_cast<uint64_t>(&block);
    impl.ccOpTilingDataTable_[tiling.opType] = offsetof(TilingBlock, cc);
    impl.InitCcuParam(0);
    EXPECT_EQ(handles[0].skipLocalRankCopy, 1);
}

TEST_F(PeerOnlyPrepareTest, RankStrideAndChunkBoundaries)
{
    const uint64_t chunk = 256ULL * 1024 * 1024;
    for (uint32_t rank = 0; rank < 2; ++rank) {
        context.rankId = rank;
        for (uint64_t count : std::vector<uint64_t>{0, chunk, chunk + 128, 2 * chunk}) {
            handles[0].count = count;
            handles[0].strideCount = 0;
            impl.InitCcuParam(0);
            impl.ccuParam_.repeatIndex = 0;
            impl.CcuPrepareForReduceScatterPeerOnlyM2M(&handles[0]);
            EXPECT_EQ(impl.xnData_[4], rank * count);
            EXPECT_EQ(impl.xnData_[5], 0U);
            const uint64_t chunks = count == 0 ? 0 : (count - 1) / chunk + 1;
            EXPECT_EQ(impl.xnData_[8], UINT64_MAX - chunks);
            EXPECT_EQ(impl.xnData_[7], chunks == 0 ? 0 : count - (chunks - 1) * chunk);
        }
    }
}

TEST_F(PeerOnlyPrepareTest, WorkspaceLayoutUnchanged)
{
    EXPECT_EQ(offsetof(CommonPrepareParamCcu, paramExt), offsetof(CommonPrepareParam, paramExt));
    EXPECT_EQ(offsetof(CommonPrepareParamCcu, wParamExt), offsetof(CommonPrepareParam, wParamExt));
    EXPECT_EQ(offsetof(CommonPrepareParamCcu, skipLocalRankCopy), offsetof(CommonPrepareParamCcu, repeat) + 1);
    EXPECT_EQ(sizeof(CommonPrepareParamCcu) % 64, 0U);
}

// hccl f4a7cf6f sync: the NHR tail copy of ReduceScatter switches from local_copy to GroupCopy, so the AIV
// prepare must write its goSize with the (loopCount=8, memSlice=32K) config. hccl 5cb93633 sync: the concurrent
// Mesh/NHR weights follow GetConcurrentPortNum(rankSize, 0, 0, meshPort, closPort, 28), i.e. Mesh 20*(rankSize-1)
// and CLOS 108 for CCU_SCHED. Expected values are derived from that hccl contract (per-rank bytes split by port
// weight, Mesh share rounded down to 128B), not from the code.
class ReduceScatterNhrGoSizePrepareTest : public ::testing::Test {
protected:
    using Impl = HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, DEFAULT_CFG>;
    Impl impl;
    CommonPrepareParamCcu handle{};
    HcclCombineOpParam context{};
    Mc2CcTilingInner tiling{};

    // CCU_V1 parallel parameter: repeatNum<<55 | repeatLoopIndex<<48 | totalLoopNum<<41
    static uint64_t PackV1ParallelParam(uint64_t repeatNum, uint64_t repeatLoopIndex, uint64_t totalLoopNum)
    {
        return (repeatNum << 55U) | (repeatLoopIndex << 48U) | (totalLoopNum << 41U);
    }

    void SetUp() override
    {
        context.rankNum = 4;
        context.rankId = 0;
        impl.newCcuFlag_ = false;
        impl.hcclContext_ = &context;
        impl.handleParamGM_ = &handle;
        impl.curVersion_ = HcclTilingVersion::NEW_TILING_VERSION;
        impl.ccuProtocolVersion_ = CcuProtocolVersion::CCU_V1;
        tiling.opType = static_cast<uint32_t>(HcclCMDType::HCCL_CMD_REDUCE_SCATTER);
        tiling.srcDataType = static_cast<uint8_t>(HCCL_DATA_TYPE_FP16);
        tiling.dstDataType = tiling.srcDataType;
        tiling.reduceType = static_cast<uint32_t>(HCCL_REDUCE_SUM);
        impl.ccOpTilingDataTable_[tiling.opType] = reinterpret_cast<uint64_t>(&tiling);
        handle.commType.prepareType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        handle.sendBuf = reinterpret_cast<GM_ADDR>(0x100000);
        handle.recvBuf = reinterpret_cast<GM_ADDR>(0x200000);
        handle.strideCount = 0;
        impl.ccuParam_.repeatIndex = 0;
        impl.InitCcuParam(0);
    }

    // ccuParam_.rankNum is snapshotted by InitCcuParam, so it must be refreshed after changing the context.
    void SetRankNum(uint32_t rankNum)
    {
        context.rankNum = rankNum;
        impl.InitCcuParam(0);
    }
};

// FP16 counts make the per-rank bytes a multiple of (meshPort+closPort)*128B for the row's rank number, so the
// Mesh share is a whole number of 128B units. The 4P rows equal a fixed 10:18 (the first one yields 1536B under
// the earlier 10:12); the 3P/2P rows would yield 768B/1408B under a fixed 10:18 and pin the rank-size dependence.
TEST_F(ReduceScatterNhrGoSizePrepareTest, ConcurrentSplitFollowsHcclPortWeightsAndWritesNhrGoSize)
{
    struct Row {
        uint32_t rankNum;
        uint64_t count;
        uint64_t meshBytes;
        std::array<uint64_t, 4> nhrGoSize;
    };
    const std::vector<Row> rows = {
        {4U, 1792U, 1280U, {0U, 0U, PackV1ParallelParam(0, 0, 1), 2304U}},
        {4U, 26880U, 19200U, {0U, 0U, PackV1ParallelParam(0, 1, 2), 1792U}},
        {4U, 229376U, 163840U, {262144U, 1U, PackV1ParallelParam(0, 0, 1), 32768U}},
        {3U, 1088U, 512U, {0U, 0U, PackV1ParallelParam(0, 0, 1), 1664U}},
        {2U, 2048U, 640U, {0U, 0U, PackV1ParallelParam(0, 0, 1), 3456U}},
    };
    for (const Row& row : rows) {
        SetRankNum(row.rankNum);
        handle.count = row.count;
        const uint64_t sliceBytes = row.count * GetHcclDataTypeSize(HCCL_DATA_TYPE_FP16);
        impl.CcuPrepareForConcurrentReduceScatterM2M(&handle);
        EXPECT_EQ(impl.xnData_[KFC_CONCURRENT_RS_MESH_INPUT], 0x100000U);
        EXPECT_EQ(impl.xnData_[KFC_CONCURRENT_RS_NHR_INPUT], 0x100000U + row.meshBytes)
            << "rankNum " << row.rankNum << " count " << row.count;
        EXPECT_EQ(impl.xnData_[KFC_CONCURRENT_RS_NHR_OUTPUT], 0x200000U + row.meshBytes)
            << "rankNum " << row.rankNum << " count " << row.count;
        EXPECT_EQ(impl.xnData_[KFC_CONCURRENT_RS_NHR_SLICE_SIZE], sliceBytes - row.meshBytes);
        for (uint32_t index = 0; index < 4U; ++index) {
            EXPECT_EQ(impl.xnData_[KFC_CONCURRENT_RS_NHR_GO_SIZE_0 + index], row.nhrGoSize[index])
                << "rankNum " << row.rankNum << " count " << row.count << " goSize[" << index << "]";
        }
    }
}

// CcuSchedReduceScatterSoleNHRMultiLink shares the kernel, so its goSize slots [10..13] cover the residual-only,
// whole-memSlice, memSlice+2B, whole-loop and empty cases.
TEST_F(ReduceScatterNhrGoSizePrepareTest, SoleNhrMultiLinkWritesTailCopyGoSize)
{
    struct Row {
        uint64_t count;
        std::array<uint64_t, 4> goSize;
    };
    const std::vector<Row> rows = {
        {50U, {0U, 0U, PackV1ParallelParam(0, 0, 1), 100U}},
        {16384U, {0U, 0U, PackV1ParallelParam(0, 0, 1), 32768U}},
        {16385U, {0U, 0U, PackV1ParallelParam(0, 1, 2), 2U}},
        {131072U, {262144U, 1U, 0U, 0U}},
        {0U, {0U, 0U, 0U, 0U}},
    };
    for (const Row& row : rows) {
        handle.count = row.count;
        impl.CcuPrepareForReduceScatterSoleNhrM2M(&handle);
        EXPECT_EQ(impl.xnData_[KFC_RS_SOLE_NHR_SLICE_SIZE], row.count * GetHcclDataTypeSize(HCCL_DATA_TYPE_FP16));
        for (uint32_t index = 0; index < 4U; ++index) {
            EXPECT_EQ(impl.xnData_[KFC_RS_SOLE_NHR_GO_SIZE_0 + index], row.goSize[index])
                << "count " << row.count << " goSize[" << index << "]";
        }
    }
}

// CcuPrepareForAllReduceSequenceM2M: the two-level split rounds down with the remainder on the last rank; each slot
// takes this rank's own block/slice.
class AllReduceSequencePrepareTest : public ::testing::Test {
protected:
    using Impl = HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, DEFAULT_CFG>;
    Impl impl;
    HcclApi::OpResCtx opResCtx{};
    CommonPrepareParamCcu handle{};

    // CCU_V1 parallel parameter: repeatNum<<55 | repeatLoopIndex<<48 | totalLoopNum<<41
    static uint64_t PackV1ParallelParam(uint64_t repeatNum, uint64_t repeatLoopIndex, uint64_t totalLoopNum)
    {
        return (repeatNum << 55U) | (repeatLoopIndex << 48U) | (totalLoopNum << 41U);
    }

    void SetUp() override
    {
        opResCtx.res[3] = 0x400000;
        opResCtx.res[4] = 0x20000; // half region 0x10000
        impl.newCcuFlag_ = true;
        impl.hcclNewContext_ = &opResCtx;
        impl.ccuProtocolVersion_ = CcuProtocolVersion::CCU_V1;
        impl.handleParamGM_ = &handle;
        handle.commType.prepareType = HcclCMDType::HCCL_CMD_ALLREDUCE;
        handle.sendBuf = reinterpret_cast<GM_ADDR>(0x100000);
        handle.recvBuf = reinterpret_cast<GM_ADDR>(0x200000);
        handle.dataType = HCCL_DATA_TYPE_FP16;
        handle.dstDataType = HCCL_DATA_TYPE_FP16;
        handle.op = HCCL_REDUCE_SUM;
        handle.strideCount = 0;
    }

    // Set this rank's parameters for the two-level topology and run prepare
    void Prepare(uint32_t l0, uint32_t l1, uint32_t rankId, uint64_t count)
    {
        opResCtx.res[6] = l0 | (static_cast<uint64_t>(l1) << 32U);
        impl.ccuParam_.rankId = rankId;
        impl.ccuParam_.scratchAddr = 0x800000;
        impl.ccuParam_.repeatIndex = 0;
        for (uint32_t i = 0; i < CCU_USED_XN_NUM; ++i) {
            impl.xnData_[i] = 0xdeadbeef;
        }
        handle.count = count;
        impl.CcuPrepareForAllReduceSequenceM2M(&handle);
        for (uint32_t i = 0; i < KFC_AR_SEQ_PARAM_NUM; ++i) {
            EXPECT_NE(impl.xnData_[i], 0xdeadbeefU) << "slot " << i << " not written";
        }
    }

    void ExpectGo(uint32_t slot, const std::array<uint64_t, 4>& expected) const
    {
        for (uint32_t index = 0; index < 4U; ++index) {
            EXPECT_EQ(impl.xnData_[slot + index], expected[index]) << "slot " << slot << " goSize[" << index << "]";
        }
    }
};

// Divisible count: every slot equals the equal-split value; one chunk, goSize is the residual branch
TEST_F(AllReduceSequencePrepareTest, DivisibleCountWritesUniformSlices)
{
    Prepare(8U, 2U, 9U, 1024U);
    constexpr uint64_t chunkSize = 128ULL * 1024 * 1024 / 8 / 128 * 128;
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_INPUT], 0x100000U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_OUTPUT], 0x200000U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_CCL_FRONT], 0x400000U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_CCL_REAR], 0x410000U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_SCRATCH], 0x800000U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_RANK_SLICE_OFFSET], 256U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_CHUNK_SIZE], chunkSize);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_CHUNK_LOOP_NUM], UINT64_MAX - 1U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_CHUNK_TAIL_SIZE], 256U);
    ExpectGo(KFC_AR_SEQ_RS_INTRA_CHUNK_GO_FULL_0, {chunkSize, 256U, 0U, 0U});
    ExpectGo(KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_0, {0U, 0U, PackV1ParallelParam(0, 0, 1), 256U});
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_AG_INTRA_SLICE_SIZE], 256U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_AG_INTRA_LAST_SLICE_SIZE], 256U);
    ExpectGo(KFC_AR_SEQ_AG_INTRA_GO_0, {0U, 0U, PackV1ParallelParam(0, 0, 1), 256U});
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_AG_INTER_SLICE_SIZE], 128U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_AG_INTER_LAST_SLICE_SIZE], 128U);
    ExpectGo(KFC_AR_SEQ_RS_AG_INTER_GO_0, {0U, 0U, PackV1ParallelParam(0, 0, 1), 128U});
}

// Last rank of its level-0 group (idx0 = L0-1): block, chunk, segment-4 sizes and goSize all follow the tail block;
// the inter last-slice slot gets the tail slice
TEST_F(AllReduceSequencePrepareTest, TailBlockRankWritesTailSizes)
{
    // count=17, L0=4, L1=2: slice1=4, tail1=5; own block 5 -> slice2=2, tail2=3
    Prepare(4U, 2U, 3U, 17U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_RANK_SLICE_OFFSET], 24U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_CHUNK_TAIL_SIZE], 10U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_CHUNK_LOOP_NUM], UINT64_MAX - 1U);
    ExpectGo(KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_0, {0U, 0U, PackV1ParallelParam(0, 0, 1), 10U});
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_AG_INTRA_SLICE_SIZE], 10U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_AG_INTRA_LAST_SLICE_SIZE], 10U);
    ExpectGo(KFC_AR_SEQ_AG_INTRA_GO_0, {0U, 0U, PackV1ParallelParam(0, 0, 1), 10U});
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_AG_INTER_SLICE_SIZE], 4U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_AG_INTER_LAST_SLICE_SIZE], 6U);
    ExpectGo(KFC_AR_SEQ_RS_AG_INTER_GO_0, {0U, 0U, PackV1ParallelParam(0, 0, 1), 4U}); // idx1 = 0 -> normal slice
}

// Non-tail rank at both levels: block and slice are the normal sizes; the last-slice slots still carry the group's
// tail block/slice sizes: the kernel selects the last slice by index and takes its size from this slot
TEST_F(AllReduceSequencePrepareTest, NonTailRankKeepsNormalSliceAndWritesTailSlots)
{
    // count=17, L0=4, L1=2, rankId=1 (idx0=1, idx1=0): normal block 8 bytes -> slice2 = tail2 = 4
    Prepare(4U, 2U, 1U, 17U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_RANK_SLICE_OFFSET], 8U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_CHUNK_TAIL_SIZE], 8U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_AG_INTRA_SLICE_SIZE], 8U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_AG_INTRA_LAST_SLICE_SIZE], 10U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_AG_INTER_SLICE_SIZE], 4U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_AG_INTER_LAST_SLICE_SIZE], 4U);
    ExpectGo(KFC_AR_SEQ_RS_AG_INTER_GO_0, {0U, 0U, PackV1ParallelParam(0, 0, 1), 4U}); // idx1 = 0 -> slice2 = 4
}

// count < L0: a non-last block is 0 bytes, chunk count 0, goSize all zero, inter slices 0
TEST_F(AllReduceSequencePrepareTest, ZeroBlockRankWritesZeroSizes)
{
    // count=1, L0=8, L1=2, rankId=0: slice1=0, tail1=1
    Prepare(8U, 2U, 0U, 1U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_CHUNK_LOOP_NUM], UINT64_MAX);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_CHUNK_TAIL_SIZE], 0U);
    ExpectGo(KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_0, {0U, 0U, 0U, 0U});
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_AG_INTRA_SLICE_SIZE], 0U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_AG_INTRA_LAST_SLICE_SIZE], 2U);
    ExpectGo(KFC_AR_SEQ_AG_INTRA_GO_0, {0U, 0U, 0U, 0U});
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_AG_INTER_SLICE_SIZE], 0U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_AG_INTER_LAST_SLICE_SIZE], 0U);
    ExpectGo(KFC_AR_SEQ_RS_AG_INTER_GO_0, {0U, 0U, 0U, 0U});
}

// Zero topology (L1 == 0): prepare writes only the sentinel opId so the server skips the frame (a stale real opId
// would make it run the four segments on stale slots); every other slot keeps the pre-filled pattern.
TEST_F(AllReduceSequencePrepareTest, ZeroTopologyWritesSentinelOpIdOnly)
{
    opResCtx.res[6] = 8U; // L1 = 0
    impl.ccuParam_.rankId = 3U;
    impl.ccuParam_.scratchAddr = 0x800000;
    impl.ccuParam_.repeatIndex = 0;
    for (uint32_t i = 0; i < CCU_USED_XN_NUM; ++i) {
        impl.xnData_[i] = 0xdeadbeef;
    }
    handle.count = 1024U;
    impl.CcuPrepareForAllReduceSequenceM2M(&handle);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_OP_ID], UINT64_MAX - 2U);
    for (uint32_t i = 1U; i < KFC_AR_SEQ_PARAM_NUM; ++i) {
        EXPECT_EQ(impl.xnData_[i], 0xdeadbeefU) << "slot " << i;
    }
}

// The relay flags live in the frame: every prepare clears both, so a 1 left by an earlier turn cannot release
// the waiting mission before the producing segment of this turn has run.
TEST_F(AllReduceSequencePrepareTest, PrepareClearsRelayFlags)
{
    opResCtx.res[6] = 8U | (2ULL << 32U);
    impl.ccuParam_.rankId = 9U;
    impl.ccuParam_.scratchAddr = 0x800000;
    impl.ccuParam_.repeatIndex = 0;
    handle.count = 1024U;
    impl.xnData_[KFC_AR_SEQ_FLAG_MESH_DONE] = 1U;
    impl.xnData_[KFC_AR_SEQ_FLAG_NHR_DONE] = 1U;
    impl.CcuPrepareForAllReduceSequenceM2M(&handle);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_FLAG_MESH_DONE], 0U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_FLAG_NHR_DONE], 0U);
}

// Last in its level-0 group and in its level-1 group: own block is the level-0 tail block and own inter slice is the
// level-1 tail slice
TEST_F(AllReduceSequencePrepareTest, BothLastRankWritesOwnTailSizes)
{
    // count=1, L0=8, L1=2, rankId=15 (idx0=7, idx1=1): block 2 bytes -> slice2=0, tail2=1 element
    Prepare(8U, 2U, 15U, 1U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_RANK_SLICE_OFFSET], 0U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_CHUNK_TAIL_SIZE], 2U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_AG_INTRA_SLICE_SIZE], 2U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_AG_INTER_SLICE_SIZE], 0U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_AG_INTER_LAST_SLICE_SIZE], 2U);
    ExpectGo(KFC_AR_SEQ_RS_AG_INTER_GO_0, {0U, 0U, PackV1ParallelParam(0, 0, 1), 2U});
}

// Multiple chunks with a tail: the loop-count encoding and the tail-chunk size follow this rank's own block
TEST_F(AllReduceSequencePrepareTest, MultiChunkTailEncodesLoopNum)
{
    // L0=2 -> chunkSize=64MB; own block = 2*chunkSize + 1000 bytes = 67109364 FP16 elements
    constexpr uint64_t chunkSize = 128ULL * 1024 * 1024 / 2 / 128 * 128;
    const uint64_t myBlock1 = (2 * chunkSize + 1000) / 2;
    Prepare(2U, 2U, 1U, 2 * myBlock1 - 1);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_CHUNK_SIZE], chunkSize);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_CHUNK_LOOP_NUM], UINT64_MAX - 3U);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_CHUNK_TAIL_SIZE], 1000U);
    ExpectGo(KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_0, {0U, 0U, PackV1ParallelParam(0, 0, 1), 1000U});
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_AG_INTRA_SLICE_SIZE], 2 * chunkSize + 1000);
    EXPECT_EQ(impl.xnData_[KFC_AR_SEQ_RS_INTRA_RANK_SLICE_OFFSET], (myBlock1 - 1) * 2);
}

// AR Sequence entry gate: non-divisible and small counts are accepted; zero L0/L1 or a level-0 tail block beyond the
// cclBuff half region returns INVALID_HANDLE_ID without consuming a handle slot. Fixture mirrors CcuMultiTilingTest,
// index 0 is AR Sequence.
class ArSequenceGateTest : public ::testing::Test {
protected:
    using Impl = HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, DEFAULT_CFG>;
    struct TilingBlock {
        Mc2InitTilingInner init{};
        Mc2CcTilingInner cc[1]{};
    } block;
    Impl impl;
    HcclApi::OpResCtx context{};
    CommonPrepareParamCcu handles[4]{};
    std::vector<uint64_t> signals;
    std::vector<uint64_t> params;
    uint64_t finished = 0;

    static void StoreSignal(uint64_t* address, uint64_t value) { *address = value; }
    static uint8_t LoadSignal(uint8_t* address) { return *address; }

    CommonPrepareParam MakeParam(uint64_t count)
    {
        CommonPrepareParam param{};
        param.commType.prepareType = HcclCMDType::HCCL_CMD_ALLREDUCE;
        param.sendBuf = reinterpret_cast<GM_ADDR>(0x100000);
        param.recvBuf = reinterpret_cast<GM_ADDR>(0x200000);
        param.count = count;
        param.dataType = HCCL_DATA_TYPE_FP16;
        param.dstDataType = HCCL_DATA_TYPE_FP16;
        param.op = HCCL_REDUCE_SUM;
        param.strideCount = 0;
        param.repeat = 1;
        return param;
    }

    void SetUp() override
    {
        MOCKER(AscendC::WriteGmBypassDCache<uint64_t>).stubs().will(invoke(StoreSignal));
        MOCKER(AscendC::ReadGmBypassDCache<uint8_t>).stubs().will(invoke(LoadSignal));
        signals.resize(HcclKfcProtocol::KFC_SIGNAL_REGION_NUM * CCU_MAX_MSG_NUM);
        params.resize(CCU_MSG_XN_NUM * CCU_MAX_MSG_NUM);
        context.ckeAddr = reinterpret_cast<uint64_t>(signals.data());
        context.xnAddr = reinterpret_cast<uint64_t>(params.data());
        context.rankSize = 16;
        context.rankId = 9;
        context.res[1] = 1000;
        context.res[2] = 1;
        context.res[3] = 0x400000;
        context.res[4] = 64ULL * 1024 * 1024;
        context.res[6] = 8U | (2ULL << 32U);
        block.cc[0].opType = static_cast<uint32_t>(HcclCMDType::HCCL_CMD_ALLREDUCE);
        context.opType[0] = block.cc[0].opType;
        block.cc[0].srcDataType = HCCL_DATA_TYPE_FP16;
        block.cc[0].dstDataType = HCCL_DATA_TYPE_FP16;
        block.cc[0].reduceType = HCCL_REDUCE_SUM;
        context.algInfo[0].offset = offsetof(TilingBlock, cc);
        context.algorithmType[0] = static_cast<uint32_t>(AlgorithmType::CcuSchedAllReduceSequenceMeshNHR);
        handles[0].commType.prepareType = HcclCMDType::HCCL_CMD_ALLREDUCE;
        handles[0].dataType = HCCL_DATA_TYPE_FP16;
        handles[0].dstDataType = HCCL_DATA_TYPE_FP16;
        // The gate looks the algorithm up by the handle being prepared, so every handle slot carries the op type
        for (auto& handle : handles) {
            handle = handles[0];
        }
        impl.InitHandleInfo(0);
        impl.handleMissionNum_[0] = context.res[2];
        impl.handleReqId_[0] = 0;
        for (auto& available : impl.msgQueueIsAvailable_) {
            available = true;
        }
        impl.newCcuFlag_ = true;
        impl.isInited_ = true;
        impl.workingFlag_ = true;
        impl.hcclNewContext_ = &context;
        impl.handleParamGM_ = handles;
        impl.finishCntGM_ = &finished;
        impl.curHandleId_ = 0;
        impl.curVersion_ = HcclTilingVersion::ONLINE_COMPILATION_TILING_VERSION;
        impl.tilingBaseAddr_ = reinterpret_cast<uint64_t>(&block);
        ASSERT_EQ(impl.SetCcTilingV2(context.algInfo[0].offset), HCCL_SUCCESS);
    }
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(ArSequenceGateTest, AcceptsNonDivisibleAndSmallCount)
{
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(1001U)), 0U); // not divisible by the 16 ranks
    EXPECT_EQ(impl.curHandleId_, 1U);
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(1U)), 1U); // count < L0 x L1
    EXPECT_EQ(impl.curHandleId_, 2U);
}

TEST_F(ArSequenceGateTest, RejectsZeroLevelTopology)
{
    context.res[6] = 8U; // L1 = 0
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(16U)), INVALID_HANDLE_ID);
    EXPECT_EQ(impl.curHandleId_, 0U);
    context.res[6] = 2ULL << 32U; // L0 = 0
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(16U)), INVALID_HANDLE_ID);
    EXPECT_EQ(impl.curHandleId_, 0U);
}

TEST_F(ArSequenceGateTest, RejectsBlockBeyondCclHalf)
{
    context.res[4] = 4096; // half region 2048 bytes
    // The gate compares the level-0 tail block, so the verdict is the same on every rank (rankId = 9 here).
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(8192U)), 0U); // tail 1024 elements = 2048 bytes == half
    EXPECT_EQ(impl.curHandleId_, 1U);
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(8194U)), INVALID_HANDLE_ID); // tail 1026 -> 2052 bytes > half
    EXPECT_EQ(impl.curHandleId_, 1U);
    context.rankId = 15;
    // The gate does not read rankId; same count, same verdict on another rank.
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(8192U)), 1U);
    EXPECT_EQ(impl.curHandleId_, 2U);
}

// Covers the CommonPrepareImpl param checks in hccl_ccu_v0.h L453-467:
// dataTypeSize == 0, count > CCU_MAX_COMM_DATA / dataTypeSize and handleId >= HCCL_MAX_HANDLE_ID
// must all be rejected with INVALID_HANDLE_ID, without consuming a handle slot.
class CommonPrepareCheckTest : public ::testing::Test {
protected:
    using Impl = HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, DEFAULT_CFG>;
    Impl impl;
    CommonPrepareParamCcu handles[HCCL_MAX_HANDLE_ID]{};
    HcclCombineOpParam context{};

    CommonPrepareParam MakeParam(
        uint64_t count, HcclDataType dataType, HcclCMDType prepareType = HcclCMDType::HCCL_CMD_ALLREDUCE)
    {
        CommonPrepareParam param{};
        param.commType.prepareType = prepareType;
        param.sendBuf = reinterpret_cast<GM_ADDR>(0x100000);
        param.recvBuf = reinterpret_cast<GM_ADDR>(0x200000);
        param.count = count;
        param.dataType = dataType;
        param.dstDataType = dataType;
        param.op = HCCL_REDUCE_MAX;
        param.strideCount = 0;
        param.repeat = 1;
        return param;
    }

    void SetUp() override
    {
        context.rankNum = 2;
        context.rankId = 1;
        impl.isInited_ = true;
        impl.curHandleId_ = 0;
        impl.workingFlag_ = false;
        impl.hcclContext_ = &context;
        impl.handleParamGM_ = handles;
    }
};

// Payload of count * dataTypeSize beyond CCU_MAX_COMM_DATA is rejected and does not consume a handle.
TEST_F(CommonPrepareCheckTest, PrepareRejectsCountBeyondCcuMaxCommData)
{
    const uint64_t int8MaxCount = CCU_MAX_COMM_DATA / GetHcclDataTypeSize(HCCL_DATA_TYPE_INT8);
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(int8MaxCount + 1, HCCL_DATA_TYPE_INT8)), INVALID_HANDLE_ID);
    EXPECT_EQ(impl.curHandleId_, 0);
    // Multi-byte dtype shrinks the element budget by its size.
    const uint64_t fp32MaxCount = CCU_MAX_COMM_DATA / GetHcclDataTypeSize(HCCL_DATA_TYPE_FP32);
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(fp32MaxCount + 1, HCCL_DATA_TYPE_FP32)), INVALID_HANDLE_ID);
    EXPECT_EQ(impl.curHandleId_, 0);
}

// count exactly at CCU_MAX_COMM_DATA / dataTypeSize still passes the check and gets a valid handle.
TEST_F(CommonPrepareCheckTest, PrepareAcceptsCountAtCcuMaxCommDataBoundary)
{
    const uint64_t int8MaxCount = CCU_MAX_COMM_DATA / GetHcclDataTypeSize(HCCL_DATA_TYPE_INT8);
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(int8MaxCount, HCCL_DATA_TYPE_INT8)), 0);
    EXPECT_EQ(impl.curHandleId_, 1);
    const uint64_t fp32MaxCount = CCU_MAX_COMM_DATA / GetHcclDataTypeSize(HCCL_DATA_TYPE_FP32);
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(fp32MaxCount, HCCL_DATA_TYPE_FP32)), 1);
    EXPECT_EQ(impl.curHandleId_, 2);
}

// Once curHandleId_ reaches HCCL_MAX_HANDLE_ID, any further Prepare is rejected; the last valid slot
// below the limit still succeeds.
TEST_F(CommonPrepareCheckTest, PrepareRejectsWhenHandleIdReachesMax)
{
    impl.curHandleId_ = HCCL_MAX_HANDLE_ID;
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(1, HCCL_DATA_TYPE_INT8)), INVALID_HANDLE_ID);
    EXPECT_EQ(impl.curHandleId_, HCCL_MAX_HANDLE_ID);
    impl.curHandleId_ = HCCL_MAX_HANDLE_ID - 1;
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(1, HCCL_DATA_TYPE_INT8)), HCCL_MAX_HANDLE_ID - 1);
    EXPECT_EQ(impl.curHandleId_, HCCL_MAX_HANDLE_ID);
}

// BATCH_WRITE is the only prepareType whose zero-sized dtype reaches the dataTypeSize == 0 branch of
// the check (other types are filtered out earlier in CommonPrepareImpl).
TEST_F(CommonPrepareCheckTest, PrepareRejectsBatchWriteWithZeroSizedDtype)
{
    const CommonPrepareParam param = MakeParam(1, HCCL_DATA_TYPE_RESERVED, HcclCMDType::HCCL_CMD_BATCH_WRITE);
    EXPECT_EQ(impl.CommonPrepareImpl<false>(param), INVALID_HANDLE_ID);
    EXPECT_EQ(impl.curHandleId_, 0);
}

// 单轮经 scratch 中转的算法（SoleMesh2Die）：rankSize × count × 元素大小超过 CCU_SCRATCH_SIZE 时 prepare 拒绝，不占
// handle
class ScratchOverflowPrepareTest : public ::testing::Test {
protected:
    using Impl = HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, DEFAULT_CFG>;
    Impl impl;
    HcclApi::OpResCtx context{};
    HcclCombineOpParam legacyContext{}; // newCcuFlag_ 为假时的上下文，与同文件旧路径夹具一致
    CommonPrepareParamCcu handles[HCCL_MAX_HANDLE_ID]{};

    CommonPrepareParam MakeParam(uint64_t count, HcclDataType dataType)
    {
        CommonPrepareParam param{};
        param.commType.prepareType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        param.sendBuf = reinterpret_cast<GM_ADDR>(0x100000);
        param.recvBuf = reinterpret_cast<GM_ADDR>(0x200000);
        param.count = count;
        param.dataType = dataType;
        param.dstDataType = dataType;
        param.op = HCCL_REDUCE_SUM;
        param.strideCount = 0;
        param.repeat = 1;
        return param;
    }

    void SetUp() override
    {
        context.rankSize = 16;
        context.opType[0] = static_cast<uint32_t>(HcclCMDType::HCCL_CMD_REDUCE_SCATTER);
        context.algorithmType[0] = static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSoleMesh2Die);
        impl.isInited_ = true;
        impl.curHandleId_ = 0;
        impl.workingFlag_ = false;
        impl.newCcuFlag_ = true;
        impl.hcclNewContext_ = &context;
        impl.handleParamGM_ = handles;
    }
};

TEST_F(ScratchOverflowPrepareTest, RejectsInputBeyondScratchCapacity)
{
    // count 为每 rank 输出份，scratch 占用 = rankSize × count × 元素大小
    const uint64_t maxCount = CCU_SCRATCH_SIZE / GetHcclDataTypeSize(HCCL_DATA_TYPE_FP16) / context.rankSize;
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(maxCount, HCCL_DATA_TYPE_FP16)), 0);
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(maxCount + 1, HCCL_DATA_TYPE_FP16)), INVALID_HANDLE_ID);
    EXPECT_EQ(impl.curHandleId_, 1);
}

// host 侧 AllocCcuOpResCtx 按 16 × MC2_WORKSPACE_SIZE 申请 scratch，AIV 侧按 CCU_SCRATCH_SIZE 拒绝超量输入；
// 两个常量分属不同头文件，在这里钉住相等
TEST_F(ScratchOverflowPrepareTest, ScratchSizeMatchesHostAllocation)
{
    EXPECT_EQ(CCU_SCRATCH_SIZE, 16ULL * ::Hccl::MC2_WORKSPACE_SIZE);
}

TEST_F(ScratchOverflowPrepareTest, OtherAlgorithmNotLimitedByScratch)
{
    // 多轮算法按容量分块，不受单轮容量约束：整份输入到 CCU_MAX_COMM_DATA 仍放行
    context.algorithmType[0] = static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSoleNHR);
    const uint64_t maxCount = CCU_MAX_COMM_DATA / GetHcclDataTypeSize(HCCL_DATA_TYPE_FP16);
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(maxCount, HCCL_DATA_TYPE_FP16)), 0);
}

TEST_F(ScratchOverflowPrepareTest, LegacyContextSkipsScratchCheck)
{
    // 容量口径是全部 rank 的输入总量；单 rank 的 count 仍须在 CCU_MAX_COMM_DATA 以内
    impl.newCcuFlag_ = false;
    impl.hcclContext_ = &legacyContext;
    const uint64_t overflowCount = CCU_SCRATCH_SIZE / GetHcclDataTypeSize(HCCL_DATA_TYPE_FP16) / context.rankSize + 1U;
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam(overflowCount, HCCL_DATA_TYPE_FP16)), 0);
}
class CcuMultiTilingTest : public ::testing::Test {
protected:
    using Impl = HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, DEFAULT_CFG>;
    struct TilingBlock {
        Mc2InitTilingInner init{};
        Mc2CcTilingInner cc[2]{};
    } block;
    Impl impl;
    HcclApi::OpResCtx context{};
    CommonPrepareParamCcu handles[HCCL_MAX_HANDLE_ID]{};
    std::vector<uint64_t> signals;
    std::vector<uint64_t> params;
    uint64_t finished = 0;

    static void StoreSignal(uint64_t* address, uint64_t value) { *address = value; }
    static uint8_t LoadSignal(uint8_t* address) { return *address; }

    void SetUp() override
    {
        MOCKER(AscendC::WriteGmBypassDCache<uint64_t>).stubs().will(invoke(StoreSignal));
        MOCKER(AscendC::ReadGmBypassDCache<uint8_t>).stubs().will(invoke(LoadSignal));
        signals.resize(HcclKfcProtocol::KFC_SIGNAL_REGION_NUM * CCU_MAX_MSG_NUM);
        params.resize(CCU_MSG_XN_NUM * CCU_MAX_MSG_NUM);
        context.ckeAddr = reinterpret_cast<uint64_t>(signals.data());
        context.xnAddr = reinterpret_cast<uint64_t>(params.data());
        context.rankSize = 2;
        context.res[1] = 1000;
        context.res[2] = 1;
        for (uint32_t i = 0; i < 2; ++i) {
            block.cc[i].opType =
                static_cast<uint32_t>(i == 0 ? HcclCMDType::HCCL_CMD_ALLREDUCE : HcclCMDType::HCCL_CMD_REDUCE_SCATTER);
            context.opType[i] = block.cc[i].opType;
            block.cc[i].srcDataType = HCCL_DATA_TYPE_FP16;
            block.cc[i].dstDataType = HCCL_DATA_TYPE_FP16;
            block.cc[i].reduceType = i == 0 ? HCCL_REDUCE_SUM : HCCL_REDUCE_MAX;
            context.algInfo[i].offset = offsetof(TilingBlock, cc) + i * sizeof(Mc2CcTilingInner);
            context.algorithmType[i] = i + 10;
            handles[i].commType.prepareType = static_cast<HcclCMDType>(block.cc[i].opType);
            handles[i].dataType = HCCL_DATA_TYPE_FP16;
            handles[i].dstDataType = HCCL_DATA_TYPE_FP16;
            handles[i].count = 32;
            impl.InitHandleInfo(i);
            impl.handleMissionNum_[i] = context.res[2];
            impl.handleReqId_[i] = i;
        }
        for (auto& available : impl.msgQueueIsAvailable_) {
            available = true;
        }
        impl.newCcuFlag_ = true;
        impl.isInited_ = true;
        impl.workingFlag_ = true;
        impl.hcclNewContext_ = &context;
        impl.handleParamGM_ = handles;
        impl.finishCntGM_ = &finished;
        impl.curVersion_ = HcclTilingVersion::ONLINE_COMPILATION_TILING_VERSION;
        impl.tilingBaseAddr_ = reinterpret_cast<uint64_t>(&block);
    }
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(CcuMultiTilingTest, SelectionAndHandleSnapshot)
{
    impl.curHandleId_ = 0;
    CommonPrepareParam param{};
    param.commType.prepareType = HcclCMDType::HCCL_CMD_ALLREDUCE;
    param.dataType = HCCL_DATA_TYPE_FP16;
    param.dstDataType = HCCL_DATA_TYPE_FP16;
    param.count = 32;
    ASSERT_EQ(impl.SetCcTilingV2(context.algInfo[0].offset), HCCL_SUCCESS);
    ASSERT_EQ(impl.CommonPrepareImpl<false>(param), 0);
    ASSERT_EQ(impl.SetCcTilingV2(context.algInfo[1].offset), HCCL_SUCCESS);
    param.commType.prepareType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    ASSERT_EQ(impl.CommonPrepareImpl<false>(param), 1);
    impl.CcuPrepareForOp(0);
    EXPECT_EQ(handles[0].op, HCCL_REDUCE_SUM);
    EXPECT_EQ(impl.GetAlgorithmType(0), 10U);
    EXPECT_EQ(impl.ccuParam_.dieSplitRatioPermille, 1000U);
    impl.CcuPrepareForOp(1);
    EXPECT_EQ(handles[1].op, HCCL_REDUCE_MAX);
    EXPECT_EQ(impl.GetAlgorithmType(1), 11U);
    EXPECT_EQ(impl.handleMissionNum_[0], 1U);
    EXPECT_EQ(impl.handleMissionNum_[1], 1U);
    EXPECT_EQ(impl.ccuParam_.dieSplitRatioPermille, 1000U);
    EXPECT_NE(GetOpId(&handles[0]), GetOpId(&handles[1]));
    impl.ccuUsedXnNum_ = 1;
    impl.xnData_[0] = GetOpId(&handles[0]);
    impl.CcuSendMsg(0, 0);
    impl.xnData_[0] = GetOpId(&handles[1]);
    impl.CcuSendMsg(1, 1);
    EXPECT_EQ(params[0], GetOpId(&handles[0]));
    EXPECT_EQ(params[CCU_MSG_XN_NUM], GetOpId(&handles[1]));
}

TEST_F(CcuMultiTilingTest, SequentialTilingsWrapTheSharedQueue)
{
    impl.workingFlag_ = false;
    impl.curHandleId_ = 0;
    CommonPrepareParam param{};
    param.commType.prepareType = HcclCMDType::HCCL_CMD_ALLREDUCE;
    param.dataType = HCCL_DATA_TYPE_FP16;
    param.count = 32;
    param.repeat = 2;
    for (uint32_t turn = 0; turn < HCCL_MAX_HANDLE_ID; ++turn) {
        ASSERT_EQ(impl.SetCcTilingV2(context.algInfo[turn % 2U].offset), HCCL_SUCCESS);
        param.commType.prepareType = static_cast<HcclCMDType>(block.cc[turn % 2U].opType);
        const auto handle = impl.CommonPrepareImpl<true>(param);
        ASSERT_NE(handle, INVALID_HANDLE_ID);
        ASSERT_EQ(impl.Wait(handle), HCCL_SUCCESS);
        ASSERT_EQ(impl.Wait(handle), HCCL_SUCCESS);
    }
    EXPECT_EQ(impl.globalCurResId_, (2U * HCCL_MAX_HANDLE_ID) % CCU_MAX_MSG_NUM);
    EXPECT_EQ(impl.globalCurWaitId_, impl.globalCurResId_);
    for (auto available : impl.msgQueueIsAvailable_) {
        EXPECT_TRUE(available);
    }
}

TEST_F(CcuMultiTilingTest, RepeatRefillAndFinalizeUseTheSharedCursor)
{
    impl.workingFlag_ = false;
    impl.curHandleId_ = 1;
    impl.handleRepeatCnt_[0] = CCU_MAX_MSG_NUM + 1U;
    impl.CommitMsgInner(0);
    EXPECT_EQ(impl.handleCommitCnt_[0], CCU_MAX_MSG_NUM);
    for (uint32_t turn = 0; turn < CCU_MAX_MSG_NUM + 1U; ++turn) {
        ASSERT_EQ(impl.Wait(0), HCCL_SUCCESS);
    }
    EXPECT_EQ(impl.handleFinishCnt_[0], CCU_MAX_MSG_NUM + 1U);
    EXPECT_EQ(impl.globalCurResId_, 1U);
    impl.workingFlag_ = true;
    impl.Finalize();
    EXPECT_EQ(params[CCU_MSG_XN_NUM], UINT64_MAX);
    EXPECT_EQ(*reinterpret_cast<uint64_t*>(impl.GetCommitCkeAddr(1, 0)), 1U);
    EXPECT_EQ(*reinterpret_cast<uint64_t*>(impl.GetCommitCkeAddr(1, 1)), 0U);
}

TEST_F(CcuMultiTilingTest, FinalizeAfterSerialWaitsWritesOneSentinel)
{
    impl.workingFlag_ = false;
    impl.curHandleId_ = 2;
    impl.Commit(0);
    ASSERT_EQ(impl.Wait(0), HCCL_SUCCESS);
    impl.Commit(1);
    ASSERT_EQ(impl.Wait(1), HCCL_SUCCESS);
    impl.workingFlag_ = true;
    impl.Finalize();
    EXPECT_EQ(params[2U * CCU_MSG_XN_NUM], UINT64_MAX);
    EXPECT_EQ(params[0], 0U);
    EXPECT_EQ(params[CCU_MSG_XN_NUM], 0U);
}

TEST_F(CcuMultiTilingTest, MixedMissionCountsAreSnapshottedPerHandle)
{
    using namespace HcclKfcProtocol;
    // Keep each tiling count independent in the context array.
    for (uint64_t first = 1U; first <= KFC_MAX_MISSION_NUM; ++first) {
        for (uint64_t second = 1U; second <= KFC_MAX_MISSION_NUM; ++second) {
            context.missionNum[0] = static_cast<uint8_t>(first);
            context.missionNum[1] = static_cast<uint8_t>(second);
            ASSERT_EQ(impl.SetCcTilingV2(context.algInfo[0].offset), HCCL_SUCCESS);
            impl.InitCcuParam(0);
            ASSERT_EQ(impl.SetCcTilingV2(context.algInfo[1].offset), HCCL_SUCCESS);
            impl.InitCcuParam(1);
            EXPECT_EQ(impl.handleMissionNum_[0], first);
            EXPECT_EQ(impl.handleMissionNum_[1], second);
            impl.CcuPrepareForOp(0);
            impl.CcuPrepareForOp(1);
            EXPECT_EQ(impl.handleMissionNum_[0], first);
            EXPECT_EQ(impl.handleMissionNum_[1], second);
        }
    }
}

TEST_F(CcuMultiTilingTest, FixedAlgorithmsKeepTheirMissionCountWithTwoServers)
{
    context.res[2] = HcclKfcProtocol::KFC_MAX_MISSION_NUM;
    context.opType[0] = static_cast<uint32_t>(HcclCMDType::HCCL_CMD_ALLGATHER);
    handles[0].commType.prepareType = HcclCMDType::HCCL_CMD_ALLGATHER;
    context.algorithmType[0] = static_cast<uint32_t>(AlgorithmType::CcuSchedAllGatherConcurMeshNHRMultiLink);
    context.algorithmType[1] = static_cast<uint32_t>(AlgorithmType::CcuReduceScatterMeshMem2Mem1D);
    EXPECT_EQ(impl.GetKfcMissionNum(0), HcclKfcProtocol::KFC_MAX_MISSION_NUM);
    EXPECT_EQ(impl.GetKfcMissionNum(1), 1U);
}

TEST_F(CcuMultiTilingTest, MergedFinalizePublishesToAllServers)
{
    for (uint32_t serverNum = 1U; serverNum <= HcclKfcProtocol::KFC_MAX_MISSION_NUM; ++serverNum) {
        std::fill(signals.begin(), signals.end(), 0U);
        context.res[2] = serverNum;
        impl.curHandleId_ = 2;
        impl.handleMissionNum_[1] = 1U;
        impl.Finalize();
        EXPECT_EQ(params[0], UINT64_MAX);
        for (uint8_t serverIndex = 0U; serverIndex < serverNum; ++serverIndex) {
            EXPECT_EQ(*reinterpret_cast<uint64_t*>(impl.GetCommitCkeAddr(0U, serverIndex)), 1U);
        }
    }
}

// SoleMesh2Die prepare 帧槽契约：段偏移 = sliceStride × rankId（带间距布局下不等于 rankId × sliceSize）
class Mesh2DiePrepareTest : public ::testing::Test {
protected:
    using Impl = HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, DEFAULT_CFG>;
    using Slot = HcclKfcProtocol::KfcRsSoleMesh2DieParamIndex;
    Impl impl;
    CommonPrepareParamCcu handle{};
    HcclCombineOpParam context{};
    Mc2CcTilingInner tiling{};
    static constexpr uint64_t SEND_BUF = 0x100000U;
    static constexpr uint64_t RECV_BUF = 0x2000000U;
    static constexpr uint64_t SCRATCH = 0x3000000U;

    void SetUp() override
    {
        context.rankNum = 16;
        context.rankId = 5;
        context.windowsOut[0] = SCRATCH;
        impl.newCcuFlag_ = false;
        impl.hcclContext_ = &context;
        impl.handleParamGM_ = &handle;
        impl.curVersion_ = HcclTilingVersion::NEW_TILING_VERSION;
        tiling.opType = static_cast<uint32_t>(HcclCMDType::HCCL_CMD_REDUCE_SCATTER);
        tiling.srcDataType = static_cast<uint8_t>(HCCL_DATA_TYPE_FP16);
        tiling.dstDataType = tiling.srcDataType;
        tiling.reduceType = static_cast<uint32_t>(HCCL_REDUCE_SUM);
        impl.ccOpTilingDataTable_[tiling.opType] = reinterpret_cast<uint64_t>(&tiling);
        handle.commType.prepareType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        handle.sendBuf = reinterpret_cast<GM_ADDR>(SEND_BUF);
        handle.recvBuf = reinterpret_cast<GM_ADDR>(RECV_BUF);
    }

    void Prepare(uint64_t count, uint64_t strideCount, uint32_t repeatIndex)
    {
        handle.count = count;
        handle.strideCount = strideCount;
        impl.InitCcuParam(0);
        impl.ccuParam_.repeatIndex = repeatIndex;
        impl.CcuPrepareForReduceScatterMesh1D2DieM2M(&handle);
    }
};

TEST_F(Mesh2DiePrepareTest, CompactLayoutOffsetIsRankTimesSliceSize)
{
    const uint64_t count = 32768U;
    const uint64_t sliceSize = count * 2U;
    Prepare(count, 0U, 0U);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_INPUT], SEND_BUF);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_OUTPUT], RECV_BUF);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_SCRATCH], SCRATCH);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_SLICE_SIZE], sliceSize);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_INPUT_SLICE_STRIDE], sliceSize);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_CURRANK_SLICE_INPUT_OFFSET], 5U * sliceSize);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_IS_INPUT_OUTPUT_EQUAL], 0U);
}

TEST_F(Mesh2DiePrepareTest, StridedLayoutOffsetUsesStrideNotSliceSize)
{
    constexpr uint64_t count = 257U;
    constexpr uint64_t strideCount = 1024U;
    constexpr uint64_t dataTypeSize = 2U;
    constexpr uint64_t sliceStride = strideCount * dataTypeSize;
    Prepare(count, strideCount, 0U);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_SLICE_SIZE], count * dataTypeSize);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_INPUT_SLICE_STRIDE], sliceStride);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_CURRANK_SLICE_INPUT_OFFSET], 5U * sliceStride);
}

TEST_F(Mesh2DiePrepareTest, RepeatAdvancesBaseBySliceSize)
{
    const uint64_t count = 32768U;
    const uint64_t sliceSize = count * 2U;
    const uint32_t repeatIndex = 3U;
    Prepare(count, 0U, repeatIndex);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_INPUT], SEND_BUF + repeatIndex * sliceSize);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_OUTPUT], RECV_BUF + repeatIndex * sliceSize);
}

TEST_F(Mesh2DiePrepareTest, SingleRoundSemanticsAndGoSizeMirror)
{
    Prepare(65536U, 0U, 0U);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_REPEAT_NUM_VAR], UINT64_MAX - 1U);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_INPUT_REPEAT_STRIDE], 0U);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_OUTPUT_REPEAT_STRIDE], 0U);
    EXPECT_NE(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_OP_ID], UINT64_MAX);
    for (uint32_t i = 0; i < 4U; ++i) {
        const uint32_t normalSlot = Slot::KFC_RS_SOLE_MESH_2DIE_GO_SIZE_NORMAL_0 + i;
        const uint32_t lastSlot = Slot::KFC_RS_SOLE_MESH_2DIE_GO_SIZE_LAST_0 + i;
        EXPECT_EQ(impl.xnData_[normalSlot], impl.xnData_[lastSlot]);
    }
    // 同址判定比较的是本 rank 输入分片地址与输出基址：基址相同但段偏移非零（rank 5）为 0，段偏移为 0 的 rank 0 才为 1
    handle.recvBuf = handle.sendBuf;
    Prepare(65536U, 0U, 0U);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_IS_INPUT_OUTPUT_EQUAL], 0U);
    context.rankId = 0U;
    Prepare(65536U, 0U, 0U);
    EXPECT_EQ(impl.xnData_[Slot::KFC_RS_SOLE_MESH_2DIE_IS_INPUT_OUTPUT_EQUAL], 1U);
}

// Regression for sequence[mesh,nhr] prepare routing: its missionNum is KFC_MAX_MISSION_NUM, so the
// algorithmType check must precede the concurrent-RS catch-all (ST direct-call bypasses CcuPrepareForOp).
class SequencePrepareRoutingTest : public ::testing::Test {
protected:
    using Impl = HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, DEFAULT_CFG>;
    struct TilingBlock {
        Mc2InitTilingInner init{};
        Mc2CcTilingInner cc[1]{};
    } block;
    Impl impl;
    HcclApi::OpResCtx context{};
    CommonPrepareParamCcu handles[HCCL_MAX_HANDLE_ID]{};
    std::vector<uint64_t> scratch;
    std::vector<uint64_t> signals;
    std::vector<uint64_t> params;
    uint64_t finished = 0;

    static void StoreSignal(uint64_t* address, uint64_t value) { *address = value; }
    static uint8_t LoadSignal(uint8_t* address) { return *address; }

    void SetUp() override
    {
        MOCKER(AscendC::WriteGmBypassDCache<uint64_t>).stubs().will(invoke(StoreSignal));
        MOCKER(AscendC::ReadGmBypassDCache<uint8_t>).stubs().will(invoke(LoadSignal));
        scratch.resize(16U * 1024 * 1024);
        signals.resize(HcclKfcProtocol::KFC_SIGNAL_REGION_NUM * CCU_MAX_MSG_NUM);
        params.resize(CCU_MSG_XN_NUM * CCU_MAX_MSG_NUM);
        context.ckeAddr = reinterpret_cast<uint64_t>(signals.data());
        context.xnAddr = reinterpret_cast<uint64_t>(params.data());
        context.rankSize = 4;
        context.res[0] = reinterpret_cast<uint64_t>(scratch.data()); // scratchAddr (128MB workspace proxy)
        context.res[1] = 1000;
        context.res[2] = 2;
        block.cc[0].opType = static_cast<uint32_t>(HcclCMDType::HCCL_CMD_REDUCE_SCATTER);
        context.opType[0] = block.cc[0].opType;
        block.cc[0].srcDataType = HCCL_DATA_TYPE_FP16;
        block.cc[0].dstDataType = HCCL_DATA_TYPE_FP16;
        block.cc[0].reduceType = HCCL_REDUCE_SUM;
        context.algInfo[0].offset = offsetof(TilingBlock, cc);
        context.algorithmType[0] = static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSequenceMeshNHR);
        handles[0].commType.prepareType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        handles[0].dataType = HCCL_DATA_TYPE_FP16;
        handles[0].dstDataType = HCCL_DATA_TYPE_FP16;
        handles[0].count = 1024;
        impl.handleMissionNum_[0] = context.res[2];
        impl.handleReqId_[0] = 0;
        for (auto& available : impl.msgQueueIsAvailable_) {
            available = true;
        }
        impl.newCcuFlag_ = true;
        impl.isInited_ = true;
        impl.workingFlag_ = true;
        impl.hcclNewContext_ = &context;
        impl.handleParamGM_ = handles;
        impl.finishCntGM_ = &finished;
        impl.curVersion_ = HcclTilingVersion::ONLINE_COMPILATION_TILING_VERSION;
        impl.tilingBaseAddr_ = reinterpret_cast<uint64_t>(&block);
    }
    void TearDown() override { GlobalMockObject::verify(); }
};

TEST_F(SequencePrepareRoutingTest, RoutesToSequencePrepareNotConcurrentCatchAll)
{
    impl.curHandleId_ = 0;
    CommonPrepareParam param{};
    param.commType.prepareType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    param.dataType = HCCL_DATA_TYPE_FP16;
    param.dstDataType = HCCL_DATA_TYPE_FP16;
    param.count = 1024;
    ASSERT_EQ(impl.SetCcTilingV2(context.algInfo[0].offset), HCCL_SUCCESS);
    ASSERT_EQ(impl.CommonPrepareImpl<false>(param), 0);
    EXPECT_EQ(impl.GetAlgorithmType(0), static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSequenceMeshNHR));
    impl.CcuPrepareForOp(0);
    const uint64_t scratchAddr = reinterpret_cast<uint64_t>(scratch.data());
    const uint64_t sliceSize = 1024U * 2U;
    const uint64_t chunkSize = (256U * 1024 * 1024) / (2U * context.rankSize);
    // Routed to the sequence prepare (30 slots), not the concurrent-RS catch-all (25-slot different layout)
    EXPECT_EQ(impl.ccuUsedXnNum_, 30U);
    EXPECT_EQ(impl.xnData_[4], sliceSize);                    // KFC_RS_SEQ_INTRA_SLICE_SIZE
    EXPECT_EQ(impl.xnData_[5], chunkSize);                    // KFC_RS_SEQ_INTRA_CHUNK_SIZE
    EXPECT_EQ(impl.xnData_[3], scratchAddr + chunkSize * 4U); // landing base = scratch + 128MB
    EXPECT_EQ(impl.xnData_[16], scratchAddr);                 // transit starts at the scratch base
    // Half-split invariant: landing base (chunk*N) clears the conservative transit bound ((N/2)*slice),
    // and landing (N*chunk from its base) must not exceed the scratch end
    EXPECT_GE(impl.xnData_[3] - impl.xnData_[16], 2U * sliceSize);
    EXPECT_LE(2U * chunkSize * context.rankSize, 256U * 1024 * 1024);
    // 输入 rank 分片步长：strideCount 未传（0）时取紧凑布局的 slice
    EXPECT_EQ(impl.xnData_[18], sliceSize);
}

TEST_F(SequencePrepareRoutingTest, StridedInputCarriesStrideNotCount)
{
    impl.curHandleId_ = 0;
    CommonPrepareParam param{};
    param.commType.prepareType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    param.dataType = HCCL_DATA_TYPE_FP16;
    param.dstDataType = HCCL_DATA_TYPE_FP16;
    param.count = 50U;
    param.strideCount = 64U; // 128B 步长大于 100B 紧凑 slice，块 q 偏移 q×128B
    ASSERT_EQ(impl.SetCcTilingV2(context.algInfo[0].offset), HCCL_SUCCESS);
    ASSERT_EQ(impl.CommonPrepareImpl<false>(param), 0);
    impl.CcuPrepareForOp(0);
    EXPECT_EQ(impl.xnData_[4], 50U * 2U);  // slice 仍按 count（输出/transit/分块口径）
    EXPECT_EQ(impl.xnData_[18], 64U * 2U); // 输入步长按 strideCount
}

// SoleMesh2Die 的路由分支须先于 missionNum 兜底，并把 ccuUsedXnNum_ 置为 19：CcuSendMsg 只拷贝并刷缓存前
// ccuUsedXnNum_ 个字，取默认值 8 时 goSize 槽不下发
class Mesh2DiePrepareRoutingTest : public SequencePrepareRoutingTest {
protected:
    static uint64_t LoadSignal64(uint64_t* address) { return 1U; } // 轮次完成信号恒为已置位

    void SetUp() override
    {
        SequencePrepareRoutingTest::SetUp();
        MOCKER(AscendC::ReadGmBypassDCache<uint64_t>).stubs().will(invoke(LoadSignal64));
        context.rankSize = 16;
        context.res[2] = 2U; // 与 host 注册的两个 mission 一致
        context.algorithmType[0] = static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSoleMesh2Die);
    }

    CommonPrepareParam MakeParam(uint8_t repeat = 1U)
    {
        CommonPrepareParam param{};
        param.commType.prepareType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        param.dataType = HCCL_DATA_TYPE_FP16;
        param.dstDataType = HCCL_DATA_TYPE_FP16;
        param.count = 1024;
        param.repeat = repeat;
        return param;
    }
};

// 帧可连续提交：算子常把多个任务全部下发后再逐个 Wait，入口不得拒绝在途帧
TEST_F(Mesh2DiePrepareRoutingTest, AcceptsConsecutiveFramesWhileInFlight)
{
    ASSERT_EQ(impl.SetCcTilingV2(context.algInfo[0].offset), HCCL_SUCCESS);
    impl.curHandleId_ = 0U;
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam()), 0);
    impl.Commit(0);
    EXPECT_EQ(impl.CommonPrepareImpl<false>(MakeParam()), 1);
    impl.Commit(1);
    EXPECT_EQ(impl.Wait(0), HCCL_SUCCESS);
    EXPECT_EQ(impl.Wait(1), HCCL_SUCCESS);
}

TEST_F(Mesh2DiePrepareRoutingTest, RoutesToMesh2DiePrepareWithFullFrameCopy)
{
    impl.curHandleId_ = 0;
    CommonPrepareParam param{};
    param.commType.prepareType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    param.dataType = HCCL_DATA_TYPE_FP16;
    param.dstDataType = HCCL_DATA_TYPE_FP16;
    param.count = 1024;
    ASSERT_EQ(impl.SetCcTilingV2(context.algInfo[0].offset), HCCL_SUCCESS);
    ASSERT_EQ(impl.CommonPrepareImpl<false>(param), 0);
    EXPECT_EQ(impl.GetAlgorithmType(0), static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSoleMesh2Die));
    EXPECT_EQ(impl.GetKfcMissionNumByType(static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSoleMesh2Die)), 2U);
    impl.CcuPrepareForOp(0);
    EXPECT_EQ(impl.ccuUsedXnNum_, 19U);
    EXPECT_EQ(impl.xnData_[HcclKfcProtocol::KFC_RS_SOLE_MESH_2DIE_REPEAT_NUM_VAR], UINT64_MAX - 1U);
}

// The device AlgorithmType mirror must track the host value, and the type-keyed mission count must report two
// missions for AR Sequence (legacy path when missionNum[i] is absent).
TEST_F(CcuMultiTilingTest, ArSequenceTypePinsValueAndTwoMissions)
{
    EXPECT_EQ(static_cast<uint32_t>(AlgorithmType::CcuSchedAllReduceSequenceMeshNHR), 168U);
    context.algorithmType[0] = static_cast<uint32_t>(AlgorithmType::CcuSchedAllReduceSequenceMeshNHR);
    ASSERT_EQ(impl.SetCcTilingV2(context.algInfo[0].offset), HCCL_SUCCESS);
    impl.handleMissionNum_[0] = 0U;
    impl.CcuPrepareForOp(0);
    EXPECT_EQ(impl.handleMissionNum_[0], HcclKfcProtocol::KFC_MAX_MISSION_NUM);
}

// AR Sequence handle in a two-tiling context: the mission count is snapshot from missionNum[i] (2 after folding
// by die), and CcuSendMsg commits to all res[2] servers.
TEST_F(CcuMultiTilingTest, ArSequenceHandleSnapshotsTwoMissionsAndCommitsToBothServers)
{
    context.res[2] = 2U;
    context.missionNum[0] = 2U;
    context.algorithmType[0] = static_cast<uint32_t>(AlgorithmType::CcuSchedAllReduceSequenceMeshNHR);
    context.rankId = 1U;
    context.res[0] = 0x800000U;
    context.res[3] = 0x400000U;
    context.res[4] = 0x20000U;
    context.res[6] = 2U | (1ULL << 32U);
    handles[0].sendBuf = reinterpret_cast<GM_ADDR>(0x100000);
    handles[0].recvBuf = reinterpret_cast<GM_ADDR>(0x200000);

    ASSERT_EQ(impl.SetCcTilingV2(context.algInfo[0].offset), HCCL_SUCCESS);
    impl.handleMissionNum_[0] = 0U;
    impl.InitCcuParam(0);
    EXPECT_EQ(impl.handleMissionNum_[0], 2U);

    impl.ccuParam_.repeatIndex = 0;
    impl.CcuPrepareForOp(0);
    EXPECT_EQ(impl.ccuUsedXnNum_, KFC_AR_SEQ_PARAM_NUM);
    impl.CcuSendMsg(0U, 0);
    EXPECT_EQ(params[KFC_AR_SEQ_FLAG_MESH_DONE], 0U);
    EXPECT_EQ(params[KFC_AR_SEQ_FLAG_NHR_DONE], 0U);
    EXPECT_EQ(params[KFC_AR_SEQ_INPUT], 0x100000U);
    EXPECT_EQ(params[KFC_AR_SEQ_OUTPUT], 0x200000U);
    EXPECT_EQ(params[KFC_AR_SEQ_RS_INTRA_RANK_SLICE_OFFSET], 32U); // rank 1 of L0 = 2: 16 elements x 2 bytes
    for (uint8_t mission = 0; mission < 2U; ++mission) {
        EXPECT_EQ(*reinterpret_cast<uint64_t*>(impl.GetCommitCkeAddr(0, mission)), 1U) << "mission " << mission;
    }
}

} // namespace
