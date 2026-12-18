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
#include "kernel_utils.h"
#include "common.h"
#include "mockcpp/mockcpp.hpp"

namespace AscendC {
namespace BlockSync {
/*
 * Cover the new MakeBarrier interface (group sync capability) on ascend910_9691.
 * On CPU debug UT build, MakeBarrier body is compiled out
 * (the MakeBarrierImpl path is gated by !ASCENDC_CPU_DEBUG), so the calls below
 * act as no-ops. The cases still validate that the public API is callable with
 * the supported SyncScope template parameter and the documented (groupID,
 * arriveNum) argument ranges, and that invocation does not crash.
 */
__global__ __aicore__ void HardMakeBarrierTest(uint8_t groupID, uint16_t arriveNum)
{
    MakeBarrier<SyncScope::InterBlock>(groupID, arriveNum);
    MakeBarrier(groupID, arriveNum);
}

__global__ __aicore__ void HardMakeBarrierDefaultScopeTest(uint8_t groupID, uint16_t arriveNum)
{
    MakeBarrier(groupID, arriveNum);
}
} // namespace BlockSync

struct MakeBarrierTestParams {
    uint8_t groupID;
    uint16_t arriveNum;
};

class MakeBarrierTestsuite : public testing::Test, public testing::WithParamInterface<MakeBarrierTestParams> {
protected:
    void SetUp() { SetGCoreType(2); }
    void TearDown() { GlobalMockObject::verify(); }
};

INSTANTIATE_TEST_CASE_P(
    TestMakeBarrier, MakeBarrierTestsuite,
    ::testing::Values(
        MakeBarrierTestParams{0, 1}, MakeBarrierTestParams{0, 64}, MakeBarrierTestParams{1, 1},
        MakeBarrierTestParams{1, 32}, MakeBarrierTestParams{159, 1}, MakeBarrierTestParams{159, 64}));

TEST_P(MakeBarrierTestsuite, MakeBarrierOpTestCase)
{
    auto param = GetParam();
    BlockSync::HardMakeBarrierTest(param.groupID, param.arriveNum);
    BlockSync::HardMakeBarrierDefaultScopeTest(param.groupID, param.arriveNum);
}

TEST_F(MakeBarrierTestsuite, MakeBarrierDefaultScope)
{
    BlockSync::MakeBarrier(0, 1);
    BlockSync::MakeBarrier(1, 32);
    SUCCEED();
}

TEST_F(MakeBarrierTestsuite, MakeBarrierExplicitInterBlockScope)
{
    BlockSync::MakeBarrier<BlockSync::SyncScope::InterBlock>(0, 1);
    BlockSync::MakeBarrier<BlockSync::SyncScope::InterBlock>(1, 64);
    SUCCEED();
}
} // namespace AscendC
