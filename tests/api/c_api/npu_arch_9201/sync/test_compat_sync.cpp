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
#include <gtest/gtest.h>
#include <mockcpp/mockcpp.hpp>

#include "c_api/stub/copy_ubuf_to_gm_align_v2.h"

namespace {
int mixVectorCount = 1;
}

inline int __get_mix_vector_num() { return mixVectorCount; }

#include "c_api/sync/sync.h"

namespace {
constexpr uint16_t flag = 3;
constexpr int64_t localBlock = 257;
constexpr int64_t peerBlock = 256;
constexpr uint8_t localCore = 2;
constexpr uint8_t peerCore = 4;
constexpr uint32_t workspaceWords = 256;

class TestCompatSync : public testing::Test {
protected:
    void SetUp() override
    {
        savedCoreType = g_coreType;
        savedWorkspace = g_sysCV11CompatCV12WorkSpace;
        g_sysCV11CompatCV12WorkSpace = reinterpret_cast<uint8_t*>(workspace.data());
        mixVectorCount = 2;
        MOCKER(get_block_idx).stubs().will(returnValue(localBlock));
        MOCKER(get_only_coreid).stubs().will(returnValue(static_cast<int64_t>(localCore)));
        MOCKER(get_coreid).stubs().will(returnValue(static_cast<int64_t>(localCore)));
        MOCKER(get_acsqid).stubs().will(returnValue(int64_t{0}));
        MOCKER_CPP(set_flag, void(pipe_t, pipe_t, event_t)).stubs();
        MOCKER_CPP(wait_flag, void(pipe_t, pipe_t, event_t)).stubs();
    }

    void TearDown() override
    {
        g_coreType = savedCoreType;
        g_sysCV11CompatCV12WorkSpace = savedWorkspace;
        mixVectorCount = 1;
        GlobalMockObject::verify();
    }

    uint8_t* MapEntry(bool vector)
    {
        return g_sysCV11CompatCV12WorkSpace + C_API_COMPATIBLE_COREID_MAP_REGION_OFFSET +
               peerBlock * sizeof(asc_compatible_core_id_info) + (vector ? sizeof(uint8_t) : 0);
    }

    template <typename T>
    T* Counter(uint64_t region, uint8_t core, bool vector)
    {
        return reinterpret_cast<T*>(
            g_sysCV11CompatCV12WorkSpace + region + core * C_API_COMPATIBLE_SYNC_SLOT_SIZE + flag * sizeof(uint64_t) +
            (vector ? sizeof(uint32_t) : 0));
    }

    static uint64_t ReadPeer(uint8_t* address, int16_t offset)
    {
        EXPECT_EQ(address, expectedMapEntry);
        EXPECT_EQ(offset, 0);
        return peerCore;
    }

    static uint32_t Publish(uint32_t* address, uint32_t count)
    {
        EXPECT_EQ(address, expectedPublishCounters[publishCount++]);
        EXPECT_EQ(count, 1U);
        return 0;
    }

    static uint64_t ReadCounter(uint32_t* address, int16_t offset)
    {
        EXPECT_EQ(address, expectedLocalCounter);
        EXPECT_EQ(offset, 0);
        return readCount++ == 0 ? 0 : expectedCount;
    }

    static int32_t Consume(int32_t* address, int32_t delta)
    {
        EXPECT_EQ(address, reinterpret_cast<int32_t*>(expectedLocalCounter));
        EXPECT_EQ(delta, -static_cast<int32_t>(expectedCount));
        return 0;
    }

    static void IntraSync(pipe_t pipe, uint64_t syncId)
    {
        EXPECT_EQ(pipe, expectedIntraPipe);
        EXPECT_EQ(syncId, flag);
    }

    void ExpectPeer(bool vector, uint64_t region, unsigned int count)
    {
        expectedMapEntry = MapEntry(vector);
        auto* peerCounter = Counter<uint32_t>(region, peerCore, vector);
        expectedPublishCounters = {
            count == 2 ? Counter<uint32_t>(region, localCore, vector) : peerCounter, peerCounter};
        publishCount = 0;
        MOCKER_CPP(ld_dev, uint64_t(uint8_t*, int16_t)).expects(once()).will(invoke(ReadPeer));
        MOCKER_CPP(atomicAdd, uint32_t(uint32_t*, uint32_t)).expects(exactly(count)).will(invoke(Publish));
    }

    void ExpectConsume(bool vector, uint64_t region, uint32_t count, uint8_t core = localCore)
    {
        expectedLocalCounter = Counter<uint32_t>(region, core, vector);
        expectedCount = count;
        readCount = 0;
        MOCKER_CPP(ld_dev, uint64_t(uint32_t*, int16_t)).expects(exactly(2)).will(invoke(ReadCounter));
        MOCKER_CPP(atomicAdd, int32_t(int32_t*, int32_t)).expects(once()).will(invoke(Consume));
    }

    void ExpectIntra(pipe_t pipe, bool wait)
    {
        expectedIntraPipe = pipe;
        if (wait) {
            MOCKER_CPP(wait_intra_block, void(pipe_t, uint64_t)).expects(once()).will(invoke(IntraSync));
        } else {
            MOCKER_CPP(set_intra_block, void(pipe_t, uint64_t)).expects(once()).will(invoke(IntraSync));
        }
    }

private:
    static inline uint8_t* expectedMapEntry = nullptr;
    static inline std::array<uint32_t*, 2> expectedPublishCounters{};
    static inline unsigned int publishCount = 0;
    static inline uint32_t* expectedLocalCounter = nullptr;
    static inline uint32_t expectedCount = 0;
    static inline uint32_t readCount = 0;
    static inline pipe_t expectedIntraPipe = PIPE_S;
    std::array<uint32_t, workspaceWords> workspace{};
    decltype(g_coreType) savedCoreType{};
    uint8_t* savedWorkspace = nullptr;
};

TEST_F(TestCompatSync, RuntimeVectorCountSelectsCompatibility)
{
    EXPECT_TRUE(asc_is_compatible_to_3510());
    mixVectorCount = 1;
    EXPECT_FALSE(asc_is_compatible_to_3510());
}

TEST_F(TestCompatSync, Mode1VectorNotifiesPeerAbove255)
{
    g_coreType = C_API_AIV_TYPE;
    ExpectPeer(true, C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, 1);
    asc_sync_subblock_arrive(PIPE_V, flag);
}

TEST_F(TestCompatSync, Mode1VectorConsumesOneNotification)
{
    g_coreType = C_API_AIV_TYPE;
    ExpectConsume(true, C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, 1, localCore % C_API_COMPATIBLE_MAX_PHY_CORE_NUM);
    asc_sync_subblock_wait(PIPE_V, flag);
}

TEST_F(TestCompatSync, Mode2VectorNotifiesBothCubes)
{
    g_coreType = C_API_AIV_TYPE;
    ExpectPeer(false, C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, 2);
    asc_sync_block_arrive(PIPE_MTE3, flag);
}

TEST_F(TestCompatSync, Mode2CubeNotifiesBothVectors)
{
    g_coreType = C_API_AIC_TYPE;
    ExpectPeer(true, C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, 2);
    asc_sync_block_arrive(PIPE_FIX, flag);
}

TEST_F(TestCompatSync, Mode2VectorConsumesTwoNotifications)
{
    g_coreType = C_API_AIV_TYPE;
    ExpectConsume(true, C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, 2);
    asc_sync_block_wait(PIPE_MTE2, flag);
}

TEST_F(TestCompatSync, Mode2CubeConsumesTwoNotifications)
{
    g_coreType = C_API_AIC_TYPE;
    ExpectConsume(false, C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, 2);
    asc_sync_block_wait(PIPE_M, flag);
}

TEST_F(TestCompatSync, Mode4VectorNotifiesLocalAndPeerCubes)
{
    g_coreType = C_API_AIV_TYPE;
    ExpectIntra(PIPE_V, false);
    ExpectPeer(false, C_API_COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET, 1);
    asc_sync_intra_arrive(PIPE_V, flag);
}

TEST_F(TestCompatSync, Mode4VectorWaitsForLocalAndPeerCubes)
{
    g_coreType = C_API_AIV_TYPE;
    ExpectIntra(PIPE_V, true);
    ExpectConsume(true, C_API_COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET, 1);
    asc_sync_intra_wait(PIPE_V, flag);
}

TEST_F(TestCompatSync, Mode4CubeUsesHardwareForLocalVector)
{
    g_coreType = C_API_AIC_TYPE;
    ExpectIntra(PIPE_M, false);
    ExpectIntra(PIPE_M, true);
    asc_sync_intra_arrive(PIPE_M, flag + C_API_COMPATIBLE_FLAGS_PER_VECTOR);
    asc_sync_intra_wait(PIPE_M, flag + C_API_COMPATIBLE_FLAGS_PER_VECTOR);
}

TEST_F(TestCompatSync, Mode4CubeUsesGmForPeerVector)
{
    g_coreType = C_API_AIC_TYPE;
    ExpectPeer(true, C_API_COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET, 1);
    ExpectConsume(false, C_API_COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET, 1);
    asc_sync_intra_arrive(PIPE_FIX, flag);
    asc_sync_intra_wait(PIPE_FIX, flag);
}
TEST_F(TestCompatSync, UnsupportedCompatibilityPipesDoNotIssueSync)
{
    MOCKER_CPP(ld_dev, uint64_t(uint8_t*, int16_t)).expects(never());
    MOCKER_CPP(ld_dev, uint64_t(uint32_t*, int16_t)).expects(never());
    MOCKER_CPP(set_intra_block, void(pipe_t, uint64_t)).expects(never());
    MOCKER_CPP(wait_intra_block, void(pipe_t, uint64_t)).expects(never());

    g_coreType = C_API_AIV_TYPE;
    asc_sync_subblock_arrive(PIPE_M, flag);
    asc_sync_subblock_wait(PIPE_M, flag);
    asc_sync_block_arrive(PIPE_M, flag);
    asc_sync_block_wait(PIPE_M, flag);
    asc_sync_intra_arrive(PIPE_M, flag);
    asc_sync_intra_wait(PIPE_M, flag);

    g_coreType = C_API_AIC_TYPE;
    asc_sync_subblock_arrive(PIPE_V, flag);
    asc_sync_subblock_wait(PIPE_V, flag);
    asc_sync_block_arrive(PIPE_V, flag);
    asc_sync_block_wait(PIPE_V, flag);
    asc_sync_intra_arrive(PIPE_V, flag);
    asc_sync_intra_wait(PIPE_V, flag);
}

TEST_F(TestCompatSync, NormalModeUsesHardwareSync)
{
    mixVectorCount = 1;
    MOCKER_CPP(ffts_cross_core_sync, void(pipe_t, uint64_t)).expects(exactly(14));
    MOCKER_CPP(wait_flag_dev, void(pipe_t, int64_t)).expects(exactly(18));
    MOCKER_CPP(set_intra_block, void(pipe_t, uint64_t)).expects(exactly(9));
    MOCKER_CPP(wait_intra_block, void(pipe_t, uint64_t)).expects(exactly(9));
    MOCKER_CPP(ld_dev, uint64_t(uint8_t*, int16_t)).expects(never());
    MOCKER_CPP(ld_dev, uint64_t(uint32_t*, int16_t)).expects(never());

    const auto sync = [](pipe_t pipe) {
        asc_sync_block_arrive(pipe, flag);
        asc_sync_block_wait(pipe, flag);
        asc_sync_subblock_arrive(pipe, flag);
        asc_sync_subblock_wait(pipe, flag);
        asc_sync_intra_arrive(pipe, flag);
        asc_sync_intra_wait(pipe, flag);
    };

    g_coreType = C_API_AIC_TYPE;
    for (pipe_t pipe : {PIPE_S, PIPE_M, PIPE_MTE1, PIPE_MTE2, PIPE_FIX}) {
        sync(pipe);
    }
    g_coreType = C_API_AIV_TYPE;
    for (pipe_t pipe : {PIPE_S, PIPE_V, PIPE_MTE2, PIPE_MTE3}) {
        sync(pipe);
    }
}
} // namespace
