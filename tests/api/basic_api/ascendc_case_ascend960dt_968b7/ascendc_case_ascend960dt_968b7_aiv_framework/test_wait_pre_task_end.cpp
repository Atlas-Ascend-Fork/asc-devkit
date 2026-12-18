/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
// Expose the EarlyStart config constants (ASCENDC_SUPER_KERNEL_EARLY_START_*) and the
// g_super_kernel_early_start_config global so the UT can reference the documented
// earlyStartConfig values. The actual WaitPreTaskEnd hardware path is still compiled
// out on CPU debug (gated by !ASCENDC_CPU_DEBUG inside WaitPreTaskEndImpl).
#ifndef __ASCENDC_SUPERKERNEL_EARLY_START_V2
#define __ASCENDC_SUPERKERNEL_EARLY_START_V2
#endif

#include <gtest/gtest.h>
#include "kernel_operator.h"
#include "kernel_utils.h"
#include "common.h"
#include "mockcpp/mockcpp.hpp"

namespace AscendC {
namespace EarlyStart {
/*
 * Cover the EarlyStart capability (SetNextTaskStart / WaitPreTaskEnd) on ascend960dt_968b7.
 * On CPU debug UT build the underlying ffts/wait_flag/__wait_prev_task intrinsics are
 * compiled out (gated by !ASCENDC_CPU_DEBUG / __ASCENDC_ENABLE_*), so the calls below
 * act as no-ops. The cases still validate that the public API is callable with the
 * supported template argument combinations (custom AIV/AIC pipes and FORCE) and that invocation does not crash.
 */

// Default-argument form declared in kernel_operator_common_intf.h
__global__ __aicore__ void HardSetNextTaskStartDefaultTest() { SetNextTaskStart(); }

// Explicit AIV/AIC pipe configuration form
template <pipe_t AIV_PIPE, pipe_t AIC_PIPE>
__global__ __aicore__ void HardSetNextTaskStartExplicitTest()
{
    SetNextTaskStart<AIV_PIPE, AIC_PIPE>();
}

// WaitPreTaskEnd with default earlyStartConfig / AIC_PIPE
__global__ __aicore__ void HardWaitPreTaskEndDefaultTest() { WaitPreTaskEnd(); }

// The public API accepts FORCE; pipe/config parameters belong to internal helpers.
template <bool FORCE>
__global__ __aicore__ void HardWaitPreTaskEndForceTest()
{
    WaitPreTaskEnd<FORCE>();
}
} // namespace EarlyStart

class WaitPreTaskEndTestsuite : public testing::Test {
protected:
    void SetUp() { SetGCoreType(2); }
    void TearDown() { GlobalMockObject::verify(); }
};

TEST_F(WaitPreTaskEndTestsuite, WaitPreTaskEndExplicitForce)
{
    EarlyStart::HardWaitPreTaskEndForceTest<false>();
    EarlyStart::HardWaitPreTaskEndForceTest<true>();
}

TEST_F(WaitPreTaskEndTestsuite, WaitPreTaskEndDefaultArgs)
{
    EarlyStart::HardWaitPreTaskEndDefaultTest();
    SUCCEED();
}

TEST_F(WaitPreTaskEndTestsuite, SetNextTaskStartDefaultArgs)
{
    EarlyStart::HardSetNextTaskStartDefaultTest();
    SUCCEED();
}

TEST_F(WaitPreTaskEndTestsuite, SetNextTaskStartExplicitPipes)
{
    EarlyStart::HardSetNextTaskStartExplicitTest<PIPE_MTE3, PIPE_FIX>();
    EarlyStart::HardSetNextTaskStartExplicitTest<PIPE_MTE2, PIPE_FIX>();
    EarlyStart::HardSetNextTaskStartExplicitTest<PIPE_MTE3, PIPE_MTE3>();
    SUCCEED();
}

TEST_F(WaitPreTaskEndTestsuite, EarlyStartConfigConstantsAreDistinct)
{
    // Ensure the EarlyStart config enum values are stable and non-overlapping.
    EXPECT_NE(ASCENDC_SUPER_KERNEL_EARLY_START_AIC_TO_AIC, ASCENDC_SUPER_KERNEL_EARLY_START_AIC_TO_AIV);
    EXPECT_NE(ASCENDC_SUPER_KERNEL_EARLY_START_AIC_TO_AIV, ASCENDC_SUPER_KERNEL_EARLY_START_AIC_TO_MIX);
    EXPECT_NE(ASCENDC_SUPER_KERNEL_EARLY_START_AIV_TO_AIC, ASCENDC_SUPER_KERNEL_EARLY_START_AIV_TO_AIV);
    EXPECT_NE(ASCENDC_SUPER_KERNEL_EARLY_START_AIV_TO_AIV, ASCENDC_SUPER_KERNEL_EARLY_START_AIV_TO_MIX);
    EXPECT_NE(ASCENDC_SUPER_KERNEL_EARLY_START_MIX_TO_AIC, ASCENDC_SUPER_KERNEL_EARLY_START_MIX_TO_AIV);
    EXPECT_NE(ASCENDC_SUPER_KERNEL_EARLY_START_MIX_TO_AIV, ASCENDC_SUPER_KERNEL_EARLY_START_MIX_TO_MIX);
    // Cross-cluster (AIC src vs AIV src) values must differ.
    EXPECT_NE(ASCENDC_SUPER_KERNEL_EARLY_START_AIC_TO_AIV, ASCENDC_SUPER_KERNEL_EARLY_START_AIV_TO_AIC);
    EXPECT_NE(ASCENDC_SUPER_KERNEL_EARLY_START_AIC_TO_MIX, ASCENDC_SUPER_KERNEL_EARLY_START_AIV_TO_MIX);
    EXPECT_NE(ASCENDC_SUPER_KERNEL_EARLY_START_MIX_TO_AIC, ASCENDC_SUPER_KERNEL_EARLY_START_MIX_TO_AIV);
}
} // namespace AscendC
