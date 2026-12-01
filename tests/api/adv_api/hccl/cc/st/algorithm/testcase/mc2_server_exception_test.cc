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
#include "mc2_server_exception_state.h"
#include "mc2_asccomm_err_types.h"

using namespace mc2_server_expt;

static Mc2AsccommErrReport MakeErrReport(uint8_t taskFound)
{
    Mc2AsccommErrReport report{};
    report.event.sqId = 5;
    report.event.taskId = 0x12345678;
    report.event.errorCode = 0x262402;
    report.event.errorType = 0x3F;
    report.event.sqeType = 11;
    report.taskFound = taskFound;
    return report;
}

TEST(Mc2ExceptionTest, ErrCallbackSetsFailureFlagAndConsume)
{
    Mc2ExceptionFailState before{};
    ASSERT_FALSE(ConsumeExceptionFailure(before));

    auto report = MakeErrReport(1);
    Mc2OnAsccommErrForTest(&report);

    Mc2ExceptionFailState snapshot{};
    ASSERT_TRUE(ConsumeExceptionFailure(snapshot));
    EXPECT_EQ(snapshot.taskId, 0x12345678U);
    EXPECT_EQ(snapshot.retCode, 0x262402U);

    Mc2ExceptionFailState after{};
    EXPECT_FALSE(ConsumeExceptionFailure(after));
}

TEST(Mc2ExceptionTest, TaskNotFoundFilteredOut)
{
    auto report = MakeErrReport(0);
    Mc2OnAsccommErrForTest(&report);

    Mc2ExceptionFailState snapshot{};
    EXPECT_FALSE(ConsumeExceptionFailure(snapshot));
}
