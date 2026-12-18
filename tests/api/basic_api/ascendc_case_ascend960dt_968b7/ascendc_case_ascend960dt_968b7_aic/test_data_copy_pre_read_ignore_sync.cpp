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
#include "mockcpp/mockcpp.hpp"
#include "kernel_operator.h"

using namespace AscendC;

namespace {
constexpr uint32_t DATA_SIZE = 128;
constexpr uint32_t BLOCK_LEN = 32;
constexpr uint16_t N_VALUE = 32;
constexpr uint16_t D_VALUE = 32;
constexpr uint16_t ND_NUM = 1;
constexpr uint16_t MATRIX_STRIDE = 0;
constexpr uint16_t NZ_C0_STRIDE = 32;
constexpr uint16_t NZ_N_STRIDE = 1;

template <typename T>
Nd2NzParams BuildNd2NzParams()
{
    Nd2NzParams params;
    params.ndNum = ND_NUM;
    params.nValue = N_VALUE;
    params.dValue = D_VALUE;
    params.srcNdMatrixStride = MATRIX_STRIDE;
    params.srcDValue = D_VALUE;
    params.dstNzC0Stride = NZ_C0_STRIDE;
    params.dstNzNStride = NZ_N_STRIDE;
    params.dstNzMatrixStride = MATRIX_STRIDE;
    return params;
}

template <typename T>
Dn2NzParams BuildDn2NzParams()
{
    Dn2NzParams params;
    params.dnNum = ND_NUM;
    params.nValue = N_VALUE;
    params.dValue = D_VALUE;
    params.srcDnMatrixStride = MATRIX_STRIDE;
    params.srcDValue = D_VALUE;
    params.dstNzC0Stride = NZ_C0_STRIDE;
    params.dstNzNStride = NZ_N_STRIDE;
    params.dstNzMatrixStride = MATRIX_STRIDE;
    return params;
}

struct PreReadIgnoreSyncParam {
    bool enablePreReadIgnoreSync;
};
} // namespace

class DataCopyPreReadIgnoreSyncSuite : public testing::Test,
                                       public testing::WithParamInterface<PreReadIgnoreSyncParam> {
protected:
    void SetUp() override
    {
        SetGCoreType(1);
        BufIdTracker::GetInstance().Reset();
    }
    void TearDown() override
    {
        GlobalMockObject::verify();
        SetGCoreType(0);
    }
};

INSTANTIATE_TEST_CASE_P(
    TEST_DATA_COPY_PRE_READ_IGNORE_SYNC, DataCopyPreReadIgnoreSyncSuite,
    ::testing::Values(PreReadIgnoreSyncParam{false}, PreReadIgnoreSyncParam{true}));

// DataCopy(LocalTensor<L1>, GlobalTensor, DataCopyParams, enablePreReadIgnoreSync)
TEST_P(DataCopyPreReadIgnoreSyncSuite, DataCopyGm2L1DataCopyParamsForwardPreReadFlag)
{
    auto param = GetParam();
    uint8_t srcGm[DATA_SIZE] = {0};
    bool actualFlag = false;

    using ImplPtr = void (*)(uint16_t*, uint16_t*, const DataCopyParams&, uint8_t, bool);
    ImplPtr implAddr = &DataCopyGM2L1Impl<uint16_t>;
    MOCKER(implAddr, ImplPtr).stubs().with(any(), any(), any(), any(), spy(actualFlag));

    TPipe tpipe;
    GlobalTensor<uint16_t> srcGlobal;
    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ uint16_t*>(srcGm), DATA_SIZE / sizeof(uint16_t));

    TBuf<TPosition::A1> tbuf;
    tpipe.InitBuffer(tbuf, DATA_SIZE);
    LocalTensor<uint16_t> dstLocal = tbuf.Get<uint16_t>();

    DataCopyParams copyParams{1, BLOCK_LEN, 0, 0};
    DataCopy(dstLocal, srcGlobal, copyParams, param.enablePreReadIgnoreSync);

    EXPECT_EQ(param.enablePreReadIgnoreSync, actualFlag);
}

// DataCopy(LocalTensor<L1>, GlobalTensor, Nd2NzParams, enablePreReadIgnoreSync)
TEST_P(DataCopyPreReadIgnoreSyncSuite, DataCopyGm2L1Nd2NzParamsForwardPreReadFlag)
{
    auto param = GetParam();
    uint8_t srcGm[DATA_SIZE] = {0};
    bool actualFlag = false;

    using ImplPtr = void (*)(uint16_t*, uint16_t*, const Nd2NzParams&, uint8_t, bool);
    ImplPtr implAddr = &DataCopyGM2L1ND2NZImpl<uint16_t, false>;
    MOCKER(implAddr, ImplPtr).stubs().with(any(), any(), any(), any(), spy(actualFlag));

    TPipe tpipe;
    GlobalTensor<uint16_t> srcGlobal;
    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ uint16_t*>(srcGm), DATA_SIZE / sizeof(uint16_t));

    TBuf<TPosition::A1> tbuf;
    tpipe.InitBuffer(tbuf, DATA_SIZE);
    LocalTensor<uint16_t> dstLocal = tbuf.Get<uint16_t>();

    Nd2NzParams nd2NzParams = BuildNd2NzParams<uint16_t>();
    DataCopy(dstLocal, srcGlobal, nd2NzParams, param.enablePreReadIgnoreSync);

    EXPECT_EQ(param.enablePreReadIgnoreSync, actualFlag);
}

// DataCopy(LocalTensor<L1>, GlobalTensor, Dn2NzParams, enablePreReadIgnoreSync)
TEST_P(DataCopyPreReadIgnoreSyncSuite, DataCopyGm2L1Dn2NzParamsForwardPreReadFlag)
{
    auto param = GetParam();
    uint8_t srcGm[DATA_SIZE] = {0};
    bool actualFlag = false;

    using ImplPtr = void (*)(uint16_t*, uint16_t*, const Dn2NzParams&, bool, uint8_t, bool);
    ImplPtr implAddr = &DataCopyGM2L1DN2NZImpl<uint16_t>;
    MOCKER(implAddr, ImplPtr).stubs().with(any(), any(), any(), any(), any(), spy(actualFlag));

    TPipe tpipe;
    GlobalTensor<uint16_t> srcGlobal;
    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ uint16_t*>(srcGm), DATA_SIZE / sizeof(uint16_t));

    TBuf<TPosition::A1> tbuf;
    tpipe.InitBuffer(tbuf, DATA_SIZE);
    LocalTensor<uint16_t> dstLocal = tbuf.Get<uint16_t>();

    Dn2NzParams dn2NzParams = BuildDn2NzParams<uint16_t>();
    DataCopy(dstLocal, srcGlobal, dn2NzParams, param.enablePreReadIgnoreSync);

    EXPECT_EQ(param.enablePreReadIgnoreSync, actualFlag);
}

// DataCopyPad(LocalTensor<L1>, GlobalTensor, DataCopyParams, DataCopyPadParams, enablePreReadIgnoreSync)
TEST_P(DataCopyPreReadIgnoreSyncSuite, DataCopyPadGm2L1DataCopyParamsForwardPreReadFlag)
{
    auto param = GetParam();
    uint8_t srcGm[DATA_SIZE] = {0};
    bool actualFlag = false;

    using ImplPtr = void (*)(uint16_t*, uint16_t*, const DataCopyParams&, const DataCopyPadParams&, uint8_t, bool);
    ImplPtr implAddr = &DataCopyPadGm2L1Impl<uint16_t, PaddingMode::Normal>;
    MOCKER(implAddr, ImplPtr).stubs().with(any(), any(), any(), any(), any(), spy(actualFlag));

    TPipe tpipe;
    GlobalTensor<uint16_t> srcGlobal;
    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ uint16_t*>(srcGm), DATA_SIZE / sizeof(uint16_t));

    TBuf<TPosition::A1> tbuf;
    tpipe.InitBuffer(tbuf, DATA_SIZE);
    LocalTensor<uint16_t> dstLocal = tbuf.Get<uint16_t>();

    DataCopyParams copyParams{1, BLOCK_LEN, 0, 0};
    DataCopyPadParams padParams{false, 0, 0, 0};
    DataCopyPad(dstLocal, srcGlobal, copyParams, padParams, param.enablePreReadIgnoreSync);

    EXPECT_EQ(param.enablePreReadIgnoreSync, actualFlag);
}

// DataCopyPad(LocalTensor<L1>, GlobalTensor, DataCopyExtParams, DataCopyPadExtParams, enablePreReadIgnoreSync)
TEST_P(DataCopyPreReadIgnoreSyncSuite, DataCopyPadGm2L1DataCopyExtParamsForwardPreReadFlag)
{
    auto param = GetParam();
    uint8_t srcGm[DATA_SIZE] = {0};
    bool actualFlag = false;

    using ImplPtr =
        void (*)(uint16_t*, uint16_t*, const DataCopyExtParams&, const DataCopyPadExtParams<uint16_t>&, uint8_t, bool);
    ImplPtr implAddr = &DataCopyPadGm2L1Impl<uint16_t, PaddingMode::Normal>;
    MOCKER(implAddr, ImplPtr).stubs().with(any(), any(), any(), any(), any(), spy(actualFlag));

    TPipe tpipe;
    GlobalTensor<uint16_t> srcGlobal;
    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ uint16_t*>(srcGm), DATA_SIZE / sizeof(uint16_t));

    TBuf<TPosition::A1> tbuf;
    tpipe.InitBuffer(tbuf, DATA_SIZE);
    LocalTensor<uint16_t> dstLocal = tbuf.Get<uint16_t>();

    DataCopyExtParams extParams{1, BLOCK_LEN * sizeof(uint16_t), 0, 0, 0};
    DataCopyPadExtParams<uint16_t> padParams{false, 0, 0, 0};
    DataCopyPad(dstLocal, srcGlobal, extParams, padParams, param.enablePreReadIgnoreSync);

    EXPECT_EQ(param.enablePreReadIgnoreSync, actualFlag);
}

// DataCopy(LocalTensor<L1>, GlobalTensor, count, enablePreReadIgnoreSync) forwards via DataCopyParams path
TEST_P(DataCopyPreReadIgnoreSyncSuite, DataCopyGm2L1CountForwardPreReadFlag)
{
    auto param = GetParam();
    uint8_t srcGm[DATA_SIZE] = {0};
    bool actualFlag = false;

    using ImplPtr = void (*)(uint16_t*, uint16_t*, const DataCopyParams&, uint8_t, bool);
    ImplPtr implAddr = &DataCopyGM2L1Impl<uint16_t>;
    MOCKER(implAddr, ImplPtr).stubs().with(any(), any(), any(), any(), spy(actualFlag));

    TPipe tpipe;
    GlobalTensor<uint16_t> srcGlobal;
    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ uint16_t*>(srcGm), DATA_SIZE / sizeof(uint16_t));

    TBuf<TPosition::A1> tbuf;
    tpipe.InitBuffer(tbuf, DATA_SIZE);
    LocalTensor<uint16_t> dstLocal = tbuf.Get<uint16_t>();

    DataCopy(dstLocal, srcGlobal, DATA_SIZE / sizeof(uint16_t), param.enablePreReadIgnoreSync);

    EXPECT_EQ(param.enablePreReadIgnoreSync, actualFlag);
}
