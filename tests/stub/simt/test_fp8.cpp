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
#include "simt_api/asc_fp8.h"

TEST(SimtFp8, PackedLanesAndTies)
{
    EXPECT_EQ(__asc_cvt_float2_to_fp8x2({-1.0f, 2.0f}, __ASC_NOSAT, __ASC_E4M3), 0x40b8U);
    EXPECT_EQ(__asc_cvt_float2_to_fp8x2({1.0625f, 1.1875f}, __ASC_NOSAT, __ASC_E4M3), 0x3a38U);
    EXPECT_EQ(__asc_cvt_float2_to_fp8x2({1.125f, 1.375f}, __ASC_NOSAT, __ASC_E5M2), 0x3e3cU);
    EXPECT_EQ(__asc_cvt_float2_to_fp8x2({0x1p-9f, -0.0f}, __ASC_NOSAT, __ASC_E4M3), 0x8001U);
    EXPECT_EQ(__asc_cvt_float2_to_fp8x2({0x1p-17f, 0x1p-16f}, __ASC_NOSAT, __ASC_E5M2), 0x0100U);
}

TEST(SimtFp8, Saturation)
{
    EXPECT_EQ(__asc_cvt_float_to_fp8(448, __ASC_NOSAT, __ASC_E4M3), 0x7eU);
    EXPECT_EQ(__asc_cvt_float_to_fp8(465, __ASC_NOSAT, __ASC_E4M3), 0x7fU);
    EXPECT_EQ(__asc_cvt_float_to_fp8(-INFINITY, __ASC_SATFINITE, __ASC_E4M3), 0xfeU);
    EXPECT_EQ(__asc_cvt_float_to_fp8(61440, __ASC_NOSAT, __ASC_E5M2), 0x7cU);
    EXPECT_EQ(__asc_cvt_float_to_fp8(-61440, __ASC_SATFINITE, __ASC_E5M2), 0xfbU);
    EXPECT_EQ(__asc_cvt_float_to_fp8(NAN, __ASC_SATFINITE, __ASC_E5M2) & 127, 127);
}

TEST(SimtFp8, HiF8VariablePrecision)
{
    auto pair = __hif822float2(__float22hif82_rna({1.0625f, -0.5f}));
    EXPECT_FLOAT_EQ(pair.x, 1.125f);
    EXPECT_FLOAT_EQ(pair.y, -0.5f);
    pair = __hif822float2(__float22hif82_rna_sat({65536.0f, 0x1p-22f}));
    EXPECT_FLOAT_EQ(pair.x, 32768.0f);
    EXPECT_FLOAT_EQ(pair.y, 0x1p-22f);
    pair = __hif822float2(__float22hif82_rna({-INFINITY, NAN}));
    EXPECT_EQ(pair.x, -INFINITY);
    EXPECT_TRUE(std::isnan(pair.y));
}

TEST(SimtFp8, FiniteCodeRoundTrips)
{
    for (int i = 0; i < 256; ++i) {
        simt_host::Fp8<3> a;
        simt_host::Fp8<2> b;
        simt_host::HiF8 h;
        a.bits = b.bits = h.bits = static_cast<uint8_t>(i);
        if ((i & 127) < 127)
            EXPECT_EQ(simt_host::Fp8<3>(float(a)).bits, i);
        if ((i & 127) < 124)
            EXPECT_EQ(simt_host::Fp8<2>(float(b)).bits, i);
        if (i != 128 && (i & 127) != 111)
            EXPECT_EQ(simt_host::HiF8(float(h)).bits, i);
    }
}
