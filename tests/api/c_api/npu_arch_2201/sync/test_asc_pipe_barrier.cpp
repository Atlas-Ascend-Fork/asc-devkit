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
#include "tests/api/c_api/stub/cce_stub.h"
#include "include/c_api/sync/sync.h"

class TestSyncVec : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

namespace {
void pipe_barrier_Stub(pipe_t pipe) {}

void pipe_barrier_v_Stub(pipe_t pipe) { EXPECT_EQ(pipe_t::PIPE_V, pipe); }
} // namespace

TEST_F(TestSyncVec, c_api_asc_sync_vec_Succ)
{
    MOCKER_CPP(pipe_barrier, void(pipe_t)).times(1).will(invoke(pipe_barrier_Stub));
    asc_sync_vec();
    GlobalMockObject::verify();
}

TEST_F(TestSyncVec, c_api_asc_sync_vec_new_Succ)
{
    MOCKER_CPP(pipe_barrier, void(pipe_t)).times(1).will(invoke(pipe_barrier_v_Stub));
    asc_sync_vec(0);
    GlobalMockObject::verify();
}

class TestSyncMte2 : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

TEST_F(TestSyncMte2, c_api_asc_sync_mte2_Succ)
{
    MOCKER_CPP(pipe_barrier, void(pipe_t)).times(1).will(invoke(+[](pipe_t actual) { EXPECT_EQ(actual, PIPE_MTE2); }));
    asc_sync_mte2(3);
    GlobalMockObject::verify();
}

class TestSyncMte3 : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

TEST_F(TestSyncMte3, c_api_asc_sync_mte3_Succ)
{
    MOCKER_CPP(pipe_barrier, void(pipe_t)).times(1).will(invoke(+[](pipe_t actual) { EXPECT_EQ(actual, PIPE_MTE3); }));
    asc_sync_mte3(3);
    GlobalMockObject::verify();
}

class TestSync : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

TEST_F(TestSync, c_api_asc_sync_Succ)
{
    MOCKER_CPP(pipe_barrier, void(pipe_t)).times(1).will(invoke(pipe_barrier_Stub));
    asc_sync();
    GlobalMockObject::verify();
}

TEST_F(TestSync, InterArrivalMasksFlag)
{
    for (pipe_t pipe : {PIPE_S, PIPE_V, PIPE_M, PIPE_MTE1, PIPE_MTE2, PIPE_MTE3, PIPE_ALL, PIPE_FIX}) {
        static pipe_t expected;
        expected = pipe;
        MOCKER_CPP(ffts_cross_core_sync, void(pipe_t, uint64_t))
            .times(1)
            .will(invoke(+[](pipe_t actual, uint64_t config) {
                EXPECT_EQ(actual, expected);
                EXPECT_EQ(config, 0xf01U);
            }));
        asc_sync_inter_arrive(pipe, 31);
        GlobalMockObject::verify();
    }
}

TEST_F(TestSync, DataBarrierModes)
{
    for (auto mode : {mem_dsb_t::DSB_DDR, mem_dsb_t::DSB_UB, mem_dsb_t::DSB_SEQ}) {
        static mem_dsb_t expected;
        expected = mode;
        MOCKER_CPP(dsb, void(mem_dsb_t)).times(1).will(invoke(+[](mem_dsb_t actual) { EXPECT_EQ(actual, expected); }));
        asc_sync_data_barrier(mode);
        GlobalMockObject::verify();
    }
}
