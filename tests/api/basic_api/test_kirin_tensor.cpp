/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "kernel_operator.h"
#include <gtest/gtest.h>

namespace AscendC {
TEST(KirinGlobalTensor, OffsetAndRebind)
{
    alignas(32) int32_t values[32]{};
    GlobalTensor<int32_t> tensor;
    tensor.SetGlobalBuffer(values, 32);
    EXPECT_EQ(tensor.GetSize(), 32U);
    EXPECT_EQ(tensor.GetPhyAddr(7), values + 7);
    auto slice = tensor[8];
    EXPECT_EQ(slice.GetPhyAddr(), values + 8);
    // operator[] shifts the address while retaining the bound buffer size.
    EXPECT_EQ(slice.GetSize(), 32U);
    tensor.SetGlobalBuffer(values + 16, 16);
    EXPECT_EQ(tensor.GetSize(), 16U);
    EXPECT_EQ(tensor.GetPhyAddr(15), values + 31);
    EXPECT_EQ(slice.GetPhyAddr(), values + 8);
}
} // namespace AscendC
