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
#include <cstring>
#include "stub_def.h"

// Local CPU stubs for scatter_ubuf_to_gm intrinsic (not yet provided by tikicpulib).
// Must be declared before including kernel_operator.h, since ScatterToGlobalImpl
// (a template) references scatter_ubuf_to_gm at its definition point.
// Signatures match the call sites in dav_9201/kernel_operator_vec_scatter_impl.h.
#define DECLARE_SCATTER_UBUF_TO_GM_STUB(dst_t, src_t, off_t)                                                \
    inline void scatter_ubuf_to_gm(                                                                         \
        __gm__ dst_t* dst, __ubuf__ src_t* src, uint8_t sid, uint8_t offsetType, __ubuf__ off_t* offsetSrc, \
        uint8_t cacheMode, uint32_t burstLen, uint32_t srcStride, uint16_t offsetNum)                       \
    {                                                                                                       \
        (void)dst;                                                                                          \
        (void)src;                                                                                          \
        (void)sid;                                                                                          \
        (void)offsetType;                                                                                   \
        (void)offsetSrc;                                                                                    \
        (void)cacheMode;                                                                                    \
        (void)burstLen;                                                                                     \
        (void)srcStride;                                                                                    \
        (void)offsetNum;                                                                                    \
    }

DECLARE_SCATTER_UBUF_TO_GM_STUB(uint8_t, uint8_t, int32_t)
DECLARE_SCATTER_UBUF_TO_GM_STUB(uint8_t, uint8_t, int64_t)
DECLARE_SCATTER_UBUF_TO_GM_STUB(uint16_t, uint16_t, int32_t)
DECLARE_SCATTER_UBUF_TO_GM_STUB(uint16_t, uint16_t, int64_t)
DECLARE_SCATTER_UBUF_TO_GM_STUB(uint32_t, uint32_t, int32_t)
DECLARE_SCATTER_UBUF_TO_GM_STUB(uint32_t, uint32_t, int64_t)
DECLARE_SCATTER_UBUF_TO_GM_STUB(uint64_t, uint64_t, int32_t)
DECLARE_SCATTER_UBUF_TO_GM_STUB(uint64_t, uint64_t, int64_t)
#undef DECLARE_SCATTER_UBUF_TO_GM_STUB

#include "kernel_operator.h"
#include "mockcpp/mockcpp.hpp"

using namespace std;
using namespace AscendC;

template <typename T, typename U>
__global__ __aicore__ void MainScatterDataCopyKernel(
    __gm__ uint8_t* __restrict__ dstGm, __gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ offsetGm,
    uint16_t offsetNum, uint32_t burstLen, uint32_t srcStride)
{
    TPipe tpipe;
    GlobalTensor<T> srcGlobal;
    GlobalTensor<U> offsetGlobal;
    GlobalTensor<T> dstGlobal;
    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ PrimT<T>*>(srcGm), offsetNum * burstLen);
    offsetGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ PrimT<U>*>(offsetGm), offsetNum);
    dstGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ PrimT<T>*>(dstGm), offsetNum * burstLen);

    TBuf<TPosition::VECCALC> srcTbuf;
    tpipe.InitBuffer(srcTbuf, offsetNum * burstLen * sizeof(PrimT<T>));
    LocalTensor<T> srcLocal = srcTbuf.Get<T>();

    TBuf<TPosition::VECCALC> offsetTbuf;
    tpipe.InitBuffer(offsetTbuf, offsetNum * sizeof(PrimT<U>));
    LocalTensor<U> offsetLocal = offsetTbuf.Get<U>();
    DataCopy(srcLocal, srcGlobal, offsetNum * burstLen);
    DataCopy(offsetLocal, offsetGlobal, offsetNum);

    set_flag(PIPE_MTE2, PIPE_V, EVENT_ID0);
    wait_flag(PIPE_MTE2, PIPE_V, EVENT_ID0);

    ScatterParams scatterParams(offsetNum, burstLen, srcStride);
    ScatterDataCopy(dstGlobal, srcLocal, offsetLocal, scatterParams);

    pipe_barrier(PIPE_ALL);
}

struct ScatterDataCopyTestParams {
    uint32_t typeSize;
    uint32_t offsetTypeSize;
    uint16_t offsetNum;
    uint32_t burstLen;
    uint32_t srcStride;
    void (*cal_func)(uint8_t*, uint8_t*, uint8_t*, uint16_t, uint32_t, uint32_t);
};

class ScatterDataCopyTestsuite : public testing::Test, public testing::WithParamInterface<ScatterDataCopyTestParams> {
protected:
    void SetUp() { SetGCoreType(2); }
    void TearDown() { SetGCoreType(0); }
};

INSTANTIATE_TEST_CASE_P(
    TEST_OPERATION_SCATTER_DATA_COPY, ScatterDataCopyTestsuite,
    ::testing::Values(
        // T = half / bfloat16_t / int16_t / uint16_t, U = int32_t
        // offsetNum and totalElem (offsetNum*burstLen) chosen to satisfy DataCopy 32B alignment:
        //   offsetNum*sizeof(U) % 32 == 0 and offsetNum*burstLen*sizeof(T) % 32 == 0
        ScatterDataCopyTestParams{2, 4, 8, 4, 0, MainScatterDataCopyKernel<half, int32_t>},
        ScatterDataCopyTestParams{2, 4, 8, 4, 0, MainScatterDataCopyKernel<bfloat16_t, int32_t>},
        ScatterDataCopyTestParams{2, 4, 8, 4, 0, MainScatterDataCopyKernel<int16_t, int32_t>},
        ScatterDataCopyTestParams{2, 4, 8, 4, 0, MainScatterDataCopyKernel<uint16_t, int32_t>},
        // U = int64_t
        ScatterDataCopyTestParams{2, 8, 4, 4, 0, MainScatterDataCopyKernel<half, int64_t>},
        // T = float / int32_t / uint32_t
        ScatterDataCopyTestParams{4, 4, 8, 8, 0, MainScatterDataCopyKernel<float, int32_t>},
        ScatterDataCopyTestParams{4, 4, 8, 8, 0, MainScatterDataCopyKernel<int32_t, int32_t>},
        ScatterDataCopyTestParams{4, 4, 8, 8, 0, MainScatterDataCopyKernel<uint32_t, int32_t>},
        ScatterDataCopyTestParams{4, 8, 4, 8, 0, MainScatterDataCopyKernel<float, int64_t>},
        // T = int8_t / uint8_t
        ScatterDataCopyTestParams{1, 4, 8, 4, 0, MainScatterDataCopyKernel<int8_t, int32_t>},
        ScatterDataCopyTestParams{1, 4, 8, 4, 0, MainScatterDataCopyKernel<uint8_t, int32_t>},
        // T = int64_t / uint64_t
        ScatterDataCopyTestParams{8, 4, 8, 8, 0, MainScatterDataCopyKernel<int64_t, int32_t>},
        ScatterDataCopyTestParams{8, 4, 8, 8, 0, MainScatterDataCopyKernel<uint64_t, int32_t>},
        // Non-zero srcStride
        ScatterDataCopyTestParams{2, 4, 8, 8, 2, MainScatterDataCopyKernel<half, int32_t>},
        ScatterDataCopyTestParams{4, 4, 8, 8, 4, MainScatterDataCopyKernel<float, int32_t>}));

TEST_P(ScatterDataCopyTestsuite, ScatterDataCopyTestCase)
{
    auto param = GetParam();
    uint32_t totalElem = param.offsetNum * param.burstLen;
    uint32_t srcBytes = totalElem * param.typeSize;
    uint32_t dstBytes = totalElem * param.typeSize;
    uint32_t offsetBytes = param.offsetNum * param.offsetTypeSize;
    uint8_t srcGm[srcBytes] = {0};
    uint8_t dstGm[dstBytes] = {0};
    uint8_t offsetGm[offsetBytes] = {0};
    param.cal_func(dstGm, srcGm, offsetGm, param.offsetNum, param.burstLen, param.srcStride);
}
