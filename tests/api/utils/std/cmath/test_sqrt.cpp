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
#include "impl/utils/std/cmath/sqrt.h"

TEST(SquareRoot, Float)
{
    EXPECT_FLOAT_EQ(AscendC::Std::sqrt(0.0f), 0.0f);
    EXPECT_FLOAT_EQ(AscendC::Std::sqrt(2.25f), 1.5f);
    EXPECT_TRUE(std::isnan(AscendC::Std::sqrt(-1.0f)));
}

TEST(SquareRoot, Integer)
{
    EXPECT_EQ(AscendC::Std::sqrt(int64_t{0}), 0);
    EXPECT_EQ(AscendC::Std::sqrt(int64_t{64}), 8);
    EXPECT_EQ(AscendC::Std::sqrt(int64_t{80}), 8);
}
