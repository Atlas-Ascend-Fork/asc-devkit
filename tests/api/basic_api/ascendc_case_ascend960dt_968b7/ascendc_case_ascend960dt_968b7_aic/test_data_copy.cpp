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
#include "kernel_operator.h"
#include "mockcpp/mockcpp.hpp"
// #include "api_check/kernel_cpu_check.h"

using namespace std;
using namespace AscendC;

struct TestDataCopyParams {
    uint32_t dataSize;
    uint32_t typeSize;
    void (*cal_func)(uint8_t*, uint8_t*, int32_t);
};

class TestDataCopySuite : public testing::Test, public testing::WithParamInterface<TestDataCopyParams> {
protected:
    void SetUp()
    {
        SetGCoreType(1);
        BufIdTracker::GetInstance().Reset();
    }
    void TearDown() { SetGCoreType(0); }
};

template <typename T>
void MainDataCopyKernel(__gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ dstGm, __gm__ int32_t dataSize)
{
    TPipe tpipe;
    GlobalTensor<T> srcGlobal;
    GlobalTensor<T> dstGlobal;

    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(srcGm), dataSize);
    dstGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(dstGm), dataSize);

    GlobalTensor<half> testGlobal;
    testGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ half*>(dstGm), dataSize);

    TSCM<TPosition::GM> tque;
    tpipe.InitBuffer(tque, 1, 4096);
    Nd2NzParams intriParams;
    intriParams.ndNum = 1;
    intriParams.nValue = 32;
    intriParams.dValue = 32;
    intriParams.srcNdMatrixStride = 0;
    intriParams.srcDValue = 32;
    intriParams.dstNzC0Stride = 32;
    intriParams.dstNzNStride = 1;
    intriParams.dstNzMatrixStride = 0;

    LocalTensor<T> inputLocal = tque.AllocTensor<T>();
    DataCopy(inputLocal, srcGlobal, intriParams);
    tque.EnQue(inputLocal);
    LocalTensor<T> outputLocal = tque.DeQue<T>();
    tque.FreeTensor(outputLocal);
}

template <typename T>
void MainDataCopyKernelFixpipe(
    __gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ dstGm, __gm__ int32_t dataSize)
{
    TPipe tpipe;
    GlobalTensor<T> srcGlobal;
    GlobalTensor<T> dstGlobal;

    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(srcGm), dataSize);
    dstGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(dstGm), dataSize);

    TBuf<TPosition::C1> tbufL1;
    tpipe.InitBuffer(tbufL1, dataSize * sizeof(uint64_t));
    LocalTensor<uint64_t> l1Local = tbufL1.Get<uint64_t>();

    TBuf<TPosition::C2PIPE2GM> tbufDeq;
    tpipe.InitBuffer(tbufDeq, dataSize * sizeof(uint64_t));
    LocalTensor<uint64_t> deqLocal = tbufDeq.Get<uint64_t>();

    TBuf<TPosition::CO1> tbuf;
    tpipe.InitBuffer(tbuf, dataSize * sizeof(T));
    LocalTensor<float> inputLocal = tbuf.Get<float>();

    DataCopyParams dataCopyParams(1, 2, 0, 0);
    DataCopy(deqLocal, l1Local, dataCopyParams);
    SetFixPipeConfig(deqLocal);
    DataCopyCO12DstParams intriParams(4, 4, 0, 0, QuantMode_t::VDEQF16, static_cast<uint8_t>(0), 0, 0);
    DataCopy(dstGlobal, inputLocal, intriParams);
    DataCopyCO12DstParams intriParams2(4, 4, 0, 0, QuantMode_t::VDEQF16, static_cast<uint8_t>(0), 1, 0);
    DataCopy(dstGlobal, inputLocal, intriParams2);
}

template <typename T>
void MainDataCopyDn2nzKernel(
    __gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ dstGm, __gm__ int32_t dataSize)
{
    TPipe tpipe;
    GlobalTensor<T> srcGlobal;
    GlobalTensor<T> dstGlobal;

    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(srcGm), dataSize);
    dstGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(dstGm), dataSize);

    GlobalTensor<half> testGlobal;
    testGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ half*>(dstGm), dataSize);

    TBuf<TPosition::A1> tbuf1;
    tpipe.InitBuffer(tbuf1, 2048);

    LocalTensor<T> inputLocal = tbuf1.Get<T>();
    Dn2NzParams intriParams1;
    intriParams1.dnNum = 1;
    intriParams1.nValue = 32;
    intriParams1.dValue = 32;
    intriParams1.srcDnMatrixStride = 0;
    intriParams1.srcDValue = 32;
    intriParams1.dstNzC0Stride = 32;
    intriParams1.dstNzNStride = 1;
    intriParams1.dstNzMatrixStride = 0;
    DataCopy(inputLocal, srcGlobal, intriParams1);
}

template <typename T>
void main_tensortrait_data_copy_kernel(
    __gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ dstGm, __gm__ int32_t dataSize)
{
    TPipe tpipe;
    GlobalTensor<TensorTrait<T>> srcGlobal;
    GlobalTensor<TensorTrait<T>> dstGlobal;

    GlobalTensor<TensorTrait<T>> disableCacheGlobal;
    disableCacheGlobal.SetL2CacheHint(AscendC::CacheMode::CACHE_MODE_DISABLE);
    disableCacheGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(dstGm));

    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(srcGm), dataSize);
    dstGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(dstGm), dataSize);

    GlobalTensor<TensorTrait<half>> testGlobal;
    testGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ half*>(dstGm), dataSize);

    TSCM<TPosition::GM> tque;
    tpipe.InitBuffer(tque, 1, 4096);
    Nd2NzParams intriParams;
    intriParams.ndNum = 1;
    intriParams.nValue = 32;
    intriParams.dValue = 32;
    intriParams.srcNdMatrixStride = 0;
    intriParams.srcDValue = 32;
    intriParams.dstNzC0Stride = 32;
    intriParams.dstNzNStride = 1;
    intriParams.dstNzMatrixStride = 0;

    LocalTensor<TensorTrait<T>> inputLocal = tque.AllocTensor<TensorTrait<T>>();
    DataCopy(inputLocal, srcGlobal, intriParams);
    tque.EnQue(inputLocal);
    LocalTensor<TensorTrait<T>> outputLocal = tque.DeQue<TensorTrait<T>>();
    tque.FreeTensor(outputLocal);
}

template <typename T>
void main_tensortrait_data_copy_dn2nz_kernel(
    __gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ dstGm, __gm__ int32_t dataSize)
{
    TPipe tpipe;
    GlobalTensor<TensorTrait<T>> srcGlobal;
    GlobalTensor<TensorTrait<T>> dstGlobal;

    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(srcGm), dataSize);
    dstGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(dstGm), dataSize);

    GlobalTensor<TensorTrait<half>> testGlobal;
    testGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ half*>(dstGm), dataSize);

    TBuf<TPosition::A1> tbuf1;
    tpipe.InitBuffer(tbuf1, 2048);

    LocalTensor<TensorTrait<T>> inputLocal = tbuf1.Get<TensorTrait<T>>();
    Dn2NzParams intriParams1;
    intriParams1.dnNum = 1;
    intriParams1.nValue = 32;
    intriParams1.dValue = 32;
    intriParams1.srcDnMatrixStride = 0;
    intriParams1.srcDValue = 32;
    intriParams1.dstNzC0Stride = 32;
    intriParams1.dstNzNStride = 1;
    intriParams1.dstNzMatrixStride = 0;
    DataCopy(inputLocal, srcGlobal, intriParams1);
}

template <typename T>
void MainDataCopyL12BTKernel(
    __gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ dstGm, __gm__ int32_t dataSize)
{
    TPipe tpipe;
    TBuf<TPosition::C1> tbufL1;
    tpipe.InitBuffer(tbufL1, dataSize * sizeof(T));
    LocalTensor<T> l1Local = tbufL1.Get<T>();

    TBuf<TPosition::C2> tbufC2;
    tpipe.InitBuffer(tbufC2, dataSize * sizeof(T));
    LocalTensor<T> biasLocal = tbufC2.Get<T>();

    DataCopy(biasLocal, l1Local, dataSize);
}

template <typename T>
void MainDataCopyL12FBKernel(
    __gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ dstGm, __gm__ int32_t dataSize)
{
    TPipe tpipe;
    TBuf<TPosition::C1> tbufL1;
    tpipe.InitBuffer(tbufL1, dataSize * sizeof(T));
    LocalTensor<T> l1Local = tbufL1.Get<T>();

    TBuf<TPosition::C2PIPE2GM> tbufFB;
    tpipe.InitBuffer(tbufFB, dataSize * sizeof(T));
    LocalTensor<T> fbLocal = tbufFB.Get<T>();

    DataCopy(fbLocal, l1Local, dataSize);
}

template <typename T>
void main_tensortrait_data_copy_kernel_fixpipe(
    __gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ dstGm, __gm__ int32_t dataSize)
{
    TPipe tpipe;
    GlobalTensor<TensorTrait<T>> srcGlobal;
    GlobalTensor<TensorTrait<T>> dstGlobal;

    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(srcGm), dataSize);
    dstGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(dstGm), dataSize);

    TBuf<TPosition::C1> tbufL1;
    tpipe.InitBuffer(tbufL1, dataSize * sizeof(uint64_t));
    LocalTensor<TensorTrait<uint64_t>> l1Local = tbufL1.Get<TensorTrait<uint64_t>>();

    TBuf<TPosition::C2PIPE2GM> tbufDeq;
    tpipe.InitBuffer(tbufDeq, dataSize * sizeof(uint64_t));
    LocalTensor<TensorTrait<uint64_t>> deqLocal = tbufDeq.Get<TensorTrait<uint64_t>>();

    TBuf<TPosition::CO1> tbuf;
    tpipe.InitBuffer(tbuf, dataSize * sizeof(T));
    LocalTensor<TensorTrait<float>> inputLocal = tbuf.Get<TensorTrait<float>>();

    DataCopyParams dataCopyParams(1, 2, 0, 0);
    DataCopy(deqLocal, l1Local, dataCopyParams);
    SetFixPipeConfig(deqLocal);
    DataCopyCO12DstParams intriParams(4, 4, 0, 0, QuantMode_t::VDEQF16, static_cast<uint8_t>(0), 0, 0);
    DataCopy(dstGlobal, inputLocal, intriParams);
    DataCopyCO12DstParams intriParams2(4, 4, 0, 0, QuantMode_t::VDEQF16, static_cast<uint8_t>(0), 1, 0);
    DataCopy(dstGlobal, inputLocal, intriParams2);
}

template <typename T>
void MainDataCopyL0C2GMCacheModeKernel(
    __gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ dstGm, __gm__ int32_t dataSize)
{
    TPipe tpipe;
    GlobalTensor<T> srcGlobal;
    GlobalTensor<T> dstGlobal;

    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(srcGm), dataSize);
    dstGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(dstGm), dataSize);

    TBuf<TPosition::CO1> tbuf;
    tpipe.InitBuffer(tbuf, dataSize * sizeof(T));
    LocalTensor<T> inputLocal = tbuf.Get<T>();

    DataCopyCO12DstParams intriParams(16, 16, 0, 0, QuantMode_t::VDEQF16, static_cast<uint8_t>(0), 0, 0);
    DataCopy(dstGlobal, inputLocal, intriParams);
}

template <typename T>
void MainDataCopyL0C2GMCacheModeWithDisableCacheKernel(
    __gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ dstGm, __gm__ int32_t dataSize)
{
    TPipe tpipe;
    GlobalTensor<T> srcGlobal;
    GlobalTensor<T> dstGlobal;

    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(srcGm), dataSize);
    dstGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ T*>(dstGm), dataSize);
    dstGlobal.SetL2CacheHint(AscendC::CacheMode::CACHE_MODE_DISABLE);

    TBuf<TPosition::CO1> tbuf;
    tpipe.InitBuffer(tbuf, dataSize * sizeof(T));
    LocalTensor<T> inputLocal = tbuf.Get<T>();

    DataCopyCO12DstParams intriParams(16, 16, 0, 0, QuantMode_t::VDEQF16, static_cast<uint8_t>(0), 0, 0);
    DataCopy(dstGlobal, inputLocal, intriParams);
}

INSTANTIATE_TEST_CASE_P(
    TEST_DATA_COPY_AIC, TestDataCopySuite,
    ::testing::Values(
        TestDataCopyParams{64, 4, MainDataCopyKernel<int32_t>}, TestDataCopyParams{64, 4, MainDataCopyKernel<uint32_t>},
        TestDataCopyParams{64, 2, MainDataCopyKernel<int16_t>}, TestDataCopyParams{64, 2, MainDataCopyKernel<uint16_t>},
        TestDataCopyParams{64, 4, MainDataCopyKernel<float>}, TestDataCopyParams{64, 2, MainDataCopyKernel<half>},
        TestDataCopyParams{64, 1, MainDataCopyKernel<int8_t>}, TestDataCopyParams{64, 1, MainDataCopyKernel<uint8_t>},
        TestDataCopyParams{64, 4, MainDataCopyDn2nzKernel<float>},
        TestDataCopyParams{64, 2, MainDataCopyDn2nzKernel<half>},
        TestDataCopyParams{64, 1, MainDataCopyDn2nzKernel<int8_t>},
        TestDataCopyParams{64, 1, MainDataCopyDn2nzKernel<bfloat16_t>},
        TestDataCopyParams{64, 1, MainDataCopyDn2nzKernel<uint8_t>},
        TestDataCopyParams{64, 1, MainDataCopyDn2nzKernel<fp8_e4m3fn_t>},
        TestDataCopyParams{64, 1, MainDataCopyDn2nzKernel<fp8_e5m2_t>},
        TestDataCopyParams{64, 1, MainDataCopyDn2nzKernel<hifloat8_t>},
        TestDataCopyParams{64, 1, MainDataCopyDn2nzKernel<int16_t>},
        TestDataCopyParams{64, 1, MainDataCopyDn2nzKernel<uint16_t>},
        TestDataCopyParams{64, 1, MainDataCopyDn2nzKernel<int32_t>},
        TestDataCopyParams{64, 1, MainDataCopyDn2nzKernel<uint32_t>},
        TestDataCopyParams{256, 1, MainDataCopyKernelFixpipe<int8_t>},
        TestDataCopyParams{64, 4, main_tensortrait_data_copy_kernel<int32_t>},
        TestDataCopyParams{64, 4, main_tensortrait_data_copy_kernel<uint32_t>},
        TestDataCopyParams{64, 2, main_tensortrait_data_copy_kernel<int16_t>},
        TestDataCopyParams{64, 2, main_tensortrait_data_copy_kernel<uint16_t>},
        TestDataCopyParams{64, 4, main_tensortrait_data_copy_kernel<float>},
        TestDataCopyParams{64, 2, main_tensortrait_data_copy_kernel<half>},
        TestDataCopyParams{64, 1, main_tensortrait_data_copy_kernel<int8_t>},
        TestDataCopyParams{64, 1, main_tensortrait_data_copy_kernel<uint8_t>},
        TestDataCopyParams{64, 4, main_tensortrait_data_copy_dn2nz_kernel<float>},
        TestDataCopyParams{64, 2, main_tensortrait_data_copy_dn2nz_kernel<half>},
        TestDataCopyParams{64, 1, main_tensortrait_data_copy_dn2nz_kernel<int8_t>},
        TestDataCopyParams{64, 1, main_tensortrait_data_copy_dn2nz_kernel<bfloat16_t>},
        TestDataCopyParams{64, 1, main_tensortrait_data_copy_dn2nz_kernel<uint8_t>},
        TestDataCopyParams{64, 1, main_tensortrait_data_copy_dn2nz_kernel<fp8_e4m3fn_t>},
        TestDataCopyParams{64, 1, main_tensortrait_data_copy_dn2nz_kernel<fp8_e5m2_t>},
        TestDataCopyParams{64, 1, main_tensortrait_data_copy_dn2nz_kernel<hifloat8_t>},
        TestDataCopyParams{64, 1, main_tensortrait_data_copy_dn2nz_kernel<int16_t>},
        TestDataCopyParams{64, 1, main_tensortrait_data_copy_dn2nz_kernel<uint16_t>},
        TestDataCopyParams{64, 1, main_tensortrait_data_copy_dn2nz_kernel<int32_t>},
        TestDataCopyParams{64, 1, main_tensortrait_data_copy_dn2nz_kernel<uint32_t>},
        TestDataCopyParams{256, 1, main_tensortrait_data_copy_kernel_fixpipe<int8_t>},
        TestDataCopyParams{256, 4, MainDataCopyL0C2GMCacheModeKernel<float>},
        TestDataCopyParams{256, 4, MainDataCopyL0C2GMCacheModeWithDisableCacheKernel<float>},
        TestDataCopyParams{64, 4, MainDataCopyL12BTKernel<float>},
        TestDataCopyParams{64, 4, MainDataCopyL12BTKernel<int32_t>},
        TestDataCopyParams{64, 2, MainDataCopyL12BTKernel<half>},
        TestDataCopyParams{64, 2, MainDataCopyL12BTKernel<bfloat16_t>},
        TestDataCopyParams{64, 4, MainDataCopyL12FBKernel<float>},
        TestDataCopyParams{64, 4, MainDataCopyL12FBKernel<int32_t>},
        TestDataCopyParams{64, 2, MainDataCopyL12FBKernel<half>},
        TestDataCopyParams{128, 1, MainDataCopyL12FBKernel<int8_t>}));

TEST_P(TestDataCopySuite, TestDataCopyPadCases)
{
    auto param = GetParam();
    uint8_t srcGm[param.dataSize * param.typeSize];
    uint8_t dstGm[param.dataSize * param.typeSize];
    param.cal_func(srcGm, dstGm, param.dataSize);
}

namespace AscendC {
// T, U for gm->l1 nd2nz
template <typename T>
class KernelDataCopyGm2UBNd2Nz {
public:
    __aicore__ inline KernelDataCopyGm2UBNd2Nz() {}
    __aicore__ inline void Init(__gm__ uint8_t* dstGm, __gm__ uint8_t* srcGm, Nd2NzParams& intriParamsIn)
    {
        intriParams = intriParamsIn;
        srcGlobal.SetGlobalBuffer((__gm__ T*)srcGm);
        dstGlobal.SetGlobalBuffer((__gm__ T*)dstGm);
        pipe.InitBuffer(
            inQueueSrcUB, 1, (((intriParams.dValue * sizeof(T) - 1) / 32 + 1) * intriParams.dstNzC0Stride * 32));
        pipe.InitBuffer(
            inQueueSrcL1, 1, (((intriParams.dValue * sizeof(T) - 1) / 32 + 1) * intriParams.dstNzC0Stride * 32));
        pipe.InitBuffer(
            inQueueSrcVecOut, 1, (((intriParams.dValue * sizeof(T) - 1) / 32 + 1) * intriParams.dstNzC0Stride * 32));
    }
    __aicore__ inline void Process()
    {
        CopyIn();
        Compute();
        CopyOut();
    }

private:
    __aicore__ inline void CopyIn()
    {
        LocalTensor<T> srcLocal = inQueueSrcUB.AllocTensor<T>();
        LocalTensor<T> srcLocalL1 = inQueueSrcL1.AllocTensor<T>();

        DataCopy(srcLocal, srcGlobal, intriParams);

        DataCopyParams params(1, 2, 0, 0);
        DataCopy(srcLocalL1, srcLocal, params);
        inQueueSrcUB.EnQue(srcLocal);
    }
    __aicore__ inline void Compute() { ; }
    __aicore__ inline void CopyOut()
    {
        LocalTensor<T> dstLocal = inQueueSrcUB.DeQue<T>();
        LocalTensor<T> dstLocalVecOut = inQueueSrcVecOut.AllocTensor<T>();
        DataCopy(
            dstLocalVecOut, dstLocal,
            {1, (((intriParams.dValue * sizeof(T) - 1) / 32 + 1) * intriParams.dstNzC0Stride * 32) / 32, 0, 0});
        inQueueSrcVecOut.EnQue(dstLocalVecOut);
        inQueueSrcVecOut.DeQue<T>();
        DataCopy(
            dstGlobal, dstLocalVecOut,
            {1, (((intriParams.dValue * sizeof(T) - 1) / 32 + 1) * intriParams.dstNzC0Stride * 32) / 32, 0, 0});

        inQueueSrcVecOut.FreeTensor(dstLocalVecOut);
        inQueueSrcUB.FreeTensor(dstLocal);
    }

private:
    TPipe pipe;
    TQue<TPosition::VECIN, 1> inQueueSrcUB;
    TQue<TPosition::A1, 1> inQueueSrcL1;
    TQue<TPosition::VECOUT, 1> inQueueSrcVecOut;
    GlobalTensor<T> srcGlobal;
    GlobalTensor<T> dstGlobal;
    Nd2NzParams intriParams;
};
} // namespace AscendC

template <typename T>
__global__ __aicore__ void MainDataCopyGm2UBNd2Nz(
    __gm__ uint8_t* dstGm, __gm__ uint8_t* srcGm, Nd2NzParams& intriParams)
{
    KernelDataCopyGm2UBNd2Nz<T> op;
    op.Init(dstGm, srcGm, intriParams);
    op.Process();
}

struct DataCopyGm2UBNd2NzTestParams {
    int32_t typeSize;
    void (*cal_func)(uint8_t*, uint8_t*, Nd2NzParams&);
    Nd2NzParams intriParams;
};

class DataCopyGm2UBNd2NzTestsuite : public testing::Test,
                                    public testing::WithParamInterface<DataCopyGm2UBNd2NzTestParams> {
protected:
    void SetUp()
    {
        SetGCoreType(2);
        BufIdTracker::GetInstance().Reset();
    }
    void TearDown() { SetGCoreType(1); }
};

INSTANTIATE_TEST_CASE_P(
    TEST_OPEARATION_DATACOPYGM2UBND2NZ, DataCopyGm2UBNd2NzTestsuite,
    ::testing::Values(
        DataCopyGm2UBNd2NzTestParams{2, MainDataCopyGm2UBNd2Nz<half>, {2, 2, 13, 48, 16, 11, 2, 48}},
        DataCopyGm2UBNd2NzTestParams{4, MainDataCopyGm2UBNd2Nz<float>, {2, 2, 13, 48, 16, 11, 2, 40}}));

TEST_P(DataCopyGm2UBNd2NzTestsuite, DataCopyGm2UBNd2NzTestsuiteOpTestCase)
{
    auto param = GetParam();
    Nd2NzParams intriParams = param.intriParams;
    uint8_t srcGm[intriParams.ndNum * intriParams.srcNdMatrixStride * param.typeSize] = {0};
    uint8_t dstGm[((intriParams.dValue * param.typeSize - 1) / 32 + 1) * intriParams.dstNzC0Stride * 32] = {0};

    param.cal_func(dstGm, srcGm, intriParams);
    for (int32_t i = 0; i < (sizeof(dstGm) / sizeof(dstGm[0])); i++) {
        EXPECT_EQ(dstGm[i], 0x00);
    }
}

namespace AscendC {
// T, U for gm->l1 nd2nz
template <typename T>
class KernelDataCopyGm2L1 {
public:
    __aicore__ inline KernelDataCopyGm2L1() {}
    __aicore__ inline void Init(__gm__ uint8_t* dstGm, __gm__ uint8_t* srcGm, Nd2NzParams& intriParamsIn)
    {
        intriParams = intriParamsIn;
        srcGlobal.SetGlobalBuffer((__gm__ T*)srcGm);
        dstGlobal.SetGlobalBuffer((__gm__ T*)dstGm);
        pipe.InitBuffer(
            inQueueSrcL1, 1, (((intriParams.dValue * sizeof(T) - 1) / 32 + 1) * intriParams.dstNzC0Stride * 32));
    }
    __aicore__ inline void Process()
    {
        LocalTensor<T> srcLocal = inQueueSrcL1.AllocTensor<T>();
        DataCopyParams params(1, 128, 0, 0);
        DataCopyPadParams padParams;
        DataCopyPad(srcLocal, srcGlobal, params, padParams);

        DataCopyExtParams params2(1, 128, 0, 0, 0);
        DataCopyPadExtParams<T> padParams2;
        DataCopyPad(srcLocal, srcGlobal, params2, padParams2);
    }

private:
    TPipe pipe;
    TQue<TPosition::A1, 1> inQueueSrcL1;
    GlobalTensor<T> srcGlobal;
    GlobalTensor<T> dstGlobal;
    Nd2NzParams intriParams;
};
} // namespace AscendC

template <typename T>
__global__ __aicore__ void MainDataCopyGm2L1(__gm__ uint8_t* dstGm, __gm__ uint8_t* srcGm, Nd2NzParams& intriParams)
{
    KernelDataCopyGm2L1<T> op;
    op.Init(dstGm, srcGm, intriParams);
    op.Process();
}

struct DataCopyGm2L1TestParams {
    int32_t typeSize;
    void (*cal_func)(uint8_t*, uint8_t*, Nd2NzParams&);
    Nd2NzParams intriParams;
};

class DataCopyGm2L1Testsuite : public testing::Test, public testing::WithParamInterface<DataCopyGm2L1TestParams> {
protected:
    void SetUp()
    {
        SetGCoreType(1);
        BufIdTracker::GetInstance().Reset();
    }
    void TearDown() { SetGCoreType(1); }
};

INSTANTIATE_TEST_CASE_P(
    TEST_OPEARATION_DATACOPYGM2L1, DataCopyGm2L1Testsuite,
    ::testing::Values(
        DataCopyGm2L1TestParams{2, MainDataCopyGm2L1<half>, {2, 2, 13, 48, 16, 11, 2, 48}},
        DataCopyGm2L1TestParams{4, MainDataCopyGm2L1<float>, {2, 2, 13, 48, 16, 11, 2, 40}},
        DataCopyGm2L1TestParams{1, MainDataCopyGm2L1<fp8_e5m2_t>, {2, 2, 13, 96, 32, 11, 2, 96}},
        DataCopyGm2L1TestParams{1, MainDataCopyGm2L1<fp8_e4m3fn_t>, {2, 2, 13, 96, 32, 11, 2, 96}}));

TEST_P(DataCopyGm2L1Testsuite, DataCopyGm2L1TestsuiteOpTestCase)
{
    auto param = GetParam();
    Nd2NzParams intriParams = param.intriParams;
    uint8_t srcGm[intriParams.ndNum * intriParams.srcNdMatrixStride * param.typeSize] = {0};
    uint8_t dstGm[((intriParams.dValue * param.typeSize - 1) / 32 + 1) * intriParams.dstNzC0Stride * 32] = {0};

    param.cal_func(dstGm, srcGm, intriParams);
    for (int32_t i = 0; i < (sizeof(dstGm) / sizeof(dstGm[0])); i++) {
        EXPECT_EQ(dstGm[i], 0x00);
    }
}

class DataCopyL0C2UBTest : public testing::Test {
protected:
    void SetUp() override
    {
        SetGCoreType(1);
        BufIdTracker::GetInstance().Reset();
        savedNdNzParam = g_fixpipeNdNzParam;
        savedNz2dnParams = Internal::GetFixpipeNz2dnParams();
        Internal::GetFixpipeNz2dnParams() = Nz2DnParams();
        g_fixpipeNdNzParam = 0;
    }

    void TearDown() override
    {
        GlobalMockObject::verify();
        KernelRaise::GetInstance().SetRaiseMode(true);
        g_fixpipeNdNzParam = savedNdNzParam;
        Internal::GetFixpipeNz2dnParams() = savedNz2dnParams;
        SetGCoreType(0);
    }

    template <typename DstT, typename SrcT, TPosition dstPosition = TPosition::VECCALC>
    void Copy(QuantMode_t quantMode, bool nz2ndEn = false, uint8_t dualDstCtl = 0, bool subBlockId = false)
    {
        DataCopyCO12DstParams params(
            32, 16, nz2ndEn ? 32 : 32 * 16 * sizeof(DstT) / ONE_BLK_SIZE, 16, quantMode, 0, false, nz2ndEn, dualDstCtl,
            subBlockId);
        CopyParams<DstT, SrcT, dstPosition>(params);
    }

    template <typename DstT, typename SrcT, TPosition dstPosition = TPosition::VECCALC>
    void CopyParams(const DataCopyCO12DstParams& params)
    {
        TPipe pipe;
        TBuf<TPosition::CO1> srcBuffer;
        TBuf<dstPosition> dstBuffer;
        pipe.InitBuffer(srcBuffer, 4096);
        pipe.InitBuffer(dstBuffer, 4096);
        LocalTensor<SrcT> src = srcBuffer.template Get<SrcT>();
        LocalTensor<DstT> dst = dstBuffer.template Get<DstT>();
        DataCopy(dst, src, params);
    }

    uint64_t savedNdNzParam = 0;
    Nz2DnParams savedNz2dnParams;
};

TEST_F(DataCopyL0C2UBTest, ParameterDefaultsAndConstructors)
{
    DataCopyCO12DstParams defaults;
    EXPECT_EQ(defaults.dualDstCtl, 0);
    EXPECT_FALSE(defaults.subBlockId);
    EXPECT_FALSE(defaults.nz2dnEn);
    DataCopyCO12DstParams legacy(32, 16, 32, 16, QuantMode_t::NoQuant, 0, false, true);
    EXPECT_EQ(legacy.dualDstCtl, 0);
    EXPECT_FALSE(legacy.subBlockId);
    DataCopyCO12DstParams extended(32, 16, 16, 16, QuantMode_t::NoQuant, 0, false, true, 2, true);
    EXPECT_EQ(extended.dualDstCtl, 2);
    EXPECT_TRUE(extended.subBlockId);
    EXPECT_FALSE(extended.nz2dnEn);
    DataCopyCO12DstParams dn(32, 16, 16, 16, QuantMode_t::NoQuant, 0, false, false, 0, true, true);
    EXPECT_TRUE(dn.nz2dnEn);
    EXPECT_TRUE(dn.subBlockId);
}

TEST_F(DataCopyL0C2UBTest, UbPositionsAndDualDestinationModes)
{
    Copy<float, float, TPosition::VECIN>(QuantMode_t::NoQuant);
    Copy<float, float, TPosition::VECOUT>(QuantMode_t::NoQuant, true);
    for (uint8_t dualMode = 0; dualMode < 3; ++dualMode) {
        Copy<float, float>(QuantMode_t::NoQuant, false, dualMode);
        Copy<float, float>(QuantMode_t::NoQuant, true, dualMode, true);
    }
}

TEST_F(DataCopyL0C2UBTest, FixpipeDataTypesAndQuantizationModes)
{
    Copy<int32_t, int32_t>(QuantMode_t::NoQuant);
    Copy<half, float>(QuantMode_t::F322F16);
    Copy<bfloat16_t, float>(QuantMode_t::F322BF16);
    Copy<half, int32_t>(QuantMode_t::DEQF16);
    Copy<half, int32_t>(QuantMode_t::VDEQF16);
    Copy<int8_t, float>(QuantMode_t::QF322B8_PRE);
    Copy<uint8_t, float>(QuantMode_t::VQF322B8_PRE);
    Copy<int8_t, int32_t>(QuantMode_t::REQ8);
    Copy<uint8_t, int32_t>(QuantMode_t::VREQ8);
    Copy<half, float>(QuantMode_t::QF322F16_PRE);
    Copy<half, float>(QuantMode_t::VQF322F16_PRE);
    Copy<bfloat16_t, float>(QuantMode_t::QF322BF16_PRE);
    Copy<bfloat16_t, float>(QuantMode_t::VQF322BF16_PRE);
    Copy<fp8_e4m3fn_t, float>(QuantMode_t::QF322FP8_PRE);
    Copy<fp8_e4m3fn_t, float>(QuantMode_t::VQF322FP8_PRE);
    Copy<hifloat8_t, float>(QuantMode_t::QF322HIF8_PRE);
    Copy<hifloat8_t, float>(QuantMode_t::VQF322HIF8_PRE);
    Copy<hifloat8_t, float>(QuantMode_t::QF322HIF8_PRE_HYBRID);
    Copy<hifloat8_t, float>(QuantMode_t::VQF322HIF8_PRE_HYBRID);
    Copy<bfloat16_t, int32_t>(QuantMode_t::QS322BF16_PRE);
    Copy<bfloat16_t, int32_t>(QuantMode_t::VQS322BF16_PRE);
    Copy<float, float>(QuantMode_t::QF322F32_PRE);
    Copy<float, float>(QuantMode_t::VQF322F32_PRE);
}

TEST_F(DataCopyL0C2UBTest, InvalidDualDestinationParameters)
{
    KernelRaise::GetInstance().SetRaiseMode(false);
    const uint64_t initialRaiseCount = KernelRaise::GetInstance().GetRaiseCount();
    Copy<float, float>(QuantMode_t::NoQuant, false, 3);
    Copy<half, float>(QuantMode_t::F322F16, false, 1);
    DataCopyCO12DstParams params(32, 15, 64, 16, QuantMode_t::NoQuant, 0, false, false, 1);
    CopyParams<float, float>(params);
    params.mSize = 16;
    params.nSize = 16;
    params.dualDstCtl = 2;
    CopyParams<float, float>(params);
    params.dualDstCtl = 0;
    params.channelSplit = true;
    CopyParams<float, float>(params);
    EXPECT_EQ(KernelRaise::GetInstance().GetRaiseCount() - initialRaiseCount, 5);
}

TEST_F(DataCopyL0C2UBTest, LegacyL1Destination)
{
    Copy<float, float, TPosition::A1>(QuantMode_t::NoQuant);
    Copy<half, float, TPosition::A1>(QuantMode_t::F322F16);
}

TEST_F(DataCopyL0C2UBTest, DestinationOverflowUsesPerUbShape)
{
    DataCopyCO12DstParams params(64, 32, 64, 32, QuantMode_t::NoQuant, 0, false, true);
    uint64_t srcOffset = 0;
    uint64_t dstOffset = 0;
    check::CalculateDataCopyMaxOffset<float, float>(Hardware::L0C, Hardware::UB, params, srcOffset, dstOffset);
    EXPECT_EQ(srcOffset, 8192);
    EXPECT_EQ(dstOffset, 8192);
    params.dualDstCtl = 1;
    check::CalculateDataCopyMaxOffset<float, float>(Hardware::L0C, Hardware::UB, params, srcOffset, dstOffset);
    EXPECT_EQ(srcOffset, 8192);
    EXPECT_EQ(dstOffset, 4096);
    params.dualDstCtl = 2;
    params.dstStride = 32;
    check::CalculateDataCopyMaxOffset<float, float>(Hardware::L0C, Hardware::UB, params, srcOffset, dstOffset);
    EXPECT_EQ(dstOffset, 4096);
    params.nz2ndEn = false;
    params.dstStride = 64;
    check::CalculateDataCopyMaxOffset<float, float>(Hardware::L0C, Hardware::UB, params, srcOffset, dstOffset);
    EXPECT_EQ(dstOffset, 4096);
}

TEST_F(DataCopyL0C2UBTest, Nz2NdMatrixStrides)
{
    DataCopyCO12DstParams params(64, 32, 64, 32, QuantMode_t::NoQuant, 0, false, true);
    g_fixpipeNdNzParam = 2 | (static_cast<uint64_t>(128) << 16) | (static_cast<uint64_t>(2048) << 32);
    uint64_t srcOffset = 0;
    uint64_t dstOffset = 0;
    check::CalculateDataCopyMaxOffset<float, float>(Hardware::L0C, Hardware::UB, params, srcOffset, dstOffset);
    EXPECT_EQ(srcOffset, 16384);
    EXPECT_EQ(dstOffset, 16384);
}

TEST_F(DataCopyL0C2UBTest, NzByteOutputOverflowUses32ElementFractals)
{
    DataCopyCO12DstParams params(64, 32, 32, 32, QuantMode_t::QF322B8_PRE, 0, false, false);
    uint64_t srcOffset = 0;
    uint64_t dstOffset = 0;
    check::CalculateDataCopyMaxOffset<float, int8_t>(Hardware::L0C, Hardware::UB, params, srcOffset, dstOffset);
    EXPECT_EQ(srcOffset, 8192);
    EXPECT_EQ(dstOffset, 2048);
    check::CalculateDataCopyMaxOffset<float, uint8_t>(Hardware::L0C, Hardware::UB, params, srcOffset, dstOffset);
    EXPECT_EQ(dstOffset, 2048);
    params.quantPre = QuantMode_t::QF322FP8_PRE;
    check::CalculateDataCopyMaxOffset<float, fp8_e4m3fn_t>(Hardware::L0C, Hardware::UB, params, srcOffset, dstOffset);
    EXPECT_EQ(dstOffset, 2048);
    params.quantPre = QuantMode_t::QF322HIF8_PRE;
    params.nSize = 96;
    check::CalculateDataCopyMaxOffset<float, hifloat8_t>(Hardware::L0C, Hardware::UB, params, srcOffset, dstOffset);
    EXPECT_EQ(dstOffset, 3072);
}

TEST_F(DataCopyL0C2UBTest, Nz2DnConfigurationAndCopies)
{
    SetFixpipeNz2dnFlag(2, 240, 2880, 2);
    const auto& config = Internal::GetFixpipeNz2dnParams();
    EXPECT_EQ(config.dnNum, 2);
    EXPECT_EQ(config.srcNzMatrixStride, 240);
    EXPECT_EQ(config.dstDnMatrixStride, 2880);
    EXPECT_EQ(config.srcNzC0Stride, 2);
    SetFixpipeNz2dnFlag(1, 0, 0, 1);
    DataCopyCO12DstParams params(32, 16, 16, 16, QuantMode_t::NoQuant, 0, false, false, 0, false, true);
    CopyParams<float, float>(params);
    params.quantPre = QuantMode_t::F322F16;
    params.subBlockId = true;
    CopyParams<half, float>(params);
    params.quantPre = QuantMode_t::F322BF16;
    CopyParams<bfloat16_t, float>(params);
    SetFixpipeNz2dnFlag(1, 0, 0, 2);
    params.srcStride = 32;
    params.quantPre = QuantMode_t::NoQuant;
    CopyParams<float, float>(params);
}

TEST_F(DataCopyL0C2UBTest, InvalidNz2DnParameters)
{
    KernelRaise::GetInstance().SetRaiseMode(false);
    uint64_t initialRaiseCount = KernelRaise::GetInstance().GetRaiseCount();
    DataCopyCO12DstParams params(32, 16, 32, 16, QuantMode_t::NoQuant, 0, false, false, 0, false, true);
    CopyParams<float, float>(params);
    EXPECT_EQ(KernelRaise::GetInstance().GetRaiseCount() - initialRaiseCount, 1);
    SetFixpipeNz2dnFlag(1, 0, 0, 1);
    initialRaiseCount = KernelRaise::GetInstance().GetRaiseCount();
    params.nz2ndEn = true;
    CopyParams<float, float>(params);
    params.nz2ndEn = false;
    params.dualDstCtl = 1;
    CopyParams<float, float>(params);
    params.dualDstCtl = 0;
    params.unitFlag = 2;
    params.srcStride = 32;
    SetFixpipeNz2dnFlag(1, 0, 0, 2);
    CopyParams<float, float>(params);
    SetFixpipeNz2dnFlag(1, 0, 0, 0);
    EXPECT_EQ(KernelRaise::GetInstance().GetRaiseCount() - initialRaiseCount, 4);
}

TEST_F(DataCopyL0C2UBTest, Nz2DnOverflowIncludesC0AndMatrixStrides)
{
    SetFixpipeNz2dnFlag(2, 240, 2880, 2);
    DataCopyCO12DstParams params(24, 24, 60, 80, QuantMode_t::NoQuant, 0, false, false, 0, false, true);
    uint64_t srcOffset = 0;
    uint64_t dstOffset = 0;
    check::CalculateDataCopyMaxOffset<float, float>(Hardware::L0C, Hardware::UB, params, srcOffset, dstOffset);
    EXPECT_EQ(srcOffset, 23456);
    EXPECT_EQ(dstOffset, 17136);
    SetFixpipeNz2dnFlag(2, 240, 0xffffffffU, 2);
    check::CalculateDataCopyMaxOffset<float, float>(Hardware::L0C, Hardware::UB, params, srcOffset, dstOffset);
    EXPECT_EQ(dstOffset, 5616ULL + 0xffffffffULL * sizeof(float));
    SetFixpipeNz2dnFlag(0, 0, 0, 1);
    check::CalculateDataCopyMaxOffset<float, float>(Hardware::L0C, Hardware::UB, params, srcOffset, dstOffset);
    EXPECT_EQ(srcOffset, 0);
    EXPECT_EQ(dstOffset, 0);
}

TEST_F(DataCopyL0C2UBTest, VectorQuantizationTiling)
{
    const auto single = GenFixpipeTiling(1024);
    EXPECT_EQ(single.nIterNum, 1);
    EXPECT_EQ(single.nSize, 1024);
    EXPECT_FALSE(single.isDb);
    const auto segmented = GenFixpipeTiling(1200);
    EXPECT_EQ(segmented.nIterNum, 2);
    EXPECT_EQ(segmented.nSize, 512);
    EXPECT_EQ(segmented.tailNSize, 176);
    EXPECT_TRUE(segmented.isDb);
}
