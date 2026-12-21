/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include "tests/stub/host_types.h"
#include "impl/utils/std/cmath/abs.h"

template <typename T>
using AbsoluteValue = testing::Test;

using AbsTypes = testing::Types<int8_t, int16_t, int32_t, int64_t, float>;
TYPED_TEST_SUITE(AbsoluteValue, AbsTypes);

TYPED_TEST(AbsoluteValue, PreservesMagnitude)
{
    EXPECT_EQ(AscendC::Std::abs(TypeParam{0}), TypeParam{0});
    EXPECT_EQ(AscendC::Std::abs(TypeParam{-17}), TypeParam{17});
    EXPECT_EQ(AscendC::Std::abs(TypeParam{17}), TypeParam{17});
}
