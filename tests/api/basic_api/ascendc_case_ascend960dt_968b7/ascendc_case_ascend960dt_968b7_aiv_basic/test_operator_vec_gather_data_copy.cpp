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

// Local CPU stubs for gather_gm_to_ubuf intrinsic (not yet provided by tikicpulib).
// Must be declared before including kernel_operator.h, since GatherFromGlobalImpl
// (a template) references gather_gm_to_ubuf at its definition point.
// Signatures match the call sites in dav_9201/kernel_operator_vec_gather_impl.h.
#define DECLARE_GATHER_GM_TO_UBIF_STUB(dst_t, src_t, off_t)                                                      \
    inline void gather_gm_to_ubuf(                                                                               \
        __ubuf__ dst_t* dst, __gm__ src_t* src, uint8_t sid, uint8_t offsetType, bool constPaddingCtrl,          \
        __ubuf__ off_t* offsetSrc, uint8_t cacheMode, uint32_t burstLen, uint32_t dstStride, uint16_t offsetNum) \
    {                                                                                                            \
        (void)dst;                                                                                               \
        (void)src;                                                                                               \
        (void)sid;                                                                                               \
        (void)offsetType;                                                                                        \
        (void)constPaddingCtrl;                                                                                  \
        (void)offsetSrc;                                                                                         \
        (void)cacheMode;                                                                                         \
        (void)burstLen;                                                                                          \
        (void)dstStride;                                                                                         \
        (void)offsetNum;                                                                                         \
    }

DECLARE_GATHER_GM_TO_UBIF_STUB(uint8_t, uint8_t, int32_t)
DECLARE_GATHER_GM_TO_UBIF_STUB(uint8_t, uint8_t, int64_t)
DECLARE_GATHER_GM_TO_UBIF_STUB(uint16_t, uint16_t, int32_t)
DECLARE_GATHER_GM_TO_UBIF_STUB(uint16_t, uint16_t, int64_t)
DECLARE_GATHER_GM_TO_UBIF_STUB(uint32_t, uint32_t, int32_t)
DECLARE_GATHER_GM_TO_UBIF_STUB(uint32_t, uint32_t, int64_t)
DECLARE_GATHER_GM_TO_UBIF_STUB(uint64_t, uint64_t, int32_t)
DECLARE_GATHER_GM_TO_UBIF_STUB(uint64_t, uint64_t, int64_t)
#undef DECLARE_GATHER_GM_TO_UBIF_STUB

#include "kernel_operator.h"
#include "mockcpp/mockcpp.hpp"

using namespace std;
using namespace AscendC;

template <typename T, typename U>
__global__ __aicore__ void MainGatherDataCopyKernel(
    __gm__ uint8_t* __restrict__ dstGm, __gm__ uint8_t* __restrict__ srcGm, __gm__ uint8_t* __restrict__ offsetGm,
    uint16_t offsetNum, uint32_t burstLen, uint32_t dstStride, GatherPaddingMode padSel, uint64_t padValue)
{
    TPipe tpipe;
    GlobalTensor<T> srcGlobal;
    GlobalTensor<U> offsetGlobal;
    GlobalTensor<T> dstGlobal;
    srcGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ PrimT<T>*>(srcGm), offsetNum * burstLen);
    offsetGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ PrimT<U>*>(offsetGm), offsetNum);
    dstGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ PrimT<T>*>(dstGm), offsetNum * burstLen);

    TBuf<TPosition::VECCALC> dstTbuf;
    tpipe.InitBuffer(dstTbuf, offsetNum * burstLen * sizeof(PrimT<T>));
    LocalTensor<T> dstLocal = dstTbuf.Get<T>();

    TBuf<TPosition::VECCALC> offsetTbuf;
    tpipe.InitBuffer(offsetTbuf, offsetNum * sizeof(PrimT<U>));
    LocalTensor<U> offsetLocal = offsetTbuf.Get<U>();
    DataCopy(offsetLocal, offsetGlobal, offsetNum);

    set_flag(PIPE_MTE2, PIPE_V, EVENT_ID0);
    wait_flag(PIPE_MTE2, PIPE_V, EVENT_ID0);

    T padValueT;
    static_assert(sizeof(T) <= sizeof(uint64_t), "T too large for padValue");
    std::memset(&padValueT, 0, sizeof(T));
    std::memcpy(&padValueT, &padValue, sizeof(T));
    GatherParams gatherParams(offsetNum, burstLen, dstStride);
    GatherPadParams<T> gatherPadParams(padSel, padValueT);
    GatherDataCopy(dstLocal, srcGlobal, offsetLocal, gatherParams, gatherPadParams);

    set_flag(PIPE_V, PIPE_MTE3, EVENT_ID0);
    wait_flag(PIPE_V, PIPE_MTE3, EVENT_ID0);
    DataCopy(dstGlobal, dstLocal, offsetNum * burstLen);
    pipe_barrier(PIPE_ALL);
}

struct GatherDataCopyTestParams {
    uint32_t typeSize;
    uint32_t offsetTypeSize;
    uint16_t offsetNum;
    uint32_t burstLen;
    uint32_t dstStride;
    GatherPaddingMode padSel;
    uint64_t padValue;
    void (*cal_func)(uint8_t*, uint8_t*, uint8_t*, uint16_t, uint32_t, uint32_t, GatherPaddingMode, uint64_t);
};

class GatherDataCopyTestsuite : public testing::Test, public testing::WithParamInterface<GatherDataCopyTestParams> {
protected:
    void SetUp() { SetGCoreType(2); }
    void TearDown() { SetGCoreType(0); }
};

INSTANTIATE_TEST_CASE_P(
    TEST_OPERATION_GATHER_DATA_COPY, GatherDataCopyTestsuite,
    ::testing::Values(
        // T = half, U = int32_t (default first-elem padding)
        // offsetNum and totalElem (offsetNum*burstLen) chosen to satisfy DataCopy 32B alignment:
        //   offsetNum*sizeof(U) % 32 == 0 and offsetNum*burstLen*sizeof(T) % 32 == 0
        GatherDataCopyTestParams{
            2, 4, 8, 4, 0, GatherPaddingMode::FIRST_ELEM_EVERY_BRUST, 0, MainGatherDataCopyKernel<half, int32_t>},
        GatherDataCopyTestParams{
            2, 4, 8, 4, 0, GatherPaddingMode::FIRST_ELEM_EVERY_BRUST, 0, MainGatherDataCopyKernel<bfloat16_t, int32_t>},
        GatherDataCopyTestParams{
            2, 8, 4, 4, 0, GatherPaddingMode::FIRST_ELEM_EVERY_BRUST, 0, MainGatherDataCopyKernel<half, int64_t>},
        // T = float / int32_t / uint32_t
        GatherDataCopyTestParams{
            4, 4, 8, 8, 0, GatherPaddingMode::FIRST_ELEM_EVERY_BRUST, 0, MainGatherDataCopyKernel<float, int32_t>},
        GatherDataCopyTestParams{
            4, 4, 8, 8, 0, GatherPaddingMode::FIRST_ELEM_EVERY_BRUST, 0, MainGatherDataCopyKernel<int32_t, int32_t>},
        GatherDataCopyTestParams{
            4, 4, 8, 8, 0, GatherPaddingMode::FIRST_ELEM_EVERY_BRUST, 0, MainGatherDataCopyKernel<uint32_t, int32_t>},
        GatherDataCopyTestParams{
            4, 8, 4, 8, 0, GatherPaddingMode::FIRST_ELEM_EVERY_BRUST, 0, MainGatherDataCopyKernel<float, int64_t>},
        // T = int8_t / uint8_t
        GatherDataCopyTestParams{
            1, 4, 8, 4, 0, GatherPaddingMode::FIRST_ELEM_EVERY_BRUST, 0, MainGatherDataCopyKernel<int8_t, int32_t>},
        GatherDataCopyTestParams{
            1, 4, 8, 4, 0, GatherPaddingMode::FIRST_ELEM_EVERY_BRUST, 0, MainGatherDataCopyKernel<uint8_t, int32_t>},
        // T = int64_t / uint64_t
        GatherDataCopyTestParams{
            8, 4, 8, 8, 0, GatherPaddingMode::FIRST_ELEM_EVERY_BRUST, 0, MainGatherDataCopyKernel<int64_t, int32_t>},
        GatherDataCopyTestParams{
            8, 4, 8, 8, 0, GatherPaddingMode::FIRST_ELEM_EVERY_BRUST, 0, MainGatherDataCopyKernel<uint64_t, int32_t>},
        // Constant padding mode
        GatherDataCopyTestParams{
            2, 4, 8, 4, 0, GatherPaddingMode::CONSTANT_PADDING_MODE, 0x3C00, MainGatherDataCopyKernel<half, int32_t>},
        GatherDataCopyTestParams{
            4, 4, 8, 8, 0, GatherPaddingMode::CONSTANT_PADDING_MODE, 0x3F800000,
            MainGatherDataCopyKernel<float, int32_t>},
        GatherDataCopyTestParams{
            1, 4, 8, 4, 0, GatherPaddingMode::CONSTANT_PADDING_MODE, 0x1, MainGatherDataCopyKernel<uint8_t, int32_t>},
        // Non-zero dstStride
        GatherDataCopyTestParams{
            2, 4, 8, 8, 2, GatherPaddingMode::FIRST_ELEM_EVERY_BRUST, 0, MainGatherDataCopyKernel<half, int32_t>},
        GatherDataCopyTestParams{
            4, 4, 8, 8, 4, GatherPaddingMode::FIRST_ELEM_EVERY_BRUST, 0, MainGatherDataCopyKernel<float, int32_t>}));

TEST_P(GatherDataCopyTestsuite, GatherDataCopyTestCase)
{
    auto param = GetParam();
    uint32_t totalElem = param.offsetNum * param.burstLen;
    uint32_t srcBytes = totalElem * param.typeSize;
    uint32_t dstBytes = totalElem * param.typeSize;
    uint32_t offsetBytes = param.offsetNum * param.offsetTypeSize;
    uint8_t srcGm[srcBytes] = {0};
    uint8_t dstGm[dstBytes] = {0};
    uint8_t offsetGm[offsetBytes] = {0};
    param.cal_func(
        dstGm, srcGm, offsetGm, param.offsetNum, param.burstLen, param.dstStride, param.padSel, param.padValue);
}
