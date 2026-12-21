/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <gtest/gtest.h>
#include <string>
#include "tests/stub/kfc/context.h"
#include "impl/basic_api/dav_9201/kfc/kfc_comm.h"

namespace {
using namespace AscendC;

class KfcComm9201Test : public testing::Test {
protected:
    SsbufWorkspaceDesc storage{};

    void SetUp() override
    {
        static_assert(MIX_NUM == 1);
        assertionCount = 0;
        ConstDefiner::Instance().cpuSSbuf = &storage;
    }

    void TearDown() override { ConstDefiner::Instance().cpuSSbuf = nullptr; }
};

TEST_F(KfcComm9201Test, ValidInstanceAddresses)
{
    EXPECT_EQ(GetMsgHead(0), reinterpret_cast<MEM_ADDR>(&storage.kfcMsg[0]));
    EXPECT_EQ(GetTilingAddr(0), reinterpret_cast<MEM_ADDR>(&storage.tilingInfo[0]));
    for (uint16_t instID = 0; instID < MAX_MATMUL_OBJ; ++instID) {
        EXPECT_EQ(GetMatmulL1AddrMsg(0, instID), reinterpret_cast<MEM_ADDR>(&storage.matmulL1AddrMsg[instID]));
    }
    EXPECT_EQ(assertionCount, 0U);
}

TEST_F(KfcComm9201Test, InvalidInstanceLogsActualInstance)
{
    // Invalid instance IDs still fit the backing array.
    // Keep subblockID different from instID to detect the original logging typo.
    for (uint16_t instID = MAX_MATMUL_OBJ; instID < MAX_MSG_COUNT_Arch3510; ++instID) {
        const auto raiseCount = assertionCount;
        testing::internal::CaptureStdout();
        GetMatmulL1AddrMsg(0, instID);
        const auto output = testing::internal::GetCapturedStdout();
        EXPECT_NE(
            output.find(
                "input instID is " + std::to_string(instID) + ", which should be in range [0, " +
                std::to_string(MAX_MATMUL_OBJ) + ")"),
            std::string::npos);
        EXPECT_EQ(assertionCount, raiseCount + 1);
    }
}

TEST_F(KfcComm9201Test, InvalidSubblockLogsActualSubblock)
{
    // The invalid subblock forms a one-past pointer; no memory is accessed.
    testing::internal::CaptureStdout();
    GetMatmulL1AddrMsg(MIX_NUM, 0);
    const auto output = testing::internal::GetCapturedStdout();
    EXPECT_NE(output.find("input i is " + std::to_string(MIX_NUM)), std::string::npos);
    EXPECT_EQ(assertionCount, 1U);
}
} // namespace
