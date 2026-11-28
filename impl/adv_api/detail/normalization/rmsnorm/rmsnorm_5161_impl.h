/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#if !defined(__ASCENDC_INCLUDE_INTERNAL_HEADERS__)
#pragma message( \
    "impl/adv_api/detail/normalization/rmsnorm/rmsnorm_5161_impl.h is an internal header file and must not be used directly. Functions or variables defined in this file may be removed in the future. Please use \"#include \"adv_api/normalization/rmsnorm.h\"\" and use public functions or variables defined in interface headers files.")
#define __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#define __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_NORMALIZATION_RMSNORM_RMSNORM_5161_IMPL_H__
#endif

#ifndef IMPL_NORMALIZATION_RMSNORM_RMSNORM_5161_IMPL_H
#define IMPL_NORMALIZATION_RMSNORM_RMSNORM_5161_IMPL_H
#include "../../../../../include/basic_api/kernel_tensor.h"
#include "../../../../../include/basic_api/kernel_basic_intf.h"
#include "kernel_tiling/kernel_tiling.h"
#ifdef ASCENDC_CPU_DEBUG
#include "../../api_check/kernel_check/normalization/rmsnorm/rmsnorm_check.h"
#endif // ASCENDC_CPU_DEBUG
#include "../../api_check/kernel_api_check.h"

namespace AscendC {

constexpr Reg::CastTrait castTraitForRmsNormEven = {
    Reg::RegLayout::ZERO, Reg::SatMode::UNKNOWN, Reg::MaskMergeMode::ZEROING, RoundMode::UNKNOWN};
constexpr Reg::CastTrait castTraitForRmsNormOdd = {
    Reg::RegLayout::ONE, Reg::SatMode::UNKNOWN, Reg::MaskMergeMode::ZEROING, RoundMode::UNKNOWN};
constexpr Reg::CastTrait castTraitForRmsNormRoundSatEven = {
    Reg::RegLayout::ZERO, Reg::SatMode::SAT, Reg::MaskMergeMode::ZEROING, RoundMode::CAST_ROUND};

template <typename T, typename U>
__simd_callee__ inline void ComputeSumEachReg(
    Reg::RegTensor<T>& vregSquareSum, Reg::RegTensor<U>& vregInput, Reg::MaskReg& mask, Reg::MaskReg& f32MaskAll)
{
    if constexpr (IsSameType<T, U>::value && (IsSameType<T, half>::value || IsSameType<T, float>::value)) {
        Reg::RegTensor<T> vregSquare;
        Reg::Mul(vregSquare, vregInput, vregInput, mask);
        Reg::Add(vregSquareSum, vregSquareSum, vregSquare, mask);
    } else if constexpr (IsSameType<T, float>::value && IsSameType<U, half>::value) {
        Reg::RegTensor<T> vreg32Input0;
        Reg::RegTensor<T> vreg32Input1;
        Reg::Cast<T, U, castTraitForRmsNormEven>(vreg32Input0, vregInput, mask);
        Reg::Cast<T, U, castTraitForRmsNormOdd>(vreg32Input1, vregInput, mask);
        Reg::Mul(vreg32Input0, vreg32Input0, vreg32Input0, f32MaskAll);
        Reg::Mul(vreg32Input1, vreg32Input1, vreg32Input1, f32MaskAll);
        Reg::Add(vregSquareSum, vregSquareSum, vreg32Input0, f32MaskAll);
        Reg::Add(vregSquareSum, vregSquareSum, vreg32Input1, f32MaskAll);
    } else {
        static_assert(
            !(IsSameType<T, half>::value && IsSameType<U, float>::value), "Type conversion only support f162f32");
    }
}

template <typename T, typename U>
__simd_vf__ inline void ComputeTmpRstd(__ubuf__ T* ubRstd, __ubuf__ U* ubInput, uint32_t elementCount)
{
    constexpr uint32_t VL_ELE_CNT = GetVecLen() / sizeof(U);
    uint32_t loopReg = (elementCount % VL_ELE_CNT == 0) ? (elementCount / VL_ELE_CNT - 1) : (elementCount / VL_ELE_CNT);
    uint32_t tailReg = (elementCount % VL_ELE_CNT == 0) ? VL_ELE_CNT : (elementCount % VL_ELE_CNT);
    Reg::MaskReg f32MaskAll = Reg::CreateMask<T, Reg::MaskPattern::ALL>();
    Reg::MaskReg f32MaskOne = Reg::CreateMask<T, Reg::MaskPattern::VL1>();
    Reg::MaskReg f16MaskAll = Reg::CreateMask<U, Reg::MaskPattern::ALL>();
    Reg::RegTensor<U> vregInput;
    Reg::RegTensor<T> vregSquareSumTmp;
    Reg::Duplicate(vregSquareSumTmp, 0, f32MaskAll);
    for (uint32_t i = 0; i < loopReg; ++i) {
        Reg::RegTensor<T> vregSquareSumRegTmp;
        Reg::Duplicate(vregSquareSumRegTmp, 0, f32MaskAll);
        Reg::LoadAlign<U>(vregInput, ubInput + i * VL_ELE_CNT);
        ComputeSumEachReg<T, U>(vregSquareSumRegTmp, vregInput, f16MaskAll, f32MaskAll);
        Reg::Add(vregSquareSumTmp, vregSquareSumTmp, vregSquareSumRegTmp, f32MaskAll);
    }
    Reg::RegTensor<T> vregSquareSumRegTmp;
    Reg::Duplicate(vregSquareSumRegTmp, 0, f32MaskAll);
    uint32_t tailRegTmp = tailReg;
    Reg::MaskReg f16MaskTail = Reg::UpdateMask<U>(tailRegTmp);
    Reg::LoadAlign<U>(vregInput, ubInput + loopReg * VL_ELE_CNT);
    ComputeSumEachReg<T, U>(vregSquareSumRegTmp, vregInput, f16MaskTail, f32MaskAll);
    Reg::Add(vregSquareSumTmp, vregSquareSumTmp, vregSquareSumRegTmp, f32MaskAll);
    Reg::Reduce<ReduceType::SUM>(vregSquareSumTmp, vregSquareSumTmp, f32MaskAll);
    Reg::RegTensor<T> vregSquareSum;
    Reg::LoadAlign<T, Reg::LoadDist::DIST_BRC_B32>(vregSquareSum, ubRstd);
    Reg::Add(vregSquareSum, vregSquareSum, vregSquareSumTmp, f32MaskAll);
    Reg::StoreAlign<T, Reg::StoreDist::DIST_FIRST_ELEMENT_B32>(ubRstd, vregSquareSum, f32MaskOne);
}

template <typename T>
__simd_vf__ inline void ComputeRstd(__ubuf__ T* ubRstd, float recNum)
{
    Reg::MaskReg f32MaskOne = Reg::CreateMask<T, Reg::MaskPattern::VL1>();
    Reg::RegTensor<T> vregRstd;
    Reg::LoadAlign<T, Reg::LoadDist::DIST_BRC_B32>(vregRstd, ubRstd);
    Reg::Muls(vregRstd, vregRstd, recNum, f32MaskOne);
    Reg::StoreAlign<T, Reg::StoreDist::DIST_FIRST_ELEMENT_B32>(ubRstd, vregRstd, f32MaskOne);
}

template <typename T>
__aicore__ inline void RmsNormOnePassNormUpdate(
    const LocalTensor<float>& accLocal, const LocalTensor<T>& xLocal, uint32_t len)
{
    ComputeTmpRstd<float, T>((__ubuf__ float*)accLocal.GetPhyAddr(), (__ubuf__ T*)xLocal.GetPhyAddr(), len);
}

template <typename T>
__aicore__ inline void RmsNormOnePassNormFinalize(const LocalTensor<float>& accLocal, float recNum)
{
    ComputeRstd<T>((__ubuf__ T*)accLocal.GetPhyAddr(), recNum);
}

template <typename T>
__simd_callee__ inline void ComputeRmsNormFused(
    __ubuf__ T* dstLocal, __ubuf__ T* srcLocal, __ubuf__ T* gammaLocal, uint32_t bsLength, uint32_t hLength,
    uint32_t oriHLength, float epsilon, float recNum)
{
    constexpr int32_t oneRepeatNum = GetVecLen() / sizeof(T);
    const uint32_t stride = static_cast<uint32_t>(oneRepeatNum);
    uint16_t loopRegK = static_cast<uint16_t>(oriHLength / stride);
    uint16_t tailRegK = static_cast<uint16_t>(oriHLength % stride);
    if ((loopRegK != 0) && (tailRegK == 0)) {
        loopRegK = loopRegK - 1;
        tailRegK = static_cast<uint16_t>(oneRepeatNum);
    }
    uint32_t tailRegTmp = tailRegK;
    Reg::MaskReg maskTail = Reg::UpdateMask<T>(tailRegTmp);

    Reg::RegTensor<float> vregSquareSum;
    Reg::RegTensor<float> vregSquareSum1;
    Reg::RegTensor<float> vreg32Input0;
    Reg::RegTensor<float> vreg32Input1;
    Reg::RegTensor<float> regOne;
    Reg::RegTensor<T> vregInput;
    Reg::RegTensor<T> vregInputMul;
    Reg::RegTensor<T> vregGamma;
    Reg::RegTensor<T> vreg16StdVar;
    Reg::MaskReg allMask32 = Reg::CreateMask<float, Reg::MaskPattern::ALL>();
    Reg::MaskReg f32maskOne = Reg::CreateMask<float, Reg::MaskPattern::VL1>();
    Reg::MaskReg allMask16 = Reg::CreateMask<T, Reg::MaskPattern::ALL>();
    Reg::Duplicate(regOne, 1.0F, allMask32);

    for (uint16_t i = 0; i < static_cast<uint16_t>(bsLength); i++) {
        const uint32_t offset = static_cast<uint32_t>(i) * hLength;
        Reg::Duplicate(vregSquareSum, 0.0F, allMask32);
        Reg::Duplicate(vregSquareSum1, 0.0F, allMask32);
        for (uint16_t i2 = 0; i2 < loopRegK; i2++) {
            Reg::LoadAlign<T>(vregInput, srcLocal + offset + static_cast<uint32_t>(i2) * stride);
            Reg::Cast<float, T, castTraitForRmsNormEven>(vreg32Input0, vregInput, allMask16);
            Reg::Cast<float, T, castTraitForRmsNormOdd>(vreg32Input1, vregInput, allMask16);
            Reg::Mul(vreg32Input0, vreg32Input0, vreg32Input0, allMask32);
            Reg::Mul(vreg32Input1, vreg32Input1, vreg32Input1, allMask32);
            Reg::Add(vregSquareSum, vregSquareSum, vreg32Input0, allMask32);
            Reg::Add(vregSquareSum1, vregSquareSum1, vreg32Input1, allMask32);
        }
        Reg::LoadAlign<T>(vregInput, srcLocal + offset + static_cast<uint32_t>(loopRegK) * stride);
        Reg::Cast<float, T, castTraitForRmsNormEven>(vreg32Input0, vregInput, maskTail);
        Reg::Cast<float, T, castTraitForRmsNormOdd>(vreg32Input1, vregInput, maskTail);
        Reg::Mul(vreg32Input0, vreg32Input0, vreg32Input0, allMask32);
        Reg::Mul(vreg32Input1, vreg32Input1, vreg32Input1, allMask32);
        Reg::Add(vregSquareSum, vregSquareSum, vreg32Input0, allMask32);
        Reg::Add(vregSquareSum1, vregSquareSum1, vreg32Input1, allMask32);
        Reg::Add(vregSquareSum, vregSquareSum, vregSquareSum1, allMask32);
        Reg::Reduce<ReduceType::SUM>(vregSquareSum, vregSquareSum, allMask32);
        Reg::Muls(vregSquareSum, vregSquareSum, recNum, f32maskOne);
        Reg::Adds(vregSquareSum, vregSquareSum, epsilon, f32maskOne);
        Reg::Sqrt(vregSquareSum, vregSquareSum, f32maskOne);
        Reg::Div(vregSquareSum, regOne, vregSquareSum, f32maskOne);
        Reg::Cast<T, float, castTraitForRmsNormRoundSatEven>(vreg16StdVar, vregSquareSum, f32maskOne);
        Reg::Duplicate(vreg16StdVar, vreg16StdVar, allMask16);
        for (uint16_t i2 = 0; i2 < loopRegK; i2++) {
            Reg::LoadAlign<T>(vregInputMul, srcLocal + offset + static_cast<uint32_t>(i2) * stride);
            Reg::Mul(vregInputMul, vregInputMul, vreg16StdVar, allMask16);
            Reg::LoadAlign<T>(vregGamma, gammaLocal + static_cast<uint32_t>(i2) * stride);
            Reg::Mul(vregInputMul, vregInputMul, vregGamma, allMask16);
            Reg::StoreAlign<T>(dstLocal + offset + static_cast<uint32_t>(i2) * stride, vregInputMul, allMask16);
        }
        Reg::LoadAlign<T>(vregInputMul, srcLocal + offset + static_cast<uint32_t>(loopRegK) * stride);
        Reg::Mul(vregInputMul, vregInputMul, vreg16StdVar, maskTail);
        Reg::LoadAlign<T>(vregGamma, gammaLocal + static_cast<uint32_t>(loopRegK) * stride);
        Reg::Mul(vregInputMul, vregInputMul, vregGamma, maskTail);
        Reg::StoreAlign<T>(dstLocal + offset + static_cast<uint32_t>(loopRegK) * stride, vregInputMul, maskTail);
    }
}

namespace RmsNormAPI {

template <typename T>
__simd_vf__ inline void RmsNormImplVf(
    __ubuf__ T* dstLocal, __ubuf__ T* srcLocal, __ubuf__ T* gammaLocal, __ubuf__ float* tmpLocal, const float epsilon,
    const RmsNormTiling tiling)
{
    (void)tmpLocal;
    const uint32_t hLength = tiling.hLength;
    const uint32_t oriHLength = tiling.originalHLength;
    const float recNum = tiling.reciprocalOfHLength;
    const uint16_t loopRound = static_cast<uint16_t>(tiling.loopRound);
    const uint32_t mainBsLength = tiling.mainBsLength;
    const uint32_t mainBshLength = tiling.mainBshLength;
    for (uint16_t i = 0; i < loopRound; i++) {
        ComputeRmsNormFused<T>(
            dstLocal + static_cast<uint64_t>(i) * mainBshLength, srcLocal + static_cast<uint64_t>(i) * mainBshLength,
            gammaLocal, mainBsLength, hLength, oriHLength, epsilon, recNum);
    }
    const uint32_t inputTailPos = tiling.inputTailPos;
    const uint32_t tailBsLength = tiling.tailBsLength;
    if (tailBsLength != 0) {
        ComputeRmsNormFused<T>(
            dstLocal + inputTailPos, srcLocal + inputTailPos, gammaLocal, tailBsLength, hLength, oriHLength, epsilon,
            recNum);
    }
}

template <typename T, bool isBasicBlock = false>
__aicore__ inline void RmsNormImpl(
    const LocalTensor<T>& dstLocal, const LocalTensor<T>& srcLocal, const LocalTensor<T>& gammaLocal,
    const LocalTensor<uint8_t>& sharedTmpBuffer, const T epsilon, const RmsNormTiling& tiling)
{
    if ASCEND_IS_AIC {
        return;
    }
    static_assert(SupportType<T, half, float>(), "current data type is not supported on current device!");
    CHECK_FUNC_HIGHLEVEL_API(
        RmsNorm, (T, isBasicBlock), (dstLocal, srcLocal, gammaLocal, sharedTmpBuffer, epsilon, tiling));
    float eps = static_cast<float>(epsilon);
    RmsNormImplVf<T>(
        (__ubuf__ T*)dstLocal.GetPhyAddr(), (__ubuf__ T*)srcLocal.GetPhyAddr(), (__ubuf__ T*)gammaLocal.GetPhyAddr(),
        (__ubuf__ float*)sharedTmpBuffer.GetPhyAddr(), eps, tiling);
}

} // namespace RmsNormAPI
} // namespace AscendC
#endif // IMPL_NORMALIZATION_RMSNORM_RMSNORM_5161_IMPL_H
#if defined(__UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_NORMALIZATION_RMSNORM_RMSNORM_5161_IMPL_H__)
#undef __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#undef __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_NORMALIZATION_RMSNORM_RMSNORM_5161_IMPL_H__
#endif
