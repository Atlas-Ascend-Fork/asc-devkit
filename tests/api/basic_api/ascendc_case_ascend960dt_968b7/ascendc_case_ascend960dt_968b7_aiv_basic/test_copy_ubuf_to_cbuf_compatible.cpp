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
#include "securec.h"
#include <utility>
#include <vector>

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
std::vector<std::pair<uint32_t, int64_t>> g_stU32; // (value, dst - ws)
std::vector<std::pair<uint64_t, int64_t>> g_stU64; // (value, dst - ws)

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
    return *src;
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

void StubStDevU32(uint32_t value, __gm__ uint32_t* dst, int16_t offset)
{
    (void)offset;
    g_stU32.emplace_back(value, reinterpret_cast<uint8_t*>(dst) - reinterpret_cast<uint8_t*>(g_wsBuf));
}

void StubStDevU64(uint64_t value, __gm__ uint64_t* dst, int16_t offset)
{
    (void)offset;
    g_stU64.emplace_back(value, reinterpret_cast<uint8_t*>(dst) - reinterpret_cast<uint8_t*>(g_wsBuf));
}

void StubNoop3(pipe_t, pipe_t, event_t) {}

bool HasStU32(uint32_t value, int64_t offset)
{
    for (const auto& item : g_stU32) {
        if (item.first == value && item.second == offset) {
            return true;
        }
    }
    return false;
}

bool HasStU64(uint64_t value, int64_t offset)
{
    for (const auto& item : g_stU64) {
        if (item.first == value && item.second == offset) {
            return true;
        }
    }
    return false;
}
} // namespace

// Cover the compatible-mode (IsCompatibleTo3510() == true) AIV path of
// CopyUbufToCbufCompatibleImpl, where the ctrl register is saved/restored around the
// copy (get_ctrl / set_atomic_none / set_ctrl) and blockIdx was widened to uint16_t for
// Ascend960DT. All COMPATIBLE_* offsets collapse to the workspace base in host UT
// (compile-only placeholders), so:
//   - the coreid map byte of block B lives at ws + B * sizeof(CompatibleCoreIdInfo);
//   - the metadata message slots and the head/tail slots all alias the workspace base,
//     with the tail slot at ws + 4 (second uint32_t) and the message fields laid out
//     per CompatibleMetaDataMessage at ws + 0/8/16/20/24/28/32/36/40.
class TestCopyUbufToCbufCompatible : public testing::Test {
protected:
    static constexpr uint32_t kWsSize = 64 * 1024;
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
        g_stU32.clear();
        g_stU64.clear();
        ws = new uint8_t[kWsSize];
        (void)memset_s(ws, kWsSize, 0, kWsSize);
        // seed the coreid map: cube id first, vector id second per block
        for (uint32_t block = 0; block < 8; block++) {
            ws[2 * block] = static_cast<uint8_t>(0x10 + block);     // cube id
            ws[2 * block + 1] = static_cast<uint8_t>(0x20 + block); // vector id
        }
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
        MOCKER_CPP(st_dev, void(uint32_t, __gm__ uint32_t*, int16_t)).stubs().will(invoke(StubStDevU32));
        MOCKER_CPP(st_dev, void(uint64_t, __gm__ uint64_t*, int16_t)).stubs().will(invoke(StubStDevU64));
        MOCKER_CPP(set_flag, void(pipe_t, pipe_t, event_t)).stubs().will(invoke(StubNoop3));
        MOCKER_CPP(wait_flag, void(pipe_t, pipe_t, event_t)).stubs().will(invoke(StubNoop3));
        MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(true));
    }
};

TEST_F(TestCopyUbufToCbufCompatible, AivCompatibleRollsBackCtrlAndWritesMetadata)
{
    InstallStubs(0, 3);
    uint16_t ubBuf[64] = {0};
    CopyUbufToCbuf<uint16_t>(
        reinterpret_cast<__cbuf__ uint16_t*>(kFakeCbufDst), reinterpret_cast<__ubuf__ uint16_t*>(ubBuf), 2, 8, 1, 1);

    // ctrl register is saved before the copy and restored afterwards
    EXPECT_EQ(g_atomicNoneCnt, 1);
    EXPECT_EQ(g_setCtrlCnt, 1);
    EXPECT_EQ(g_lastSetCtrl, static_cast<uint64_t>(kCtrlValue));

    // opposite block 1's cube id byte lives at ws + 2; its tail slot at ws + 4
    EXPECT_EQ(g_lastLdU8Offset, 2);
    EXPECT_EQ(g_lastLdU32Offset, 4);

    // both the direct L1 copy and the GM payload mirror of the ubuf data are issued
    EXPECT_EQ(g_ub2l1Cnt, 1);
    EXPECT_EQ(g_lastUb2L1BlockCount, 2U);
    EXPECT_EQ(g_lastUb2L1BlockLen, 8U);
    EXPECT_EQ(g_ub2gmCnt, 1);
    EXPECT_EQ(reinterpret_cast<uint64_t>(g_lastUb2GmDst), reinterpret_cast<uint64_t>(ws) + kFakeCbufDst);

    // metadata message fields (all slots alias the workspace base)
    EXPECT_TRUE((HasStU64(reinterpret_cast<uint64_t>(ws) + kFakeCbufDst, 0))); // srcGmAddr = payloadSlot
    EXPECT_TRUE((HasStU64(kFakeCbufDst, 8)));                                  // dstL1Addr
    EXPECT_TRUE((HasStU32(0, 16)));                                            // srcBlockId = blockIdx
    EXPECT_TRUE((HasStU32(1, 20)));                                            // dstBlockId = opposite
    EXPECT_TRUE((HasStU32(2, 24)));                                            // blockCount
    EXPECT_TRUE((HasStU32(8, 28)));                                            // blockLen
    EXPECT_TRUE((HasStU32(1, 32)));                                            // srcGap
    EXPECT_TRUE((HasStU32(1, 36)));                                            // dstGap
    EXPECT_TRUE((HasStU32(1, 40)));                                            // flag
    // tail is advanced modulo the queue depth
    EXPECT_TRUE((HasStU32((3 + 1) % 64, 4)));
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

    EXPECT_TRUE((HasStU32(300, 16))); // srcBlockId keeps the full uint16_t range
    EXPECT_TRUE((HasStU32(301, 20)));
    // coreid map byte of the opposite block is read at ws + 45 * sizeof(CompatibleCoreIdInfo)
    EXPECT_EQ(g_lastLdU8Offset, 602);
    EXPECT_EQ(g_setCtrlCnt, 1);
    GlobalMockObject::verify();
}

TEST_F(TestCopyUbufToCbufCompatible, AivNotCompatibleCallsCopyDirectly)
{
    MOCKER_CPP(IsCompatibleTo3510).stubs().will(returnValue(false));
    MOCKER_CPP(copy_ubuf_to_cbuf, void(__cbuf__ void*, __ubuf__ void*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t))
        .stubs()
        .will(invoke(StubCopyUbufToCbuf));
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
    EXPECT_TRUE(g_stU32.empty());
    EXPECT_TRUE(g_stU64.empty());
    GlobalMockObject::verify();
}
} // namespace AscendC
