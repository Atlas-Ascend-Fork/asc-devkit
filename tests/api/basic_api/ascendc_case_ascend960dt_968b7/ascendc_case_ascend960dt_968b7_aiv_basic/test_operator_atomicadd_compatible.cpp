/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <gtest/gtest.h>
#include "mockcpp/mockcpp.hpp"
#include "kernel_operator.h"

using namespace std;
using namespace AscendC;

namespace {
int64_t g_blockIdxStubVal = 0;

int64_t StubGetBlockIdx() { return g_blockIdxStubVal; }
} // namespace

// Cover the compatible-mode (IsCompatibleTo3510() == true) branches of AtomicAddImpl:
//   - AIV core always executes atomicAdd;
//   - AIC core executes atomicAdd only on even blocks, odd blocks return 0 without touching GM;
//   - non-compatible mode keeps the original atomicAdd path.
class TestOperatorAtomicAddCompatible : public testing::Test {
protected:
    void SetUp() override
    {
        g_coreTypeTemp = g_coreType;
        g_blockIdxStubVal = 0;
    }
    void TearDown() override { g_coreType = g_coreTypeTemp; }

    void InstallBlockIdxStub(int64_t blockIdx)
    {
        g_blockIdxStubVal = blockIdx;
        MOCKER_CPP(get_block_idx, int64_t(void)).stubs().will(invoke(StubGetBlockIdx));
    }

    int32_t g_coreTypeTemp = 0;
};

TEST_F(TestOperatorAtomicAddCompatible, AIVExecutesAtomicAddInCompatibleMode)
{
    uint32_t buffer = 10;
    g_coreType = AscendC::AIV_TYPE;
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));

    uint32_t old = AtomicAdd(reinterpret_cast<__gm__ uint32_t*>(&buffer), 5U);
    EXPECT_EQ(old, 10U);
    EXPECT_EQ(buffer, 15U);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorAtomicAddCompatible, AICEvenBlockExecutesAtomicAddInCompatibleMode)
{
    uint32_t buffer = 10;
    g_coreType = AscendC::AIC_TYPE;
    InstallBlockIdxStub(0);
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));

    uint32_t old = AtomicAdd(reinterpret_cast<__gm__ uint32_t*>(&buffer), 5U);
    EXPECT_EQ(old, 10U);
    EXPECT_EQ(buffer, 15U);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorAtomicAddCompatible, AICOddBlockSkipsAtomicAddInCompatibleMode)
{
    uint32_t buffer = 10;
    g_coreType = AscendC::AIC_TYPE;
    InstallBlockIdxStub(1);
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));

    uint32_t ret = AtomicAdd(reinterpret_cast<__gm__ uint32_t*>(&buffer), 5U);
    EXPECT_EQ(ret, 0U);
    // odd AIC block does not own the GM atomic unit, the buffer keeps untouched
    EXPECT_EQ(buffer, 10U);
    GlobalMockObject::verify();
}

TEST_F(TestOperatorAtomicAddCompatible, AICKeepsAtomicAddWhenNotCompatible)
{
    uint32_t buffer = 10;
    g_coreType = AscendC::AIC_TYPE;
    InstallBlockIdxStub(1);
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(false));

    uint32_t old = AtomicAdd(reinterpret_cast<__gm__ uint32_t*>(&buffer), 5U);
    EXPECT_EQ(old, 10U);
    EXPECT_EQ(buffer, 15U);
    GlobalMockObject::verify();
}
