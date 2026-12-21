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
#include "stub_reg.h"
#include "securec.h"

// Host stand-in for the device-only intrinsic queried by IsCompatibleTo3510().
// Must be declared before any AscendC internal header parses kernel_utils.h.
// Returning COMPATIBLE_MODE_TASK_RATIO (2) keeps the whole translation unit in
// the compatible state, matching the ASCEND_OP_COMPATIBILITY_MODE=1 build.
inline uint64_t __get_mix_vector_num() { return 2; }

#include "kernel_operator.h"
#include "impl/basic_api/dav_9201/kfc/kfc_comm_server.h"
#include "impl/adv_api/detail/kfc/kfc_register_obj.h"

namespace {
using namespace AscendC;

int64_t g_blockIdxStubVal = 0;
int32_t g_setIntraBlockCnt = 0;
uint64_t g_lastIntraFlagId = 0;

int64_t StubGetBlockIdx() { return g_blockIdxStubVal; }

void StubSetIntraBlock(pipe_t pipe, uint64_t flagId)
{
    (void)pipe;
    g_setIntraBlockCnt++;
    g_lastIntraFlagId = flagId;
}

// Cover the compile-time ASCEND_OP_COMPATIBILITY_MODE branches added for
// Ascend960DT compatible mode in kfc_comm.h / kfc_comm_server.h /
// kfc_comm_client.h / kfc_register_obj.h (commit "fix kfc conflict in
// compatible mode"): MIX_NUM layout, master/slave consumer roles,
// slaveConsumed handshake and the extra KFC_SYNC_ID + 16 clear flag.
class KfcCompat9201Test : public testing::Test {
protected:
    static constexpr uint32_t kSsbufSize = 64 * 1024;
    uint8_t* ssbuf = nullptr;
    uint8_t* oldSsbuf = nullptr;
    int32_t oldCoreType = 0;

    void SetUp() override
    {
        KernelRaise::GetInstance().SetRaiseMode(false);
        // MIX_NUM == 2 grows SsbufWorkspaceDesc (extra slaveConsumed words);
        // give the descriptor a private, large enough backing buffer.
        oldSsbuf = ConstDefiner::Instance().cpuSSbuf;
        ssbuf = new uint8_t[kSsbufSize];
        (void)memset_s(ssbuf, kSsbufSize, 0, kSsbufSize);
        ConstDefiner::Instance().cpuSSbuf = ssbuf;
        oldCoreType = g_coreType;
        g_coreType = AIC_TYPE;
        g_blockIdxStubVal = 0;
        g_setIntraBlockCnt = 0;
        g_lastIntraFlagId = 0;
    }

    void TearDown() override
    {
        ConstDefiner::Instance().cpuSSbuf = oldSsbuf;
        g_coreType = oldCoreType;
        KernelRaise::GetInstance().SetRaiseMode(true);
        delete[] ssbuf;
    }

    void InstallBlockIdxStub(int64_t blockIdx)
    {
        g_blockIdxStubVal = blockIdx;
        MOCKER_CPP(get_block_idx, int64_t(void)).stubs().will(invoke(StubGetBlockIdx));
    }
};

TEST_F(KfcCompat9201Test, MixNumIsTwoUnderCompatibilityMode)
{
    // compatible mode pairs one AIC with two AIV, doubling the ssbuf consumers
    EXPECT_EQ(MIX_NUM, 2);
}

TEST_F(KfcCompat9201Test, ConsumerRoleFollowsBlockParity)
{
    InstallBlockIdxStub(0);
    EXPECT_EQ(GetKfcConsumerRole(), KfcConsumerRole::MASTER);
    GlobalMockObject::verify();

    InstallBlockIdxStub(1);
    EXPECT_EQ(GetKfcConsumerRole(), KfcConsumerRole::SLAVE);
    GlobalMockObject::verify();
}

TEST_F(KfcCompat9201Test, SlaveConsumedAddrMatchesCompatLayout)
{
    auto* desc = reinterpret_cast<SsbufWorkspaceDesc*>(ssbuf);
    for (int i = 0; i < MIX_NUM; i++) {
        EXPECT_EQ(GetSlaveConsumedAddr(i), reinterpret_cast<MEM_ADDR>(&desc->slaveConsumed[i]));
    }
}

TEST_F(KfcCompat9201Test, ServerInitSetsConsumerRoleAndCounter)
{
    auto* desc = reinterpret_cast<SsbufWorkspaceDesc*>(ssbuf);

    InstallBlockIdxStub(0);
    KfcCommServer<false> master;
    master.Init(nullptr, 0);
    EXPECT_EQ(master.consumerRole, KfcConsumerRole::MASTER);
    EXPECT_EQ(master.consumedCnt, 0U);
    EXPECT_EQ(master.slaveConsumed, reinterpret_cast<MSG_POS volatile uint32_t*>(&desc->slaveConsumed[0]));
    EXPECT_EQ(master.msgRcvHead, reinterpret_cast<MSG_POS KfcMsg*>(GetMsgHead(0)));
    GlobalMockObject::verify();

    InstallBlockIdxStub(1);
    KfcCommServer<false> slave;
    slave.Init(nullptr, 1);
    EXPECT_EQ(slave.consumerRole, KfcConsumerRole::SLAVE);
    EXPECT_EQ(slave.consumedCnt, 0U);
    EXPECT_EQ(slave.slaveConsumed, reinterpret_cast<MSG_POS volatile uint32_t*>(&desc->slaveConsumed[1]));
    EXPECT_EQ(slave.msgRcvHead, reinterpret_cast<MSG_POS KfcMsg*>(GetMsgHead(1)));
    GlobalMockObject::verify();
}

TEST_F(KfcCompat9201Test, SlaveFreeMessageBumpsCounterWithoutClear)
{
    InstallBlockIdxStub(1);
    KfcCommServer<false> server;
    server.Init(nullptr, 1);
    GlobalMockObject::verify();

    KfcMsg msg;
    msg.head = KfcMsgMakeFlag(KFC_Enum::MMFUN_INIT, 0);
    const uint32_t headBefore = msg.head;
    *(server.slaveConsumed) = 0;

    server.FreeMessage(&msg);
    // the slave consumer does not clear the message slot, it only publishes
    // its consumed count for the master to poll
    EXPECT_EQ(msg.head, headBefore);
    EXPECT_EQ(*(server.slaveConsumed), 1U);
    EXPECT_EQ(server.consumedCnt, 1U);
}

TEST_F(KfcCompat9201Test, MasterFreeMessageWaitsSlaveThenClears)
{
    InstallBlockIdxStub(0);
    KfcCommServer<false> server;
    server.Init(nullptr, 0);
    GlobalMockObject::verify();

    // pre-publish the slave count so the master does not spin
    *(server.slaveConsumed) = 1;

    KfcMsg msg;
    msg.head = KfcMsgMakeFlag(KFC_Enum::MMFUN_INIT, 0);
    server.FreeMessage(&msg);
    EXPECT_EQ(msg.head, 0U);
    EXPECT_EQ(msg.userCustomData, 0U);
    EXPECT_EQ(server.consumedCnt, 1U);
}

TEST_F(KfcCompat9201Test, ClearSSbufImplZeroesSlaveConsumedRegion)
{
    constexpr uint32_t kfcSSbufSize =
        MIX_NUM * BIDIRECTION_NUM * MAX_MSG_COUNT_Arch3510 * sizeof(KfcMsg) / sizeof(uint32_t);
    constexpr uint32_t l1MsgSize = 16 * sizeof(MsgMatmulL1Addr) / sizeof(uint32_t);
    constexpr uint32_t tilingSize = sizeof(TilingInfo) / sizeof(uint32_t);
    constexpr uint32_t slaveConsumedOffset = kfcSSbufSize + l1MsgSize + MIX_NUM * tilingSize;

    (void)memset_s(ssbuf, kSsbufSize, 0xFF, kSsbufSize);
    ClearSSbufImpl();

    auto* words = reinterpret_cast<uint32_t*>(ssbuf);
    // message heads and tiling valid flags are cleared as before
    EXPECT_EQ(words[0], 0U);
    EXPECT_EQ(words[kfcSSbufSize + l1MsgSize], 0U);
    EXPECT_EQ(words[kfcSSbufSize + l1MsgSize + tilingSize], 0U);
    // compatible mode additionally clears the slaveConsumed handshake words
    for (uint32_t i = 0; i < MIX_NUM; i++) {
        EXPECT_EQ(words[slaveConsumedOffset + i], 0U);
    }
    // words before the handshake region stay untouched by the clear loop
    EXPECT_EQ(words[slaveConsumedOffset - 1], 0xFFFFFFFFU);
}

TEST_F(KfcCompat9201Test, ClearWorkspaceRaisesMasterAndCompatSyncFlags)
{
    __gm__ uint8_t* oldWs = g_sysCV11CompatCV12WorkSpace;
    g_sysCV11CompatCV12WorkSpace = ssbuf;
    InstallBlockIdxStub(0);
    MOCKER_CPP(set_intra_block, void (*)(pipe_t, uint64_t)).stubs().will(invoke(StubSetIntraBlock));

    ClearWorkspace(nullptr);
    // AIC master (even block) raises the regular sync flag ...
    EXPECT_EQ(g_setIntraBlockCnt, 1);
    EXPECT_EQ(g_lastIntraFlagId, static_cast<uint64_t>(KFC_SYNC_ID));
    GlobalMockObject::verify();

    // the compatible-mode flag (KFC_SYNC_ID + 16) takes the soft-counter path
    // on an even block: the opposite-vec counter in the compat workspace is bumped
    auto* words = reinterpret_cast<uint32_t*>(ssbuf);
    const uint32_t counterIdx = (KFC_SYNC_ID + 16) % 16 * sizeof(uint64_t) / sizeof(uint32_t) + 1;
    EXPECT_EQ(words[counterIdx], 1U);

    g_sysCV11CompatCV12WorkSpace = oldWs;
}
} // namespace

int main(int argc, char** argv)
{
    AscendC::StubInit();
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
