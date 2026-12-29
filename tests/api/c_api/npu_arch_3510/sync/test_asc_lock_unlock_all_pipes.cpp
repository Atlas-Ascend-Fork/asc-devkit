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

class TestAscLockUnlockAllPipes : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() { g_coreType = C_API_AIV_TYPE; }
};

namespace {
constexpr uint8_t testMutexId = 7;

struct MutexExpectation {
    pipe_t pipe;
    bool nonBlock;
} mutexExpectation;

void checkMutexCall(pipe_t pipe, uint8_t mutexId, bool nonBlock)
{
    EXPECT_EQ(mutexExpectation.pipe, pipe);
    EXPECT_EQ(testMutexId, mutexId);
    EXPECT_EQ(mutexExpectation.nonBlock, nonBlock);
}

void get_buf_stub(pipe_t pipe, uint8_t mutexId, bool nonBlock) { checkMutexCall(pipe, mutexId, nonBlock); }

void rls_buf_stub(pipe_t pipe, uint8_t mutexId, bool nonBlock) { checkMutexCall(pipe, mutexId, nonBlock); }
} // namespace

// asc_lock / asc_unlock must forward the pipe and mutex id to get_buf / rls_buf.
// ASC_LOCK_BLOCK maps to nonBlock == false and ASC_LOCK_NON_BLOCK to nonBlock == true.
#define TEST_ASC_LOCK_UNLOCK(coreName, coreType, pipeName)                                    \
    TEST_F(TestAscLockUnlockAllPipes, c_api_asc_lock_block_##coreName##_##pipeName)           \
    {                                                                                         \
        g_coreType = coreType;                                                                \
        mutexExpectation = {pipe_t::pipeName, false};                                         \
        MOCKER_CPP(get_buf, void(pipe_t, uint8_t, bool)).times(1).will(invoke(get_buf_stub)); \
        asc_lock(pipe_t::pipeName, testMutexId, ASC_LOCK_BLOCK);                              \
        GlobalMockObject::verify();                                                           \
    }                                                                                         \
                                                                                              \
    TEST_F(TestAscLockUnlockAllPipes, c_api_asc_lock_non_block_##coreName##_##pipeName)       \
    {                                                                                         \
        g_coreType = coreType;                                                                \
        mutexExpectation = {pipe_t::pipeName, true};                                          \
        MOCKER_CPP(get_buf, void(pipe_t, uint8_t, bool)).times(1).will(invoke(get_buf_stub)); \
        asc_lock(pipe_t::pipeName, testMutexId, ASC_LOCK_NON_BLOCK);                          \
        GlobalMockObject::verify();                                                           \
    }                                                                                         \
                                                                                              \
    TEST_F(TestAscLockUnlockAllPipes, c_api_asc_unlock_block_##coreName##_##pipeName)         \
    {                                                                                         \
        g_coreType = coreType;                                                                \
        mutexExpectation = {pipe_t::pipeName, false};                                         \
        MOCKER_CPP(rls_buf, void(pipe_t, uint8_t, bool)).times(1).will(invoke(rls_buf_stub)); \
        asc_unlock(pipe_t::pipeName, testMutexId, ASC_LOCK_BLOCK);                            \
        GlobalMockObject::verify();                                                           \
    }                                                                                         \
                                                                                              \
    TEST_F(TestAscLockUnlockAllPipes, c_api_asc_unlock_non_block_##coreName##_##pipeName)     \
    {                                                                                         \
        g_coreType = coreType;                                                                \
        mutexExpectation = {pipe_t::pipeName, true};                                          \
        MOCKER_CPP(rls_buf, void(pipe_t, uint8_t, bool)).times(1).will(invoke(rls_buf_stub)); \
        asc_unlock(pipe_t::pipeName, testMutexId, ASC_LOCK_NON_BLOCK);                        \
        GlobalMockObject::verify();                                                           \
    }

TEST_ASC_LOCK_UNLOCK(AIC, C_API_AIC_TYPE, PIPE_S);
TEST_ASC_LOCK_UNLOCK(AIC, C_API_AIC_TYPE, PIPE_M);
TEST_ASC_LOCK_UNLOCK(AIC, C_API_AIC_TYPE, PIPE_MTE1);
TEST_ASC_LOCK_UNLOCK(AIC, C_API_AIC_TYPE, PIPE_MTE2);
TEST_ASC_LOCK_UNLOCK(AIC, C_API_AIC_TYPE, PIPE_FIX);

TEST_ASC_LOCK_UNLOCK(AIV, C_API_AIV_TYPE, PIPE_S);
TEST_ASC_LOCK_UNLOCK(AIV, C_API_AIV_TYPE, PIPE_MTE2);
TEST_ASC_LOCK_UNLOCK(AIV, C_API_AIV_TYPE, PIPE_MTE3);
TEST_ASC_LOCK_UNLOCK(AIV, C_API_AIV_TYPE, PIPE_V);
