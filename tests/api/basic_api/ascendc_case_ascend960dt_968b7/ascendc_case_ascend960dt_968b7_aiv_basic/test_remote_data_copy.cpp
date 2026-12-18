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
#include "mockcpp/mockcpp.hpp"

using namespace std;
using namespace AscendC;

struct TestRemoteDataCopyParams {
    uint32_t dataSize;
    uint32_t typeSize;
    void (*cal_func)(uint8_t*, uint8_t*, int32_t);
};

class TestRemoteDataCopySuite : public testing::Test, public testing::WithParamInterface<TestRemoteDataCopyParams> {
protected:
    void SetUp() { SetGCoreType(2); }
    void TearDown() { SetGCoreType(0); }
};

template <typename T>
void MainRemoteDataCopyKernel(__gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ dstGm, int32_t dataSize)
{
    TPipe tpipe;
    GlobalTensor<T> srcGlobal;
    GlobalTensor<T> dstGlobal;

    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(srcGm), dataSize);
    dstGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(dstGm), dataSize);

    LocalTensor<T> inputLocal;
    TBuffAddr tbuf;
    tbuf.logicPos = static_cast<uint8_t>(TPosition::VECCALC);
    inputLocal.SetAddr(tbuf);
    inputLocal.InitBuffer(0, dataSize);

    DataCopyExtParams dataCopyParams{1, dataSize * sizeof(T), 0, 0, 0};
    RemoteDataCopyParams remoteParams(true, WritePacketSize::NORMAL, RemoteBufferPage::SIZE_16K_BYTES, true);
    RemoteDataCopy(dstGlobal, inputLocal, dataCopyParams, remoteParams);
}

template <typename T>
void MainRemoteDataCopyLevel2Kernel(
    __gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ dstGm, int32_t dataSize)
{
    TPipe tpipe;
    GlobalTensor<T> srcGlobal;
    GlobalTensor<T> dstGlobal;

    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(srcGm), dataSize);
    dstGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(dstGm), dataSize);

    LocalTensor<T> inputLocal;
    TBuffAddr tbuf;
    tbuf.logicPos = static_cast<uint8_t>(TPosition::VECCALC);
    inputLocal.SetAddr(tbuf);
    inputLocal.InitBuffer(0, dataSize);

    RemoteDataCopyParams remoteParams(true, WritePacketSize::NORMAL, RemoteBufferPage::SIZE_16K_BYTES, true);
    RemoteDataCopy(dstGlobal, inputLocal, dataSize, remoteParams);
}

INSTANTIATE_TEST_CASE_P(
    TEST_REMOTE_DATA_COPY, TestRemoteDataCopySuite,
    ::testing::Values(
        TestRemoteDataCopyParams{64, 4, MainRemoteDataCopyKernel<int32_t>},
        TestRemoteDataCopyParams{64, 2, MainRemoteDataCopyKernel<half>},
        TestRemoteDataCopyParams{64, 4, MainRemoteDataCopyKernel<float>},
        TestRemoteDataCopyParams{64, 2, MainRemoteDataCopyKernel<int16_t>},
        TestRemoteDataCopyParams{64, 1, MainRemoteDataCopyKernel<int8_t>},
        TestRemoteDataCopyParams{64, 1, MainRemoteDataCopyKernel<uint8_t>}));

TEST_P(TestRemoteDataCopySuite, TestRemoteDataCopyCases)
{
    auto param = GetParam();
    uint8_t srcGm[param.dataSize * param.typeSize];
    uint8_t dstGm[param.dataSize * param.typeSize];
    param.cal_func(srcGm, dstGm, param.dataSize);
}

class TestRemoteDataCopyAicSuite : public ::testing::Test {
protected:
    void SetUp() { SetGCoreType(1); }
    void TearDown() { SetGCoreType(0); }
};

TEST_F(TestRemoteDataCopyAicSuite, testCaseRemoteDataCopyOnAicNoop)
{
    TPipe tpipe;
    GlobalTensor<int32_t> dstGlobal;
    LocalTensor<int32_t> inputLocal;
    TBuffAddr tbuf;
    tbuf.logicPos = static_cast<uint8_t>(TPosition::VECCALC);
    inputLocal.SetAddr(tbuf);
    inputLocal.InitBuffer(0, 64);

    DataCopyExtParams dataCopyParams{1, 64 * sizeof(int32_t), 0, 0, 0};
    RemoteDataCopyParams remoteParams(true, WritePacketSize::NORMAL, RemoteBufferPage::SIZE_16K_BYTES, true);
    RemoteDataCopy(dstGlobal, inputLocal, dataCopyParams, remoteParams);
    RemoteDataCopy(dstGlobal, inputLocal, 64, remoteParams);
}

class TestRemoteDataCopyStubSuite : public ::testing::Test {
protected:
    void SetUp() { SetGCoreType(2); }
    void TearDown()
    {
        GlobalMockObject::verify();
        SetGCoreType(0);
    }
};

void copy_ubuf_to_gm_align_v2_RemoteStub(
    __gm__ void* dst, __ubuf__ void* src, uint8_t sid, uint32_t burstNum, uint32_t burstLen, bool rswCtrl,
    bool rswPacketCtrl, uint8_t rswBuffsetSize, uint8_t l2CacheCtl, uint64_t burstDstStride, uint32_t burstSrcStride,
    bool nonEodCtrl)
{
    (void)dst;
    (void)src;
    (void)sid;
    (void)burstNum;
    (void)burstLen;
    (void)rswCtrl;
    (void)rswPacketCtrl;
    (void)rswBuffsetSize;
    (void)l2CacheCtl;
    (void)burstDstStride;
    (void)burstSrcStride;
    (void)nonEodCtrl;
}

TEST_F(TestRemoteDataCopyStubSuite, testCaseRemoteDataCopyLevel0Succ)
{
    constexpr uint32_t dataSize = 64;
    uint8_t srcGm[dataSize * sizeof(int32_t)] = {0};
    uint8_t dstGm[dataSize * sizeof(int32_t)] = {0};

    MOCKER(
        copy_ubuf_to_gm_align_v2, void (*)(
                                      __gm__ void*, __ubuf__ void*, uint8_t, uint32_t, uint32_t, bool, bool, uint8_t,
                                      uint8_t, uint64_t, uint32_t, bool))
        .times(1)
        .will(invoke(copy_ubuf_to_gm_align_v2_RemoteStub));
    MainRemoteDataCopyKernel<int32_t>(srcGm, dstGm, dataSize);
}

TEST_F(TestRemoteDataCopyStubSuite, testCaseRemoteDataCopyLevel2Succ)
{
    constexpr uint32_t dataSize = 64;
    uint8_t srcGm[dataSize * sizeof(int32_t)] = {0};
    uint8_t dstGm[dataSize * sizeof(int32_t)] = {0};

    MOCKER(
        copy_ubuf_to_gm_align_v2, void (*)(
                                      __gm__ void*, __ubuf__ void*, uint8_t, uint32_t, uint32_t, bool, bool, uint8_t,
                                      uint8_t, uint64_t, uint32_t, bool))
        .times(1)
        .will(invoke(copy_ubuf_to_gm_align_v2_RemoteStub));
    MainRemoteDataCopyLevel2Kernel<int32_t>(srcGm, dstGm, dataSize);
}
