/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <tuple>
#include <vector>
#include <gtest/gtest.h>
#include "early_start_trace.h"
#include "kernel_operator.h"

namespace AscendC {
namespace {
using Internal::ASCENDC_SUPER_KERNEL_EARLY_START_CTRL_SPLIT_CORE;
using Internal::ASCENDC_SUPER_KERNEL_EARLY_START_WAIT_MASK;
constexpr uint32_t SET_BITS = Internal::ASCENDC_SUPER_KERNEL_EARLY_START_MASK_AIC_TO_AIC_SET |
                              Internal::ASCENDC_SUPER_KERNEL_EARLY_START_MASK_AIV_TO_AIV_SET;
// A bit that belongs to neither wait nor set masks must survive every call untouched.
constexpr uint32_t RESERVED_BIT = 1U << 14;

// <core type, loose (split-core), native Wait present, native Set present>
class TestEarlyStart : public testing::TestWithParam<std::tuple<int32_t, bool, bool, bool>> {
protected:
    void SetUp() override
    {
        g_coreType = std::get<0>(GetParam());
        syncCalls.clear();
        g_super_kernel_early_start_config = 0;
    }

    void TearDown() override
    {
        g_coreType = 0;
        g_super_kernel_early_start_config = 0;
    }

    static bool IsAIC() { return g_coreType == AIC; }

    bool Loose() const { return std::get<1>(GetParam()); }

    bool NativeWait() const { return std::get<2>(GetParam()); }

    bool NativeSet() const { return std::get<3>(GetParam()); }

    uint32_t ControlBits() const
    {
        return RESERVED_BIT | (Loose() ? ASCENDC_SUPER_KERNEL_EARLY_START_CTRL_SPLIT_CORE : 0);
    }

    uint32_t TaskStartConfig() const { return ControlBits() | SET_BITS | ASCENDC_SUPER_KERNEL_EARLY_START_WAIT_MASK; }

    uint32_t OwnSetBit() const
    {
        return IsAIC() ? Internal::ASCENDC_SUPER_KERNEL_EARLY_START_MASK_AIC_TO_AIC_SET :
                         Internal::ASCENDC_SUPER_KERNEL_EARLY_START_MASK_AIV_TO_AIV_SET;
    }

    uint32_t AfterWaitConfig() const { return TaskStartConfig() & ~ASCENDC_SUPER_KERNEL_EARLY_START_WAIT_MASK; }

    uint32_t AfterSetConfig() const { return AfterWaitConfig() & ~OwnSetBit(); }

    std::vector<SyncCall> ExpectedWait() const
    {
        const uint16_t ownFlag = IsAIC() ? SYNC_AIC_FLAG : SYNC_AIV_ONLY_ALL;
        const uint16_t sendFlag = IsAIC() ? SYNC_AIC_AIV_FLAG : SYNC_AIV_FLAG;
        const uint16_t recvFlag = IsAIC() ? SYNC_AIV_FLAG : SYNC_AIC_AIV_FLAG;
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 3510
        if (!Loose()) {
            // Tight mode keeps cross-core traffic inside the block.
            std::vector<SyncCall> calls = {{ SyncKind::WAIT, PIPE_S, ownFlag }};
            calls.push_back({SyncKind::INTRA_SET, PIPE_MTE3, sendFlag});
            if (IsAIC()) {
                calls.push_back({SyncKind::INTRA_SET, PIPE_MTE3, static_cast<uint64_t>(sendFlag) + SYNC_FLAG_ID_MAX});
            }
            calls.push_back({SyncKind::INTRA_WAIT, PIPE_S, recvFlag});
            if (IsAIC()) {
                calls.push_back({SyncKind::INTRA_WAIT, PIPE_S, static_cast<uint64_t>(recvFlag) + SYNC_FLAG_ID_MAX});
            }
            return calls;
        }
#endif
        return {
            {SyncKind::WAIT, PIPE_S, ownFlag},
            {SyncKind::SET, PIPE_MTE3, GetffstMsg(0x02, sendFlag)},
            {SyncKind::WAIT, PIPE_S, recvFlag}};
    }

    SyncCall ExpectedSet(pipe_t pipe) const
    {
        return {SyncKind::SET, pipe, GetffstMsg(0, IsAIC() ? SYNC_AIC_FLAG : SYNC_AIV_ONLY_ALL)};
    }
};

#ifdef __ASCENDC_SUPERKERNEL_EARLY_START_V3
TEST_P(TestEarlyStart, WaitClearsOnlyWaitBitsAndRepeatsNothing)
{
    uint32_t config = TaskStartConfig();
    const auto expected = ExpectedWait();
    WaitPreTaskEndV3Impl(config); // Wrapper entry.
    EXPECT_EQ(syncCalls, expected);
    EXPECT_EQ(config, AfterWaitConfig());
    EXPECT_EQ(config & ASCENDC_SUPER_KERNEL_EARLY_START_WAIT_MASK, 0U);
    EXPECT_EQ(config & SET_BITS, SET_BITS);
    EXPECT_EQ(
        config & ASCENDC_SUPER_KERNEL_EARLY_START_CTRL_SPLIT_CORE,
        Loose() ? ASCENDC_SUPER_KERNEL_EARLY_START_CTRL_SPLIT_CORE : 0U);
    if (NativeWait()) {
        WaitPreTaskEndV3Impl(config); // Native call must not repeat the consumed handshake.
    }
    WaitPreTaskEndV3Impl(config);
    EXPECT_EQ(syncCalls, expected);
    EXPECT_EQ(config, AfterWaitConfig());
}

TEST_P(TestEarlyStart, SetClearsOnlyOwnSetBitAndRepeatsNothing)
{
    uint32_t config = AfterWaitConfig();
    // Wrapper defaults are AIV_PIPE = PIPE_MTE3 and AIC_PIPE = PIPE_FIX.
    const SyncCall wrapperSet = ExpectedSet(IsAIC() ? PIPE_FIX : PIPE_MTE3);
    // The native operator in the test uses AIV_PIPE = PIPE_MTE2 and AIC_PIPE = PIPE_MTE3.
    const SyncCall nativeSet = ExpectedSet(IsAIC() ? PIPE_MTE3 : PIPE_MTE2);
    if (NativeSet()) {
        SetNextTaskStartV3Impl<PIPE_MTE2, PIPE_MTE3>(config); // Native Set goes first.
        EXPECT_EQ(syncCalls, std::vector<SyncCall>{nativeSet});
    }
    SetNextTaskStartV3Impl<PIPE_MTE3, PIPE_FIX>(config); // Wrapper fallback.
    EXPECT_EQ(syncCalls, std::vector<SyncCall>{NativeSet() ? nativeSet : wrapperSet});
    EXPECT_EQ(config, AfterSetConfig());
    EXPECT_EQ(config & OwnSetBit(), 0U);
    EXPECT_EQ(config & (SET_BITS & ~OwnSetBit()), SET_BITS & ~OwnSetBit());
    SetNextTaskStartV3Impl<PIPE_MTE3, PIPE_FIX>(config);
    SetNextTaskStartV3Impl<PIPE_MTE2, PIPE_MTE3>(config);
    EXPECT_EQ(syncCalls.size(), 1U);
    EXPECT_EQ(config, AfterSetConfig());
}

TEST_P(TestEarlyStart, PublicApisUpdateTheSharedTaskConfig)
{
    g_super_kernel_early_start_config = TaskStartConfig();
    WaitPreTaskEnd();
    EXPECT_EQ(syncCalls, ExpectedWait());
    EXPECT_EQ(g_super_kernel_early_start_config, AfterWaitConfig());
    if (NativeWait()) {
        WaitPreTaskEnd();
    }
    SetNextTaskStart();
    if (NativeSet()) {
        SetNextTaskStart<PIPE_MTE2, PIPE_MTE3>();
    }
    SetNextTaskStart();
    EXPECT_EQ(syncCalls.size(), ExpectedWait().size() + 1U);
    EXPECT_EQ(g_super_kernel_early_start_config, AfterSetConfig());
}
#else
TEST_P(TestEarlyStart, ForceWithoutV3KeepsConfigAndRepeatsHandshake)
{
    uint32_t config = TaskStartConfig();
    const auto expected = ExpectedWait();
    WaitPreTaskEndV3Impl(config);
    EXPECT_EQ(syncCalls, expected);
    EXPECT_EQ(config, TaskStartConfig());
    WaitPreTaskEndV3Impl(config);
    EXPECT_EQ(syncCalls.size(), 2U * expected.size());
    EXPECT_EQ(config, TaskStartConfig());
    SetNextTaskStartV3Impl<PIPE_MTE2, PIPE_MTE3>(config);
    SetNextTaskStartV3Impl<PIPE_MTE2, PIPE_MTE3>(config);
    EXPECT_EQ(syncCalls.size(), 2U * expected.size() + 2U);
    EXPECT_EQ(config, TaskStartConfig());

    // FORCE entry points route to the same implementations and must not consume bits either.
    g_super_kernel_early_start_config = TaskStartConfig();
    syncCalls.clear();
    WaitPreTaskEnd<true>();
    auto expectedCalls = expected;
    if (NativeWait()) {
        WaitPreTaskEnd<true>();
        expectedCalls.insert(expectedCalls.end(), expected.begin(), expected.end());
    }
    EXPECT_EQ(syncCalls, expectedCalls);
    EXPECT_EQ(g_super_kernel_early_start_config, TaskStartConfig());
    if (NativeSet()) {
        SetNextTaskStart<PIPE_MTE2, PIPE_MTE3, true>();
        expectedCalls.push_back(ExpectedSet(IsAIC() ? PIPE_MTE3 : PIPE_MTE2));
    }
    SetNextTaskStart<PIPE_MTE3, PIPE_FIX, true>();
    expectedCalls.push_back(ExpectedSet(IsAIC() ? PIPE_FIX : PIPE_MTE3));
    EXPECT_EQ(syncCalls, expectedCalls);
    EXPECT_EQ(g_super_kernel_early_start_config, TaskStartConfig());
}
#endif

#if __NPU_ARCH__ == 3510
INSTANTIATE_TEST_SUITE_P(
    A5, TestEarlyStart, testing::Combine(testing::Values(AIC, AIV), testing::Bool(), testing::Bool(), testing::Bool()));
#else
INSTANTIATE_TEST_SUITE_P(
    A3, TestEarlyStart,
    testing::Combine(testing::Values(AIC, AIV), testing::Values(false), testing::Bool(), testing::Bool()));
#endif
} // namespace
} // namespace AscendC
