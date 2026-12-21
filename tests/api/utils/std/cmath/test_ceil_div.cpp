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
#include <limits>
#include "tests/stub/host_types.h"

namespace {
unsigned int ceilingCalls = 0;

template <typename Dividend, typename Divisor>
auto get_repeat_ceiling(Dividend dividend, Divisor divisor)
{
    ++ceilingCalls;
    return dividend / divisor + (dividend % divisor != 0);
}
} // namespace

#include "impl/utils/std/cmath/ceil_align.h"
#include "impl/utils/std/cmath/divide.h"

using AscendC::Std::ceil_div;

static_assert(ceil_div(8192U, 2048U) == 4U);
static_assert(ceil_div(8193U, 2048U) == 5U);
static_assert(ceil_div(0U, 2048U) == 0U);
static_assert(ceil_div(8192, 0) == 0);

class TEST_CEIL_DIV : public testing::Test {};

TEST_F(TEST_CEIL_DIV, UINT32_CASE)
{
    EXPECT_EQ(ceil_div(8192U, 2048U), 4U);
    EXPECT_EQ(ceil_div(8193U, 2048U), 5U);
    EXPECT_EQ(ceil_div(0U, 2048U), 0U);
}

TEST_F(TEST_CEIL_DIV, SIGNED_CASE)
{
    EXPECT_EQ(ceil_div(33, 16), 3);
    EXPECT_EQ(ceil_div(32, 16), 2);
    EXPECT_EQ(ceil_div(1, 0), 0);
}

TEST_F(TEST_CEIL_DIV, OverflowAndDispatch)
{
    ceilingCalls = 0;
    uint32_t maximum = std::numeric_limits<uint32_t>::max();
    EXPECT_EQ(ceil_div(maximum, 2U), 2147483648U);
    EXPECT_EQ(ceil_div(maximum, 0U), 0U);
    EXPECT_EQ(ceil_div(maximum, maximum), 1U);
    constexpr auto arch = __NPU_ARCH__;
    constexpr bool usesRepeatCeiling = arch == 3510 || arch == 5102 || arch == 3003 || arch == 3103 || arch == 3113;
    EXPECT_EQ(ceilingCalls, usesRepeatCeiling ? 2U : 0U);
}

TEST_F(TEST_CEIL_DIV, AlignBoundary)
{
    for (uint32_t alignment : {1U, 3U, 16U, 32U, 256U}) {
        EXPECT_EQ(AscendC::Std::ceil_align(0U, alignment), 0U);
        EXPECT_EQ(AscendC::Std::ceil_align(alignment, alignment), alignment);
        EXPECT_EQ(AscendC::Std::ceil_align(alignment + 1, alignment), alignment * 2);
    }
}

TEST_F(TEST_CEIL_DIV, DivideSignedAndMixedWidth)
{
    EXPECT_EQ(AscendC::Std::divide(-7, 3), -2);
    EXPECT_EQ(AscendC::Std::divide(uint64_t{1} << 40, 256U), uint64_t{1} << 32);
    EXPECT_FLOAT_EQ(AscendC::Std::divide(7.0f, 2), 3.5f);
}
