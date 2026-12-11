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
#include "c_api/cube_datamove/cube_datamove.h"

namespace {
class TestAscSetGm2l1Padding : public testing::Test {
protected:
    void SetUp() override { g_coreType = C_API_AIC_TYPE; }
    void TearDown() override
    {
        g_coreType = savedCoreType;
        GlobalMockObject::verify();
    }

private:
    const int32_t savedCoreType = g_coreType;
};

template <uint64_t expected>
void CheckConfig(uint64_t config)
{
    EXPECT_EQ(config, expected);
}

#define TEST_GM2L1_PADDING_AIC(type, value, expected)                                                 \
    TEST_F(TestAscSetGm2l1Padding, Aic_##type)                                                        \
    {                                                                                                 \
        MOCKER_CPP(set_padding, void(uint64_t)).times(0);                                             \
        MOCKER_CPP(set_pad_val_outtol1, void(uint64_t)).times(1).will(invoke(CheckConfig<expected>)); \
        asc_set_gm2l1_padding(static_cast<type>(value));                                              \
    }

TEST_GM2L1_PADDING_AIC(uint64_t, 0xFEDCBA9876543210ULL, 0xFEDCBA9876543210ULL)
TEST_GM2L1_PADDING_AIC(int8_t, -128, 0x8080)
TEST_GM2L1_PADDING_AIC(uint8_t, 0xAB, 0xABAB)
TEST_GM2L1_PADDING_AIC(int16_t, -2, 0xFFFE)
TEST_GM2L1_PADDING_AIC(uint16_t, 0xABCD, 0xABCD)
TEST_GM2L1_PADDING_AIC(half, -1.5f, 0xBE00)
TEST_GM2L1_PADDING_AIC(bfloat16_t, -1.5f, 0xBFC0)
TEST_GM2L1_PADDING_AIC(int32_t, -2, 0xFFFFFFFE)
TEST_GM2L1_PADDING_AIC(uint32_t, 0x89ABCDEF, 0x89ABCDEF)
TEST_GM2L1_PADDING_AIC(float, -1.5f, 0xBFC00000)

#undef TEST_GM2L1_PADDING_AIC

TEST_F(TestAscSetGm2l1Padding, AivSkipsPaddingWrite)
{
    g_coreType = C_API_AIV_TYPE;
    MOCKER_CPP(set_padding, void(uint64_t)).times(0);
    MOCKER_CPP(set_pad_val_outtol1, void(uint64_t)).times(0);
    asc_set_gm2l1_padding(uint64_t{0x1234});
}
} // namespace
