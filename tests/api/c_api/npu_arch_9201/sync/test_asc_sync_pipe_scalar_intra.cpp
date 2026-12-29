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
#include "c_api/asc_simd.h"

class TestAscSyncPipeScalarIntra : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() { g_coreType = C_API_AIV_TYPE; }
};

namespace {
constexpr uint16_t testFlagId = 9;

struct PipePairExpectation {
    pipe_t srcPipe;
    pipe_t dstPipe;
} pairExpectation;

struct IntraExpectation {
    pipe_t pipe;
    bool called;
} intraExpectation;

void checkFlagCall(pipe_t srcPipe, pipe_t dstPipe, event_t eventId)
{
    EXPECT_EQ(pairExpectation.srcPipe, srcPipe);
    EXPECT_EQ(pairExpectation.dstPipe, dstPipe);
    EXPECT_EQ(event_t::EVENT_ID5, eventId);
}

void set_flag_stub(pipe_t srcPipe, pipe_t dstPipe, event_t eventId) { checkFlagCall(srcPipe, dstPipe, eventId); }

void wait_flag_stub(pipe_t srcPipe, pipe_t dstPipe, event_t eventId) { checkFlagCall(srcPipe, dstPipe, eventId); }

void checkIntraCall(pipe_t pipe, uint16_t flagId)
{
    EXPECT_EQ(intraExpectation.pipe, pipe);
    EXPECT_EQ(testFlagId, flagId);
    intraExpectation.called = true;
}

void set_intra_block_stub(pipe_t pipe, uint16_t flagId) { checkIntraCall(pipe, flagId); }

void wait_intra_block_stub(pipe_t pipe, uint16_t flagId) { checkIntraCall(pipe, flagId); }

void expectPair(pipe_t srcPipe, pipe_t dstPipe) { pairExpectation = {srcPipe, dstPipe}; }

void expectIntra(pipe_t pipe) { intraExpectation = {pipe, false}; }
} // namespace

// asc_sync_pipe_to_scalar: pipe -> PIPE_S, asc_sync_scalar_to_pipe: PIPE_S -> pipe, both on EVENT_ID5.
#define TEST_ASC_SYNC_PIPE_SCALAR(coreName, coreType, pipeName)                                     \
    TEST_F(TestAscSyncPipeScalarIntra, c_api_asc_sync_pipe_to_scalar_##coreName##_##pipeName)       \
    {                                                                                               \
        g_coreType = coreType;                                                                      \
        expectPair(pipe_t::pipeName, pipe_t::PIPE_S);                                               \
        MOCKER_CPP(set_flag, void(pipe_t, pipe_t, event_t)).times(1).will(invoke(set_flag_stub));   \
        MOCKER_CPP(wait_flag, void(pipe_t, pipe_t, event_t)).times(1).will(invoke(wait_flag_stub)); \
        asc_sync_pipe_to_scalar(pipe_t::pipeName);                                                  \
        GlobalMockObject::verify();                                                                 \
    }                                                                                               \
                                                                                                    \
    TEST_F(TestAscSyncPipeScalarIntra, c_api_asc_sync_scalar_to_pipe_##coreName##_##pipeName)       \
    {                                                                                               \
        g_coreType = coreType;                                                                      \
        expectPair(pipe_t::PIPE_S, pipe_t::pipeName);                                               \
        MOCKER_CPP(set_flag, void(pipe_t, pipe_t, event_t)).times(1).will(invoke(set_flag_stub));   \
        MOCKER_CPP(wait_flag, void(pipe_t, pipe_t, event_t)).times(1).will(invoke(wait_flag_stub)); \
        asc_sync_scalar_to_pipe(pipe_t::pipeName);                                                  \
        GlobalMockObject::verify();                                                                 \
    }

// asc_sync_hardware_intra_arrive / wait accept PIPE_S on both cores.
#define TEST_ASC_SYNC_HARDWARE_INTRA(coreName, coreType, pipeName)                                         \
                                                                                                           \
    TEST_F(TestAscSyncPipeScalarIntra, c_api_asc_sync_hardware_intra_arrive_##coreName##_##pipeName)       \
    {                                                                                                      \
        g_coreType = coreType;                                                                             \
        expectIntra(pipe_t::pipeName);                                                                     \
        MOCKER_CPP(set_intra_block, void(pipe_t, uint16_t)).times(1).will(invoke(set_intra_block_stub));   \
        asc_sync_hardware_intra_arrive(pipe_t::pipeName, testFlagId);                                      \
        EXPECT_TRUE(intraExpectation.called);                                                              \
        GlobalMockObject::verify();                                                                        \
    }                                                                                                      \
                                                                                                           \
    TEST_F(TestAscSyncPipeScalarIntra, c_api_asc_sync_hardware_intra_wait_##coreName##_##pipeName)         \
    {                                                                                                      \
        g_coreType = coreType;                                                                             \
        expectIntra(pipe_t::pipeName);                                                                     \
        MOCKER_CPP(wait_intra_block, void(pipe_t, uint16_t)).times(1).will(invoke(wait_intra_block_stub)); \
        asc_sync_hardware_intra_wait(pipe_t::pipeName, testFlagId);                                        \
        EXPECT_TRUE(intraExpectation.called);                                                              \
        GlobalMockObject::verify();                                                                        \
    }

TEST_ASC_SYNC_PIPE_SCALAR(AIC, C_API_AIC_TYPE, PIPE_M);
TEST_ASC_SYNC_PIPE_SCALAR(AIC, C_API_AIC_TYPE, PIPE_MTE1);
TEST_ASC_SYNC_PIPE_SCALAR(AIC, C_API_AIC_TYPE, PIPE_MTE2);
TEST_ASC_SYNC_PIPE_SCALAR(AIC, C_API_AIC_TYPE, PIPE_FIX);
TEST_ASC_SYNC_HARDWARE_INTRA(AIC, C_API_AIC_TYPE, PIPE_S);
TEST_ASC_SYNC_HARDWARE_INTRA(AIC, C_API_AIC_TYPE, PIPE_M);
TEST_ASC_SYNC_HARDWARE_INTRA(AIC, C_API_AIC_TYPE, PIPE_MTE1);
TEST_ASC_SYNC_HARDWARE_INTRA(AIC, C_API_AIC_TYPE, PIPE_MTE2);
TEST_ASC_SYNC_HARDWARE_INTRA(AIC, C_API_AIC_TYPE, PIPE_FIX);

TEST_ASC_SYNC_PIPE_SCALAR(AIV, C_API_AIV_TYPE, PIPE_V);
TEST_ASC_SYNC_PIPE_SCALAR(AIV, C_API_AIV_TYPE, PIPE_MTE2);
TEST_ASC_SYNC_PIPE_SCALAR(AIV, C_API_AIV_TYPE, PIPE_MTE3);
TEST_ASC_SYNC_HARDWARE_INTRA(AIV, C_API_AIV_TYPE, PIPE_S);
TEST_ASC_SYNC_HARDWARE_INTRA(AIV, C_API_AIV_TYPE, PIPE_V);
TEST_ASC_SYNC_HARDWARE_INTRA(AIV, C_API_AIV_TYPE, PIPE_MTE2);
TEST_ASC_SYNC_HARDWARE_INTRA(AIV, C_API_AIV_TYPE, PIPE_MTE3);
