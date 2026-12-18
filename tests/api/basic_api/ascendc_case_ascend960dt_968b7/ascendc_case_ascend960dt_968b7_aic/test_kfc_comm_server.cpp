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
#include "mockcpp/mockcpp.hpp"
#include "kernel_operator.h"
#include "securec.h"
using namespace std;
using namespace AscendC;

struct TestKfcServerParams {
    uint64_t blockIdx;
};

class TestKfcServerSuite : public testing::Test, public testing::WithParamInterface<TestKfcServerParams> {
public:
    TPipe tpipe;

protected:
    void SetUp() {}
    void TearDown() {}
};

INSTANTIATE_TEST_CASE_P(TestKfcServer, TestKfcServerSuite, ::testing::Values(TestKfcServerParams{0}));

TEST_P(TestKfcServerSuite, TestKfcServerConstruct)
{
    int32_t gCoreTypeTemp = g_coreType;
    AscendC::SetGCoreType(2);
    auto param = GetParam();
    MOCKER_CPP(GetBlockIdxImpl).stubs().will(returnValue(param.blockIdx));
    KfcCommServer<0> kfcAIC;
    kfcAIC.Init(nullptr, param.blockIdx);
    EXPECT_EQ(kfcAIC.msgRcvPos, 0);
    EXPECT_EQ(kfcAIC.subBlockID, param.blockIdx);

    MSG_POS KfcMsg* msgHeadPtr = (MSG_POS KfcMsg*)GetMsgHead(param.blockIdx);
    EXPECT_EQ(reinterpret_cast<uint8_t*>(kfcAIC.msgRcvHead), reinterpret_cast<uint8_t*>(msgHeadPtr));

    MSG_POS KfcMsg testMsg = {};
    testMsg.head = 1;
    MSG_POS KfcMsg* msgPtr = &testMsg;
    kfcAIC.FreeMessage(msgPtr);
    EXPECT_EQ(*(reinterpret_cast<MSG_POS uint64_t*>(msgPtr)), 0);

    AscendC::SetGCoreType(gCoreTypeTemp);

    uint32_t flag = 0;
    uint32_t KfcMsgState = KfcMsgGetState(flag);
    KFC_Enum funID = KFC_Enum::MMFUN_INIT;
    uint16_t instID = 0x1234;
    uint32_t KfcMsgFlag = KfcMsgMakeFlag(funID, instID);
}
