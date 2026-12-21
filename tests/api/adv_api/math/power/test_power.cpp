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
#include "kernel_operator.h"

using namespace AscendC;

class test_power : public testing::Test {
protected:
    void SetUp() { AscendC::SetGCoreType(2); }
    void TearDown() { AscendC::SetGCoreType(0); }
};

TEST_F(test_power, Int32NegativeExponent)
{
    constexpr int32_t bases[] = {INT32_MAX, 3, -INT32_MAX, INT32_MIN, 1, -1, -1, 0};
    constexpr int32_t exponents[] = {-2, 2, -4, -1, -3, -3, -2, -1};
    constexpr int32_t expected[] = {0, 9, 0, 0, 1, -1, 1, 0};
    constexpr uint32_t count = 64;
    constexpr uint32_t cases = sizeof(expected) / sizeof(expected[0]);
    TPipe pipe;
    TBuf<TPosition::VECCALC> baseBuf;
    TBuf<TPosition::VECCALC> expBuf;
    TBuf<TPosition::VECCALC> dstBuf;
    pipe.InitBuffer(baseBuf, count * sizeof(int32_t));
    pipe.InitBuffer(expBuf, count * sizeof(int32_t));
    pipe.InitBuffer(dstBuf, count * sizeof(int32_t));
    auto base = baseBuf.Get<int32_t>();
    auto exponent = expBuf.Get<int32_t>();
    auto result = dstBuf.Get<int32_t>();
    for (uint32_t idx = 0; idx < count; ++idx) {
        base.SetValue(idx, bases[idx % cases]);
        exponent.SetValue(idx, exponents[idx % cases]);
    }
    PipeBarrier<PIPE_ALL>();
    Power<int32_t, false>(result, base, exponent);
    PipeBarrier<PIPE_ALL>();
    for (uint32_t idx = 0; idx < count; ++idx) {
        EXPECT_EQ(result.GetValue(idx), expected[idx % cases]) << "lane " << idx;
    }
}

TEST_F(test_power, Int32SplitAndTail)
{
    constexpr uint32_t count = 131;
    constexpr int32_t bases[] = {0, -2, 2, -1, 3};
    constexpr int32_t exponents[] = {0, 5, 3, -4, 2};
    constexpr int32_t expected[] = {1, -32, 8, 1, 9};
    TPipe pipe;
    TBuf<TPosition::VECCALC> baseBuf;
    TBuf<TPosition::VECCALC> expBuf;
    TBuf<TPosition::VECCALC> dstBuf;
    pipe.InitBuffer(baseBuf, count * sizeof(int32_t));
    pipe.InitBuffer(expBuf, count * sizeof(int32_t));
    pipe.InitBuffer(dstBuf, (count + 1) * sizeof(int32_t));
    auto base = baseBuf.Get<int32_t>();
    auto exponent = expBuf.Get<int32_t>();
    auto result = dstBuf.Get<int32_t>();
    result.SetValue(count, 12345);
    for (uint32_t i = 0; i < count; ++i) {
        base.SetValue(i, bases[i % 5]);
        exponent.SetValue(i, exponents[i % 5]);
    }
    Power<int32_t, false>(result, base, exponent, count);
    for (uint32_t i = 0; i < count; ++i) {
        EXPECT_EQ(result.GetValue(i), expected[i % 5]) << "lane " << i;
    }
    EXPECT_EQ(result.GetValue(count), 12345);

    Power<int32_t, false>(result, base, 3, count);
    for (uint32_t i = 0; i < count; ++i) {
        const auto x = bases[i % 5];
        EXPECT_EQ(result.GetValue(i), x * x * x) << "lane " << i;
    }
    EXPECT_EQ(result.GetValue(count), 12345);

    Power<int32_t, false>(result, 2, exponent, count);
    constexpr int32_t powersOfTwo[] = {1, 32, 8, 0, 4};
    for (uint32_t i = 0; i < count; ++i) {
        EXPECT_EQ(result.GetValue(i), powersOfTwo[i % 5]) << "lane " << i;
    }
    EXPECT_EQ(result.GetValue(count), 12345);
}
