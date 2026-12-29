/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <gtest/gtest.h>
#include <mockcpp/mockcpp.hpp>
#include "c_api/stub/cce_stub.h"
#include "include/c_api/asc_simd.h"

class TestAscSyncNotifyWait : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() { g_coreType = C_API_AIV_TYPE; }
};

namespace {
constexpr event_t testEvent = event_t::EVENT_ID3;

struct FlagExpectation {
    pipe_t srcPipe;
    pipe_t dstPipe;
    bool called;
} flagExpectation;

void set_flag_stub(pipe_t srcPipe, pipe_t dstPipe, event_t eventId)
{
    EXPECT_EQ(flagExpectation.srcPipe, srcPipe);
    EXPECT_EQ(flagExpectation.dstPipe, dstPipe);
    EXPECT_EQ(testEvent, eventId);
    flagExpectation.called = true;
}

void wait_flag_stub(pipe_t srcPipe, pipe_t dstPipe, event_t eventId) { set_flag_stub(srcPipe, dstPipe, eventId); }

void expectFlag(pipe_t srcPipe, pipe_t dstPipe) { flagExpectation = {srcPipe, dstPipe, false}; }
} // namespace

// Every valid (srcPipe, dstPipe) pair of asc_sync_notify / asc_sync_wait must reach
// set_flag / wait_flag with the same pipe pair and event id.
#define TEST_ASC_SYNC_NOTIFY(coreName, coreType, srcName, dstName)                                \
    TEST_F(TestAscSyncNotifyWait, c_api_asc_sync_notify_##coreName##_##srcName##_##dstName)       \
    {                                                                                             \
        g_coreType = coreType;                                                                    \
        expectFlag(pipe_t::srcName, pipe_t::dstName);                                             \
        MOCKER_CPP(set_flag, void(pipe_t, pipe_t, event_t)).times(1).will(invoke(set_flag_stub)); \
        MOCKER_CPP(wait_flag, void(pipe_t, pipe_t, event_t)).times(0);                            \
        asc_sync_notify(pipe_t::srcName, pipe_t::dstName, testEvent);                             \
        EXPECT_TRUE(flagExpectation.called);                                                      \
        GlobalMockObject::verify();                                                               \
    }

#define TEST_ASC_SYNC_WAIT(coreName, coreType, srcName, dstName)                                    \
    TEST_F(TestAscSyncNotifyWait, c_api_asc_sync_wait_##coreName##_##srcName##_##dstName)           \
    {                                                                                               \
        g_coreType = coreType;                                                                      \
        expectFlag(pipe_t::srcName, pipe_t::dstName);                                               \
        MOCKER_CPP(wait_flag, void(pipe_t, pipe_t, event_t)).times(1).will(invoke(wait_flag_stub)); \
        MOCKER_CPP(set_flag, void(pipe_t, pipe_t, event_t)).times(0);                               \
        asc_sync_wait(pipe_t::srcName, pipe_t::dstName, testEvent);                                 \
        EXPECT_TRUE(flagExpectation.called);                                                        \
        GlobalMockObject::verify();                                                                 \
    }

#define TEST_ASC_SYNC_NOTIFY_WAIT(coreName, coreType, srcName, dstName) \
    TEST_ASC_SYNC_NOTIFY(coreName, coreType, srcName, dstName)          \
    TEST_ASC_SYNC_WAIT(coreName, coreType, srcName, dstName)

// AIC: PIPE_S -> {PIPE_MTE2, PIPE_FIX}
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_S, PIPE_MTE2);
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_S, PIPE_FIX);
// AIC: PIPE_M -> {PIPE_MTE1, PIPE_MTE2, PIPE_FIX}
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_M, PIPE_MTE1);
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_M, PIPE_MTE2);
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_M, PIPE_FIX);
// AIC: PIPE_MTE1 -> {PIPE_M, PIPE_MTE2, PIPE_FIX}
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_MTE1, PIPE_M);
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_MTE1, PIPE_MTE2);
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_MTE1, PIPE_FIX);
// AIC: PIPE_MTE2 -> {PIPE_S, PIPE_M, PIPE_MTE1, PIPE_FIX}
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_MTE2, PIPE_S);
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_MTE2, PIPE_M);
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_MTE2, PIPE_MTE1);
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_MTE2, PIPE_FIX);
// AIC: PIPE_FIX -> {PIPE_S, PIPE_M, PIPE_MTE1, PIPE_MTE2}
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_FIX, PIPE_S);
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_FIX, PIPE_M);
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_FIX, PIPE_MTE1);
TEST_ASC_SYNC_NOTIFY_WAIT(AIC, C_API_AIC_TYPE, PIPE_FIX, PIPE_MTE2);

// AIV: PIPE_S -> {PIPE_V, PIPE_MTE2, PIPE_MTE3}
TEST_ASC_SYNC_NOTIFY_WAIT(AIV, C_API_AIV_TYPE, PIPE_S, PIPE_V);
TEST_ASC_SYNC_NOTIFY_WAIT(AIV, C_API_AIV_TYPE, PIPE_S, PIPE_MTE2);
TEST_ASC_SYNC_NOTIFY_WAIT(AIV, C_API_AIV_TYPE, PIPE_S, PIPE_MTE3);
// AIV: PIPE_V -> {PIPE_S, PIPE_MTE2, PIPE_MTE3}
TEST_ASC_SYNC_NOTIFY_WAIT(AIV, C_API_AIV_TYPE, PIPE_V, PIPE_S);
TEST_ASC_SYNC_NOTIFY_WAIT(AIV, C_API_AIV_TYPE, PIPE_V, PIPE_MTE2);
TEST_ASC_SYNC_NOTIFY_WAIT(AIV, C_API_AIV_TYPE, PIPE_V, PIPE_MTE3);
// AIV: PIPE_MTE2 -> {PIPE_S, PIPE_V, PIPE_MTE3}
TEST_ASC_SYNC_NOTIFY_WAIT(AIV, C_API_AIV_TYPE, PIPE_MTE2, PIPE_S);
TEST_ASC_SYNC_NOTIFY_WAIT(AIV, C_API_AIV_TYPE, PIPE_MTE2, PIPE_V);
TEST_ASC_SYNC_NOTIFY_WAIT(AIV, C_API_AIV_TYPE, PIPE_MTE2, PIPE_MTE3);
// AIV: PIPE_MTE3 -> {PIPE_S, PIPE_V, PIPE_MTE2}
TEST_ASC_SYNC_NOTIFY_WAIT(AIV, C_API_AIV_TYPE, PIPE_MTE3, PIPE_S);
TEST_ASC_SYNC_NOTIFY_WAIT(AIV, C_API_AIV_TYPE, PIPE_MTE3, PIPE_V);
TEST_ASC_SYNC_NOTIFY_WAIT(AIV, C_API_AIV_TYPE, PIPE_MTE3, PIPE_MTE2);
