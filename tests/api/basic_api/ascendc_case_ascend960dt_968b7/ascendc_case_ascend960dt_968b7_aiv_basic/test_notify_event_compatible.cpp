/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <gtest/gtest.h>
#include "mockcpp/mockcpp.hpp"
#include "kernel_operator.h"

using namespace std;

namespace AscendC {
namespace {
// PIPE_S is used for every notification so the `pipe != PIPE_S` stall branch is
// compiled out and no set_flag/wait_flag stubbing is required.
constexpr pipe_t NOTIFY_PIPE = PIPE_S;

int64_t g_blockIdxStubVal = 0;
int32_t g_setIntraBlockCnt = 0;
uint64_t g_lastIntraFlagId = 0;
int64_t g_lastLdDevOffset = -1;

__gm__ uint8_t* g_wsBuf = nullptr;

int64_t StubGetBlockIdx() { return g_blockIdxStubVal; }

int64_t StubGetAcsqid() { return 0; }

int64_t StubGetOnlyCoreid() { return 3; }

void StubSetIntraBlock(pipe_t pipe, uint64_t flagId)
{
    (void)pipe;
    g_setIntraBlockCnt++;
    g_lastIntraFlagId = flagId;
}

// Record which byte of the compatible workspace the coreid map lookup touched,
// so the uint16_t oppositeBlockId computation is observable from the test.
uint64_t StubLdDev(__gm__ uint8_t* src, int16_t offset)
{
    (void)offset;
    g_lastLdDevOffset = src - (g_wsBuf + COMPATIBLE_COREID_MAP_REGION_OFFSET);
    return *src;
}

uint32_t CounterWord(const uint8_t* ws, uint64_t region, uint32_t coreId, uint32_t flag, bool vectorHalf)
{
    const auto* slot = ws + region + coreId * COMPATIBLE_SYNC_SLOT_SIZE + flag * sizeof(uint64_t);
    return reinterpret_cast<volatile const uint32_t*>(slot)[vectorHalf ? 1 : 0];
}
} // namespace

class TestNotifyEventCompatible : public testing::Test {
protected:
    uint8_t* ws = nullptr;
    int32_t oldCoreType = 0;

    void SetUp() override
    {
        oldCoreType = g_coreType;
        g_coreType = AIV_TYPE;
        g_blockIdxStubVal = 0;
        g_setIntraBlockCnt = 0;
        g_lastIntraFlagId = 0;
        g_lastLdDevOffset = -1;
        ws = new uint8_t[COMPATIBLE_WORKSPACE_SIZE]{};
        auto* coreMap = reinterpret_cast<CompatibleCoreIdInfo*>(ws + COMPATIBLE_COREID_MAP_REGION_OFFSET);
        coreMap[0] = {0x10, 0x20};
        coreMap[1] = {0x11, 0x21};
        g_wsBuf = reinterpret_cast<__gm__ uint8_t*>(ws);
        g_sysCV11CompatCV12WorkSpace = g_wsBuf;
    }

    void TearDown() override
    {
        g_sysCV11CompatCV12WorkSpace = nullptr;
        g_wsBuf = nullptr;
        g_coreType = oldCoreType;
        delete[] ws;
    }

    void InstallStubs(int64_t blockIdx)
    {
        g_blockIdxStubVal = blockIdx;
        MOCKER_CPP(get_block_idx, int64_t(void)).stubs().will(invoke(StubGetBlockIdx));
        MOCKER_CPP(get_acsqid, int64_t(void)).stubs().will(invoke(StubGetAcsqid));
        MOCKER_CPP(get_only_coreid, int64_t(void)).stubs().will(invoke(StubGetOnlyCoreid));
        MOCKER_CPP(set_intra_block, void (*)(pipe_t, uint64_t)).stubs().will(invoke(StubSetIntraBlock));
        MOCKER_CPP(ld_dev, uint64_t(__gm__ uint8_t*, int16_t)).stubs().will(invoke(StubLdDev));
        MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    }
};

TEST_F(TestNotifyEventCompatible, Mode4AivEvenBlockNotifiesOppositeCubeCounter)
{
    InstallStubs(0);
    CrossCoreSetFlag<4, NOTIFY_PIPE>(3);

    EXPECT_EQ(g_setIntraBlockCnt, 1);
    EXPECT_EQ(g_lastIntraFlagId, 3U);
    EXPECT_EQ(g_lastLdDevOffset, 2);
    EXPECT_EQ(CounterWord(ws, COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET, 0x11, 3, false), 1U);
    EXPECT_EQ(CounterWord(ws, COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET, 0x11, 3, true), 0U);
    GlobalMockObject::verify();
}

TEST_F(TestNotifyEventCompatible, Mode4AivOddBlockReadsOppositeCubeIdByte)
{
    InstallStubs(1);
    CrossCoreSetFlag<4, NOTIFY_PIPE>(3);

    EXPECT_EQ(g_setIntraBlockCnt, 1);
    EXPECT_EQ(g_lastLdDevOffset, 0);
    EXPECT_EQ(CounterWord(ws, COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET, 0x10, 3, false), 1U);
    GlobalMockObject::verify();
}

TEST_F(TestNotifyEventCompatible, Mode2AivBumpsOwnAndOppositeCubeCounters)
{
    InstallStubs(0);
    CrossCoreSetFlag<2, NOTIFY_PIPE>(5);

    EXPECT_EQ(g_setIntraBlockCnt, 0);
    EXPECT_EQ(g_lastLdDevOffset, 2);
    EXPECT_EQ(CounterWord(ws, COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, StubGetOnlyCoreid(), 5, false), 1U);
    EXPECT_EQ(CounterWord(ws, COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, 0x11, 5, false), 1U);
    EXPECT_EQ(CounterWord(ws, COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, 0x11, 5, true), 0U);
    EXPECT_EQ(CounterWord(ws, COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, StubGetOnlyCoreid(), 5, true), 0U);
    GlobalMockObject::verify();
}

TEST_F(TestNotifyEventCompatible, Mode2AivOddBlockReadsOppositeCubeIdByte)
{
    InstallStubs(1);
    CrossCoreSetFlag<2, NOTIFY_PIPE>(5);

    EXPECT_EQ(g_lastLdDevOffset, 0);
    EXPECT_EQ(CounterWord(ws, COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, StubGetOnlyCoreid(), 5, false), 1U);
    EXPECT_EQ(CounterWord(ws, COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, 0x10, 5, false), 1U);
    GlobalMockObject::verify();
}

TEST_F(TestNotifyEventCompatible, Mode1AivEvenBlockBumpsOppositeVectorCounter)
{
    InstallStubs(0);
    CrossCoreSetFlag<1, NOTIFY_PIPE>(6);

    EXPECT_EQ(g_setIntraBlockCnt, 0);
    EXPECT_EQ(g_lastLdDevOffset, 3);
    EXPECT_EQ(CounterWord(ws, COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, 0x21, 6, true), 1U);
    EXPECT_EQ(CounterWord(ws, COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, 0x21, 6, false), 0U);
    GlobalMockObject::verify();
}

TEST_F(TestNotifyEventCompatible, Mode1AivOddBlockReadsOppositeVectorIdByte)
{
    InstallStubs(1);
    CrossCoreSetFlag<1, NOTIFY_PIPE>(6);

    EXPECT_EQ(g_lastLdDevOffset, 1);
    EXPECT_EQ(CounterWord(ws, COMPATIBLE_SYNC_COUNTER_REGION_OFFSET, 0x20, 6, true), 1U);
    GlobalMockObject::verify();
}
} // namespace AscendC
