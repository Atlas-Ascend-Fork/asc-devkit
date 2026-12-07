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
#define private public
#define protected public
#include "kernel_operator.h"
#include "mockcpp/mockcpp.hpp"
#include "test_utils.h"

using namespace std;
using namespace AscendC;

#define CONV2D_C0(type) (32u / sizeof(type))
#define CONV2D_C0_BYTES(type) (CONV2D_C0(type) * sizeof(type))
#define CONV2D_ALIGN_C0(v, type) (((v) + CONV2D_C0(type) - 1) / CONV2D_C0(type) * CONV2D_C0(type))
#define CONV2D_ALIGN_N0(v) (((v) + 15) & ~15u)

enum class InputConvertMode : uint8_t { NZ, ND2NZ, DN2NZ };

enum class OutputConvertMode : uint8_t { NZ, NZ2ND, NZ2DN };

struct LoopEnhanceParam {
    uint32_t pH = 0;
    uint32_t pW = 0;
};

template <
    typename xType = uint8_t, typename filterType = uint8_t, typename biasType = uint8_t,
    typename preQuantType = uint8_t, typename preReluType = uint8_t, typename eltwiseType = uint8_t,
    typename antiQuantType = uint8_t, typename postQuantType = uint8_t, typename paddingType = uint8_t,
    typename yType = uint8_t, typename preQuantOutType = uint8_t>
struct Conv2dBitModeKernelParams {
    uint32_t xN = 0;
    uint32_t xC = 0;
    uint32_t xH = 0;
    uint32_t xW = 0;
    uint32_t filterH = 0;
    uint32_t filterW = 0;
    uint32_t dilationH = 0;
    uint32_t dilationW = 0;
    uint32_t strideH = 0;
    uint32_t strideW = 0;
    uint32_t yC = 0;
    InputConvertMode inputConvertMode = InputConvertMode::NZ;
    OutputConvertMode outputConvertMode = OutputConvertMode::NZ;
    LoopEnhanceParam loopEnhanceParam = {0, 0};
    uint32_t xSize = 0;
    uint32_t filterSize = 0;
    uint32_t biasSize = 0;
    uint32_t preQuantSize = 0;
    uint32_t preReluSize = 0;
    uint32_t eltwiseSize = 0;
    uint32_t antiQuantSize = 0;
    uint32_t postQuantSize = 0;
    uint32_t paddingSize = 0;
    uint32_t ySize = 0;
    __gm__ xType* __restrict__ x = nullptr;
    __gm__ filterType* __restrict__ filter = nullptr;
    __gm__ biasType* __restrict__ bias = nullptr;
    __gm__ preQuantType* __restrict__ preQuant = nullptr;
    __gm__ preReluType* __restrict__ preRelu = nullptr;
    __gm__ eltwiseType* __restrict__ eltwise = nullptr;
    __gm__ antiQuantType* __restrict__ antiQuant = nullptr;
    __gm__ postQuantType* __restrict__ postQuant = nullptr;
    __gm__ paddingType* __restrict__ padding = nullptr;
    __gm__ yType* __restrict__ y = nullptr;
};

template <
    typename xType = uint8_t, typename filterType = uint8_t, typename biasType = uint8_t,
    typename preQuantType = uint8_t, typename preReluType = uint8_t, typename eltwiseType = uint8_t,
    typename antiQuantType = uint8_t, typename postQuantType = uint8_t, typename paddingType = uint8_t,
    typename yType = uint8_t, typename preQuantOutType = uint8_t>
void main_conv2d_bitmode_kernel(const Conv2dBitModeKernelParams<
                                xType, filterType, biasType, preQuantType, preReluType, eltwiseType, antiQuantType,
                                postQuantType, paddingType, yType, preQuantOutType>& params)
{
    TPipe tpipe;

    // L1 tensors
    LOCAL_TENSOR_REGISTER(fmapL1, xType, A1, 0, params.xSize / sizeof(xType))
    LOCAL_TENSOR_REGISTER(weightL1, filterType, B1, 0, params.filterSize / sizeof(filterType))
    LOCAL_TENSOR_REGISTER(biasL1, biasType, B1, 0, params.biasSize / sizeof(biasType))
    LOCAL_TENSOR_REGISTER(preQuantL1, preQuantType, B1, 0, params.preQuantSize / sizeof(preQuantType))
    LOCAL_TENSOR_REGISTER(preReluL1, preReluType, B1, 0, params.preReluSize / sizeof(preReluType))
    LOCAL_TENSOR_REGISTER(antiQuantL1, antiQuantType, B1, 0, params.antiQuantSize / sizeof(antiQuantType))
    LOCAL_TENSOR_REGISTER(eltwiseL1, eltwiseType, A1, 0, params.eltwiseSize / sizeof(eltwiseType))
    LOCAL_TENSOR_REGISTER(postQuantL1, postQuantType, B1, 0, params.postQuantSize / sizeof(postQuantType))
    LOCAL_TENSOR_REGISTER(paddingL1, paddingType, B1, 0, params.paddingSize / sizeof(paddingType))

    // BT/FB/PT tensors
    LOCAL_TENSOR_REGISTER(biasBT, biasType, C2, 0, params.biasSize / sizeof(biasType))
    LOCAL_TENSOR_REGISTER(preQuantFB, preQuantType, C2PIPE2GM, 0, params.preQuantSize / sizeof(preQuantType))
    LOCAL_TENSOR_REGISTER(preReluFB, preReluType, C2PIPE2GM, 0, params.preReluSize / sizeof(preReluType))
    LOCAL_TENSOR_REGISTER(antiQuantFB, antiQuantType, C2PIPE2GM, 0, params.antiQuantSize / sizeof(antiQuantType))
    LOCAL_TENSOR_REGISTER(postQuantFB, postQuantType, C2PIPE2GM, 0, params.postQuantSize / sizeof(postQuantType))
    LOCAL_TENSOR_REGISTER(paddingPT, paddingType, C2PT, 0, params.paddingSize / sizeof(paddingType))

    // L0B tensors
    LOCAL_TENSOR_REGISTER(weightL0B, filterType, B2, 0, params.filterSize / sizeof(filterType))

    // dst tensor
    LOCAL_TENSOR_REGISTER(dstL1, yType, CO1, 0, params.ySize / sizeof(yType))

    // GM -> L1
    GlobalTensor<xType> xGlobal;
    xGlobal.SetGlobalBuffer(params.x, params.xSize / sizeof(xType));
    if (params.inputConvertMode == InputConvertMode::ND2NZ) {
        Nd2NzParams fmapNd2NzParams;
        fmapNd2NzParams.ndNum = 1;
        fmapNd2NzParams.nValue = static_cast<uint16_t>(params.xN * params.xH * params.xW);
        fmapNd2NzParams.dValue = params.xC;
        fmapNd2NzParams.srcNdMatrixStride = 0;
        fmapNd2NzParams.srcDValue = params.xC;
        fmapNd2NzParams.dstNzC0Stride = static_cast<uint16_t>(params.xN * params.xH * params.xW);
        fmapNd2NzParams.dstNzNStride = 1;
        fmapNd2NzParams.dstNzMatrixStride = 0;
        DataCopy(fmapL1, xGlobal, fmapNd2NzParams);
    } else if (params.inputConvertMode == InputConvertMode::DN2NZ) {
        Dn2NzParams fmapDn2NzParams;
        fmapDn2NzParams.dnNum = 1;
        fmapDn2NzParams.nValue = static_cast<uint16_t>(params.xN * params.xH * params.xW);
        fmapDn2NzParams.dValue = params.xC;
        fmapDn2NzParams.srcDnMatrixStride = 0;
        fmapDn2NzParams.srcDValue = params.xN * params.xH * params.xW;
        fmapDn2NzParams.dstNzC0Stride = static_cast<uint16_t>(params.xN * params.xH * params.xW);
        fmapDn2NzParams.dstNzNStride = 1;
        fmapDn2NzParams.dstNzMatrixStride = 0;
        DataCopy(fmapL1, xGlobal, fmapDn2NzParams);
    } else {
        DataCopyExtParams fmapCopyParams(1, params.xSize, 0, 0, 0);
        DataCopyPadExtParams<xType> fmapPadParams(false, 0, 0, 0);
        DataCopyPad(fmapL1, xGlobal, fmapCopyParams, fmapPadParams);
    }
    pipe_barrier(PIPE_ALL);
    GlobalTensor<filterType> filterGlobal;
    filterGlobal.SetGlobalBuffer(params.filter, params.filterSize / sizeof(filterType));
    DataCopyExtParams weightCopyParams(1, params.filterSize, 0, 0, 0);
    DataCopyPadExtParams<filterType> weightPadParams(false, 0, 0, 0);
    DataCopyPad(weightL1, filterGlobal, weightCopyParams, weightPadParams);
    pipe_barrier(PIPE_ALL);
    GlobalTensor<biasType> biasGlobal;
    biasGlobal.SetGlobalBuffer(params.bias, params.biasSize / sizeof(biasType));
    DataCopyExtParams biasCopyParams(1, params.biasSize, 0, 0, 0);
    DataCopyPadExtParams<biasType> biasPadParams(false, 0, 0, 0);
    DataCopyPad(biasL1, biasGlobal, biasCopyParams, biasPadParams);
    pipe_barrier(PIPE_ALL);
    GlobalTensor<preQuantType> preQuantGlobal;
    preQuantGlobal.SetGlobalBuffer(params.preQuant, params.preQuantSize / sizeof(preQuantType));
    DataCopyExtParams preQuantCopyParams(1, params.preQuantSize, 0, 0, 0);
    DataCopyPadExtParams<preQuantType> preQuantPadParams(false, 0, 0, 0);
    DataCopyPad(preQuantL1, preQuantGlobal, preQuantCopyParams, preQuantPadParams);
    pipe_barrier(PIPE_ALL);
    GlobalTensor<preReluType> preReluGlobal;
    preReluGlobal.SetGlobalBuffer(params.preRelu, params.preReluSize / sizeof(preReluType));
    DataCopyExtParams preReluCopyParams(1, params.preReluSize, 0, 0, 0);
    DataCopyPadExtParams<preReluType> preReluPadParams(false, 0, 0, 0);
    DataCopyPad(preReluL1, preReluGlobal, preReluCopyParams, preReluPadParams);
    pipe_barrier(PIPE_ALL);
    GlobalTensor<eltwiseType> eltwiseGlobal;
    eltwiseGlobal.SetGlobalBuffer(params.eltwise, params.eltwiseSize / sizeof(eltwiseType));
    DataCopyExtParams eltwiseCopyParams(1, params.eltwiseSize, 0, 0, 0);
    DataCopyPadExtParams<eltwiseType> eltwisePadParams(false, 0, 0, 0);
    DataCopyPad(eltwiseL1, eltwiseGlobal, eltwiseCopyParams, eltwisePadParams);
    pipe_barrier(PIPE_ALL);
    GlobalTensor<antiQuantType> antiQuantGlobal;
    antiQuantGlobal.SetGlobalBuffer(params.antiQuant, params.antiQuantSize / sizeof(antiQuantType));
    DataCopyExtParams antiQuantCopyParams(1, params.antiQuantSize, 0, 0, 0);
    DataCopyPadExtParams<antiQuantType> antiQuantPadParams(false, 0, 0, 0);
    DataCopyPad(antiQuantL1, antiQuantGlobal, antiQuantCopyParams, antiQuantPadParams);
    pipe_barrier(PIPE_ALL);
    GlobalTensor<postQuantType> postQuantGlobal;
    postQuantGlobal.SetGlobalBuffer(params.postQuant, params.postQuantSize / sizeof(postQuantType));
    DataCopyExtParams postQuantCopyParams(1, params.postQuantSize, 0, 0, 0);
    DataCopyPadExtParams<postQuantType> postQuantPadParams(false, 0, 0, 0);
    DataCopyPad(postQuantL1, postQuantGlobal, postQuantCopyParams, postQuantPadParams);
    pipe_barrier(PIPE_ALL);
    GlobalTensor<paddingType> paddingGlobal;
    paddingGlobal.SetGlobalBuffer(params.padding, params.paddingSize / sizeof(paddingType));
    DataCopyExtParams paddingCopyParams(1, params.paddingSize, 0, 0, 0);
    DataCopyPadExtParams<paddingType> paddingPadParams(false, 0, 0, 0);
    DataCopyPad(paddingL1, paddingGlobal, paddingCopyParams, paddingPadParams);
    pipe_barrier(PIPE_ALL);

    // L1 -> BT/FB/PT  (DataCopyParams.blockLen unit is 32-byte blocks)
    DataCopyParams biasL1ToBTParams(1, static_cast<uint16_t>((params.biasSize + 31) / 32), 0, 0);
    DataCopy(biasBT, biasL1, biasL1ToBTParams);
    pipe_barrier(PIPE_ALL);
    DataCopyParams preQuantL1ToFBParams(1, static_cast<uint16_t>((params.preQuantSize + 31) / 32), 0, 0);
    DataCopy(preQuantFB, preQuantL1, preQuantL1ToFBParams);
    pipe_barrier(PIPE_ALL);
    DataCopyParams preReluL1ToFBParams(1, static_cast<uint16_t>((params.preReluSize + 31) / 32), 0, 0);
    DataCopy(preReluFB, preReluL1, preReluL1ToFBParams);
    pipe_barrier(PIPE_ALL);
    DataCopyParams antiQuantL1ToFBParams(1, static_cast<uint16_t>((params.antiQuantSize + 31) / 32), 0, 0);
    DataCopy(antiQuantFB, antiQuantL1, antiQuantL1ToFBParams);
    pipe_barrier(PIPE_ALL);
    DataCopyParams postQuantL1ToFBParams(1, static_cast<uint16_t>((params.postQuantSize + 31) / 32), 0, 0);
    DataCopy(postQuantFB, postQuantL1, postQuantL1ToFBParams);
    pipe_barrier(PIPE_ALL);
    DataCopyParams paddingL1ToPTParams(1, static_cast<uint16_t>((params.paddingSize + 31) / 32), 0, 0);
    DataCopy(paddingPT, paddingL1, paddingL1ToPTParams);
    pipe_barrier(PIPE_ALL);

    // weight L1->L0B
    const uint16_t loadDataMStep = static_cast<uint16_t>((params.yC + 16u - 1) / 16u);
    const uint16_t loadDataKStep =
        static_cast<uint16_t>((params.xC * params.filterH * params.filterW * sizeof(filterType) + 32u - 1) / 32u);
    LoadData2DParamsV2 loadDataParams(
        0, 0, loadDataMStep, loadDataKStep, static_cast<int32_t>(loadDataMStep), loadDataMStep, false, 0);
    LoadData(weightL0B, weightL1, loadDataParams);
    pipe_barrier(PIPE_ALL);

    // Set SPR registers before ConvFix (BitMode: wrap params in *BitModeParams)
    const uint32_t yH = (params.xH - (params.filterH - 1) * params.dilationH - 1) / params.strideH + 1;
    const uint32_t yW = (params.xW - (params.filterW - 1) * params.dilationW - 1) / params.strideW + 1;
    SetConvKernel(ConvKernelBitModeParams(ConvKernelParams(
        static_cast<uint8_t>(params.strideW), static_cast<uint8_t>(params.strideH),
        static_cast<uint16_t>(params.filterW), static_cast<uint16_t>(params.filterH),
        static_cast<uint8_t>(params.dilationW), static_cast<uint8_t>(params.dilationH),
        static_cast<uint16_t>(params.yC))));
    SetConvFMatrix(ConvFMatrixBitModeParams(
        ConvFMatrixParams(static_cast<uint16_t>(params.xW), static_cast<uint16_t>(params.xH), 0, 0, 0, 0)));
    SetConvFMatrixStepPos(ConvFMatrixStepPosBitModeParams(ConvFMatrixStepPosParams(
        0, 0,
        static_cast<uint16_t>(
            (params.xW - (params.filterW - 1) * params.dilationW - 1) / params.strideW * params.strideW + 1),
        static_cast<uint16_t>(
            (params.xH - (params.filterH - 1) * params.dilationH - 1) / params.strideH * params.strideH + 1))));
    SetConvFMatrixDual0(ConvFMatrixDual0BitModeParams(ConvFMatrixDual0Params()));
    SetConvFMatrixDual1(
        ConvFMatrixDual1BitModeParams(ConvFMatrixDual1Params(static_cast<uint16_t>(params.xH * params.xW), 0)));
    SetConvPadding<paddingType>(ConvPaddingBitModeParams<paddingType>(ConvPaddingParams<paddingType>(0, 1, 0)));
    uint8_t shiftValue = 0;
    if constexpr (IsSameType<xType, half>::value && IsSameType<filterType, half>::value) {
        shiftValue = 42;
    }
    SetFixPipeConfig(FixPipeConfigBitModeParams(FixPipeConfigParams(0, 0, 0, 0, shiftValue, 0)));
    SetFixpipePreQuantFlag(0x37800000); // DEFAULT_PREQUANT_VALUE: pure float deq scale (1>>16)
    SetFixPipeReluAlpha(FixPipeReluAlphaBitModeParams(FixPipeReluAlphaParams()));
    SetFixpipePostQuantFlag(0);
    SetFixPipeClipRelu(0);
    constexpr uint32_t POS_ANTIQUANT_MODE = 44;
    constexpr uint8_t ANT_QUANT_MODE_S8_VECTOR = 1;
    constexpr uint8_t ANT_QUANT_MODE_S16_VECTOR = 7;
    constexpr uint8_t antiQuantMode =
        sizeof(eltwiseType) == sizeof(int16_t) ? ANT_QUANT_MODE_S16_VECTOR : ANT_QUANT_MODE_S8_VECTOR;
    SetFixpipeEltAntiq(static_cast<uint64_t>(antiQuantMode) << POS_ANTIQUANT_MODE);
    SetFixPipeAddr(FixPipeAddrBitModeParams(FixPipeAddrParams(
        false, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(eltwiseL1.GetPhyAddr()) >> 5),
        static_cast<uint32_t>(yW), static_cast<uint32_t>(yH * yW))));
    SetConvStridePara(
        ConvStrideBitModeParams(ConvStrideParams(static_cast<uint16_t>(yW), static_cast<uint16_t>(yH * yW))));

    // ConvFix (BitMode: ConvFixBitModeParams constructed from ConvFixParams)
    pre_quant_t preQuantMode = pre_quant_t::No_Quant;
    if constexpr (IsSameType<preQuantOutType, int16_t>::value) {
        preQuantMode = pre_quant_t::DEQS16_Vector;
    } else if constexpr (IsSameType<preQuantOutType, int8_t>::value) {
        preQuantMode = pre_quant_t::REQS8_Vector;
    } else if constexpr (IsSameType<preQuantOutType, half>::value) {
        preQuantMode = pre_quant_t::DEQF16_Vector;
    } else if constexpr (IsSameType<preQuantOutType, int32_t>::value) {
        preQuantMode = pre_quant_t::DEQS32_Vector;
    }
    post_quant_t postQuantMode = post_quant_t::No_Quant;
    if constexpr (IsSameType<yType, int16_t>::value) {
        postQuantMode = post_quant_t::SHIFT2S16_Vector;
    } else if constexpr (IsSameType<yType, int8_t>::value) {
        postQuantMode = post_quant_t::SHIFT2S8_Vector;
    } else if constexpr (IsSameType<yType, int32_t>::value) {
        postQuantMode = post_quant_t::SHIFT2S32_Vector;
    }
    ConvFixBitModeParams convFixParams(ConvFixParams(
        false, true, preQuantMode, pre_relu_t::VectorRelu, postQuantMode, 0, 0, eltwise_op_t::Op_Add, true, false,
        lsb_mask_t::Disable, false, false, false, instr_id_t::ID_0, false, false, static_cast<uint16_t>(params.xC)));
    ConvFix(dstL1, fmapL1, weightL0B, biasBT, convFixParams);
    pipe_barrier(PIPE_ALL);

    // dst L1->GM (BitMode: FixpBitModeParams for Fixpipe)
    GlobalTensor<yType> yGlobal;
    yGlobal.SetGlobalBuffer(params.y, params.ySize / sizeof(yType));
    if (params.loopEnhanceParam.pH != 1 || params.loopEnhanceParam.pW != 1) {
        const uint16_t p1 = static_cast<uint16_t>(params.loopEnhanceParam.pH);
        const uint16_t p2 = static_cast<uint16_t>(params.loopEnhanceParam.pW);
        const uint16_t wo = static_cast<uint16_t>(yW);
        const uint16_t ho = static_cast<uint16_t>(yH);
        constexpr uint32_t c0Size = 32u; // ConvApi::C0_SIZE

        // SPR.FIXP_NZ_PARA
        FixpNzParaBitModeParams nzParaParams(FixpNzParaParams(ho, wo, p2 * wo * p1 * c0Size));
        SetFixpNzPara(nzParaParams);

        // SPR.FIXP_LOOPENHANCE_PARA
        FixpLoopenhanceParaBitModeParams leParaParams(FixpLoopenhanceParaParams(p2 * wo * c0Size, p2, false, false));
        SetFixpLoopenhancePara(leParaParams);

        // FixpParams: loop3Size=P1, loop2Size=wo, loop2DstStride=P2*C0_SIZE,
        //             loop3SrcStride=P2*wo*ho, loop2SrcStride=0, loop1SrcStride=wo*ho
        FixpBitModeParams fixpParams(FixpParams(
            p1, wo, p2 * c0Size, static_cast<uint16_t>(p2 * wo * ho), 0, static_cast<uint16_t>(wo * ho),
            fixp_trans_mode_t::LOOP_ENHANCE));

        Fixpipe(yGlobal, dstL1, fixpParams);
    } else if (params.outputConvertMode == OutputConvertMode::NZ2ND) {
        Nz2NdParamsFull dstNz2NdParams(
            1, static_cast<uint16_t>(params.xN * yH * yW), params.yC, 1,
            static_cast<uint16_t>(params.xN * yH * yW * CONV2D_C0(yType) / 16), static_cast<uint64_t>(params.yC), 1);
        DataCopy(yGlobal, dstL1, dstNz2NdParams);
    } else if (params.outputConvertMode == OutputConvertMode::NZ2DN) {
        Nz2DnParamsFull dstNz2DnParams(
            1, static_cast<uint16_t>(params.xN * yH * yW), params.yC, 0,
            static_cast<uint16_t>(params.xN * yH * yW * CONV2D_C0(yType) / 16),
            static_cast<uint64_t>(params.xN * yH * yW), 0);
        DataCopy(yGlobal, dstL1, dstNz2DnParams);
    } else {
        DataCopyExtParams dstCopyParams(1, params.ySize, 0, 0, 0);
        DataCopyPad(yGlobal, dstL1, dstCopyParams);
    }
}

class TestOperatorConv2dBitMode : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

// clang-format off
#define CONV2D_BITMODE_TEST_CASE( \
    suiteName, casePrefix, xType, filterType, biasType, preQuantType, preReluType, eltwiseType, antiQuantType, \
    postQuantType, paddingType, yType, preQuantOutType, xN_, xC_, xH_, xW_, filterH_, filterW_, dilationH_, \
    dilationW_, strideH_, strideW_, yC_, inputConvert, outputConvert, loopEnhancePH, loopEnhancePW) \
    TEST_F(suiteName, casePrefix##_##xType##_##filterType##_##biasType##_##preQuantType##_##preReluType \
        ##_##eltwiseType##_##antiQuantType##_##postQuantType##_##paddingType##_##yType##_##preQuantOutType \
        ##_##xN_##_##xC_##_##xH_##_##xW_##_##filterH_##_##filterW_##_##dilationH_##_##dilationW \
        ##_##strideH_##_##strideW_##_##yC_##_##inputConvert##_##outputConvert##_##loopEnhancePH##_##loopEnhancePW) \
    { \
        const uint32_t yH = (xH_ - (filterH_ - 1) * dilationH_ - 1) / strideH_ + 1; \
        const uint32_t yW = (xW_ - (filterW_ - 1) * dilationW_ - 1) / strideW_ + 1; \
        const uint32_t xSize = xN_ * CONV2D_ALIGN_C0(xC_, xType) * xH_ * xW_ * sizeof(xType); \
        const uint32_t filterSize = \
            CONV2D_ALIGN_N0(yC_) * CONV2D_ALIGN_C0(xC_, filterType) * filterH_ * filterW_ * sizeof(filterType); \
        const uint32_t biasSize = yC_ * sizeof(biasType); \
        const uint32_t preQuantSize = yC_ * sizeof(preQuantType); \
        const uint32_t preReluSize = yC_ * sizeof(preReluType); \
        const uint32_t eltwiseSize = xN_ * CONV2D_ALIGN_C0(yC_, eltwiseType) * yH * yW * sizeof(eltwiseType); \
        const uint32_t antiQuantSize = yC_ * sizeof(antiQuantType); \
        const uint32_t postQuantSize = yC_ * sizeof(postQuantType); \
        const uint32_t paddingSize = xC_ * sizeof(paddingType); \
        const uint32_t ySize = xN_ * CONV2D_ALIGN_C0(yC_, yType) * yH * yW * sizeof(yType); \
        Conv2dBitModeKernelParams< \
            xType, filterType, biasType, preQuantType, preReluType, eltwiseType, antiQuantType, postQuantType, \
            paddingType, yType, preQuantOutType> \
            params{}; \
        uint8_t xGm[xSize] = {0}; \
        params.x = reinterpret_cast<__gm__ xType*>(xGm); \
        uint8_t filterGm[filterSize] = {0}; \
        params.filter = reinterpret_cast<__gm__ filterType*>(filterGm); \
        uint8_t biasGm[biasSize] = {0}; \
        params.bias = reinterpret_cast<__gm__ biasType*>(biasGm); \
        uint8_t preQuantGm[preQuantSize] = {0}; \
        params.preQuant = reinterpret_cast<__gm__ preQuantType*>(preQuantGm); \
        uint8_t preReluGm[preReluSize] = {0}; \
        params.preRelu = reinterpret_cast<__gm__ preReluType*>(preReluGm); \
        uint8_t eltwiseGm[eltwiseSize] = {0}; \
        params.eltwise = reinterpret_cast<__gm__ eltwiseType*>(eltwiseGm); \
        uint8_t antiQuantGm[antiQuantSize] = {0}; \
        params.antiQuant = reinterpret_cast<__gm__ antiQuantType*>(antiQuantGm); \
        uint8_t postQuantGm[postQuantSize] = {0}; \
        params.postQuant = reinterpret_cast<__gm__ postQuantType*>(postQuantGm); \
        uint8_t paddingGm[paddingSize] = {0}; \
        params.padding = reinterpret_cast<__gm__ paddingType*>(paddingGm); \
        uint8_t yGm[ySize] = {0}; \
        params.y = reinterpret_cast<__gm__ yType*>(yGm); \
        params.xN = xN_; \
        params.xC = xC_; \
        params.xH = xH_; \
        params.xW = xW_; \
        params.filterH = filterH_; \
        params.filterW = filterW_; \
        params.dilationH = dilationH_; \
        params.dilationW = dilationW_; \
        params.strideH = strideH_; \
        params.strideW = strideW_; \
        params.yC = yC_; \
        params.inputConvertMode = InputConvertMode::inputConvert; \
        params.outputConvertMode = OutputConvertMode::outputConvert; \
        params.loopEnhanceParam.pH = loopEnhancePH; \
        params.loopEnhanceParam.pW = loopEnhancePW; \
        params.xSize = xSize; \
        params.filterSize = filterSize; \
        params.biasSize = biasSize; \
        params.preQuantSize = preQuantSize; \
        params.preReluSize = preReluSize; \
        params.eltwiseSize = eltwiseSize; \
        params.antiQuantSize = antiQuantSize; \
        params.postQuantSize = postQuantSize; \
        params.paddingSize = paddingSize; \
        params.ySize = ySize; \
        main_conv2d_bitmode_kernel(params); \
        for (uint32_t i = 0; i < ySize; i++) { \
            EXPECT_EQ(yGm[i], 0x00); \
        } \
    }
// clang-format on

CONV2D_BITMODE_TEST_CASE(
    TestOperatorConv2dBitMode, Conv2DBitMode, int16_t, int8_t, int32_t, uint64_t, uint32_t, uint16_t, uint32_t,
    uint64_t, int16_t, int16_t, int16_t, 1, 64, 16, 16, 3, 3, 1, 1, 1, 1, 64, NZ, NZ, 1, 1)
CONV2D_BITMODE_TEST_CASE(
    TestOperatorConv2dBitMode, Conv2DBitMode, int16_t, int8_t, int32_t, uint64_t, uint32_t, uint16_t, uint32_t,
    uint64_t, int16_t, int16_t, int16_t, 1, 64, 16, 16, 3, 3, 1, 1, 1, 1, 64, NZ, NZ, 2, 2)
CONV2D_BITMODE_TEST_CASE(
    TestOperatorConv2dBitMode, Conv2DBitMode, int16_t, int8_t, int32_t, uint64_t, uint32_t, uint16_t, uint32_t,
    uint64_t, int16_t, int16_t, int16_t, 1, 64, 16, 16, 3, 3, 1, 1, 1, 1, 64, ND2NZ, NZ2ND, 1, 1)
CONV2D_BITMODE_TEST_CASE(
    TestOperatorConv2dBitMode, Conv2DBitMode, int16_t, int8_t, int32_t, uint64_t, uint32_t, uint16_t, uint32_t,
    uint64_t, int16_t, int16_t, int16_t, 1, 64, 16, 16, 3, 3, 1, 1, 1, 1, 64, DN2NZ, NZ2DN, 1, 1)
CONV2D_BITMODE_TEST_CASE(
    TestOperatorConv2dBitMode, Conv2DBitMode, int8_t, int8_t, int32_t, uint64_t, uint32_t, uint16_t, uint32_t, uint64_t,
    int8_t, int16_t, int16_t, 1, 64, 16, 16, 3, 3, 1, 1, 1, 1, 64, NZ, NZ, 1, 1)
CONV2D_BITMODE_TEST_CASE(
    TestOperatorConv2dBitMode, Conv2DBitMode, int8_t, int8_t, int32_t, uint64_t, uint32_t, uint16_t, uint32_t, uint64_t,
    int8_t, int16_t, int16_t, 1, 64, 16, 16, 3, 3, 1, 1, 1, 1, 64, ND2NZ, NZ2ND, 1, 1)
CONV2D_BITMODE_TEST_CASE(
    TestOperatorConv2dBitMode, Conv2DBitMode, int8_t, int8_t, int32_t, uint64_t, uint32_t, uint16_t, uint32_t, uint64_t,
    int8_t, int16_t, int16_t, 1, 64, 16, 16, 3, 3, 1, 1, 1, 1, 64, DN2NZ, NZ2DN, 1, 1)
CONV2D_BITMODE_TEST_CASE(
    TestOperatorConv2dBitMode, Conv2DBitMode, half, half, int32_t, uint64_t, uint32_t, uint16_t, uint32_t, uint64_t,
    half, int16_t, int16_t, 1, 64, 16, 16, 3, 3, 1, 1, 1, 1, 32, NZ, NZ, 1, 1)
CONV2D_BITMODE_TEST_CASE(
    TestOperatorConv2dBitMode, Conv2DBitMode, half, half, int32_t, uint64_t, uint32_t, uint16_t, uint32_t, uint64_t,
    half, int16_t, int16_t, 1, 64, 16, 16, 3, 3, 1, 1, 1, 1, 32, ND2NZ, NZ2ND, 1, 1)
CONV2D_BITMODE_TEST_CASE(
    TestOperatorConv2dBitMode, Conv2DBitMode, half, half, int32_t, uint64_t, uint32_t, uint16_t, uint32_t, uint64_t,
    half, int16_t, int16_t, 1, 64, 16, 16, 3, 3, 1, 1, 1, 1, 32, DN2NZ, NZ2DN, 1, 1)
