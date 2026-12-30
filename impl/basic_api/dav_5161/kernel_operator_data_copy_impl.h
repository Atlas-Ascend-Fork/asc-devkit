/*
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*!
 * \file kernel_operator_data_copy_impl.h
 * \brief
 */
#if !defined(__ASCENDC_INCLUDE_INTERNAL_HEADERS__)
#pragma message( \
    "impl/basic_api/dav_5161/kernel_operator_data_copy_impl.h is an internal header file and must not be used directly. Functions or variables defined in this file may be removed in the future. Please use \"#include \"basic_api/kernel_tensor.h\"\" and use public functions or variables defined in interface headers files.")
#define __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#define __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_DATA_COPY_IMPL_H__
#endif

#ifndef ASCENDC_MODULE_OPERATOR_DATA_COPY_IMPL_H
#define ASCENDC_MODULE_OPERATOR_DATA_COPY_IMPL_H
#include "kernel_operator_common_impl.h"
#include "../kernel_utils.h"

namespace AscendC {
// all input params: need conversion by *32
constexpr uint8_t BYTE_32_ALIGN = 32; // in unit of 32 bytes
constexpr uint8_t FIX_VAL = 16;

/* **************************************************************************************************
 * DataCopy                                         *
 * ************************************************************************************************* */

// only support VecCore    PIPE_MTE2
// GM -> UB: copy_gm_to_ubuf_align_v2: support changing padding value
// Note: dst stride in normal mode is in unit of 32Bytes, in compact mode is in unit of is 1Byte
template <typename T, PaddingMode mode = PaddingMode::Normal>
__aicore__ inline void CopyGmToUbufAlignV2(
    __ubuf__ T* dst, __gm__ T* src, const uint16_t blockCount, const uint32_t blockLen, const uint8_t leftPaddingCount,
    const uint8_t rightPaddingCount, const int64_t srcStride, const int64_t dstStride, const bool isDataCopyPad,
    const bool isPad = true, const uint8_t sid = 0)
{
    // DataCopy is in unit of 32 bytes, DataCopyPad is in unit of 1byte
    uint32_t unitOfBytes = (isDataCopyPad) ? 1 : BYTE_32_ALIGN;
    uint32_t burstLength = blockLen * unitOfBytes;
    uint32_t padLength = leftPaddingCount * sizeof(T) + rightPaddingCount * sizeof(T);
    uint64_t actSrcStride = srcStride * unitOfBytes + burstLength; // GM  DataCopy:32Bytes, DataCopyPad:1Byte
    uint32_t actDstStride = 0;
    uint8_t leftPaddingCnt = leftPaddingCount;
    uint8_t rigntPaddingCnt = rightPaddingCount;
    if constexpr (mode == PaddingMode::Normal) {
        actDstStride =
            AlignUp(static_cast<uint32_t>(dstStride) * BYTE_32_ALIGN + burstLength + padLength, BYTE_32_ALIGN);
    } else {
        actDstStride = burstLength;
        rigntPaddingCnt = 0;
        leftPaddingCnt = 0;
    }
    if constexpr (sizeof(T) == B64_BYTE_SIZE) { // B64
        copy_gm_to_ubuf_align_v2(
            (__ubuf__ uint32_t*)dst, (__gm__ uint32_t*)src, sid, blockCount, burstLength, leftPaddingCnt * 2,
            rigntPaddingCnt * 2, isPad, actSrcStride, actDstStride);
    } else if constexpr (sizeof(T) == B32_BYTE_SIZE) {
        copy_gm_to_ubuf_align_v2(
            (__ubuf__ uint32_t*)dst, (__gm__ uint32_t*)src, sid, blockCount, burstLength, leftPaddingCnt,
            rigntPaddingCnt, isPad, actSrcStride, actDstStride);
    } else if constexpr (sizeof(T) == B16_BYTE_SIZE) {
        copy_gm_to_ubuf_align_v2(
            (__ubuf__ uint16_t*)dst, (__gm__ uint16_t*)src, sid, blockCount, burstLength, leftPaddingCnt,
            rigntPaddingCnt, isPad, actSrcStride, actDstStride);
    } else if constexpr (sizeof(T) == B8_BYTE_SIZE) {
        copy_gm_to_ubuf_align_v2(
            (__ubuf__ uint8_t*)dst, (__gm__ uint8_t*)src, sid, blockCount, burstLength, leftPaddingCnt, rigntPaddingCnt,
            isPad, actSrcStride, actDstStride);
    } else {
        ASSERT(false && "unsupported data type of copy from gm to ubuf on current device");
    }
}

// only support VecCore   PIPE_MTE3
// UB -> GM: copy_ubuf_to_gm_align_v2
template <typename T, PaddingMode mode = PaddingMode::Normal>
__aicore__ inline void CopyUbufToGmAlignV2(
    __gm__ T* dst, __ubuf__ T* src, const uint16_t blockCount, const uint32_t blockLen, const int64_t srcStride,
    const int64_t dstStride, const bool isDataCopyPad, const uint8_t sid = 0)
{
    // DataCopy is in unit of 32 bytes, DataCopyPad is in unit of 1byte / 32bytes
    uint32_t unitOfBytes = (isDataCopyPad) ? 1 : BYTE_32_ALIGN;
    uint32_t burstLength = blockLen * unitOfBytes;
    uint32_t actSrcStride = 0;
    if constexpr (mode == PaddingMode::Normal) {
        // UB   DataCopy:32Bytes, DataCopyPad:32Bytes
        actSrcStride = static_cast<uint32_t>(srcStride) * BYTE_32_ALIGN + burstLength;
        // srcstride should be 32B aligned
        actSrcStride = DivCeil(actSrcStride, BYTE_32_ALIGN) * BYTE_32_ALIGN;
    } else {
        actSrcStride = burstLength;
    }
    // GM   DataCopy:32Bytes, DataCopyPad:1Byte
    uint64_t actDstStride = dstStride * unitOfBytes + burstLength;
    copy_ubuf_to_gm_align_v2(dst, src, sid, blockCount, burstLength, actDstStride, actSrcStride);
}

// only support CubeCore   PIPE_MTE2
// GM -> L1: copy_gm_to_cbuf_align_v2
template <typename T>
__aicore__ inline void CopyGmToCbufAlignV2(
    __cbuf__ T* dst, __gm__ T* src, const uint32_t blockCount, const uint32_t blockLen, const uint8_t leftPadding,
    const uint8_t rightPadding, const bool isPad, const uint32_t srcStride, const uint32_t dstStride,
    const bool isDataCopyPad, const uint8_t sid = 0)
{
    uint32_t unitOfBytes = (isDataCopyPad) ? 1 : BYTE_32_ALIGN;
    uint32_t burstLength = blockLen * unitOfBytes;
    uint32_t padLength = leftPadding * sizeof(T) + rightPadding * sizeof(T);
    uint64_t actSrcStride = srcStride * unitOfBytes + burstLength;
    uint32_t actDstStride = AlignUp(dstStride * BYTE_32_ALIGN + burstLength + padLength, BYTE_32_ALIGN);

    if constexpr (sizeof(T) == B64_BYTE_SIZE) {
        copy_gm_to_cbuf_align_v2(
            (__cbuf__ uint32_t*)dst, (__gm__ uint32_t*)src, (uint8_t)sid, blockCount, burstLength, leftPadding * 2,
            rightPadding * 2, isPad, actSrcStride, actDstStride);
    } else if constexpr (sizeof(T) == B32_BYTE_SIZE) {
        copy_gm_to_cbuf_align_v2(
            (__cbuf__ uint32_t*)dst, (__gm__ uint32_t*)src, (uint8_t)sid, blockCount, burstLength, leftPadding,
            rightPadding, isPad, actSrcStride, actDstStride);
    } else if constexpr (sizeof(T) == B16_BYTE_SIZE) {
        copy_gm_to_cbuf_align_v2(
            (__cbuf__ uint16_t*)dst, (__gm__ uint16_t*)src, (uint8_t)sid, blockCount, burstLength, leftPadding,
            rightPadding, isPad, actSrcStride, actDstStride);
    } else if constexpr (sizeof(T) == B8_BYTE_SIZE) {
        copy_gm_to_cbuf_align_v2(
            (__cbuf__ uint8_t*)dst, (__gm__ uint8_t*)src, (uint8_t)sid, blockCount, burstLength, leftPadding,
            rightPadding, isPad, actSrcStride, actDstStride);
    } else {
        ASSERT(false && "unsupported data type of copy from gm to cbuf on current device");
    }
}

// only support CubeCore   PIPE_MTE3
// L1 -> GM: copy_cbuf_to_gm_align_v2
template <typename T>
__aicore__ inline void CopyCbufToGmAlignV2(
    __gm__ T* dst, __cbuf__ T* src, const uint32_t blockCount, const uint32_t blockLen, const uint32_t srcStride,
    const uint32_t dstStride, const uint8_t sid = 0)
{
    uint32_t burstLength = blockLen * BYTE_32_ALIGN;
    uint32_t actSrcStride = srcStride * BYTE_32_ALIGN + burstLength;
    uint64_t actDstStride = dstStride * BYTE_32_ALIGN + burstLength;

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5101)
    copy_cbuf_to_gm_align_v2(
        (__gm__ T*)dst, (__cbuf__ T*)src, sid, blockCount, burstLength, actDstStride, actSrcStride);
#endif

#if defined(__NPU_ARCH__) && ((__NPU_ARCH__ == 5161) || (__NPU_ARCH__ == 5165) || (__NPU_ARCH__ == 5163))
    if constexpr (SupportBytes<T, 1, 2>()) {
        // ISA/API: Is the ND matrix number to be moved
        uint64_t ndNum = 1;
        // ISA/API: unit of element
        uint32_t loop2SizeFull = static_cast<uint32_t>(burstLength / sizeof(T));
        // ISA/API: unit of element
        uint32_t loop3Size = blockCount;
        // ISA: loop2SrcStride = 1, and does not to be set by programmer.
        constexpr uint64_t loop2SrcStride = 1;
        // ISA: unit of C0_size(32B)
        uint64_t loop3SrcStride = DivCeil(actSrcStride, BYTE_32_ALIGN);
        // ISA: unit of C0_size(32B)
        uint64_t loop4SrcStride = 0;
        // ISA: unit of byte
        uint64_t loop2DstStride = actDstStride;
        // ISA: unit of byte
        uint64_t loop4DstStride = 0;

        // SPR.FIXP_NZ_PARA
        uint64_t config = ndNum | (loop4SrcStride << 16) | (loop4DstStride << 32);
        set_fixp_nz_para(config);

        constexpr uint16_t MAX_LOOP2_SIZE = 0xffe0;
        if (likely(loop2SizeFull <= MAX_LOOP2_SIZE)) {
            fix_cbuf_to_gm(
                dst, src, loop3Size, (uint16_t)loop2SizeFull, loop2DstStride, loop3SrcStride, loop2SrcStride,
                fixp_trans_mode_t::NORMAL_DMA, sid);
        } else {
            uint64_t numChunks = DivCeil(loop2SizeFull, MAX_LOOP2_SIZE);
            for (uint64_t i = 0; i < numChunks; i++) {
                uint16_t chunkLoop2Size =
                    (uint16_t)((i == numChunks - 1) ? (loop2SizeFull - i * MAX_LOOP2_SIZE) : MAX_LOOP2_SIZE);
                fix_cbuf_to_gm(
                    dst + i * MAX_LOOP2_SIZE, src + i * MAX_LOOP2_SIZE, loop3Size, chunkLoop2Size, loop2DstStride,
                    loop3SrcStride, loop2SrcStride, fixp_trans_mode_t::NORMAL_DMA, sid);
            }
        }
    } else {
        ASSERT(false && "fix copy only support type b8/b16 on current device");
    }
#endif
}

template <typename T>
__aicore__ inline void DataCopyGM2UBImpl(__ubuf__ T* dst, __gm__ T* src, const DataCopyParams& intriParams)
{
    CopyGmToUbufAlignV2(
        dst, src, intriParams.blockCount, intriParams.blockLen, 0, 0, intriParams.srcStride, intriParams.dstStride,
        false, true, intriParams.sid);
}

template <typename T>
__aicore__ inline void DataCopyGM2L1Impl(__cbuf__ T* dst, __gm__ T* src, const DataCopyParams& intriParams)
{
    CopyGmToCbufAlignV2(
        dst, src, intriParams.blockCount, intriParams.blockLen, 0, 0, false, intriParams.srcStride,
        intriParams.dstStride, false, intriParams.sid);
}

template <typename T>
__aicore__ inline void DataCopyUB2GMImpl(__gm__ T* dst, __ubuf__ T* src, const DataCopyParams& intriParams)
{
#ifdef ASCENDC_CPU_DEBUG
    DataCopyWithAtomic(dst, src, intriParams);
#endif // ASCENDC_CPU_DEBUG
    CopyUbufToGmAlignV2(
        dst, src, intriParams.blockCount, intriParams.blockLen, intriParams.srcStride, intriParams.dstStride, false,
        intriParams.sid);
}

template <typename T>
__aicore__ inline void DataCopyUB2UBImpl(__ubuf__ T* dst, __ubuf__ T* src, const DataCopyParams& intriParams)
{
    // 当前#1018实现有问题，需要手动拼1017的config值
    uint64_t config = ((uint64_t)intriParams.dstStride << 48) + (((uint64_t)intriParams.srcStride) << 32) +
                      (((uint64_t)intriParams.blockLen) << 16) + ((uint64_t)intriParams.blockCount);
    copy_ubuf_to_ubuf((__ubuf__ void*)dst, (__ubuf__ void*)src, config);
}

template <typename T>
__aicore__ inline void DataCopyUB2L1Impl(__cbuf__ T* dst, __ubuf__ T* src, const DataCopyParams& intriParams)
{
    copy_ubuf_to_cbuf(
        (__cbuf__ void*)dst, (__ubuf__ void*)src, (uint8_t)0, intriParams.blockCount, intriParams.blockLen,
        intriParams.srcStride, intriParams.dstStride);
}

template <typename T>
__aicore__ inline void DataCopyL12UBImpl(__ubuf__ T* dst, __cbuf__ T* src, const DataCopyParams& intriParams)
{
    if constexpr (SupportBytes<T, 1, 2>()) {
        constexpr uint32_t POS_LOOP3_SIZE = 40;
        constexpr uint32_t POS_MODE = 61;
        constexpr uint32_t POS_LOOP4_SRC_STRIDE = 48;

        uint64_t xm = 0;
        xm |= ((uint64_t)intriParams.blockLen * 32 / sizeof(T)) << POS_LOOP3_SIZE;
        xm |= (uint64_t)fixp_trans_mode_t::NORMAL_DMA << POS_MODE;

        uint64_t xt = ((uint64_t)intriParams.blockLen + (uint64_t)intriParams.srcStride);

        uint64_t config = 0;
        config |= (uint64_t)intriParams.blockCount;
        config |= ((uint64_t)intriParams.blockLen + (uint64_t)intriParams.dstStride) << POS_LOOP4_SRC_STRIDE;

        set_fixp_nz_para(config);
        fix_cbuf_to_ubuf((__ubuf__ int8_t*)dst, (__cbuf__ int8_t*)src, xm, xt);
    } else {
        ASSERT(false && "fix copy only support type b8/b16 on current device");
    }
}

template <typename T>
__aicore__ inline void DataCopyL12GMImpl(__gm__ T* dst, __cbuf__ T* src, const DataCopyParams& intriParams)
{
    CopyCbufToGmAlignV2(
        dst, src, intriParams.blockCount, intriParams.blockLen, intriParams.srcStride, intriParams.dstStride,
        intriParams.sid);
}

template <typename T>
__aicore__ inline void DataCopyL12BTImpl(
    const uint64_t dst, __cbuf__ T* src, const uint16_t isenableConv, const DataCopyParams& intriParams)
{
    uint8_t fixVal = 0;
    if constexpr (std::is_same<T, half>::value) {
        fixVal = intriParams.fixShiftVal == 0 ? FIX_VAL : intriParams.fixShiftVal;
    }
    if constexpr (
        std::is_same<T, bfloat16_t>::value || std::is_same<T, float>::value || std::is_same<T, int32_t>::value ||
        std::is_same<T, half>::value) {
        // the destination gap size must be even.
        uint16_t dstStrideAlign = AlignUp(intriParams.dstStride, 2);
        copy_cbuf_to_bt(
            dst, src, isenableConv, intriParams.blockCount, intriParams.blockLen, intriParams.srcStride, dstStrideAlign,
            fixVal);
    } else {
        ASSERT(false && "unsupported data type of copy from cbuf to bt on current device");
    }
}

template <typename T>
__aicore__ inline void DataCopyL12FBImpl(uint64_t dst, __cbuf__ T* src, const DataCopyParams& intriParams)
{
    dst &= static_cast<uint64_t>(0xFFFF);
    constexpr uint8_t POS_DST_MEM_BLOCK = 16;
    dst |= static_cast<uint64_t>(intriParams.postProcBufBlock & 0x7) << POS_DST_MEM_BLOCK;

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5101)
    copy_cbuf_to_fbuf_v2(
        (__fbuf__ void*)dst, (__cbuf__ void*)src, intriParams.blockCount, intriParams.blockLen, intriParams.srcStride,
        intriParams.dstStride);
#else
    copy_cbuf_to_fbuf_v2(
        (__fbuf__ void*)dst, (__cbuf__ void*)src, false, intriParams.blockCount, intriParams.blockLen,
        intriParams.srcStride, intriParams.dstStride);
#endif
}

template <typename T>
__aicore__ inline void DataCopyL12PTImpl(const uint64_t dst, __cbuf__ T* src, const DataCopyParams& intriParams)
{
    copy_cbuf_to_pt(
        dst, (__cbuf__ void*)src, intriParams.blockCount, intriParams.blockLen, intriParams.srcStride,
        intriParams.dstStride);
}

/* **************************************************************************************************
 * ND2NZ                                         *
 * ************************************************************************************************* */
// Small C0 Mode: only when D value <= 4 can enable
__aicore__ inline void SmallC0Checker(bool enableSmallC0, uint16_t dValue)
{
    if (enableSmallC0) {
        ASCENDC_ASSERT((dValue <= 4), {
            KERNEL_LOG(
                KERNEL_ERROR, "Small C0 requires dValue to be at most 4, got %u.", static_cast<unsigned int>(dValue));
        });
    }
}

template <typename T, bool enableSmallC0 = false>
__aicore__ inline void DataCopyGM2L1ND2NZImplBase(
    __cbuf__ T* dst, __gm__ T* src, const Nd2NzParams& intriParams, const uint8_t cacheMode = 0)
{
    SmallC0Checker(enableSmallC0, intriParams.dValue);

    if constexpr (g_gm_overflow_check) {
        __gm__ uint8_t* workSpace = GetSysWorkSpacePtr();
        AscendCUtils::CheckGmMemOverflowNd2Nz(src, workSpace, true, intriParams);
    }

    uint16_t loop2DstStride = intriParams.dstNzNStride;  // loop2DstStride = dst_nz_n_stride
    uint16_t loop3DstStride = intriParams.dstNzC0Stride; // loop3_dst_stride = dst_nz_c0_Stride
    // loop4DstStride: dst_nz_matrix_stride * size_of_dst_type / C0_size
    uint16_t loop4DstStride = static_cast<uint16_t>(intriParams.dstNzMatrixStride * sizeof(T) / ONE_BLK_SIZE);

    uint64_t mte2NzPara = static_cast<uint64_t>(loop4DstStride) << 48; // MTE2_NZ_PARA[63:48]
    mte2NzPara |= static_cast<uint64_t>(loop3DstStride) << 32;         // MTE2_NZ_PARA[47:32]
    mte2NzPara |= static_cast<uint64_t>(loop2DstStride) << 16;         // MTE2_NZ_PARA[31:16]
    mte2NzPara |= static_cast<uint64_t>(intriParams.ndNum);            // MTE2_NZ_PARA[15:0]
    set_mte2_nz_para(mte2NzPara); // CCE: store parameters for ND2NZ DMA instructions

    // input params: srcDValue, srcNdMatrixStride                        unit of element nums
    // expected params for ISA: loop1_src_stride, loop4SrcStride       uint of bytes
    // loop1SrcStride = srcD * sizeof(srcType)     loop4SrcStride = srcNdMatrixStride * sizeof(srcType)
    uint64_t loop1SrcStride = intriParams.srcDValue * sizeof(T);
    uint64_t loop4SrcStride = intriParams.srcNdMatrixStride * sizeof(T);
    // config0 -> Xm: [3:0]=sid [43:4]=loop1_src_stride(bytes) [47:44]=cacheMode [63:48]=N
    uint64_t config0 =
        (((uint64_t)intriParams.sid & 0xf) << 0 | (loop1SrcStride & 0xffffffffff) << 4 |
         ((uint64_t)cacheMode & 0xf) << 44 | ((uint64_t)intriParams.nValue & 0xffff) << 48);
    // config1 -> Xt: [20:0]=D [60:21]=loop4_src_stride(bytes) [61]=SMALLC_EN [63:62]=reserved
    uint64_t config1 =
        (((uint64_t)intriParams.dValue & 0x1fffff) << 0 | (loop4SrcStride & 0xffffffffff) << 21 |
         ((uint64_t)enableSmallC0 & 0x1) << 61);
    if constexpr (sizeof(T) == B8_BYTE_SIZE) {
        copy_gm_to_cbuf_multi_nd2nz((__cbuf__ int8_t*)dst, (__gm__ int8_t*)src, config0, config1);
    }
    if constexpr (sizeof(T) == B16_BYTE_SIZE) {
        copy_gm_to_cbuf_multi_nd2nz((__cbuf__ half*)dst, (__gm__ half*)src, config0, config1);
    }
    if constexpr (sizeof(T) == B32_BYTE_SIZE) {
        copy_gm_to_cbuf_multi_nd2nz((__cbuf__ float*)dst, (__gm__ float*)src, config0, config1);
    }
}

template <typename T, bool enableSmallC0 = false>
__aicore__ inline void DataCopyGM2L1ND2NZImpl(
    __cbuf__ T* dst, __gm__ T* src, const Nd2NzParams& intriParams, const uint8_t cacheMode = 0)
{
    if constexpr (g_gm_overflow_check) {
        __gm__ uint8_t* workSpace = GetSysWorkSpacePtr();
        AscendCUtils::CheckGmMemOverflowNd2Nz(src, workSpace, true, intriParams);
    }
    DataCopyGM2L1ND2NZImplBase<T, enableSmallC0>((__cbuf__ T*)dst, (__gm__ T*)src, intriParams, cacheMode);
}

template <typename T>
__aicore__ inline void DataCopyGM2UBND2NZImpl(
    __ubuf__ T* dst, __gm__ T* src, const Nd2NzParams& intriParams, const uint8_t cacheMode = 0)
{
    ASSERT(false && "unsupported data copy GM to UB ND2NZ on current device");
}

/* **************************************************************************************************
 * DN2NZ                                         *
 * ************************************************************************************************* */

template <typename T>
__aicore__ inline void DataCopyGM2L1DN2NZImplBase(
    __cbuf__ T* dst, __gm__ T* src, const Dn2NzParams& intriParams, bool enableSmallC0, const uint8_t cacheMode = 0)
{
    SmallC0Checker(enableSmallC0, intriParams.dValue);

    if constexpr (g_gm_overflow_check) {
        __gm__ uint8_t* workSpace = GetSysWorkSpacePtr();
        AscendCUtils::CheckGmMemOverflowDn2Nz(src, workSpace, true, intriParams);
    }

    uint16_t loop2DstStride = intriParams.dstNzNStride;  // loop2DstStride = dst_nz_n_stride
    uint16_t loop3DstStride = intriParams.dstNzC0Stride; // loop3_dst_stride = dst_nz_c0_Stride
    // loop4DstStride: dst_nz_matrix_stride * size_of_dst_type / C0_size
    uint16_t loop4DstStride = static_cast<uint16_t>(intriParams.dstNzMatrixStride * sizeof(T) / ONE_BLK_SIZE);

    uint64_t mte2NzPara = static_cast<uint64_t>(loop4DstStride) << 48; // MTE2_NZ_PARA[63:48]
    mte2NzPara |= static_cast<uint64_t>(loop3DstStride) << 32;         // MTE2_NZ_PARA[47:32]
    mte2NzPara |= static_cast<uint64_t>(loop2DstStride) << 16;         // MTE2_NZ_PARA[31:16]
    mte2NzPara |= static_cast<uint64_t>(intriParams.dnNum);            // MTE2_NZ_PARA[15:0]
    set_mte2_nz_para(mte2NzPara); // CCE: store parameters for DN2NZ DMA instructions

    // input params: srcDValue, srcDnMatrixStride                        unit of element nums
    // expected params for ISA: loop1_src_stride, loop4SrcStride       uint of bytes
    // loop1SrcStride = srcD * sizeof(srcType)     loop4SrcStride = srcDnMatrixStride * sizeof(srcType)
    uint64_t loop1SrcStride = intriParams.srcDValue * sizeof(T);
    uint64_t loop4SrcStride = intriParams.srcDnMatrixStride * sizeof(T);

    copy_gm_to_cbuf_multi_dn2nz(
        (__cbuf__ T*)dst, (__gm__ T*)src, intriParams.sid, loop1SrcStride, cacheMode, intriParams.nValue,
        intriParams.dValue, loop4SrcStride, enableSmallC0);
}

template <typename T>
__aicore__ inline void DataCopyGM2L1DN2NZImpl(
    __cbuf__ T* dst, __gm__ T* src, const Dn2NzParams& intriParams, bool enableSmallC0, const uint8_t cacheMode = 0)
{
    if constexpr (g_gm_overflow_check) {
        __gm__ uint8_t* workSpace = GetSysWorkSpacePtr();
        AscendCUtils::CheckGmMemOverflowDn2Nz(src, workSpace, true, intriParams);
    }
    if constexpr (SupportType<T, fp4x2_e2m1_t, fp4x2_e1m2_t>()) {
        ASCENDC_ASSERT((intriParams.nValue % 2 == 0), {
            KERNEL_LOG(
                KERNEL_ERROR, "A 4-bit source dtype requires an even inner axis (nValue); got %u.",
                static_cast<unsigned int>(intriParams.nValue));
        });
        // data is transferred based on the b8 type, and parameters are set based on the b8 type
        DataCopyGM2L1DN2NZImplBase((__cbuf__ uint8_t*)dst, (__gm__ uint8_t*)src, intriParams, enableSmallC0, cacheMode);
    } else {
        DataCopyGM2L1DN2NZImplBase((__cbuf__ T*)dst, (__gm__ T*)src, intriParams, enableSmallC0, cacheMode);
    }
}

template <typename T>
__aicore__ inline void DataCopyUB2L1ND2NZImpl(__cbuf__ T* dst, __ubuf__ T* src, const Nd2NzParams& intriParams)
{
    uint16_t ndNum = intriParams.ndNum;
    uint16_t nValue = intriParams.nValue;
    uint16_t dValue = intriParams.dValue;
    uint16_t srcNdMatrixStride = intriParams.srcNdMatrixStride;
    uint16_t srcDValue = intriParams.srcDValue;
    uint16_t dstNzC0Stride = intriParams.dstNzC0Stride;
    uint16_t dstNzNStride = intriParams.dstNzNStride;
    uint16_t dstNzMatrixStride = intriParams.dstNzMatrixStride;

    ASCENDC_DEBUG_ASSERT(
        ((dValue * sizeof(T)) % BYTE_32_ALIGN == 0),
        KERNEL_LOG_INTERNAL(KERNEL_ERROR, "dValue should be 32B aligned."));
    ASCENDC_DEBUG_ASSERT(
        ((srcNdMatrixStride * sizeof(T)) % BYTE_32_ALIGN == 0),
        KERNEL_LOG_INTERNAL(
            KERNEL_ERROR,
            "srcNdMatrixStride input is %llu elements. The checked size is %llu bytes and must be 32B aligned.",
            static_cast<unsigned long long>(intriParams.srcNdMatrixStride),
            static_cast<unsigned long long>(srcNdMatrixStride * sizeof(T))));
    ASCENDC_DEBUG_ASSERT(
        ((srcDValue * sizeof(T)) % BYTE_32_ALIGN == 0),
        KERNEL_LOG_INTERNAL(
            KERNEL_ERROR, "srcDValue input is %llu elements. The checked size is %llu bytes and must be 32B aligned.",
            static_cast<unsigned long long>(intriParams.srcDValue),
            static_cast<unsigned long long>(srcDValue * sizeof(T))));
    ASCENDC_DEBUG_ASSERT(
        ((dstNzMatrixStride * sizeof(T)) % BYTE_32_ALIGN == 0),
        KERNEL_LOG_INTERNAL(
            KERNEL_ERROR,
            "dstNzMatrixStride input is %u elements. The checked size is %llu bytes and must be 32B aligned.",
            static_cast<unsigned int>(intriParams.dstNzMatrixStride),
            static_cast<unsigned long long>(dstNzMatrixStride * sizeof(T))));

    uint32_t elementsPerBlock = ONE_BLK_SIZE / sizeof(T);
    uint32_t NBlockSize = dValue / elementsPerBlock;
    for (uint32_t ndIdx = 0; ndIdx < ndNum; ++ndIdx) {
        for (int i = 0; i < NBlockSize; ++i) {
            uint32_t offsetDst = ndIdx * dstNzMatrixStride + i * elementsPerBlock * dstNzC0Stride;
            uint32_t offsetSrc = ndIdx * srcNdMatrixStride + i * elementsPerBlock;
            copy_ubuf_to_cbuf(
                dst + offsetDst, src + offsetSrc, 0, nValue, 1, srcDValue / elementsPerBlock - 1, dstNzNStride - 1);
        }
    }
}

/* **************************************************************************************************
 * NZ2ND                                         *
 * ************************************************************************************************* */

template <typename T>
__aicore__ inline void DataCopyL12GMNZ2NDImpl(__gm__ T* dst, __cbuf__ T* src, const Nz2NdParamsFull& intriParams)
{
    if constexpr (SupportBytes<T, 1, 2>()) {
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5101)
        // ISA/API: Is the ND matrix number to be moved
        uint64_t ndNum = intriParams.ndNum;
        // ISA/API: unit of element
        uint16_t loop2Size = intriParams.nValue;
        // ISA/API: unit of element
        uint32_t loop3Size = intriParams.dValue;
        // ISA: loop2SrcStride = 1, and does not to be set by programmer.
        constexpr uint64_t loop2SrcStride = 1;
        // ISA: unit of C0_size(32B)    API: unit of 16 elements
        uint64_t loop3SrcStride = intriParams.srcNStride * sizeof(T) >> 1;
        // ISA: unit of C0_size(32B)    API: unit of 256 elements
        uint64_t loop4SrcStride = intriParams.srcNdMatrixStride * sizeof(T) * 8;
        // ISA: unit of byte    API: unit of element
        uint64_t loop2DstStride = intriParams.dstDStride * sizeof(T);
        // ISA: unit of byte    API: unit of element
        uint64_t loop4DstStride = intriParams.dstNdMatrixStride * sizeof(T);

        // SPR.FIXP_NZ_PARA
        uint64_t config = ndNum | (loop2SrcStride << 16) | (loop3SrcStride << 32) | (loop4SrcStride << 48);
        set_fixp_nz_para(config);

        fix_cbuf_to_gm(
            dst, src, loop2DstStride, loop3Size, fixp_trans_mode_t::NZ2ND, loop4DstStride, loop2Size, intriParams.sid);
#endif

#if defined(__NPU_ARCH__) && ((__NPU_ARCH__ == 5161) || (__NPU_ARCH__ == 5165) || (__NPU_ARCH__ == 5163))
        // ISA/API: Is the ND matrix number to be moved
        uint64_t ndNum = intriParams.ndNum;
        // ISA/API: unit of element
        uint16_t loop2Size = intriParams.nValue;
        // ISA/API: unit of element
        uint32_t loop3Size = intriParams.dValue;
        // ISA: loop2SrcStride = 1, and does not to be set by programmer.
        constexpr uint64_t loop2SrcStride = 1;
        // ISA: unit of C0_size(32B)    API: unit of 16 elements
        uint64_t loop3SrcStride = intriParams.srcNStride * sizeof(T) >> 1;
        // ISA: unit of C0_size(32B)    API: unit of 256 elements
        uint64_t loop4SrcStride = intriParams.srcNdMatrixStride * sizeof(T) * 8;
        // ISA: unit of byte    API: unit of element
        uint64_t loop2DstStride = intriParams.dstDStride * sizeof(T);
        // ISA: unit of byte    API: unit of element
        uint64_t loop4DstStride = intriParams.dstNdMatrixStride * sizeof(T);

        // SPR.FIXP_NZ_PARA
        uint64_t config = ndNum | (loop4SrcStride << 16) | (loop4DstStride << 32);
        set_fixp_nz_para(config);

        fix_cbuf_to_gm(
            dst, src, loop3Size, loop2Size, loop2DstStride, loop3SrcStride, loop2SrcStride, fixp_trans_mode_t::NZ2ND,
            intriParams.sid);
#endif
    } else {
        ASSERT(false && "Fix copy supports only b8/b16 types on this device.");
    }
}

template <typename T>
__aicore__ inline void DataCopyL12UBNZ2NDImpl(__ubuf__ T* dst, __cbuf__ T* src, const Nz2NdParamsFull& intriParams)
{
    if constexpr (SupportBytes<T, 1, 2>()) {
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5101)
        // ISA/API: Is the ND matrix number to be moved
        uint64_t ndNum = intriParams.ndNum;
        // ISA/API: unit of element
        uint16_t loop2Size = intriParams.nValue;
        // ISA/API: unit of element
        uint32_t loop3Size = intriParams.dValue;
        // ISA: loop2SrcStride = 1, and does not to be set by programmer.
        constexpr uint64_t loop2SrcStride = 1;
        // ISA: unit of C0_size(32B)    API: unit of 16 elements
        uint64_t loop3SrcStride = intriParams.srcNStride * sizeof(T) >> 1;
        // ISA: unit of C0_size(32B)    API: unit of 256 elements
        uint64_t loop4SrcStride = intriParams.srcNdMatrixStride * sizeof(T) * 8;
        // ISA: unit of byte    API: unit of element
        uint64_t loop2DstStride = intriParams.dstDStride * sizeof(T);
        // ISA: unit of byte    API: unit of element
        uint64_t loop4DstStride = intriParams.dstNdMatrixStride * sizeof(T);

        // SPR.FIXP_NZ_PARA
        uint64_t config = ndNum | (loop2SrcStride << 16) | (loop3SrcStride << 32) | (loop4SrcStride << 48);
        set_fixp_nz_para(config);

        fix_cbuf_to_ubuf(dst, src, loop2DstStride, loop3Size, fixp_trans_mode_t::NZ2ND, loop4DstStride, loop2Size);
#endif

#if defined(__NPU_ARCH__) && ((__NPU_ARCH__ == 5161) || (__NPU_ARCH__ == 5165) || (__NPU_ARCH__ == 5163))
        // ISA/API: Is the ND matrix number to be moved
        uint64_t ndNum = intriParams.ndNum;
        // ISA/API: unit of element
        uint16_t loop2Size = intriParams.nValue;
        // ISA/API: unit of element
        uint32_t loop3Size = intriParams.dValue;
        // ISA: loop2SrcStride = 1, and does not to be set by programmer.
        constexpr uint64_t loop2SrcStride = 1;
        // ISA: unit of C0_size(32B)    API: unit of 16 elements
        uint64_t loop3SrcStride = intriParams.srcNStride * sizeof(T) >> 1;
        // ISA: unit of C0_size(32B)    API: unit of 256 elements
        uint64_t loop4SrcStride = intriParams.srcNdMatrixStride * sizeof(T) * 8;
        // ISA: unit of byte    API: unit of element
        uint64_t loop2DstStride = intriParams.dstDStride * sizeof(T);
        // ISA: unit of byte    API: unit of element
        uint64_t loop4DstStride = intriParams.dstNdMatrixStride * sizeof(T);

        // SPR.FIXP_NZ_PARA
        uint64_t config = ndNum | (loop4SrcStride << 16) | (loop4DstStride << 32);
        set_fixp_nz_para(config);

        fix_cbuf_to_ubuf(
            dst, src, loop3Size, loop2Size, loop2DstStride, loop3SrcStride, loop2SrcStride, fixp_trans_mode_t::NZ2ND);
#endif
    } else {
        ASSERT(false && "Fix copy supports only b8/b16 types on this device.");
    }
}

template <typename T>
__aicore__ inline void DataCopyUB2GMNZ2NDImpl(__gm__ T* dst, __ubuf__ T* src, const Nz2NdParamsFull& intriParams)
{
    ASSERT(false && "unsupported data copy UB to GM NZ2ND on current device");
}

/* **************************************************************************************************
 * NZ2DN                                         *
 * ************************************************************************************************* */
template <typename T>
__aicore__ inline void DataCopyL12GMNZ2DNImpl(__gm__ T* dst, __cbuf__ T* src, const Nz2DnParamsFull& intriParams)
{
    if constexpr (SupportBytes<T, 1, 2>()) {
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5101)
        // ISA/API: Is the ND matrix number to be moved
        uint64_t dnNum = intriParams.dnNum;
        // ISA/API: unit of element
        uint16_t loop2Size = intriParams.nValue;
        // ISA/API: unit of element
        uint32_t loop3Size = intriParams.dValue;
        // ISA: loop2SrcStride = 1, and does not to be set by programmer.
        constexpr uint64_t loop2SrcStride = 1;
        // ISA: unit of C0_size(32B)    API: unit of 16 elements
        uint64_t loop3SrcStride = intriParams.srcNStride * sizeof(T) >> 1;
        // ISA: unit of C0_size(32B)    API: unit of 256 elements
        uint64_t loop4SrcStride = intriParams.srcNzMatrixStride * sizeof(T) * 8;
        // ISA: unit of byte    API: unit of element
        uint64_t loop2DstStride = intriParams.dstNStride * sizeof(T);
        // ISA: unit of byte    API: unit of element
        uint64_t loop4DstStride = intriParams.dstDnMatrixStride * sizeof(T);

        // SPR.FIXP_NZ_PARA
        uint64_t config = dnNum | (loop2SrcStride << 16) | (loop3SrcStride << 32) | (loop4SrcStride << 48);
        set_fixp_nz_para(config);

        fix_cbuf_to_gm(
            dst, src, loop2DstStride, loop3Size, fixp_trans_mode_t::NZ2DN, loop4DstStride, loop2Size, intriParams.sid);
#endif

#if defined(__NPU_ARCH__) && ((__NPU_ARCH__ == 5161) || (__NPU_ARCH__ == 5165) || (__NPU_ARCH__ == 5163))
        // ISA/API: Is the ND matrix number to be moved
        uint64_t dnNum = intriParams.dnNum;
        // ISA/API: unit of element
        uint16_t loop2Size = intriParams.nValue;
        // ISA/API: unit of element
        uint32_t loop3Size = intriParams.dValue;
        // ISA: loop2SrcStride = 1, and does not to be set by programmer.
        constexpr uint64_t loop2SrcStride = 1;
        // ISA: unit of C0_size(32B)    API: unit of 16 elements
        uint64_t loop3SrcStride = intriParams.srcNStride * sizeof(T) >> 1;
        // ISA: unit of C0_size(32B)    API: unit of 256 elements
        uint64_t loop4SrcStride = intriParams.srcNzMatrixStride * sizeof(T) * 8;
        // ISA: unit of byte    API: unit of element
        uint64_t loop2DstStride = intriParams.dstNStride * sizeof(T);
        // ISA: unit of byte    API: unit of element
        uint64_t loop4DstStride = intriParams.dstDnMatrixStride * sizeof(T);

        // SPR.FIXP_NZ_PARA
        uint64_t config = dnNum | (loop4SrcStride << 16) | (loop4DstStride << 32);
        set_fixp_nz_para(config);

        fix_cbuf_to_gm(
            dst, src, loop3Size, loop2Size, loop2DstStride, loop3SrcStride, loop2SrcStride, fixp_trans_mode_t::NZ2DN,
            intriParams.sid);
#endif
    } else {
        ASSERT(false && "Fix copy supports only b8/b16 types on this device.");
    }
}

template <typename T>
__aicore__ inline void DataCopyL12UBNZ2DNImpl(__ubuf__ T* dst, __cbuf__ T* src, const Nz2DnParamsFull& intriParams)
{
    if constexpr (SupportBytes<T, 1, 2>()) {
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5101)
        // ISA/API: Is the ND matrix number to be moved
        uint64_t dnNum = intriParams.dnNum;
        // ISA/API: unit of element
        uint16_t loop2Size = intriParams.nValue;
        // ISA/API: unit of element
        uint32_t loop3Size = intriParams.dValue;
        // ISA: loop2SrcStride = 1, and does not to be set by programmer.
        constexpr uint64_t loop2SrcStride = 1;
        // ISA: unit of C0_size(32B)    API: unit of 16 elements
        uint64_t loop3SrcStride = intriParams.srcNStride * sizeof(T) >> 1;
        // ISA: unit of C0_size(32B)    API: unit of 256 elements
        uint64_t loop4SrcStride = intriParams.srcNzMatrixStride * sizeof(T) * 8;
        // ISA: unit of byte    API: unit of element
        uint64_t loop2DstStride = intriParams.dstNStride * sizeof(T);
        // ISA: unit of byte    API: unit of element
        uint64_t loop4DstStride = intriParams.dstDnMatrixStride * sizeof(T);

        // SPR.FIXP_NZ_PARA
        uint64_t config = dnNum | (loop2SrcStride << 16) | (loop3SrcStride << 32) | (loop4SrcStride << 48);
        set_fixp_nz_para(config);

        fix_cbuf_to_ubuf(dst, src, loop2DstStride, loop3Size, fixp_trans_mode_t::NZ2DN, loop4DstStride, loop2Size);
#endif

#if defined(__NPU_ARCH__) && ((__NPU_ARCH__ == 5161) || (__NPU_ARCH__ == 5165) || (__NPU_ARCH__ == 5163))
        // ISA/API: Is the ND matrix number to be moved
        uint64_t dnNum = intriParams.dnNum;
        // ISA/API: unit of element
        uint16_t loop2Size = intriParams.nValue;
        // ISA/API: unit of element
        uint32_t loop3Size = intriParams.dValue;
        // ISA: loop2SrcStride = 1, and does not to be set by programmer.
        constexpr uint64_t loop2SrcStride = 1;
        // ISA: unit of C0_size(32B)    API: unit of 16 elements
        uint64_t loop3SrcStride = intriParams.srcNStride * sizeof(T) >> 1;
        // ISA: unit of C0_size(32B)    API: unit of 256 elements
        uint64_t loop4SrcStride = intriParams.srcNzMatrixStride * sizeof(T) * 8;
        // ISA: unit of byte    API: unit of element
        uint64_t loop2DstStride = intriParams.dstNStride * sizeof(T);
        // ISA: unit of byte    API: unit of element
        uint64_t loop4DstStride = intriParams.dstDnMatrixStride * sizeof(T);

        // SPR.FIXP_NZ_PARA
        uint64_t config = dnNum | (loop4SrcStride << 16) | (loop4DstStride << 32);
        set_fixp_nz_para(config);

        fix_cbuf_to_ubuf(
            dst, src, loop3Size, loop2Size, loop2DstStride, loop3SrcStride, loop2SrcStride, fixp_trans_mode_t::NZ2DN);
#endif
    } else {
        ASSERT(false && "Fix copy supports only b8/b16 types on this device.");
    }
}

template <typename T>
__aicore__ inline void DataCopyUB2GMNZ2DNImpl(__gm__ T* dst, __ubuf__ T* src, const Nz2DnParamsFull& intriParams)
{
    ASSERT(false && "unsupported data copy UB to GM NZ2DN on current device");
}

/* **************************************************************************************************
 * Copy                                             *
 * ************************************************************************************************* */

// Copy::Level 0 - mask bit mode
template <typename T, bool isSetMask = true>
__aicore__ inline void CopyImpl(
    __ubuf__ T* dst, __ubuf__ T* src, const uint64_t mask[2], const uint8_t repeatTimes,
    const CopyRepeatParams& repeatParams)
{
    ASSERT(false && "unsupported data copy from gm to ubuf nd2nz on this version");
}

// Copy::Level 0 - mask count mode
template <typename T, bool isSetMask>
__aicore__ inline void CopyImpl(
    __ubuf__ T* dst, __ubuf__ T* src, const uint64_t mask, const uint8_t repeatTimes,
    const CopyRepeatParams& repeatParams)
{
    ASSERT(false && "unsupported data copy from gm to ubuf nd2nz on this version");
}

/* **************************************************************************************************
 * DataCopy Enhanced                                             *
 * ************************************************************************************************* */

template <typename T, typename U>
__aicore__ inline void DataCopyL12L0CImpl(
    __cc__ T* dst, __cbuf__ U* src, const DataCopyParams& intriParams, const DataCopyEnhancedParams& enhancedParams)
{
    ASSERT(false && "unsupported data copy L1 to L0C on current device");
}

template <typename T, typename U>
__aicore__ inline void DataCopyL0C2UBImpl(
    __ubuf__ T* dst, __cc__ U* src, const DataCopyParams& intriParams, const DataCopyEnhancedParams& enhancedParams)
{
    ASSERT(false && "unsupported data copy L0C to UB on current device");
}

template <typename T, typename U>
__aicore__ inline void DataCopyL0C2L1Impl(__cbuf__ T* dst, __cc__ U* src, const DataCopyCO12DstParams& intriParams)
{
    ASCENDC_ASSERT(false, { KERNEL_LOG(KERNEL_ERROR, "unsupported data copy L0C to L1 on current device"); });
}

template <typename T, typename U>
__aicore__ inline void DataCopyL0C2GMImpl(__gm__ T* dst, __cc__ U* src, const DataCopyCO12DstParams& intriParams)
{
    ASCENDC_ASSERT(false, { KERNEL_LOG(KERNEL_ERROR, "unsupported data copy L0C to GM on current device"); });
}

template <typename T, typename U>
__aicore__ inline void DataCopyUB2L0CImpl(
    __cc__ T* dst, __ubuf__ U* src, const DataCopyParams& intriParams, const DataCopyEnhancedParams& enhancedParams)
{
    ASSERT(false && "unsupported data copy UB to L0C on current device");
}

template <typename T>
__aicore__ inline void DataCopySliceGm2UBImpl(__ubuf__ T* dst, __gm__ T* src, const DataCopyParams& intriParams)
{
    uint32_t offsetSrc = 0;
    uint32_t offsetDst = 0;
    for (uint32_t i = 0; i < intriParams.blockCount; i++) {
        offsetSrc = i * (intriParams.blockLen * ONE_BLK_SIZE + intriParams.srcStride);
        offsetDst = i * (intriParams.blockLen * ONE_BLK_SIZE + intriParams.dstStride);
        DataCopyGM2UBImpl(
            dst + offsetDst / sizeof(T), src + offsetSrc / sizeof(T), {1, intriParams.blockLen, 0, 0, intriParams.sid});
    }
}

template <typename T>
__aicore__ inline void DataCopySliceUB2GMImpl(__gm__ T* dst, __ubuf__ T* src, const DataCopyParams& intriParams)
{
    uint32_t offsetSrc = 0;
    uint32_t offsetDst = 0;
    for (uint32_t i = 0; i < intriParams.blockCount; i++) {
        offsetSrc = i * (intriParams.blockLen * ONE_BLK_SIZE + intriParams.srcStride);
        offsetDst = i * (intriParams.blockLen * ONE_BLK_SIZE + intriParams.dstStride);
        DataCopyUB2GMImpl(
            dst + offsetDst / sizeof(T), src + offsetSrc / sizeof(T), {1, intriParams.blockLen, 0, 0, intriParams.sid});
    }
}

/* **************************************************************************************************
 * DataCopyPad                                             *
 * ************************************************************************************************* */

__aicore__ inline void CheckSrcGmDataCopyExtParamsRange(const DataCopyExtParams& intriParams)
{
    ASCENDC_ASSERT((intriParams.srcStride <= static_cast<int64_t>((1ul << 40) - 1)), {
        KERNEL_LOG(KERNEL_ERROR, "srcStride is %d, which should be no more than 2^40-1", intriParams.srcStride);
    });
    ASCENDC_ASSERT((intriParams.srcStride >= (-static_cast<int64_t>(intriParams.blockLen))), {
        KERNEL_LOG(
            KERNEL_ERROR, "srcStride is %d, which should be no less than %d", intriParams.srcStride,
            -intriParams.blockLen);
    });
    ASCENDC_ASSERT((intriParams.dstStride <= static_cast<int64_t>(65535)), {
        KERNEL_LOG(KERNEL_ERROR, "dstStride is %d, which should be no more than 65535", intriParams.dstStride);
    });
    ASCENDC_ASSERT((intriParams.dstStride >= static_cast<int64_t>(0)), {
        KERNEL_LOG(KERNEL_ERROR, "dstStride is %d, which should be no less than 0", intriParams.dstStride);
    });
}

template <typename T, PaddingMode mode = PaddingMode::Normal>
__aicore__ inline void DataCopyPadGm2UBImpl(
    __ubuf__ T* dst, __gm__ T* src, const DataCopyParams& intriParams, const DataCopyPadParams& padParams)
{
    if (padParams.isPad == true) {
        set_pad_val_outtoub(padParams.paddingValue);
    }
    if constexpr (sizeof(T) > B32_BYTE_SIZE) {
        ASCENDC_ASSERT((padParams.paddingValue == 0), {
            KERNEL_LOG(
                KERNEL_ERROR, "b64 paddingValue must be zero on this device; current bits: 0x%llx.",
                static_cast<unsigned long long>(GetScalarBitcodeValue(padParams.paddingValue)));
        });
    }
    if constexpr (g_gm_overflow_check) {
        __gm__ uint8_t* workSpace = GetSysWorkSpacePtr();
        AscendCUtils::CheckGmMemOverflowNormal(src, workSpace, true, true, intriParams);
    }
    CopyGmToUbufAlignV2<T, mode>(
        dst, src, intriParams.blockCount, intriParams.blockLen, padParams.leftPadding, padParams.rightPadding,
        intriParams.srcStride, intriParams.dstStride, true, padParams.isPad, intriParams.sid); // padding is 0
}

template <typename T, PaddingMode mode>
__aicore__ inline void DataCopyPadGm2UBImpl(
    __ubuf__ T* dst, __gm__ T* src, const DataCopyExtParams& intriParams, const DataCopyPadExtParams<T>& padParams,
    const uint8_t cacheMode = 0)
{
    if (padParams.isPad == true) {
        set_pad_val_outtoub(GetScalarBitcodeValue(padParams.paddingValue));
    }
    if constexpr (sizeof(T) > B32_BYTE_SIZE) {
        ASCENDC_ASSERT((padParams.paddingValue == 0), {
            KERNEL_LOG(
                KERNEL_ERROR, "b64 paddingValue must be zero on this device; current bits: 0x%llx.",
                static_cast<unsigned long long>(GetScalarBitcodeValue(padParams.paddingValue)));
        });
    }
    if constexpr (g_gm_overflow_check) {
        __gm__ uint8_t* workSpace = GetSysWorkSpacePtr();
        AscendCUtils::CheckGmMemOverflowNormal(src, workSpace, true, true, intriParams);
    }

    CheckSrcGmDataCopyExtParamsRange(intriParams);
    CopyGmToUbufAlignV2<T, mode>(
        dst, src, intriParams.blockCount, intriParams.blockLen, padParams.leftPadding, padParams.rightPadding,
        intriParams.srcStride, intriParams.dstStride, true, padParams.isPad, intriParams.sid);
}

template <typename T>
__aicore__ inline void DataCopyPadGm2L1Impl(
    __cbuf__ T* dst, __gm__ T* src, const DataCopyParams& intriParams, const DataCopyPadParams& padParams)
{
    if constexpr (g_gm_overflow_check) {
        __gm__ uint8_t* workSpace = GetSysWorkSpacePtr();
        AscendCUtils::CheckGmMemOverflowNormal(src, workSpace, true, (uint64_t) true, intriParams);
    }
    if (padParams.isPad) {
        set_pad_val_outtol1(padParams.paddingValue);
    }
    CopyGmToCbufAlignV2(
        dst, src, intriParams.blockCount, intriParams.blockLen, padParams.leftPadding, padParams.rightPadding,
        padParams.isPad, intriParams.srcStride, intriParams.dstStride, true, intriParams.sid);
}

template <typename T, PaddingMode mode = PaddingMode::Normal>
__aicore__ inline void DataCopyPadGm2L1Impl(
    __cbuf__ T* dst, __gm__ T* src, const DataCopyExtParams& intriParams, const DataCopyPadExtParams<T>& padParams,
    const uint8_t cacheMode = 0)
{
    if constexpr (g_gm_overflow_check) {
        __gm__ uint8_t* workSpace = GetSysWorkSpacePtr();
        AscendCUtils::CheckGmMemOverflowNormal(src, workSpace, true, (uint64_t) true, intriParams);
    }
    if (padParams.isPad) {
        set_pad_val_outtol1(GetScalarBitcodeValue(padParams.paddingValue));
    }
    CopyGmToCbufAlignV2(
        dst, src, intriParams.blockCount, intriParams.blockLen, padParams.leftPadding, padParams.rightPadding,
        padParams.isPad, intriParams.srcStride, intriParams.dstStride, true, intriParams.sid);
}

// UB -> GM   DataCopyPad with DataCopyParams
template <typename T, PaddingMode mode = PaddingMode::Normal>
__aicore__ inline void DataCopyPadUB2GMImpl(__gm__ T* dst, __ubuf__ T* src, const DataCopyParams& intriParams)
{
    CopyUbufToGmAlignV2<T, mode>(
        dst, src, intriParams.blockCount, intriParams.blockLen, intriParams.srcStride, intriParams.dstStride, true,
        intriParams.sid);
}

// UB -> GM   DataCopyPad with DataCopyExtParams
template <typename T, PaddingMode mode>
__aicore__ inline void DataCopyPadUB2GMImpl(
    __gm__ T* dst, __ubuf__ T* src, const DataCopyExtParams& intriParams, const uint8_t cacheMode = 0)
{
    ASCENDC_ASSERT((intriParams.dstStride <= static_cast<int64_t>(1ul << 40 - 1)), {
        KERNEL_LOG(KERNEL_ERROR, "dstStride is %d, which should be no more than 2^40-1", intriParams.dstStride);
    });
    ASCENDC_ASSERT((intriParams.dstStride >= static_cast<int64_t>(0)), {
        KERNEL_LOG(KERNEL_ERROR, "dstStride is %d, which should be no less than 0", intriParams.dstStride);
    });
    ASCENDC_ASSERT((intriParams.srcStride <= static_cast<int64_t>(65535)), {
        KERNEL_LOG(KERNEL_ERROR, "srcStride is %d, which should be no more than 65535", intriParams.srcStride);
    });
    ASCENDC_ASSERT((intriParams.srcStride >= static_cast<int64_t>(0)), {
        KERNEL_LOG(KERNEL_ERROR, "srcStride is %d, which should be no less than 0", intriParams.srcStride);
    });
    CopyUbufToGmAlignV2<T, mode>(
        dst, src, intriParams.blockCount, intriParams.blockLen, intriParams.srcStride, intriParams.dstStride, true,
        intriParams.sid);
}

template <typename T>
__aicore__ inline void DataCopyPadUB2L1Impl(__cbuf__ T* dst, __ubuf__ T* src, const DataCopyParams& intriParams)
{
    ASSERT(false && "unsupported data copy UB to L1 on current device");
}

template <typename T, PaddingMode mode = PaddingMode::Normal>
__aicore__ inline void DataCopyPadL12GMImpl(__gm__ T* dst, __cbuf__ T* src, const DataCopyParams& intriParams)
{
    if constexpr (g_gm_overflow_check) {
        __gm__ uint8_t* workSpace = GetSysWorkSpacePtr();
        AscendCUtils::CheckGmMemOverflowNormal(dst, workSpace, false, (uint64_t) true, intriParams);
    }

    uint32_t srcStride = 0;
    if constexpr (mode == PaddingMode::Normal) {
        srcStride = AlignUp(intriParams.srcStride * BYTE_32_ALIGN + intriParams.blockLen, BYTE_32_ALIGN);
    } else {
        srcStride = intriParams.blockLen;
    }
    uint64_t dstStride = intriParams.blockLen + intriParams.dstStride;

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5101)
    copy_cbuf_to_gm_align_v2(
        dst, src, (uint8_t)intriParams.sid, (uint32_t)intriParams.blockCount, (uint32_t)intriParams.blockLen, dstStride,
        srcStride);
#endif

#if defined(__NPU_ARCH__) && ((__NPU_ARCH__ == 5161) || (__NPU_ARCH__ == 5165) || (__NPU_ARCH__ == 5163))
    if constexpr (SupportBytes<T, 1, 2>()) {
        // ISA/API: Is the ND matrix number to be moved
        uint64_t ndNum = 1;
        // ISA/API: unit of element
        uint32_t loop2SizeFull = static_cast<uint32_t>(intriParams.blockLen / sizeof(T));
        // ISA/API: unit of element
        uint32_t loop3Size = intriParams.blockCount;
        // ISA: loop2SrcStride = 1, and does not to be set by programmer.
        constexpr uint64_t loop2SrcStride = 1;
        // ISA: unit of C0_size(32B)
        uint64_t loop3SrcStride = DivCeil(srcStride, BYTE_32_ALIGN);
        // ISA: unit of C0_size(32B)
        uint64_t loop4SrcStride = 0;
        // ISA: unit of byte
        uint64_t loop2DstStride = dstStride;
        // ISA: unit of byte
        uint64_t loop4DstStride = 0;

        // SPR.FIXP_NZ_PARA
        uint64_t config = ndNum | (loop4SrcStride << 16) | (loop4DstStride << 32);
        set_fixp_nz_para(config);

        constexpr uint16_t MAX_LOOP2_SIZE = 0xffe0;
        if (likely(loop2SizeFull <= MAX_LOOP2_SIZE)) {
            fix_cbuf_to_gm(
                dst, src, loop3Size, (uint16_t)loop2SizeFull, loop2DstStride, loop3SrcStride, loop2SrcStride,
                fixp_trans_mode_t::NORMAL_DMA, intriParams.sid);
        } else {
            uint64_t numChunks = DivCeil(loop2SizeFull, MAX_LOOP2_SIZE);
            for (uint64_t i = 0; i < numChunks; i++) {
                uint16_t chunkLoop2Size =
                    (uint16_t)((i == numChunks - 1) ? (loop2SizeFull - i * MAX_LOOP2_SIZE) : MAX_LOOP2_SIZE);
                fix_cbuf_to_gm(
                    dst + i * MAX_LOOP2_SIZE, src + i * MAX_LOOP2_SIZE, loop3Size, chunkLoop2Size, loop2DstStride,
                    loop3SrcStride, loop2SrcStride, fixp_trans_mode_t::NORMAL_DMA, intriParams.sid);
            }
        }

    } else {
        ASSERT(false && "fix copy only support type b8/b16 on current device");
    }
#endif
}

template <typename T, PaddingMode mode>
__aicore__ inline void DataCopyPadL12GMImpl(__gm__ T* dst, __cbuf__ T* src, const DataCopyExtParams& intriParams)
{
    if constexpr (g_gm_overflow_check) {
        __gm__ uint8_t* workSpace = GetSysWorkSpacePtr();
        AscendCUtils::CheckGmMemOverflowNormal(dst, workSpace, false, (uint64_t) true, intriParams);
    }

    uint32_t srcStride = 0;
    if constexpr (mode == PaddingMode::Normal) {
        srcStride = AlignUp(intriParams.srcStride * BYTE_32_ALIGN + intriParams.blockLen, BYTE_32_ALIGN);
    } else {
        srcStride = intriParams.blockLen;
    }
    uint64_t dstStride = intriParams.blockLen + intriParams.dstStride;

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5101)
    copy_cbuf_to_gm_align_v2(
        dst, src, (uint8_t)intriParams.sid, (uint32_t)intriParams.blockCount, (uint32_t)intriParams.blockLen, dstStride,
        srcStride);
#endif

#if defined(__NPU_ARCH__) && ((__NPU_ARCH__ == 5161) || (__NPU_ARCH__ == 5165) || (__NPU_ARCH__ == 5163))
    if constexpr (SupportBytes<T, 1, 2>()) {
        // ISA/API: Is the ND matrix number to be moved
        uint64_t ndNum = 1;
        // ISA/API: unit of element
        uint32_t loop2SizeFull = static_cast<uint32_t>(intriParams.blockLen / sizeof(T));
        // ISA/API: unit of element
        uint32_t loop3Size = intriParams.blockCount;
        // ISA: loop2SrcStride = 1, and does not to be set by programmer.
        constexpr uint64_t loop2SrcStride = 1;
        // ISA: unit of C0_size(32B)
        uint64_t loop3SrcStride = DivCeil(srcStride, BYTE_32_ALIGN);
        // ISA: unit of C0_size(32B)
        uint64_t loop4SrcStride = 0;
        // ISA: unit of byte
        uint64_t loop2DstStride = dstStride;
        // ISA: unit of byte
        uint64_t loop4DstStride = 0;

        // SPR.FIXP_NZ_PARA
        uint64_t config = ndNum | (loop4SrcStride << 16) | (loop4DstStride << 32);
        set_fixp_nz_para(config);

        constexpr uint16_t MAX_LOOP2_SIZE = 0xffe0;
        if (likely(loop2SizeFull <= MAX_LOOP2_SIZE)) {
            fix_cbuf_to_gm(
                dst, src, loop3Size, (uint16_t)loop2SizeFull, loop2DstStride, loop3SrcStride, loop2SrcStride,
                fixp_trans_mode_t::NORMAL_DMA, intriParams.sid);
        } else {
            uint64_t numChunks = DivCeil(loop2SizeFull, MAX_LOOP2_SIZE);
            for (uint64_t i = 0; i < numChunks; i++) {
                uint16_t chunkLoop2Size =
                    (uint16_t)((i == numChunks - 1) ? (loop2SizeFull - i * MAX_LOOP2_SIZE) : MAX_LOOP2_SIZE);
                fix_cbuf_to_gm(
                    dst + i * MAX_LOOP2_SIZE, src + i * MAX_LOOP2_SIZE, loop3Size, chunkLoop2Size, loop2DstStride,
                    loop3SrcStride, loop2SrcStride, fixp_trans_mode_t::NORMAL_DMA, intriParams.sid);
            }
        }
    } else {
        ASSERT(false && "fix copy only support type b8/b16 on current device");
    }
#endif
}

template <typename T>
__aicore__ inline void DataCopyUB2L0CIntf(
    const LocalTensor<T>& dstLocal, const LocalTensor<T>& srcLocal, const DataCopyParams& intriParams,
    const DataCopyEnhancedParams& enhancedParams)
{
    ASCENDC_REPORT_NOT_SUPPORT(false, "DataCopy from UB(CO2) to L0C Buffer(CO1)");
}

#pragma begin_pipe(V)
template <typename T>
__aicore__ inline void DataCopyUB2UBIntf(
    const LocalTensor<T>& dstLocal, const LocalTensor<T>& srcLocal, const DataCopyParams& intriParams)
{
    DataCopyUB2UBImpl(
        (__ubuf__ PrimT<T>*)dstLocal.GetPhyAddr(), (__ubuf__ PrimT<T>*)srcLocal.GetPhyAddr(), intriParams);
}
#pragma end_pipe

template <typename T>
__aicore__ inline void DataCopyL12UBIntf(
    const LocalTensor<T>& dstLocal, const LocalTensor<T>& srcLocal, const DataCopyParams& intriParams)
{
    DataCopyL12UBImpl((__ubuf__ T*)dstLocal.GetPhyAddr(), (__cbuf__ T*)srcLocal.GetPhyAddr(), intriParams);
}

__aicore__ inline void NdDmaDciImpl()
{
#if ((!defined(ASCENDC_CPU_DEBUG)) || ASCENDC_CPU_DEBUG == 0)
    nd_dma_dci();
#endif
}

template <uint8_t dim, const NdDmaConfig& config>
__aicore__ inline void SetNDDMALoopInfo(
    const MultiCopyLoopInfo<dim>& params, const uint8_t idx, uint64_t& padCount, uint32_t& loopSize,
    uint64_t& loopStride)
{
    constexpr uint8_t loopEncodingOffset = 16;
    constexpr uint8_t lpEncodingOffset = 16;
    constexpr uint8_t rpEncodingOffset = 8;
    constexpr uint8_t srcStrideEncodingOffset = 20;

    const uint8_t loopLpSize = config.loopLpSize == NdDmaConfig::unsetPad ? params.loopLpSize[idx] : config.loopLpSize;
    const uint8_t loopRpSize = config.loopRpSize == NdDmaConfig::unsetPad ? params.loopRpSize[idx] : config.loopRpSize;

    padCount |= static_cast<uint64_t>(loopLpSize & 0xff) << (loopEncodingOffset * idx - lpEncodingOffset);
    padCount |= static_cast<uint64_t>(loopRpSize & 0xff) << (loopEncodingOffset * idx - rpEncodingOffset);
    loopSize = params.loopSize[idx];
    loopStride = (params.loopSrcStride[idx] << srcStrideEncodingOffset) |
                 static_cast<uint64_t>(params.loopDstStride[idx] & 0xfffff);
}

template <uint8_t dim>
__aicore__ inline MultiCopyLoopInfo<dim> BuildLoopInfoForTwiceB32(const MultiCopyLoopInfo<dim>& params)
{
    MultiCopyLoopInfo<dim> newParams;
    for (uint32_t i = 0; i < dim; i++) {
        newParams.loopSize[i] = params.loopSize[i];
        newParams.loopSrcStride[i] = params.loopSrcStride[i] * 2;
        newParams.loopDstStride[i] = params.loopDstStride[i] * 2;
        newParams.loopLpSize[i] = params.loopLpSize[i];
        newParams.loopRpSize[i] = params.loopRpSize[i];
    }
    newParams.sid = params.sid;
    return newParams;
}

template <uint8_t prevDim, uint8_t actualDim, bool hasPad>
__aicore__ inline MultiCopyLoopInfo<actualDim> BuildLoopInfoByFuseAxis(const MultiCopyLoopInfo<prevDim> params)
{
    MultiCopyLoopInfo<actualDim> newParams;
    newParams.loopSize[0] = 2;
    newParams.loopSrcStride[0] = 1;
    newParams.loopDstStride[0] = 1;
    for (uint32_t i = 1; i < actualDim; i++) {
        newParams.loopSize[i] = params.loopSize[i - 1];
        newParams.loopSrcStride[i] = params.loopSrcStride[i - 1] * 2;
        newParams.loopDstStride[i] = params.loopDstStride[i - 1] * 2;
        if constexpr (hasPad) {
            newParams.loopLpSize[i] = params.loopLpSize[i - 1];
            newParams.loopRpSize[i] = params.loopRpSize[i - 1];
        }
    }
    newParams.sid = params.sid;
    return newParams;
}

template <typename T, uint8_t dim, const NdDmaConfig& config>
__aicore__ inline void DataCopyWithNDDMAImpl(
    __ubuf__ T* dst, __gm__ T* src, const MultiCopyLoopInfo<dim>& params, const T constValue,
    const uint8_t cacheMode = 0);

template <typename T, uint8_t dim, const NdDmaConfig& config>
__aicore__ inline void DataCopyWithNDDMAB64Impl(
    __ubuf__ T* dst, __gm__ T* src, const MultiCopyLoopInfo<dim>& params, const T constValue, const uint8_t cacheMode)
{
    static_assert(!config.isNearestValueMode, "nddma b64 only supports constant value mode");
    ASCENDC_ASSERT((constValue == 0), {
        KERNEL_LOG(
            KERNEL_ERROR, "B64 NDDMA only supports zero constant padding; current constValue bits: 0x%llx.",
            static_cast<unsigned long long>(GetScalarBitcodeValue(constValue)));
    });
    if constexpr (dim <= 4) {
        auto newParams = BuildLoopInfoByFuseAxis<dim, dim + 1, true>(params);
        DataCopyWithNDDMAImpl<uint32_t, dim + 1, config>(
            reinterpret_cast<__ubuf__ uint32_t*>(dst), reinterpret_cast<__gm__ uint32_t*>(src), newParams, 0u,
            cacheMode);
    } else if constexpr (config.loopLpSize == 0 && config.loopRpSize == 0 && !config.ascOptimize) {
        if (params.loopSize[dim - 1] == 1) {
            auto newParams = BuildLoopInfoByFuseAxis<dim, dim, false>(params);
            DataCopyWithNDDMAImpl<uint32_t, dim, config>(
                reinterpret_cast<__ubuf__ uint32_t*>(dst), reinterpret_cast<__gm__ uint32_t*>(src), newParams, 0u,
                cacheMode);
        } else {
            auto newParams = BuildLoopInfoForTwiceB32(params);
            // Do NDDMA B32 twice, one for odd index, one for even index. ND DMA Instr allows ub addr byte align.
            for (uint32_t i = 0; i < 2; i++) {
                DataCopyWithNDDMAImpl<uint32_t, dim, config>(
                    reinterpret_cast<__ubuf__ uint32_t*>(dst) + i, reinterpret_cast<__gm__ uint32_t*>(src) + i,
                    newParams, 0u, cacheMode);
            }
        }
    } else {
        auto newParams = BuildLoopInfoForTwiceB32(params);
        // Do NDDMA B32 twice, one for odd index, one for even index. ND DMA Instr allows ub addr byte align.
        for (uint32_t i = 0; i < 2; i++) {
            DataCopyWithNDDMAImpl<uint32_t, dim, config>(
                reinterpret_cast<__ubuf__ uint32_t*>(dst) + i, reinterpret_cast<__gm__ uint32_t*>(src) + i, newParams,
                0u, cacheMode);
        }
    }
}

template <typename T, uint8_t dim, const NdDmaConfig& config>
__aicore__ inline void DataCopyWithNDDMAImpl(
    __ubuf__ T* dst, __gm__ T* src, const MultiCopyLoopInfo<dim>& params, const T constValue, const uint8_t cacheMode)
{
    static_assert(dim <= 5, "nddma only support dim <= 5");
    static_assert(
        config.loopLpSize <= 0xff || config.loopLpSize == NdDmaConfig::unsetPad,
        "loopLpSize in config must be either <= 0xff or unset");
    static_assert(
        config.loopRpSize <= 0xff || config.loopRpSize == NdDmaConfig::unsetPad,
        "loopRpSize in config must be either <= 0xff or unset");
    if constexpr (sizeof(T) == 8) {
        DataCopyWithNDDMAB64Impl<T, dim, config>(dst, src, params, constValue, cacheMode);
        return;
    }
    if constexpr (g_gm_overflow_check) {
        AscendCUtils::CheckGmMemOverflowNddma(src, params);
    }
    constexpr uint8_t dim0Idx{0}, dim1Idx{1}, dim2Idx{2}, dim3Idx{3}, dim4Idx{4};
    uint32_t loop0Size{params.loopSize[dim0Idx]}, loop1Size{1}, loop2Size{1}, loop3Size{1}, loop4Size{1};
    uint64_t padCount{0};
    uint8_t loop0LeftPadSize =
        config.loopLpSize == NdDmaConfig::unsetPad ? params.loopLpSize[dim0Idx] : config.loopLpSize;
    uint8_t loop0RightPadSize =
        config.loopRpSize == NdDmaConfig::unsetPad ? params.loopRpSize[dim0Idx] : config.loopRpSize;
    uint64_t loop0Stride{0};
    uint64_t loop1Stride{0};
    uint64_t loop2Stride{0};
    uint64_t loop3Stride{0};
    uint64_t loop4Stride{0};
    // LoopStride: [59: 20] srcStride, [19: 0] dstStride
    loop0Stride =
        (params.loopSrcStride[dim0Idx] << 20) | static_cast<uint64_t>(params.loopDstStride[dim0Idx] & 0xfffff);
    if constexpr (dim > 1) {
        SetNDDMALoopInfo<dim, config>(params, dim1Idx, padCount, loop1Size, loop1Stride);
    }
    if constexpr (dim > 2) {
        SetNDDMALoopInfo<dim, config>(params, dim2Idx, padCount, loop2Size, loop2Stride);
    }
    if constexpr (dim > 3) {
        SetNDDMALoopInfo<dim, config>(params, dim3Idx, padCount, loop3Size, loop3Stride);
    }
    if constexpr (dim > 4) {
        SetNDDMALoopInfo<dim, config>(params, dim4Idx, padCount, loop4Size, loop4Stride);
    }
    set_pad_cnt_nddma(padCount);

    set_loop0_stride_nddma(loop0Stride);
    set_loop1_stride_nddma(loop1Stride);
    set_loop2_stride_nddma(loop2Stride);
    set_loop3_stride_nddma(loop3Stride);
    set_loop4_stride_nddma(loop4Stride);

    if constexpr (sizeof(T) == B8_BYTE_SIZE) {
        set_pad_val_nddma(*reinterpret_cast<const uint8_t*>(&constValue));
        nddma_out_to_ub_b8(
            dst, src, params.sid, loop0Size, loop1Size, loop2Size, loop3Size, loop4Size, loop0LeftPadSize,
            loop0RightPadSize, !config.isNearestValueMode, cacheMode);
    } else if constexpr (sizeof(T) == B16_BYTE_SIZE) {
        set_pad_val_nddma(*reinterpret_cast<const uint16_t*>(&constValue));
        nddma_out_to_ub_b16(
            dst, src, params.sid, loop0Size, loop1Size, loop2Size, loop3Size, loop4Size, loop0LeftPadSize,
            loop0RightPadSize, !config.isNearestValueMode, cacheMode);
    } else if constexpr (sizeof(T) == B32_BYTE_SIZE) {
        set_pad_val_nddma(*reinterpret_cast<const uint32_t*>(&constValue));
        nddma_out_to_ub_b32(
            dst, src, params.sid, loop0Size, loop1Size, loop2Size, loop3Size, loop4Size, loop0LeftPadSize,
            loop0RightPadSize, !config.isNearestValueMode, cacheMode);
    }
}
} // namespace AscendC
#endif // ASCENDC_MODULE_OPERATOR_DATA_COPY_IMPL_H

#if defined(__UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_DATA_COPY_IMPL_H__)
#undef __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#undef __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_DATA_COPY_IMPL_H__
#endif
