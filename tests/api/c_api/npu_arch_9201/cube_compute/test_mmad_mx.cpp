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
#include "c_api/stub/cce_stub.h"

namespace {
struct MadMxArgs {
    unsigned int calls = 0;
    float* c = nullptr;
    const void* a = nullptr;
    const void* b = nullptr;
    uint64_t bias = 0;
    uint64_t scale_a = 0;
    uint64_t scale_b = 0;
    uint16_t m = 0;
    uint16_t k = 0;
    uint16_t n = 0;
    uint8_t unit_flag = 0;
    bool disable_gemv = false;
    bool source = false;
    bool init = false;
};

MadMxArgs mad_mx_args;

// The 13-argument instruction exceeds mockcpp's default hook parameter limit.
template <typename A, typename B>
void mad_mx_stub(
    float* c, uint64_t bias, A* a, uint64_t scale_a, B* b, uint64_t scale_b, uint16_t m, uint16_t k, uint16_t n,
    uint8_t unit_flag, bool disable_gemv, bool source, bool init)
{
    mad_mx_args = {mad_mx_args.calls + 1, c,      a,   b, bias, scale_a, scale_b, m, k, n, unit_flag,
                   disable_gemv,          source, init};
}
} // namespace

// Rename both functions in this translation unit to avoid changing inline definitions used by other tests.
#define mad_mx mad_mx_stub
#define asc_mmad_mx test_asc_mmad_mx
#include "c_api/asc_simd.h"
#undef asc_mmad_mx
#undef mad_mx

#define TEST_MMAD_MX(a_type, b_type, type_prefix)                                                                   \
    class TestMmadMx##type_prefix##CAPI : public testing::Test {                                                    \
    protected:                                                                                                      \
        void SetUp() override                                                                                       \
        {                                                                                                           \
            g_coreType = C_API_AIC_TYPE;                                                                            \
            mad_mx_args = {};                                                                                       \
        }                                                                                                           \
        void TearDown() override { g_coreType = C_API_AIV_TYPE; }                                                   \
    };                                                                                                              \
                                                                                                                    \
    TEST_F(TestMmadMx##type_prefix##CAPI, ExplicitScale)                                                            \
    {                                                                                                               \
        auto c = reinterpret_cast<float*>(0x400);                                                                   \
        auto a = reinterpret_cast<a_type*>(0x1200);                                                                 \
        auto b = reinterpret_cast<b_type*>(0x3400);                                                                 \
        test_asc_mmad_mx(                                                                                           \
            c, a, uint64_t{0x55}, b, uint64_t{0x77}, 4, 64, 6, asc_unit_flag_mode::ENABLE_KEEP, true, false, true); \
        EXPECT_EQ(mad_mx_args.calls, 1U);                                                                           \
        EXPECT_EQ(mad_mx_args.c, c);                                                                                \
        EXPECT_EQ(mad_mx_args.a, a);                                                                                \
        EXPECT_EQ(mad_mx_args.b, b);                                                                                \
        EXPECT_EQ(mad_mx_args.bias, 0U);                                                                            \
        EXPECT_EQ(mad_mx_args.scale_a, 0x55U);                                                                      \
        EXPECT_EQ(mad_mx_args.scale_b, 0x77U);                                                                      \
        EXPECT_EQ(mad_mx_args.m, 4);                                                                                \
        EXPECT_EQ(mad_mx_args.k, 64);                                                                               \
        EXPECT_EQ(mad_mx_args.n, 6);                                                                                \
        EXPECT_EQ(mad_mx_args.unit_flag, static_cast<uint8_t>(asc_unit_flag_mode::ENABLE_KEEP));                    \
        EXPECT_TRUE(mad_mx_args.disable_gemv);                                                                      \
        EXPECT_FALSE(mad_mx_args.source);                                                                           \
        EXPECT_TRUE(mad_mx_args.init);                                                                              \
    }                                                                                                               \
                                                                                                                    \
    TEST_F(TestMmadMx##type_prefix##CAPI, ExplicitScaleBias)                                                        \
    {                                                                                                               \
        auto c = reinterpret_cast<float*>(0x400);                                                                   \
        auto a = reinterpret_cast<a_type*>(0x1200);                                                                 \
        auto b = reinterpret_cast<b_type*>(0x3400);                                                                 \
        test_asc_mmad_mx(                                                                                           \
            c, a, uint64_t{0x55}, b, uint64_t{0x77}, uint64_t{0x80}, 4, 64, 6, asc_unit_flag_mode::ENABLE_KEEP,     \
            false);                                                                                                 \
        EXPECT_EQ(mad_mx_args.calls, 1U);                                                                           \
        EXPECT_EQ(mad_mx_args.bias, 0x80U);                                                                         \
        EXPECT_EQ(mad_mx_args.scale_a, 0x55U);                                                                      \
        EXPECT_EQ(mad_mx_args.scale_b, 0x77U);                                                                      \
        EXPECT_TRUE(mad_mx_args.source);                                                                            \
        EXPECT_FALSE(mad_mx_args.init);                                                                             \
    }                                                                                                               \
                                                                                                                    \
    TEST_F(TestMmadMx##type_prefix##CAPI, ImplicitScale)                                                            \
    {                                                                                                               \
        auto c = reinterpret_cast<float*>(0x400);                                                                   \
        auto a = reinterpret_cast<a_type*>(0x1200);                                                                 \
        auto b = reinterpret_cast<b_type*>(0x3400);                                                                 \
        test_asc_mmad_mx(c, a, b, 4, 64, 6, asc_unit_flag_mode::ENABLE_KEEP, false, true, false);                   \
        EXPECT_EQ(mad_mx_args.calls, 1U);                                                                           \
        EXPECT_EQ(mad_mx_args.c, c);                                                                                \
        EXPECT_EQ(mad_mx_args.a, a);                                                                                \
        EXPECT_EQ(mad_mx_args.b, b);                                                                                \
        EXPECT_EQ(mad_mx_args.bias, 0U);                                                                            \
        EXPECT_EQ(mad_mx_args.scale_a, 0x120U);                                                                     \
        EXPECT_EQ(mad_mx_args.scale_b, 0x340U);                                                                     \
        EXPECT_EQ(mad_mx_args.m, 4);                                                                                \
        EXPECT_EQ(mad_mx_args.k, 64);                                                                               \
        EXPECT_EQ(mad_mx_args.n, 6);                                                                                \
        EXPECT_EQ(mad_mx_args.unit_flag, static_cast<uint8_t>(asc_unit_flag_mode::ENABLE_KEEP));                    \
        EXPECT_FALSE(mad_mx_args.disable_gemv);                                                                     \
        EXPECT_TRUE(mad_mx_args.source);                                                                            \
        EXPECT_FALSE(mad_mx_args.init);                                                                             \
    }                                                                                                               \
                                                                                                                    \
    TEST_F(TestMmadMx##type_prefix##CAPI, ImplicitScaleBias)                                                        \
    {                                                                                                               \
        auto c = reinterpret_cast<float*>(0x400);                                                                   \
        auto a = reinterpret_cast<a_type*>(0x1200);                                                                 \
        auto b = reinterpret_cast<b_type*>(0x3400);                                                                 \
        test_asc_mmad_mx(c, a, b, uint64_t{0x80}, 4, 64, 6, asc_unit_flag_mode::ENABLE_KEEP, false);                \
        EXPECT_EQ(mad_mx_args.calls, 1U);                                                                           \
        EXPECT_EQ(mad_mx_args.bias, 0x80U);                                                                         \
        EXPECT_EQ(mad_mx_args.scale_a, 0x120U);                                                                     \
        EXPECT_EQ(mad_mx_args.scale_b, 0x340U);                                                                     \
        EXPECT_TRUE(mad_mx_args.source);                                                                            \
        EXPECT_FALSE(mad_mx_args.init);                                                                             \
    }                                                                                                               \
                                                                                                                    \
    TEST_F(TestMmadMx##type_prefix##CAPI, ImplicitScaleOnAiv)                                                       \
    {                                                                                                               \
        g_coreType = C_API_AIV_TYPE;                                                                                \
        auto c = reinterpret_cast<float*>(0x400);                                                                   \
        auto a = reinterpret_cast<a_type*>(0x1200);                                                                 \
        auto b = reinterpret_cast<b_type*>(0x3400);                                                                 \
        test_asc_mmad_mx(c, a, b, 4, 64, 6, asc_unit_flag_mode::ENABLE_KEEP, false, true, false);                   \
        test_asc_mmad_mx(c, a, b, uint64_t{0x80}, 4, 64, 6, asc_unit_flag_mode::ENABLE_KEEP, false);                \
        EXPECT_EQ(mad_mx_args.calls, 0U);                                                                           \
    }

TEST_MMAD_MX(fp4x2_e1m2_t, fp4x2_e1m2_t, E1m2E1m2)
TEST_MMAD_MX(fp4x2_e1m2_t, fp4x2_e2m1_t, E1m2E2m1)
TEST_MMAD_MX(fp4x2_e2m1_t, fp4x2_e1m2_t, E2m1E1m2)
TEST_MMAD_MX(fp4x2_e2m1_t, fp4x2_e2m1_t, E2m1E2m1)
TEST_MMAD_MX(fp8_e4m3fn_t, fp8_e4m3fn_t, E4m3E4m3)
TEST_MMAD_MX(fp8_e4m3fn_t, fp8_e5m2_t, E4m3E5m2)
TEST_MMAD_MX(fp8_e5m2_t, fp8_e4m3fn_t, E5m2E4m3)
TEST_MMAD_MX(fp8_e5m2_t, fp8_e5m2_t, E5m2E5m2)
TEST_MMAD_MX(hif4x2_t, hif4x2_t, Hif4Hif4)
TEST_MMAD_MX(fp8_e4m3fn_t, hif4x2_t, E4m3Hif4)
TEST_MMAD_MX(fp8_e4m3fn_t, fp4x2_e2m1_t, E4m3E2m1)
TEST_MMAD_MX(half, fp4x2_e2m1_t, HalfE2m1)
TEST_MMAD_MX(half, hif4x2_t, HalfHif4)
TEST_MMAD_MX(bfloat16_t, fp4x2_e2m1_t, Bfloat16E2m1)
TEST_MMAD_MX(bfloat16_t, hif4x2_t, Bfloat16Hif4)

#undef TEST_MMAD_MX
