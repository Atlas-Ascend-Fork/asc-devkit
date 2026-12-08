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
#include "tests/api/c_api/stub/cce_stub.h"
#include "c_api/asc_simd.h"

namespace {
uint32_t vfExecutionCount = 0;
void vf_add() { ++vfExecutionCount; }
void other_vf() { ++vfExecutionCount; }
constexpr auto VF_POINTER = &vf_add;
} // namespace

// CPU Debug skips device prefetch; compiler constraints are covered by device examples.
class TestAscVfPrefetch : public testing::Test {
protected:
    void SetUp() override
    {
        savedCoreType = g_coreType;
        vfExecutionCount = 0;
#if defined(__DAV_VEC__)
        g_coreType = AscendC::AIV;
#elif defined(__DAV_CUBE__)
        g_coreType = AscendC::AIC;
#endif
    }

    void TearDown() override { g_coreType = savedCoreType; }

    int32_t savedCoreType = AscendC::AIV;
};

TEST_F(TestAscVfPrefetch, FunctionName)
{
    asc_vf_prefetch<vf_add>();
    EXPECT_EQ(0U, vfExecutionCount);
}

TEST_F(TestAscVfPrefetch, FunctionAddress)
{
    asc_vf_prefetch<&vf_add>();
    EXPECT_EQ(0U, vfExecutionCount);
}

TEST_F(TestAscVfPrefetch, ConstexprFunctionPointer)
{
    asc_vf_prefetch<VF_POINTER>();
    EXPECT_EQ(0U, vfExecutionCount);
}

TEST_F(TestAscVfPrefetch, DifferentFunction)
{
    asc_vf_prefetch<other_vf>();
    EXPECT_EQ(0U, vfExecutionCount);
}
