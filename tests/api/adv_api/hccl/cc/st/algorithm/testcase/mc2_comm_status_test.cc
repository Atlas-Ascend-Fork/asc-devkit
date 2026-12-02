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

#include "hcomm_comm_status_dl.h"

namespace {

HcclResult GetSuspendingStatus(const char*, HcclCommStatus* status)
{
    *status = HCCL_COMM_STATUS_SUSPENDING;
    return HCCL_SUCCESS;
}

HcclResult GetReadyStatus(const char*, HcclCommStatus* status)
{
    *status = HCCL_COMM_STATUS_READY;
    return HCCL_SUCCESS;
}

HcclResult FailQuery(const char*, HcclCommStatus*) { return HCCL_E_INTERNAL; }

class Mc2CommStatusTest : public testing::Test {
protected:
    void TearDown() override { Mc2HcommCommStatusResetTestFunctions(); }
};

} // namespace

TEST_F(Mc2CommStatusTest, SuspendingStatusIsForwarded)
{
    Mc2HcommCommStatusSetTestFunctions(GetSuspendingStatus);

    HcclCommStatus status = HCCL_COMM_STATUS_RESERVED;
    EXPECT_EQ(Mc2HcclCommGetStatus("comm", &status), HCCL_SUCCESS);
    EXPECT_EQ(status, HCCL_COMM_STATUS_SUSPENDING);
}

TEST_F(Mc2CommStatusTest, ReadyStatusIsForwarded)
{
    Mc2HcommCommStatusSetTestFunctions(GetReadyStatus);

    HcclCommStatus status = HCCL_COMM_STATUS_RESERVED;
    EXPECT_EQ(Mc2HcclCommGetStatus("comm", &status), HCCL_SUCCESS);
    EXPECT_EQ(status, HCCL_COMM_STATUS_READY);
}

TEST_F(Mc2CommStatusTest, MissingSymbolDegradesToNotSupport)
{
    Mc2HcommCommStatusResetTestFunctions();

    HcclCommStatus status = HCCL_COMM_STATUS_RESERVED;
    EXPECT_EQ(Mc2HcclCommGetStatus("comm", &status), HCCL_E_NOT_SUPPORT);
}

TEST_F(Mc2CommStatusTest, QueryErrorIsForwarded)
{
    Mc2HcommCommStatusSetTestFunctions(FailQuery);

    HcclCommStatus status = HCCL_COMM_STATUS_RESERVED;
    EXPECT_EQ(Mc2HcclCommGetStatus("comm", &status), HCCL_E_INTERNAL);
}
