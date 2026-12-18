/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

// 测试 CheckPrefetchParams / CheckPrefetchToNZParams 参数校验逻辑的边界条件。
// ASCENDC_CHECK_VALUE_RANGE 与 ASCENDC_ASSERT 失败时最终都会调用 raise(SIGABRT)，
// 通过 MOCKER(raise) stub 防止进程 abort，并用 g_raiseCount 统计 raise 调用次数。
//
// CheckPrefetchParams<T> 校验：
//   ASCENDC_CHECK_VALUE_RANGE(burstNum,   1, 0x1fffff)        // 21 bit
//   ASCENDC_CHECK_VALUE_RANGE(burstLen,   1, 0x1fffff)
//   ASCENDC_CHECK_VALUE_RANGE(srcStride,  0, 0xffffffffff)
//   ASCENDC_ASSERT(burstLen % sizeof(T) == 0)
//
// CheckPrefetchToNZParams<T, layout> 校验：
//   ASCENDC_CHECK_VALUE_RANGE(dValue,          1, 0x1fffff)
//   ASCENDC_CHECK_VALUE_RANGE(srcDValue,       0, 0xffffffffff / sizeof(T))
//   ASCENDC_CHECK_VALUE_RANGE(srcMatrixStride, 0, 0xffffffffff / sizeof(T))
#include <gtest/gtest.h>
#include <mockcpp/mockcpp.hpp>
#include "kernel_operator.h"

using namespace AscendC;

namespace {
// 全局计数器：统计 raise(SIGABRT) 被调用的次数
static uint32_t g_raiseCount = 0;

int32_t RaiseStub(int32_t sig)
{
    (void)sig;
    g_raiseCount++;
    return 0;
}
} // namespace

class TestPrefetchParamsCheck : public testing::Test {
protected:
    void SetUp()
    {
        g_raiseCount = 0;
        // stub raise 防止校验失败时进程 abort
        MOCKER(raise, int32_t(*)(int32_t)).stubs().will(invoke(RaiseStub));
    }
    void TearDown() { GlobalMockObject::verify(); }
};

// ============================================================
// CheckPrefetchParams<uint32_t> 边界  (sizeof(uint32_t) = 4)
// ============================================================

// ----- burstNum 边界 -----
TEST_F(TestPrefetchParamsCheck, BurstNumMinBoundaryPass)
{
    PrefetchParams p(1, 4, 0); // burstNum=1 (下界)
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, BurstNumMaxBoundaryPass)
{
    PrefetchParams p(0x1fffff, 4, 0); // burstNum=0x1fffff (上界, 21bit)
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, BurstNumZeroFail)
{
    PrefetchParams p(0, 4, 0); // burstNum=0 < 下界
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_GT(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, BurstNumOverflowFail)
{
    PrefetchParams p(0x200000, 4, 0); // burstNum > 21bit 上界
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_GT(g_raiseCount, 0u);
}

// ----- burstLen 边界 -----
TEST_F(TestPrefetchParamsCheck, BurstLenOneFailNotAligned)
{
    PrefetchParams p(1, 1, 0); // burstLen=1 通过 range，但 1 % 4 != 0
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_GT(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, BurstLen4BAlignedPass)
{
    PrefetchParams p(1, 4, 0); // 最小 4B 对齐
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, BurstLen4096AlignedPass)
{
    PrefetchParams p(1, 4096, 0); // 4096 % 4 == 0
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, BurstLenMaxBoundaryFailNotAligned)
{
    PrefetchParams p(1, 0x1fffff, 0); // 0x1fffff=2097151, 2097151%4=3 ≠ 0
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_GT(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, BurstLenMaxAlignedPass)
{
    // 0x1ffffc = 2097148, 2097148 % 4 == 0，且 <= 0x1fffff 上界
    PrefetchParams p(1, 0x1ffffc, 0);
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, BurstLen33FailNotAligned)
{
    PrefetchParams p(1, 33, 0); // 33 % 4 = 1 ≠ 0
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_GT(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, BurstLenZeroFail)
{
    PrefetchParams p(1, 0, 0); // burstLen=0 < 下界
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_GT(g_raiseCount, 0u);
}

// ----- srcStride 边界 -----
TEST_F(TestPrefetchParamsCheck, SrcStrideMinBoundaryPass)
{
    PrefetchParams p(1, 4, 0); // srcStride=0 (下界)
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, SrcStrideMaxBoundaryPass)
{
    PrefetchParams p(1, 4, 0xffffffffffLL); // srcStride=0xffffffffff (上界)
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, SrcStrideOverflowFail)
{
    PrefetchParams p(1, 4, 0x10000000000LL); // srcStride > 0xffffffffff 上界
    CheckPrefetchParams<uint32_t>(p, "test");
    EXPECT_GT(g_raiseCount, 0u);
}

// ----- sizeof(T) 依赖：T=uint8_t 时 burstLenAlign=1 -----
TEST_F(TestPrefetchParamsCheck, BurstLenOnePassWhenTypeIsUint8)
{
    PrefetchParams p(1, 1, 0); // burstLen=1, 1 % sizeof(uint8_t) == 0 → 通过
    CheckPrefetchParams<uint8_t>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

// ============================================================
// CheckPrefetchToNZParams<uint32_t, layout> 边界  (sizeof(uint32_t) = 4)
// srcDValueLimit = 0xffffffffff / 4 = 0x3FFFFFFFFF
// ============================================================

// ----- dValue 边界 -----
TEST_F(TestPrefetchParamsCheck, DValueMinBoundaryPass)
{
    PrefetchToNZParams<PrefetchLayout::ROW_MAJOR> p{1, 16, 1, 0, 0}; // dValue=1 (下界)
    CheckPrefetchToNZParams<uint32_t, PrefetchLayout::ROW_MAJOR>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, DValueMaxBoundaryPass)
{
    PrefetchToNZParams<PrefetchLayout::ROW_MAJOR> p{1, 16, 0x1fffff, 0, 0}; // dValue=0x1fffff (上界)
    CheckPrefetchToNZParams<uint32_t, PrefetchLayout::ROW_MAJOR>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, DValueZeroFail)
{
    PrefetchToNZParams<PrefetchLayout::ROW_MAJOR> p{1, 16, 0, 0, 0}; // dValue=0 < 下界
    CheckPrefetchToNZParams<uint32_t, PrefetchLayout::ROW_MAJOR>(p, "test");
    EXPECT_GT(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, DValueOverflowFail)
{
    PrefetchToNZParams<PrefetchLayout::ROW_MAJOR> p{1, 16, 0x200000, 0, 0}; // dValue > 上界
    CheckPrefetchToNZParams<uint32_t, PrefetchLayout::ROW_MAJOR>(p, "test");
    EXPECT_GT(g_raiseCount, 0u);
}

// ----- srcDValue 边界 -----
TEST_F(TestPrefetchParamsCheck, SrcDValueMinBoundaryPass)
{
    PrefetchToNZParams<PrefetchLayout::ROW_MAJOR> p{1, 16, 256, 0, 0}; // srcDValue=0 (下界)
    CheckPrefetchToNZParams<uint32_t, PrefetchLayout::ROW_MAJOR>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, SrcDValueMaxBoundaryPass)
{
    // srcDValue=0x3FFFFFFFFF (上界, 0xffffffffff / 4)
    PrefetchToNZParams<PrefetchLayout::ROW_MAJOR> p{1, 16, 256, 0, 0x3FFFFFFFFFULL};
    CheckPrefetchToNZParams<uint32_t, PrefetchLayout::ROW_MAJOR>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, SrcDValueOverflowFail)
{
    // srcDValue=0x4000000000 > 0x3FFFFFFFFF 上界
    PrefetchToNZParams<PrefetchLayout::ROW_MAJOR> p{1, 16, 256, 0, 0x4000000000ULL};
    CheckPrefetchToNZParams<uint32_t, PrefetchLayout::ROW_MAJOR>(p, "test");
    EXPECT_GT(g_raiseCount, 0u);
}

// ----- srcMatrixStride 边界 -----
TEST_F(TestPrefetchParamsCheck, SrcMatrixStrideMinBoundaryPass)
{
    PrefetchToNZParams<PrefetchLayout::ROW_MAJOR> p{1, 16, 256, 0, 0}; // srcMatrixStride=0 (下界)
    CheckPrefetchToNZParams<uint32_t, PrefetchLayout::ROW_MAJOR>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, SrcMatrixStrideMaxBoundaryPass)
{
    // srcMatrixStride=0x3FFFFFFFFF (上界, 0xffffffffff / 4)
    PrefetchToNZParams<PrefetchLayout::ROW_MAJOR> p{1, 16, 256, 0x3FFFFFFFFFULL, 0};
    CheckPrefetchToNZParams<uint32_t, PrefetchLayout::ROW_MAJOR>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, SrcMatrixStrideOverflowFail)
{
    // srcMatrixStride=0x4000000000 > 0x3FFFFFFFFF 上界
    PrefetchToNZParams<PrefetchLayout::ROW_MAJOR> p{1, 16, 256, 0x4000000000ULL, 0};
    CheckPrefetchToNZParams<uint32_t, PrefetchLayout::ROW_MAJOR>(p, "test");
    EXPECT_GT(g_raiseCount, 0u);
}

// ----- sizeof(T) 依赖：T=uint8_t 时 srcDValueLimit = 0xffffffffff / 1 = 0xffffffffff -----
TEST_F(TestPrefetchParamsCheck, SrcDValueMaxPassWhenTypeIsUint8)
{
    // srcDValue=0xffffffffff (上界, 0xffffffffff / sizeof(uint8_t) = 0xffffffffff)
    PrefetchToNZParams<PrefetchLayout::ROW_MAJOR> p{1, 16, 256, 0, 0xffffffffffULL};
    CheckPrefetchToNZParams<uint8_t, PrefetchLayout::ROW_MAJOR>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

// ----- COLUMN_MAJOR layout 同参数集覆盖 -----
TEST_F(TestPrefetchParamsCheck, ColumnMajorAllMaxPass)
{
    // dValue=0x1fffff, srcDValue 和 srcMatrixStride 均取上界
    PrefetchToNZParams<PrefetchLayout::COLUMN_MAJOR> p{1, 16, 0x1fffff, 0x3FFFFFFFFFULL, 0x3FFFFFFFFFULL};
    CheckPrefetchToNZParams<uint32_t, PrefetchLayout::COLUMN_MAJOR>(p, "test");
    EXPECT_EQ(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, ColumnMajorDValueZeroFail)
{
    PrefetchToNZParams<PrefetchLayout::COLUMN_MAJOR> p{1, 16, 0, 0, 0}; // dValue=0 < 下界
    CheckPrefetchToNZParams<uint32_t, PrefetchLayout::COLUMN_MAJOR>(p, "test");
    EXPECT_GT(g_raiseCount, 0u);
}

TEST_F(TestPrefetchParamsCheck, ColumnMajorSrcMatrixStrideOverflowFail)
{
    PrefetchToNZParams<PrefetchLayout::COLUMN_MAJOR> p{1, 16, 256, 0x4000000000ULL, 0}; // srcMatrixStride 越界
    CheckPrefetchToNZParams<uint32_t, PrefetchLayout::COLUMN_MAJOR>(p, "test");
    EXPECT_GT(g_raiseCount, 0u);
}
