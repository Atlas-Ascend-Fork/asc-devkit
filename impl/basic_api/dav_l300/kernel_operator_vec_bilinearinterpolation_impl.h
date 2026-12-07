/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*!
 * \file kernel_operator_vec_bilinearinterpolation_impl.h
 * \brief
 */
#if !defined(__ASCENDC_INCLUDE_INTERNAL_HEADERS__)
#pragma message( \
    "impl/basic_api/dav_l300/kernel_operator_vec_bilinearinterpolation_impl.h is an internal header file and must not be used directly. Functions or variables defined in this file may be removed in the future. Please use \"#include \"basic_api/kernel_tensor.h\"\" and use public functions or variables defined in interface headers files.")
#define __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#define __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_VEC_BILINEARINTERPOLATION_IMPL_H__
#endif
#ifndef ASCENDC_MODULE_OPERATOR_VEC_BILINEARINTERPOLATION_IMPL_H
#define ASCENDC_MODULE_OPERATOR_VEC_BILINEARINTERPOLATION_IMPL_H
#include "../../../include/basic_api/kernel_tensor.h"
#if ASCENDC_CPU_DEBUG
#include "../kernel_check.h"
#endif

#pragma begin_pipe(V)
namespace AscendC {
namespace Internal {
template <bool isMaskBitMode, typename T>
__simd_vf__ inline void BilinearInterpolationRepeatModeLevel0VFImpl(
    __ubuf__ T* dst, __ubuf__ T* src0, __ubuf__ uint32_t* src0Offset, __ubuf__ T* src1,
    const BasicAPIMaskStruct maskArrayStruct, const uint64_t maskCount, const uint8_t hRepeat, const uint8_t vRepeat,
    uint16_t dstBlkStride, uint16_t vROffset, __ubuf__ uint64_t* maskBuf)
{
    uint32_t count = VecMicroGetCount<true, true, isMaskBitMode>(maskArrayStruct.maskArray, maskCount, maskBuf);
    Reg::MaskReg maskFull = Reg::CreateMask<T>();
    ;
    Reg::MaskReg maskRegVal = VecMicroGetMaskReg<T, true, true, isMaskBitMode>(maskBuf, count);
    Reg::RegTensor<T> dstVReg;
    Reg::RegTensor<T> srcVReg0;
    Reg::RegTensor<T> srcVReg1;
    Reg::RegTensor<T> tmpVReg;
    Reg::RegTensor<uint32_t> idxReg;

    for (uint16_t rowIdx = 0; rowIdx < static_cast<uint16_t>(vRepeat); ++rowIdx) {
        Reg::Duplicate(dstVReg, static_cast<T>(0), maskFull);
        for (uint16_t colIdx = 0; colIdx < static_cast<uint16_t>(hRepeat); ++colIdx) {
            Reg::LoadAlign(
                idxReg, src0Offset + rowIdx * hRepeat * DEFAULT_REPEAT_STRIDE + colIdx * DEFAULT_REPEAT_STRIDE);
            Reg::GatherB(srcVReg0, src0, idxReg, maskFull);

            Reg::LoadAlign<T, Reg::LoadDist::DIST_E2B_B16>(
                srcVReg1, src1 + rowIdx * hRepeat * DEFAULT_BLK_NUM + colIdx * DEFAULT_BLK_NUM);

            Reg::Mul(tmpVReg, srcVReg0, srcVReg1, maskRegVal);
            Reg::Add(dstVReg, tmpVReg, dstVReg, maskRegVal);
        }
        Reg::StoreAlign<T, Reg::DataCopyMode::DATA_BLOCK_COPY>(
            dst + rowIdx * vROffset, dstVReg, dstBlkStride, maskRegVal);
    }
}

template <bool isMaskBitMode, typename T>
__simd_vf__ inline void BilinearInterpolationNoRepeatModeLevel0VFImpl(
    __ubuf__ T* dst, __ubuf__ T* src0, __ubuf__ uint32_t* src0Offset, __ubuf__ T* src1,
    const BasicAPIMaskStruct maskArrStruct, const uint64_t maskCnt, const uint8_t hRepeat, const uint8_t vRepeat,
    uint16_t dstBlkStride, uint16_t vROffset, __ubuf__ uint64_t* maskBuffer)
{
    uint32_t elemCount = VecMicroGetCount<true, true, isMaskBitMode>(maskArrStruct.maskArray, maskCnt, maskBuffer);
    Reg::MaskReg fullMask = Reg::CreateMask<T>();
    Reg::MaskReg maskRegBuffer = VecMicroGetMaskReg<T, true, true, isMaskBitMode>(maskBuffer, elemCount);
    Reg::RegTensor<T> dstVRegBuf;
    Reg::RegTensor<T> srcVRegBuf0;
    Reg::RegTensor<T> srcVRegBuf1;
    Reg::RegTensor<T> tmpVRegBuf;
    Reg::RegTensor<uint32_t> idxRegBuf;

    for (uint16_t vIdx = 0; vIdx < static_cast<uint16_t>(vRepeat); ++vIdx) {
        Reg::Duplicate(dstVRegBuf, static_cast<T>(0), fullMask);
        for (uint16_t hIdx = 0; hIdx < static_cast<uint16_t>(hRepeat); ++hIdx) {
            Reg::LoadAlign(
                idxRegBuf, src0Offset + vIdx * hRepeat * DEFAULT_REPEAT_STRIDE + hIdx * DEFAULT_REPEAT_STRIDE);
            Reg::GatherB(srcVRegBuf0, src0, idxRegBuf, fullMask);

            Reg::LoadAlign<T, Reg::LoadDist::DIST_BRC_B16>(srcVRegBuf1, src1 + vIdx * hRepeat + hIdx);
            Reg::Mul(tmpVRegBuf, srcVRegBuf0, srcVRegBuf1, maskRegBuffer);
            Reg::Add(dstVRegBuf, tmpVRegBuf, dstVRegBuf, maskRegBuffer);
        }
        Reg::StoreAlign<T, Reg::DataCopyMode::DATA_BLOCK_COPY>(
            dst + vIdx * vROffset, dstVRegBuf, dstBlkStride, maskRegBuffer);
    }
}

template <bool isMaskBitMode, typename T>
__aicore__ inline void VecBilinearInterpolationLevel0Template(
    __ubuf__ T* dst, __ubuf__ T* src0, __ubuf__ uint32_t* src0Offset, __ubuf__ T* src1, const uint64_t maskArray[],
    const uint64_t maskCount, const uint8_t hRepeat, const uint8_t vRepeat, bool repeatMode, uint16_t dstBlkStride,
    uint16_t vROffset)
{
    BasicAPIMaskStruct maskArrayStruct;
    if constexpr (isMaskBitMode) {
        ASCENDC_ASSERT(maskCount == 0, "In bit mask mode, maskCount is expected to be zero.");
        maskArrayStruct = *(reinterpret_cast<const BasicAPIMaskStruct*>(maskArray));
    } else {
        ASCENDC_ASSERT(maskArray == nullptr, "In normal mask mode, maskArray pointer should be null.");
    }

    if constexpr (isMaskBitMode) {
        SetVectorMask<T>(maskArray[1], maskArray[0]); // set mask to SPR.MASK, movp in VF
    }
    if (!repeatMode) {
        BilinearInterpolationNoRepeatModeLevel0VFImpl<isMaskBitMode, T>(
            dst, src0, src0Offset, src1, maskArrayStruct, maskCount, hRepeat, vRepeat, dstBlkStride, vROffset, nullptr);
    } else {
        BilinearInterpolationRepeatModeLevel0VFImpl<isMaskBitMode, T>(
            dst, src0, src0Offset, src1, maskArrayStruct, maskCount, hRepeat, vRepeat, dstBlkStride, vROffset, nullptr);
    }
}
} // namespace Internal

// BilinearInterpolation level-0 normal
template <typename T>
__aicore__ inline void BilinearInterpolationCalc(
    const LocalTensor<T>& dstLocal, const LocalTensor<T>& src0Local, const LocalTensor<uint32_t>& src0OffsetLocal,
    const LocalTensor<T>& src1Local, uint64_t mask, uint8_t hRepeat, bool repeatMode, uint16_t dstBlkStride,
    uint16_t vROffset, uint8_t vRepeat, const LocalTensor<uint8_t>& sharedTmpBuffer)
{
    using PrimType = PrimT<T>;
    static_assert(SupportType<PrimType, half>(), "BilinearInterpolation api only support half on current device");

    __ubuf__ PrimType* dst = (__ubuf__ PrimType*)dstLocal.GetPhyAddr();
    __ubuf__ PrimType* src0 = (__ubuf__ PrimType*)src0Local.GetPhyAddr();
    __ubuf__ uint32_t* src0Offset = (__ubuf__ uint32_t*)src0OffsetLocal.GetPhyAddr();
    __ubuf__ PrimType* src1 = (__ubuf__ PrimType*)src1Local.GetPhyAddr();
    Internal::VecBilinearInterpolationLevel0Template<false>(
        dst, src0, src0Offset, src1, nullptr, mask, hRepeat, vRepeat, repeatMode, dstBlkStride, vROffset);
}

// BilinearInterpolation level-0 bitwise
template <typename T>
__aicore__ inline void BilinearInterpolationCalc(
    const LocalTensor<T>& dstLocal, const LocalTensor<T>& src0Local, const LocalTensor<uint32_t>& src0OffsetLocal,
    const LocalTensor<T>& src1Local, uint64_t mask[], uint8_t hRepeat, bool repeatMode, uint16_t dstBlkStride,
    uint16_t vROffset, uint8_t vRepeat, const LocalTensor<uint8_t>& sharedTmpBuffer)
{
    using PrimType = PrimT<T>;
    static_assert(SupportType<PrimType, half>(), "BilinearInterpolation api only support half on current device");

    __ubuf__ PrimType* dst = (__ubuf__ PrimType*)dstLocal.GetPhyAddr();
    __ubuf__ PrimType* src0 = (__ubuf__ PrimType*)src0Local.GetPhyAddr();
    __ubuf__ uint32_t* src0Offset = (__ubuf__ uint32_t*)src0OffsetLocal.GetPhyAddr();
    __ubuf__ PrimType* src1 = (__ubuf__ PrimType*)src1Local.GetPhyAddr();
    Internal::VecBilinearInterpolationLevel0Template<true>(
        dst, src0, src0Offset, src1, mask, 0, hRepeat, vRepeat, repeatMode, dstBlkStride, vROffset);
}
} // namespace AscendC
#pragma end_pipe
#endif // ASCENDC_MODULE_OPERATOR_VEC_BILINEARINTERPALATION_IMPL_H
#if defined(__UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_VEC_BILINEARINTERPOLATION_IMPL_H__)
#undef __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#undef __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_VEC_BILINEARINTERPOLATION_IMPL_H__
#endif
