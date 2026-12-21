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
#include <cstddef>
#include <cstring>

using namespace std;

namespace AscendC {
namespace {
constexpr int64_t kCtrlValue = 0x5A5A1234;
constexpr uint64_t kFakeCbufDst = 0x1000; // fake L1 offset used as the cbuf destination

int64_t g_blockIdxStubVal = 0;
uint32_t g_tailStubVal = 0;
int32_t g_atomicNoneCnt = 0;
int32_t g_setCtrlCnt = 0;
uint64_t g_lastSetCtrl = 0;
int64_t g_lastLdU8Offset = -1;
int64_t g_lastLdU32Offset = -1;
int32_t g_ub2l1Cnt = 0;
int32_t g_ub2gmCnt = 0;
uint8_t* g_lastUb2GmDst = nullptr;
uint16_t g_lastUb2L1BlockCount = 0;
uint16_t g_lastUb2L1BlockLen = 0;
constexpr uint8_t kOppositeCoreId = 17;
constexpr uint64_t kTailOffset = COMPATIBLE_METADATA_HEADTAIL_REGION_OFFSET +
                                 kOppositeCoreId * COMPATIBLE_METADATA_HEADTAIL_SLOT_SIZE +
                                 offsetof(CompatibleMetaDataHeadTailInfo, tail);

__gm__ uint8_t* g_wsBuf = nullptr;

int64_t StubGetBlockIdx() { return g_blockIdxStubVal; }

int64_t StubGetAcsqid() { return 0; }

int64_t StubGetCtrl() { return kCtrlValue; }

void StubSetCtrl(uint64_t config)
{
    g_setCtrlCnt++;
    g_lastSetCtrl = config;
}

void StubSetAtomicNone() { g_atomicNoneCnt++; }

uint64_t StubLdDevU8(__gm__ uint8_t* src, int16_t offset)
{
    (void)offset;
    g_lastLdU8Offset = src - g_wsBuf;
    return kOppositeCoreId;
}

uint64_t StubLdDevU32(__gm__ uint32_t* src, int16_t offset)
{
    (void)offset;
    g_lastLdU32Offset = reinterpret_cast<uint8_t*>(src) - reinterpret_cast<uint8_t*>(g_wsBuf);
    return g_tailStubVal;
}

void StubCopyUbufToCbuf(
    __cbuf__ void* dst, __ubuf__ void* src, uint8_t sid, uint16_t blockCount, uint16_t blockLen, uint16_t srcStride,
    uint16_t dstStride)
{
    (void)dst;
    (void)src;
    (void)sid;
    (void)srcStride;
    (void)dstStride;
    g_ub2l1Cnt++;
    g_lastUb2L1BlockCount = blockCount;
    g_lastUb2L1BlockLen = blockLen;
}

void StubCopyUbufToGmAlignV2(
    __gm__ void* dst, __ubuf__ void* src, uint8_t sid, uint32_t nBurst, uint32_t lenBurst, bool isPad, bool enableRSW,
    uint8_t bufferPage, uint8_t cacheMode, uint64_t dstStride, uint32_t srcStride, bool enableRetry)
{
    (void)src;
    (void)sid;
    (void)nBurst;
    (void)lenBurst;
    (void)isPad;
    (void)enableRSW;
    (void)bufferPage;
    (void)cacheMode;
    (void)dstStride;
    (void)srcStride;
    (void)enableRetry;
    g_ub2gmCnt++;
    g_lastUb2GmDst = reinterpret_cast<uint8_t*>(dst);
}

template <typename T>
void StubStDev(T value, __gm__ T* dst, int16_t offset)
{
    std::memcpy(reinterpret_cast<uint8_t*>(dst) + offset, &value, sizeof(T));
}

void StubNoop3(pipe_t, pipe_t, event_t) {}

} // namespace

class TestCopyUbufToCbufCompatible : public testing::Test {
protected:
    uint8_t* ws = nullptr;
    int32_t oldCoreType = 0;

    void SetUp() override
    {
        oldCoreType = g_coreType;
        g_coreType = AIV_TYPE;
        g_blockIdxStubVal = 0;
        g_tailStubVal = 0;
        g_atomicNoneCnt = 0;
        g_setCtrlCnt = 0;
        g_lastSetCtrl = 0;
        g_lastLdU8Offset = -1;
        g_lastLdU32Offset = -1;
        g_ub2l1Cnt = 0;
        g_ub2gmCnt = 0;
        g_lastUb2GmDst = nullptr;
        g_lastUb2L1BlockCount = 0;
        g_lastUb2L1BlockLen = 0;
        ws = new uint8_t[COMPATIBLE_WORKSPACE_SIZE]{};
        g_wsBuf = reinterpret_cast<__gm__ uint8_t*>(ws);
        g_sysCV11CompatCV12WorkSpace = g_wsBuf;
    }

    void TearDown() override
    {
        g_sysCV11CompatCV12WorkSpace = nullptr;
        g_wsBuf = nullptr;
        g_coreType = oldCoreType;
        delete[] ws;
    }

    CompatibleMetaDataMessage& Metadata(uint32_t tail)
    {
        auto* queue = reinterpret_cast<CompatibleMetaDataMessage*>(ws + COMPATIBLE_METADATA_QUEUE_REGION_OFFSET);
        return queue[kOppositeCoreId * COMPATIBLE_METADATA_QUEUE_DEPTH + tail];
    }

    void InstallStubs(int64_t blockIdx, uint32_t tail)
    {
        g_blockIdxStubVal = blockIdx;
        g_tailStubVal = tail;
        MOCKER_CPP(get_block_idx, int64_t(void)).stubs().will(invoke(StubGetBlockIdx));
        MOCKER_CPP(get_acsqid, int64_t(void)).stubs().will(invoke(StubGetAcsqid));
        MOCKER_CPP(get_ctrl, int64_t(void)).stubs().will(invoke(StubGetCtrl));
        MOCKER_CPP(set_ctrl, void(uint64_t)).stubs().will(invoke(StubSetCtrl));
        MOCKER_CPP(set_atomic_none).stubs().will(invoke(StubSetAtomicNone));
        MOCKER_CPP(ld_dev, uint64_t(__gm__ uint8_t*, int16_t)).stubs().will(invoke(StubLdDevU8));
        MOCKER_CPP(ld_dev, uint64_t(__gm__ uint32_t*, int16_t)).stubs().will(invoke(StubLdDevU32));
        MOCKER_CPP(
            copy_ubuf_to_cbuf, void(__cbuf__ void*, __ubuf__ void*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t))
            .stubs()
            .will(invoke(StubCopyUbufToCbuf));
        MOCKER_CPP(
            copy_ubuf_to_gm_align_v2, void(
                                          __gm__ void*, __ubuf__ void*, uint8_t, uint32_t, uint32_t, bool, bool,
                                          uint8_t, uint8_t, uint64_t, uint32_t, bool))
            .stubs()
            .will(invoke(StubCopyUbufToGmAlignV2));
        MOCKER_CPP(st_dev, void(uint16_t, __gm__ uint16_t*, int16_t)).stubs().will(invoke(StubStDev<uint16_t>));
        MOCKER_CPP(st_dev, void(uint32_t, __gm__ uint32_t*, int16_t)).stubs().will(invoke(StubStDev<uint32_t>));
        MOCKER_CPP(st_dev, void(uint64_t, __gm__ uint64_t*, int16_t)).stubs().will(invoke(StubStDev<uint64_t>));
        MOCKER_CPP(set_flag, void(pipe_t, pipe_t, event_t)).stubs().will(invoke(StubNoop3));
        MOCKER_CPP(wait_flag, void(pipe_t, pipe_t, event_t)).stubs().will(invoke(StubNoop3));
        MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    }
};

TEST_F(TestCopyUbufToCbufCompatible, AivCompatibleRollsBackCtrlAndWritesMetadata)
{
    InstallStubs(0, 3);
    Metadata(3).srcBlockId = UINT32_MAX;
    uint16_t ubBuf[64] = {0};
    CopyUbufToCbuf<uint16_t>(
        reinterpret_cast<__cbuf__ uint16_t*>(kFakeCbufDst), reinterpret_cast<__ubuf__ uint16_t*>(ubBuf), 2, 8, 1, 1);

    // ctrl register is saved before the copy and restored afterwards
    EXPECT_EQ(g_atomicNoneCnt, 1);
    EXPECT_EQ(g_setCtrlCnt, 1);
    EXPECT_EQ(g_lastSetCtrl, static_cast<uint64_t>(kCtrlValue));

    EXPECT_EQ(g_lastLdU8Offset, COMPATIBLE_COREID_MAP_REGION_OFFSET + sizeof(CompatibleCoreIdInfo));
    EXPECT_EQ(g_lastLdU32Offset, kTailOffset);

    // both the direct L1 copy and the GM payload mirror of the ubuf data are issued
    EXPECT_EQ(g_ub2l1Cnt, 1);
    EXPECT_EQ(g_lastUb2L1BlockCount, 2U);
    EXPECT_EQ(g_lastUb2L1BlockLen, 8U);
    EXPECT_EQ(g_ub2gmCnt, 1);
    auto* payload = ws + COMPATIBLE_L1_REGION_OFFSET + kOppositeCoreId * COMPATIBLE_L1_SLOT_SIZE + kFakeCbufDst;
    EXPECT_EQ(g_lastUb2GmDst, payload);

    const auto& message = Metadata(3);
    EXPECT_EQ(message.srcGmAddr, reinterpret_cast<uint64_t>(payload));
    EXPECT_EQ(message.dstL1Addr, kFakeCbufDst);
    EXPECT_EQ(message.srcBlockId, 0U);
    EXPECT_EQ(message.dstBlockId, 1U);
    EXPECT_EQ(message.blockCount, 2U);
    EXPECT_EQ(message.blockLen, 8U);
    EXPECT_EQ(message.srcGap, 1U);
    EXPECT_EQ(message.dstGap, 1U);
    EXPECT_EQ(message.flag, 1U);
    EXPECT_EQ(*reinterpret_cast<uint32_t*>(ws + kTailOffset), (3 + 1) % COMPATIBLE_METADATA_QUEUE_DEPTH);
    GlobalMockObject::verify();
}

TEST_F(TestCopyUbufToCbufCompatible, AivCompatibleKeepsWideBlockIdx)
{
    // blockIdx was widened to uint16_t: a value above UINT8_MAX must not be truncated
    // when written to the metadata srcBlockId field (300 instead of 44)
    InstallStubs(300, 0);
    uint16_t ubBuf[64] = {0};
    CopyUbufToCbuf<uint16_t>(
        reinterpret_cast<__cbuf__ uint16_t*>(kFakeCbufDst), reinterpret_cast<__ubuf__ uint16_t*>(ubBuf), 1, 4, 0, 0);

    EXPECT_EQ(Metadata(0).srcBlockId, 300U);
    EXPECT_EQ(Metadata(0).dstBlockId, 301U);
    EXPECT_EQ(g_lastLdU8Offset, COMPATIBLE_COREID_MAP_REGION_OFFSET + 301 * sizeof(CompatibleCoreIdInfo));
    EXPECT_EQ(g_setCtrlCnt, 1);
    GlobalMockObject::verify();
}

TEST_F(TestCopyUbufToCbufCompatible, AivNotCompatibleCallsCopyDirectly)
{
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(false));
    MOCKER_CPP(copy_ubuf_to_cbuf, void(__cbuf__ void*, __ubuf__ void*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t))
        .stubs()
        .will(invoke(StubCopyUbufToCbuf));
    MOCKER_CPP(st_dev, void(uint16_t, __gm__ uint16_t*, int16_t)).times(0);
    MOCKER_CPP(st_dev, void(uint32_t, __gm__ uint32_t*, int16_t)).times(0);
    MOCKER_CPP(st_dev, void(uint64_t, __gm__ uint64_t*, int16_t)).times(0);
    MOCKER_CPP(get_ctrl, int64_t(void)).times(0);
    MOCKER_CPP(set_ctrl, void(uint64_t)).times(0);
    MOCKER_CPP(set_atomic_none).times(0);

    uint16_t ubBuf[64] = {0};
    CopyUbufToCbuf<uint16_t>(
        reinterpret_cast<__cbuf__ uint16_t*>(kFakeCbufDst), reinterpret_cast<__ubuf__ uint16_t*>(ubBuf), 2, 8, 1, 1);

    // non-compatible mode keeps the direct copy path without touching ctrl/atomic state
    EXPECT_EQ(g_ub2l1Cnt, 1);
    EXPECT_EQ(g_setCtrlCnt, 0);
    EXPECT_EQ(g_atomicNoneCnt, 0);
    EXPECT_EQ(g_ub2gmCnt, 0);
    GlobalMockObject::verify();
}
} // namespace AscendC
