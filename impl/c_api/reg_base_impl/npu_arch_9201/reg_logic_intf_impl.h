/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#if !defined(ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS)
#warning \
    "impl/c_api/reg_base_impl/npu_arch_9201/reg_logic_intf_impl.h is an internal header file and must not be used directly. Functions or variables defined in this file maybe removed in the future. Please use "#include "c_api/asc_simd.h"" and use public functions or variables defined in interface headers files."
#define ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#define UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC
#endif

#ifndef IMPL_C_API_REG_BASE_IMPL_NPU_ARCH_9201_REG_LOGIC_INTF_IMPL_H
#define IMPL_C_API_REG_BASE_IMPL_NPU_ARCH_9201_REG_LOGIC_INTF_IMPL_H

#include "impl/c_api/reg_base_impl/utils_impl.h"

__simd_callee__ inline void asc_shiftleft(
    vector_uint8_t& dst, vector_uint8_t src, vector_uint8_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshl(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft(vector_int8_t& dst, vector_int8_t src, vector_uint8_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshl(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft(
    vector_uint16_t& dst, vector_uint16_t src, vector_uint16_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshl(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft(
    vector_int16_t& dst, vector_int16_t src, vector_uint16_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshl(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft(
    vector_uint32_t& dst, vector_uint32_t src, vector_uint32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshl(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft(
    vector_int32_t& dst, vector_int32_t src, vector_uint32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshl(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline vector_uint8_t asc_shiftleft(vector_uint8_t src, vector_uint8_t shift, vector_bool mask)
{
    vector_uint8_t dst;
    asc_shiftleft(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int8_t asc_shiftleft(vector_int8_t src, vector_uint8_t shift, vector_bool mask)
{
    vector_int8_t dst;
    asc_shiftleft(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint16_t asc_shiftleft(vector_uint16_t src, vector_uint16_t shift, vector_bool mask)
{
    vector_uint16_t dst;
    asc_shiftleft(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int16_t asc_shiftleft(vector_int16_t src, vector_uint16_t shift, vector_bool mask)
{
    vector_int16_t dst;
    asc_shiftleft(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint32_t asc_shiftleft(vector_uint32_t src, vector_uint32_t shift, vector_bool mask)
{
    vector_uint32_t dst;
    asc_shiftleft(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int32_t asc_shiftleft(vector_int32_t src, vector_uint32_t shift, vector_bool mask)
{
    vector_int32_t dst;
    asc_shiftleft(dst, src, shift, mask);
    return dst;
}

// Per lane, forward = max(shift, 0) and reverse = forward - shift. Unsigned subtraction
// preserves the magnitude of the most negative shift at each element width.
__simd_callee__ inline void asc_shiftleft(
    vector_uint8_t& dst, vector_uint8_t src, vector_int8_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vector_int8_t positive_shift;
        vector_uint8_t reverse_shift;
        vmaxs(positive_shift, shift, static_cast<int8_t>(0), mask, MODE_ZEROING);
        const auto& forward_shift = reinterpret_cast<vector_uint8_t&>(positive_shift);
        vsub(reverse_shift, forward_shift, reinterpret_cast<vector_uint8_t&>(shift), mask, MODE_ZEROING);
        vshl(dst, src, forward_shift, mask, MODE_ZEROING);
        vshr(dst, dst, reverse_shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft(vector_int8_t& dst, vector_int8_t src, vector_int8_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vector_int8_t positive_shift;
        vector_uint8_t reverse_shift;
        vmaxs(positive_shift, shift, static_cast<int8_t>(0), mask, MODE_ZEROING);
        const auto& forward_shift = reinterpret_cast<vector_uint8_t&>(positive_shift);
        vsub(reverse_shift, forward_shift, reinterpret_cast<vector_uint8_t&>(shift), mask, MODE_ZEROING);
        vshl(dst, src, forward_shift, mask, MODE_ZEROING);
        vshr(dst, dst, reverse_shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft(
    vector_uint16_t& dst, vector_uint16_t src, vector_int16_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vector_int16_t positive_shift;
        vector_uint16_t reverse_shift;
        vmaxs(positive_shift, shift, static_cast<int16_t>(0), mask, MODE_ZEROING);
        const auto& forward_shift = reinterpret_cast<vector_uint16_t&>(positive_shift);
        vsub(reverse_shift, forward_shift, reinterpret_cast<vector_uint16_t&>(shift), mask, MODE_ZEROING);
        vshl(dst, src, forward_shift, mask, MODE_ZEROING);
        vshr(dst, dst, reverse_shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft(
    vector_int16_t& dst, vector_int16_t src, vector_int16_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vector_int16_t positive_shift;
        vector_uint16_t reverse_shift;
        vmaxs(positive_shift, shift, static_cast<int16_t>(0), mask, MODE_ZEROING);
        const auto& forward_shift = reinterpret_cast<vector_uint16_t&>(positive_shift);
        vsub(reverse_shift, forward_shift, reinterpret_cast<vector_uint16_t&>(shift), mask, MODE_ZEROING);
        vshl(dst, src, forward_shift, mask, MODE_ZEROING);
        vshr(dst, dst, reverse_shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft(
    vector_uint32_t& dst, vector_uint32_t src, vector_int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vector_int32_t positive_shift;
        vector_uint32_t reverse_shift;
        vmaxs(positive_shift, shift, static_cast<int32_t>(0), mask, MODE_ZEROING);
        const auto& forward_shift = reinterpret_cast<vector_uint32_t&>(positive_shift);
        vsub(reverse_shift, forward_shift, reinterpret_cast<vector_uint32_t&>(shift), mask, MODE_ZEROING);
        vshl(dst, src, forward_shift, mask, MODE_ZEROING);
        vshr(dst, dst, reverse_shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft(
    vector_int32_t& dst, vector_int32_t src, vector_int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vector_int32_t positive_shift;
        vector_uint32_t reverse_shift;
        vmaxs(positive_shift, shift, static_cast<int32_t>(0), mask, MODE_ZEROING);
        const auto& forward_shift = reinterpret_cast<vector_uint32_t&>(positive_shift);
        vsub(reverse_shift, forward_shift, reinterpret_cast<vector_uint32_t&>(shift), mask, MODE_ZEROING);
        vshl(dst, src, forward_shift, mask, MODE_ZEROING);
        vshr(dst, dst, reverse_shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline vector_uint8_t asc_shiftleft(vector_uint8_t src, vector_int8_t shift, vector_bool mask)
{
    vector_uint8_t dst;
    asc_shiftleft(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int8_t asc_shiftleft(vector_int8_t src, vector_int8_t shift, vector_bool mask)
{
    vector_int8_t dst;
    asc_shiftleft(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint16_t asc_shiftleft(vector_uint16_t src, vector_int16_t shift, vector_bool mask)
{
    vector_uint16_t dst;
    asc_shiftleft(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int16_t asc_shiftleft(vector_int16_t src, vector_int16_t shift, vector_bool mask)
{
    vector_int16_t dst;
    asc_shiftleft(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint32_t asc_shiftleft(vector_uint32_t src, vector_int32_t shift, vector_bool mask)
{
    vector_uint32_t dst;
    asc_shiftleft(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int32_t asc_shiftleft(vector_int32_t src, vector_int32_t shift, vector_bool mask)
{
    vector_int32_t dst;
    asc_shiftleft(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline void asc_shiftright(
    vector_uint8_t& dst, vector_uint8_t src, vector_int8_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vector_int8_t positive_shift;
        vector_uint8_t reverse_shift;
        vmaxs(positive_shift, shift, static_cast<int8_t>(0), mask, MODE_ZEROING);
        const auto& forward_shift = reinterpret_cast<vector_uint8_t&>(positive_shift);
        vsub(reverse_shift, forward_shift, reinterpret_cast<vector_uint8_t&>(shift), mask, MODE_ZEROING);
        vshr(dst, src, forward_shift, mask, MODE_ZEROING);
        vshl(dst, dst, reverse_shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright(vector_int8_t& dst, vector_int8_t src, vector_int8_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vector_int8_t positive_shift;
        vector_uint8_t reverse_shift;
        vmaxs(positive_shift, shift, static_cast<int8_t>(0), mask, MODE_ZEROING);
        const auto& forward_shift = reinterpret_cast<vector_uint8_t&>(positive_shift);
        vsub(reverse_shift, forward_shift, reinterpret_cast<vector_uint8_t&>(shift), mask, MODE_ZEROING);
        vshr(dst, src, forward_shift, mask, MODE_ZEROING);
        vshl(dst, dst, reverse_shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright(
    vector_uint16_t& dst, vector_uint16_t src, vector_int16_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vector_int16_t positive_shift;
        vector_uint16_t reverse_shift;
        vmaxs(positive_shift, shift, static_cast<int16_t>(0), mask, MODE_ZEROING);
        const auto& forward_shift = reinterpret_cast<vector_uint16_t&>(positive_shift);
        vsub(reverse_shift, forward_shift, reinterpret_cast<vector_uint16_t&>(shift), mask, MODE_ZEROING);
        vshr(dst, src, forward_shift, mask, MODE_ZEROING);
        vshl(dst, dst, reverse_shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright(
    vector_int16_t& dst, vector_int16_t src, vector_int16_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vector_int16_t positive_shift;
        vector_uint16_t reverse_shift;
        vmaxs(positive_shift, shift, static_cast<int16_t>(0), mask, MODE_ZEROING);
        const auto& forward_shift = reinterpret_cast<vector_uint16_t&>(positive_shift);
        vsub(reverse_shift, forward_shift, reinterpret_cast<vector_uint16_t&>(shift), mask, MODE_ZEROING);
        vshr(dst, src, forward_shift, mask, MODE_ZEROING);
        vshl(dst, dst, reverse_shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright(
    vector_uint32_t& dst, vector_uint32_t src, vector_int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vector_int32_t positive_shift;
        vector_uint32_t reverse_shift;
        vmaxs(positive_shift, shift, static_cast<int32_t>(0), mask, MODE_ZEROING);
        const auto& forward_shift = reinterpret_cast<vector_uint32_t&>(positive_shift);
        vsub(reverse_shift, forward_shift, reinterpret_cast<vector_uint32_t&>(shift), mask, MODE_ZEROING);
        vshr(dst, src, forward_shift, mask, MODE_ZEROING);
        vshl(dst, dst, reverse_shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright(
    vector_int32_t& dst, vector_int32_t src, vector_int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vector_int32_t positive_shift;
        vector_uint32_t reverse_shift;
        vmaxs(positive_shift, shift, static_cast<int32_t>(0), mask, MODE_ZEROING);
        const auto& forward_shift = reinterpret_cast<vector_uint32_t&>(positive_shift);
        vsub(reverse_shift, forward_shift, reinterpret_cast<vector_uint32_t&>(shift), mask, MODE_ZEROING);
        vshr(dst, src, forward_shift, mask, MODE_ZEROING);
        vshl(dst, dst, reverse_shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline vector_uint8_t asc_shiftright(vector_uint8_t src, vector_int8_t shift, vector_bool mask)
{
    vector_uint8_t dst;
    asc_shiftright(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int8_t asc_shiftright(vector_int8_t src, vector_int8_t shift, vector_bool mask)
{
    vector_int8_t dst;
    asc_shiftright(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint16_t asc_shiftright(vector_uint16_t src, vector_int16_t shift, vector_bool mask)
{
    vector_uint16_t dst;
    asc_shiftright(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int16_t asc_shiftright(vector_int16_t src, vector_int16_t shift, vector_bool mask)
{
    vector_int16_t dst;
    asc_shiftright(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint32_t asc_shiftright(vector_uint32_t src, vector_int32_t shift, vector_bool mask)
{
    vector_uint32_t dst;
    asc_shiftright(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int32_t asc_shiftright(vector_int32_t src, vector_int32_t shift, vector_bool mask)
{
    vector_int32_t dst;
    asc_shiftright(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_uint8_t& dst, vector_uint8_t src, uint8_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshls(dst, src, static_cast<uint16_t>(shift), mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft_scalar(vector_int8_t& dst, vector_int8_t src, uint8_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshls(dst, src, static_cast<uint16_t>(shift), mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_uint16_t& dst, vector_uint16_t src, uint16_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshls(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_int16_t& dst, vector_int16_t src, uint16_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshls(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_uint32_t& dst, vector_uint32_t src, uint32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshls(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_int32_t& dst, vector_int32_t src, uint32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshls(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline vector_uint8_t asc_shiftleft_scalar(vector_uint8_t src, uint8_t shift, vector_bool mask)
{
    vector_uint8_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int8_t asc_shiftleft_scalar(vector_int8_t src, uint8_t shift, vector_bool mask)
{
    vector_int8_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint16_t asc_shiftleft_scalar(vector_uint16_t src, uint16_t shift, vector_bool mask)
{
    vector_uint16_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int16_t asc_shiftleft_scalar(vector_int16_t src, uint16_t shift, vector_bool mask)
{
    vector_int16_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint32_t asc_shiftleft_scalar(vector_uint32_t src, uint32_t shift, vector_bool mask)
{
    vector_uint32_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int32_t asc_shiftleft_scalar(vector_int32_t src, uint32_t shift, vector_bool mask)
{
    vector_int32_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline void asc_shiftright(
    vector_uint8_t& dst, vector_uint8_t src, vector_uint8_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshr(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright(
    vector_int8_t& dst, vector_int8_t src, vector_uint8_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshr(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright(
    vector_uint16_t& dst, vector_uint16_t src, vector_uint16_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshr(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright(
    vector_int16_t& dst, vector_int16_t src, vector_uint16_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshr(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright(
    vector_uint32_t& dst, vector_uint32_t src, vector_uint32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshr(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright(
    vector_int32_t& dst, vector_int32_t src, vector_uint32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshr(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline vector_uint8_t asc_shiftright(vector_uint8_t src, vector_uint8_t shift, vector_bool mask)
{
    vector_uint8_t dst;
    asc_shiftright(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int8_t asc_shiftright(vector_int8_t src, vector_uint8_t shift, vector_bool mask)
{
    vector_int8_t dst;
    asc_shiftright(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint16_t asc_shiftright(vector_uint16_t src, vector_uint16_t shift, vector_bool mask)
{
    vector_uint16_t dst;
    asc_shiftright(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int16_t asc_shiftright(vector_int16_t src, vector_uint16_t shift, vector_bool mask)
{
    vector_int16_t dst;
    asc_shiftright(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint32_t asc_shiftright(vector_uint32_t src, vector_uint32_t shift, vector_bool mask)
{
    vector_uint32_t dst;
    asc_shiftright(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int32_t asc_shiftright(vector_int32_t src, vector_uint32_t shift, vector_bool mask)
{
    vector_int32_t dst;
    asc_shiftright(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_uint8_t& dst, vector_uint8_t src, uint8_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshrs(dst, src, static_cast<uint16_t>(shift), mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_int8_t& dst, vector_int8_t src, uint8_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshrs(dst, src, static_cast<uint16_t>(shift), mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_uint16_t& dst, vector_uint16_t src, uint16_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshrs(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_int16_t& dst, vector_int16_t src, uint16_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshrs(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_uint32_t& dst, vector_uint32_t src, uint32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshrs(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_int32_t& dst, vector_int32_t src, uint32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        vshrs(dst, src, shift, mask, MODE_ZEROING);
    }
}

__simd_callee__ inline vector_uint8_t asc_shiftright_scalar(vector_uint8_t src, uint8_t shift, vector_bool mask)
{
    vector_uint8_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int8_t asc_shiftright_scalar(vector_int8_t src, uint8_t shift, vector_bool mask)
{
    vector_int8_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint16_t asc_shiftright_scalar(vector_uint16_t src, uint16_t shift, vector_bool mask)
{
    vector_uint16_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int16_t asc_shiftright_scalar(vector_int16_t src, uint16_t shift, vector_bool mask)
{
    vector_int16_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint32_t asc_shiftright_scalar(vector_uint32_t src, uint32_t shift, vector_bool mask)
{
    vector_uint32_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int32_t asc_shiftright_scalar(vector_int32_t src, uint32_t shift, vector_bool mask)
{
    vector_int32_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

// Byte shifts consume only the low 8 bits of the uint16_t instruction operand.
// Clamp before narrowing, using unsigned subtraction to handle INT32_MIN.
__simd_callee__ inline uint16_t asc_saturate_shift_magnitude(int32_t shift, uint16_t limit)
{
    const uint32_t magnitude = shift < 0 ? 0U - static_cast<uint32_t>(shift) : static_cast<uint32_t>(shift);
    return magnitude > limit ? limit : static_cast<uint16_t>(magnitude);
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_uint8_t& dst, vector_uint8_t src, int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        const uint16_t amount = asc_saturate_shift_magnitude(shift, UINT8_MAX);
        if (shift >= 0) {
            vshls(dst, src, amount, mask, MODE_ZEROING);
        } else {
            vshrs(dst, src, amount, mask, MODE_ZEROING);
        }
    }
}

__simd_callee__ inline void asc_shiftleft_scalar(vector_int8_t& dst, vector_int8_t src, int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        const uint16_t amount = asc_saturate_shift_magnitude(shift, UINT8_MAX);
        if (shift >= 0) {
            vshls(dst, src, amount, mask, MODE_ZEROING);
        } else {
            vshrs(dst, src, amount, mask, MODE_ZEROING);
        }
    }
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_uint16_t& dst, vector_uint16_t src, int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        const uint16_t amount = asc_saturate_shift_magnitude(shift, UINT16_MAX);
        if (shift >= 0) {
            vshls(dst, src, amount, mask, MODE_ZEROING);
        } else {
            vshrs(dst, src, amount, mask, MODE_ZEROING);
        }
    }
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_int16_t& dst, vector_int16_t src, int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        const uint16_t amount = asc_saturate_shift_magnitude(shift, UINT16_MAX);
        if (shift >= 0) {
            vshls(dst, src, amount, mask, MODE_ZEROING);
        } else {
            vshrs(dst, src, amount, mask, MODE_ZEROING);
        }
    }
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_uint32_t& dst, vector_uint32_t src, int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        if (shift >= 0) {
            vshls(dst, src, static_cast<uint32_t>(shift), mask, MODE_ZEROING);
        } else {
            const uint32_t shift_magnitude = 0U - static_cast<uint32_t>(shift);
            vshrs(dst, src, static_cast<uint32_t>(shift_magnitude), mask, MODE_ZEROING);
        }
    }
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_int32_t& dst, vector_int32_t src, int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        if (shift >= 0) {
            vshls(dst, src, static_cast<uint32_t>(shift), mask, MODE_ZEROING);
        } else {
            const uint32_t shift_magnitude = 0U - static_cast<uint32_t>(shift);
            vshrs(dst, src, static_cast<uint32_t>(shift_magnitude), mask, MODE_ZEROING);
        }
    }
}

__simd_callee__ inline vector_uint8_t asc_shiftleft_scalar(vector_uint8_t src, int32_t shift, vector_bool mask)
{
    vector_uint8_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int8_t asc_shiftleft_scalar(vector_int8_t src, int32_t shift, vector_bool mask)
{
    vector_int8_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint16_t asc_shiftleft_scalar(vector_uint16_t src, int32_t shift, vector_bool mask)
{
    vector_uint16_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int16_t asc_shiftleft_scalar(vector_int16_t src, int32_t shift, vector_bool mask)
{
    vector_int16_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint32_t asc_shiftleft_scalar(vector_uint32_t src, int32_t shift, vector_bool mask)
{
    vector_uint32_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int32_t asc_shiftleft_scalar(vector_int32_t src, int32_t shift, vector_bool mask)
{
    vector_int32_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_uint8_t& dst, vector_uint8_t src, int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        const uint16_t amount = asc_saturate_shift_magnitude(shift, UINT8_MAX);
        if (shift >= 0) {
            vshrs(dst, src, amount, mask, MODE_ZEROING);
        } else {
            vshls(dst, src, amount, mask, MODE_ZEROING);
        }
    }
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_int8_t& dst, vector_int8_t src, int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        const uint16_t amount = asc_saturate_shift_magnitude(shift, UINT8_MAX);
        if (shift >= 0) {
            vshrs(dst, src, amount, mask, MODE_ZEROING);
        } else {
            vshls(dst, src, amount, mask, MODE_ZEROING);
        }
    }
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_uint16_t& dst, vector_uint16_t src, int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        const uint16_t amount = asc_saturate_shift_magnitude(shift, UINT16_MAX);
        if (shift >= 0) {
            vshrs(dst, src, amount, mask, MODE_ZEROING);
        } else {
            vshls(dst, src, amount, mask, MODE_ZEROING);
        }
    }
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_int16_t& dst, vector_int16_t src, int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        const uint16_t amount = asc_saturate_shift_magnitude(shift, UINT16_MAX);
        if (shift >= 0) {
            vshrs(dst, src, amount, mask, MODE_ZEROING);
        } else {
            vshls(dst, src, amount, mask, MODE_ZEROING);
        }
    }
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_uint32_t& dst, vector_uint32_t src, int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        if (shift >= 0) {
            vshrs(dst, src, static_cast<uint32_t>(shift), mask, MODE_ZEROING);
        } else {
            const uint32_t shift_magnitude = 0U - static_cast<uint32_t>(shift);
            vshls(dst, src, static_cast<uint32_t>(shift_magnitude), mask, MODE_ZEROING);
        }
    }
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_int32_t& dst, vector_int32_t src, int32_t shift, vector_bool mask)
{
    if ASC_IS_AIV {
        if (shift >= 0) {
            vshrs(dst, src, static_cast<uint32_t>(shift), mask, MODE_ZEROING);
        } else {
            const uint32_t shift_magnitude = 0U - static_cast<uint32_t>(shift);
            vshls(dst, src, static_cast<uint32_t>(shift_magnitude), mask, MODE_ZEROING);
        }
    }
}

__simd_callee__ inline vector_uint8_t asc_shiftright_scalar(vector_uint8_t src, int32_t shift, vector_bool mask)
{
    vector_uint8_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int8_t asc_shiftright_scalar(vector_int8_t src, int32_t shift, vector_bool mask)
{
    vector_int8_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint16_t asc_shiftright_scalar(vector_uint16_t src, int32_t shift, vector_bool mask)
{
    vector_uint16_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int16_t asc_shiftright_scalar(vector_int16_t src, int32_t shift, vector_bool mask)
{
    vector_int16_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint32_t asc_shiftright_scalar(vector_uint32_t src, int32_t shift, vector_bool mask)
{
    vector_uint32_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int32_t asc_shiftright_scalar(vector_int32_t src, int32_t shift, vector_bool mask)
{
    vector_int32_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_uint8_t& dst, vector_uint8_t src, int16_t shift, vector_bool mask)
{
    asc_shiftleft_scalar(dst, src, static_cast<int32_t>(shift), mask);
}

__simd_callee__ inline void asc_shiftleft_scalar(vector_int8_t& dst, vector_int8_t src, int16_t shift, vector_bool mask)
{
    asc_shiftleft_scalar(dst, src, static_cast<int32_t>(shift), mask);
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_uint16_t& dst, vector_uint16_t src, int16_t shift, vector_bool mask)
{
    asc_shiftleft_scalar(dst, src, static_cast<int32_t>(shift), mask);
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_int16_t& dst, vector_int16_t src, int16_t shift, vector_bool mask)
{
    asc_shiftleft_scalar(dst, src, static_cast<int32_t>(shift), mask);
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_uint32_t& dst, vector_uint32_t src, int16_t shift, vector_bool mask)
{
    asc_shiftleft_scalar(dst, src, static_cast<int32_t>(shift), mask);
}

__simd_callee__ inline void asc_shiftleft_scalar(
    vector_int32_t& dst, vector_int32_t src, int16_t shift, vector_bool mask)
{
    asc_shiftleft_scalar(dst, src, static_cast<int32_t>(shift), mask);
}

__simd_callee__ inline vector_uint8_t asc_shiftleft_scalar(vector_uint8_t src, int16_t shift, vector_bool mask)
{
    vector_uint8_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int8_t asc_shiftleft_scalar(vector_int8_t src, int16_t shift, vector_bool mask)
{
    vector_int8_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint16_t asc_shiftleft_scalar(vector_uint16_t src, int16_t shift, vector_bool mask)
{
    vector_uint16_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int16_t asc_shiftleft_scalar(vector_int16_t src, int16_t shift, vector_bool mask)
{
    vector_int16_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint32_t asc_shiftleft_scalar(vector_uint32_t src, int16_t shift, vector_bool mask)
{
    vector_uint32_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int32_t asc_shiftleft_scalar(vector_int32_t src, int16_t shift, vector_bool mask)
{
    vector_int32_t dst;
    asc_shiftleft_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_uint8_t& dst, vector_uint8_t src, int16_t shift, vector_bool mask)
{
    asc_shiftright_scalar(dst, src, static_cast<int32_t>(shift), mask);
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_int8_t& dst, vector_int8_t src, int16_t shift, vector_bool mask)
{
    asc_shiftright_scalar(dst, src, static_cast<int32_t>(shift), mask);
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_uint16_t& dst, vector_uint16_t src, int16_t shift, vector_bool mask)
{
    asc_shiftright_scalar(dst, src, static_cast<int32_t>(shift), mask);
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_int16_t& dst, vector_int16_t src, int16_t shift, vector_bool mask)
{
    asc_shiftright_scalar(dst, src, static_cast<int32_t>(shift), mask);
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_uint32_t& dst, vector_uint32_t src, int16_t shift, vector_bool mask)
{
    asc_shiftright_scalar(dst, src, static_cast<int32_t>(shift), mask);
}

__simd_callee__ inline void asc_shiftright_scalar(
    vector_int32_t& dst, vector_int32_t src, int16_t shift, vector_bool mask)
{
    asc_shiftright_scalar(dst, src, static_cast<int32_t>(shift), mask);
}

__simd_callee__ inline vector_uint8_t asc_shiftright_scalar(vector_uint8_t src, int16_t shift, vector_bool mask)
{
    vector_uint8_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int8_t asc_shiftright_scalar(vector_int8_t src, int16_t shift, vector_bool mask)
{
    vector_int8_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint16_t asc_shiftright_scalar(vector_uint16_t src, int16_t shift, vector_bool mask)
{
    vector_uint16_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int16_t asc_shiftright_scalar(vector_int16_t src, int16_t shift, vector_bool mask)
{
    vector_int16_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_uint32_t asc_shiftright_scalar(vector_uint32_t src, int16_t shift, vector_bool mask)
{
    vector_uint32_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

__simd_callee__ inline vector_int32_t asc_shiftright_scalar(vector_int32_t src, int16_t shift, vector_bool mask)
{
    vector_int32_t dst;
    asc_shiftright_scalar(dst, src, shift, mask);
    return dst;
}

#endif

#if defined(UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC)
#undef ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#undef UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC
#endif
