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
#include "include/c_api/asc_simd.h"

class TestINITINSTR : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() { g_coreType = C_API_AIV_TYPE; }
};

namespace {
void asc_init_Stub() {}

void init_zero_stub(uint64_t value) { EXPECT_EQ(0ULL, value); }
} // namespace

TEST_F(TestINITINSTR, c_api_asc_init_Succ)
{
    MOCKER_CPP(set_atomic_none).times(1).will(invoke(asc_init_Stub));
    asc_init();
    GlobalMockObject::verify();
}

TEST_F(TestINITINSTR, c_api_asc_init_AIC_Succ)
{
    g_coreType = C_API_AIC_TYPE;
    MOCKER_CPP(set_atomic_none).times(1);
    MOCKER_CPP(set_mask_norm, void(void)).times(1);
    MOCKER_CPP(set_l1_3d_size, void(uint64_t)).times(1).will(invoke(init_zero_stub));
    MOCKER_CPP(set_padding, void(uint64_t)).times(1).will(invoke(init_zero_stub));
    // The AIC branch must not touch the vector mask.
    MOCKER_CPP(set_vector_mask, void(uint64_t, uint64_t)).times(0);

    asc_init();
    GlobalMockObject::verify();
}
