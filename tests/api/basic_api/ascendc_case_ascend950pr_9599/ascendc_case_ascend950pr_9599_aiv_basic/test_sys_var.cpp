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
#include <mockcpp/mockcpp.hpp>
#include "stub_fun.h"
#include "kernel_operator.h"

using namespace AscendC;

namespace {
int64_t g_blockNumStubVal = 0;

int64_t GetBlockNumStub() { return g_blockNumStubVal; }
} // namespace

TEST(TEST_SYS_VAR, GetArchVersion)
{
    uint32_t coreVersion = 0;
    GetArchVersion(coreVersion);

    EXPECT_EQ(coreVersion, 3510U);
}

TEST(TEST_SYS_VAR, GetBlockNumNotCompatibleTo3510)
{
    EXPECT_FALSE(IsCompatibleTo3510());

    g_blockNumStubVal = 8;
    MOCKER_CPP(get_block_num, int64_t(void)).stubs().will(invoke(GetBlockNumStub));
    EXPECT_EQ(GetBlockNum(), 8);

    g_blockNumStubVal = 16;
    EXPECT_EQ(GetBlockNum(), 16);
    GlobalMockObject::verify();
}

TEST(TEST_SYS_VAR, GetBlockNumConsistentWithUnderlyingValue) { EXPECT_EQ(GetBlockNum(), get_block_num()); }

TEST(TEST_SYS_VAR, GetBlockNumDividedByTaskRatioWhenCompatibleTo3510)
{
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    g_blockNumStubVal = 8;
    MOCKER_CPP(get_block_num, int64_t(void)).stubs().will(invoke(GetBlockNumStub));
    EXPECT_EQ(GetBlockNum(), 4);
    g_blockNumStubVal = 16;
    EXPECT_EQ(GetBlockNum(), 8);
    GlobalMockObject::verify();
}
