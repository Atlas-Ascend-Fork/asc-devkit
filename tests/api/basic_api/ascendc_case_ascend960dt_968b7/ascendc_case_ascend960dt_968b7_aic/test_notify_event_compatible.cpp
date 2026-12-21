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
#include "securec.h"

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
    g_lastLdDevOffset = src - g_wsBuf;
    return *src;
}

uint32_t CounterWord(const uint8_t* ws, uint64_t byteOffset)
{
    return *reinterpret_cast<volatile const uint32_t*>(ws + byteOffset);
}
} // namespace

// Cover the compatible-mode (IsCompatibleTo3510() == true) AIC notification paths
// of NotifyEventCompatibleMode4Impl / Mode2Impl, whose opposite block id was
// widened to uint16_t for Ascend960DT. All COMPATIBLE_* offsets collapse to the
// workspace base in host UT (compile-only placeholders), so:
//   - the coreid map byte of block B lives at ws + B * sizeof(CompatibleCoreIdInfo)
//     (cube id first, vector id second);
//   - the mode4 counter slot of flag F lives at ws + (F % 16) * sizeof(uint64_t),
//     the mode2 slot at ws + F * sizeof(uint64_t), with the vector counter in the
//     upper half (+4).
// Counter slots of small flags overlap the seeded coreid map bytes, so counter
// assertions are relative to the value observed right before the notification.
class TestNotifyEventCompatible : public testing::Test {
protected:
    static constexpr uint32_t kWsSize = 64 * 1024;
    uint8_t* ws = nullptr;
    int32_t oldCoreType = 0;

    void SetUp() override
    {
        oldCoreType = g_coreType;
        g_coreType = AIC_TYPE;
        g_blockIdxStubVal = 0;
        g_setIntraBlockCnt = 0;
        g_lastIntraFlagId = 0;
        g_lastLdDevOffset = -1;
        ws = new uint8_t[kWsSize];
        (void)memset_s(ws, kWsSize, 0, kWsSize);
        // seed the coreid map: even/odd cube and vector ids are distinguishable
        for (uint32_t block = 0; block < 8; block++) {
            ws[2 * block] = static_cast<uint8_t>(0x10 + block);     // cube id
            ws[2 * block + 1] = static_cast<uint8_t>(0x20 + block); // vector id
        }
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

TEST_F(TestNotifyEventCompatible, Mode4AicLowFlagEvenBlockUsesHardPath)
{
    const uint32_t counterBefore = CounterWord(ws, 1 * sizeof(uint64_t) + sizeof(uint32_t));
    InstallStubs(0);
    CrossCoreSetFlag<4, NOTIFY_PIPE>(1);

    // (flagId <= 15 && even block) notifies the paired vec core via the hard path,
    // no coreid map lookup and no counter bump
    EXPECT_EQ(g_setIntraBlockCnt, 1);
    EXPECT_EQ(g_lastIntraFlagId, 1U);
    EXPECT_EQ(g_lastLdDevOffset, -1);
    EXPECT_EQ(CounterWord(ws, 1 * sizeof(uint64_t) + sizeof(uint32_t)), counterBefore);
    GlobalMockObject::verify();
}

TEST_F(TestNotifyEventCompatible, Mode4AicHighFlagEvenBlockBumpsOppositeVectorCounter)
{
    const uint32_t counterBefore = CounterWord(ws, sizeof(uint32_t));
    InstallStubs(0);
    CrossCoreSetFlag<4, NOTIFY_PIPE>(16);

    // (flagId > 15 && even block) takes the soft path: opposite block is 1, its
    // vector id byte sits at ws + 3, counter lives at (16 % 16) * 8 + 4
    EXPECT_EQ(g_setIntraBlockCnt, 0);
    EXPECT_EQ(g_lastLdDevOffset, 3);
    EXPECT_EQ(CounterWord(ws, sizeof(uint32_t)), counterBefore + 1U);
    GlobalMockObject::verify();
}

TEST_F(TestNotifyEventCompatible, Mode4AicLowFlagOddBlockBumpsOppositeVectorCounter)
{
    const uint32_t counterBefore = CounterWord(ws, 2 * sizeof(uint64_t) + sizeof(uint32_t));
    InstallStubs(1);
    CrossCoreSetFlag<4, NOTIFY_PIPE>(2);

    // (flagId <= 15 && odd block) also takes the soft path: opposite block is 0,
    // its vector id byte sits at ws + 1
    EXPECT_EQ(g_setIntraBlockCnt, 0);
    EXPECT_EQ(g_lastLdDevOffset, 1);
    EXPECT_EQ(CounterWord(ws, 2 * sizeof(uint64_t) + sizeof(uint32_t)), counterBefore + 1U);
    GlobalMockObject::verify();
}

TEST_F(TestNotifyEventCompatible, Mode2AicBumpsOwnAndOppositeVectorCounters)
{
    const uint32_t cubeBefore = CounterWord(ws, 7 * sizeof(uint64_t));
    const uint32_t vecBefore = CounterWord(ws, 7 * sizeof(uint64_t) + sizeof(uint32_t));
    InstallStubs(0);
    CrossCoreSetFlag<2, NOTIFY_PIPE>(7);

    // slot size is 0 in host UT, so own and opposite counters share one address
    // and the vector half of the flag word is bumped twice
    EXPECT_EQ(g_lastLdDevOffset, 3);
    EXPECT_EQ(CounterWord(ws, 7 * sizeof(uint64_t)), cubeBefore);
    EXPECT_EQ(CounterWord(ws, 7 * sizeof(uint64_t) + sizeof(uint32_t)), vecBefore + 2U);
    GlobalMockObject::verify();
}

TEST_F(TestNotifyEventCompatible, Mode2AicOddBlockReadsOppositeVectorIdByte)
{
    const uint32_t vecBefore = CounterWord(ws, 7 * sizeof(uint64_t) + sizeof(uint32_t));
    InstallStubs(1);
    CrossCoreSetFlag<2, NOTIFY_PIPE>(7);

    EXPECT_EQ(g_lastLdDevOffset, 1);
    EXPECT_EQ(CounterWord(ws, 7 * sizeof(uint64_t) + sizeof(uint32_t)), vecBefore + 2U);
    GlobalMockObject::verify();
}
} // namespace AscendC
