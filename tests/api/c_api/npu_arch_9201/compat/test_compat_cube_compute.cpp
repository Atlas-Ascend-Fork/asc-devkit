/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "../utils/test_compat_instr_utils.h"
#include "c_api/cube_compute/cube_compute.h"

namespace CompatTest {
using Unit = asc_unit_flag_mode;

class TestCompatCubeCompute : public TestCompatInstrUtils {
protected:
    template <typename C, typename A, typename B>
    static void RecordMad(C*, A*, B*, uint16_t, uint16_t, uint16_t, uint8_t unit, bool, bool, bool)
    {
        madFlags.push_back(unit);
    }

    template <typename Bias>
    static void RecordMx(
        float*, Bias, fp8_e4m3fn_t*, uint64_t, fp8_e4m3fn_t*, uint64_t, uint16_t, uint16_t, uint16_t, uint8_t unit,
        bool, bool, bool)
    {
        madFlags.push_back(unit);
    }

    TestCompatCubeCompute() { madFlags.clear(); }
    inline static std::vector<uint8_t> madFlags;
    float dst[16]{};
};

TEST_F(TestCompatCubeCompute, MmadSynchronizesOnlyEnabledFlags)
{
    using Mad = decltype(RecordMad<float, half, half>);
    MOCKER_CPP(mad, Mad).stubs().will(invoke(RecordMad<float, half, half>));
    half a[16]{};
    asc_mmad(dst, a, a, 16, 16, 16, Unit::DISABLE, false, false, true);
    EXPECT_TRUE(syncs.empty());
    for (auto unit : {Unit::ENABLE_KEEP, Unit::ENABLE_UPDATE}) {
        asc_mmad(dst, a, a, 16, 16, 16, unit, false, false, true);
        ExpectSync(PIPE_FIX, PIPE_M);
    }
    mixVectorCount = 1;
    asc_mmad(dst, a, a, 16, 16, 16, Unit::ENABLE_KEEP, false, false, true);
    EXPECT_TRUE(syncs.empty());
    g_coreType = C_API_AIV_TYPE;
    asc_mmad(dst, a, a, 16, 16, 16, Unit::ENABLE_UPDATE, false, false, true);
    EXPECT_EQ(madFlags, (std::vector<uint8_t>{0, 0, 0, 2}));
}

TEST_F(TestCompatCubeCompute, MmadMxImplicitAndExplicitScales)
{
    auto noBias = HookInstruction<RecordMx<int>>(mad_mx);
    auto withBias = HookInstruction<RecordMx<uint64_t>>(mad_mx);
    fp8_e4m3fn_t a[32]{};
    for (auto type : {C_API_AIC_TYPE, C_API_AIV_TYPE}) {
        g_coreType = type;
        asc_mmad_mx(dst, a, a, 16, 32, 16, Unit::ENABLE_UPDATE, false, false, true);
        ExpectSync(PIPE_FIX, PIPE_M, type == C_API_AIC_TYPE ? 1 : 0);
        asc_mmad_mx(dst, a, a, uint64_t{0}, 16, 32, 16, Unit::ENABLE_KEEP, false);
        ExpectSync(PIPE_FIX, PIPE_M, type == C_API_AIC_TYPE ? 1 : 0);
        asc_mmad_mx(dst, a, 0, a, 0, 16, 32, 16, Unit::ENABLE_UPDATE, false, false, true);
        EXPECT_TRUE(syncs.empty());
    }
    EXPECT_EQ(madFlags, (std::vector<uint8_t>{0, 0, 3}));
}

// Exercise the legacy uint8_t signatures directly. A missing overload must fail at link time.
#define TEST_LEGACY_MMAD(C, A, B)                                      \
    TEST_F(TestCompatCubeCompute, LegacyMmad_##A##_##B)                \
    {                                                                  \
        using Mad = decltype(RecordMad<C, A, B>);                      \
        MOCKER_CPP(mad, Mad).stubs().will(invoke(RecordMad<C, A, B>)); \
        A a[32]{};                                                     \
        B b[32]{};                                                     \
        C c[16]{};                                                     \
        asc_mmad(c, a, b, 16, 32, 16, uint8_t{0}, false, false, true); \
        asc_mmad(c, a, b, 16, 32, 16, uint8_t{2}, false, false, true); \
        asc_mmad(c, a, b, 16, 32, 16, uint8_t{3}, false, false, true); \
        ExpectSync(PIPE_FIX, PIPE_M, 2);                               \
        g_coreType = C_API_AIV_TYPE;                                   \
        asc_mmad(c, a, b, 16, 32, 16, uint8_t{3}, false, false, true); \
        g_coreType = C_API_AIC_TYPE;                                   \
        mixVectorCount = 1;                                            \
        asc_mmad(c, a, b, 16, 32, 16, uint8_t{2}, false, false, true); \
        EXPECT_TRUE(syncs.empty());                                    \
        EXPECT_EQ(madFlags, (std::vector<uint8_t>{0, 0, 0, 2}));       \
    }

TEST_LEGACY_MMAD(float, bfloat16_t, bfloat16_t)
TEST_LEGACY_MMAD(float, fp8_e4m3fn_t, fp8_e4m3fn_t)
TEST_LEGACY_MMAD(float, fp8_e4m3fn_t, fp8_e5m2_t)
TEST_LEGACY_MMAD(float, fp8_e5m2_t, fp8_e4m3fn_t)
TEST_LEGACY_MMAD(float, fp8_e5m2_t, fp8_e5m2_t)
TEST_LEGACY_MMAD(float, half, half)
TEST_LEGACY_MMAD(float, float, float)
TEST_LEGACY_MMAD(float, hifloat8_t, hifloat8_t)
TEST_LEGACY_MMAD(int32_t, int8_t, int8_t)
#undef TEST_LEGACY_MMAD
} // namespace CompatTest
