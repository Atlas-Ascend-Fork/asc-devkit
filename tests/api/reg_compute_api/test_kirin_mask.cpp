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
template <typename T>
void CheckMaskTail()
{
    constexpr uint32_t lanes = GetVecLen() / sizeof(T);
    uint32_t remaining = lanes + 3;
    __VEC_SCOPE__
    {
        Reg::UpdateMask<T>(remaining);
        EXPECT_EQ(remaining, 3U);
        Reg::UpdateMask<T>(remaining);
        EXPECT_EQ(remaining, 0U);
        Reg::UpdateMask<T>(remaining);
        EXPECT_EQ(remaining, 0U);
    }
}

TEST(KirinRegMask, FullVectorAndTail)
{
    CheckMaskTail<uint8_t>();
    CheckMaskTail<uint16_t>();
    CheckMaskTail<uint32_t>();
}
} // namespace AscendC
