/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#if defined(__NPU_COMPILER_INTERNAL_PURE_SIMT__)
#error "compute/reg_mask.h cannot be used with compile flag --enable-simt enabled."
#endif

#if !defined(ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS)
#define ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#define UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_REG_COMPUTE_COMPUTE_REG_MASK_H
#endif

#ifndef INCLUDE_C_API_REG_COMPUTE_COMPUTE_REG_MASK_H
#define INCLUDE_C_API_REG_COMPUTE_COMPUTE_REG_MASK_H
#include "c_api/defs/defs.h"

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510 || (__NPU_ARCH__ == 9201 && ASC_DEVKIT_VERSION_NUM >= 90300000))
#include "impl/c_api/reg_base_impl/reg_mask_intf_impl.h"
#endif

/**
 * @ingroup simd_c_api.reg_compute.reg_mask
 * @brief Generates a b8 mask from the element count value and subtracts the 256-element vector processing granularity
 * from value in place.
 *
 * @override_id asc_update_mask_b8__Ru32
 * @archs 3510
 * @param [in,out] value Number of remaining elements; after the call it becomes value = (value < 256) ? 0 : (value -
 * 256), so the count is consumed by one b8 vector processing unit.
 *
 * @return Returns the resulting vector_bool mask register.
 */
__simd_callee__ inline vector_bool asc_update_mask_b8(uint32_t& value);

/**
 * @ingroup simd_c_api.reg_compute.reg_mask
 * @brief Generates a b16 mask from the element count value and subtracts the 128-element vector processing granularity
 * from value in place.
 *
 * @override_id asc_update_mask_b16__Ru32
 * @archs 3510
 * @param [in,out] value Number of remaining elements; after the call it becomes value = (value < 128) ? 0 : (value -
 * 128), so the count is consumed by one b16 vector processing unit.
 *
 * @return Returns the resulting vector_bool mask register.
 */
__simd_callee__ inline vector_bool asc_update_mask_b16(uint32_t& value);

/**
 * @ingroup simd_c_api.reg_compute.reg_mask
 * @brief Generates a b32 mask from the element count value and subtracts the 64-element vector processing granularity
 * from value in place.
 *
 * @override_id asc_update_mask_b32__Ru32
 * @archs 3510
 * @param [in,out] value Number of remaining elements; after the call it becomes value = (value < 64) ? 0 : (value -
 *   64), so the count is consumed by one b32 vector processing unit. Counted in elements (not bytes); do not subtract
 *   64 manually from the same counter in addition to this call (value == 0 returns an all-zero mask and leaves value
 *   == 0; 1 <= value < 64 enables leading value lanes and sets value = 0). Mutated in-place (decremented by active
 *   elements); reset a fresh copy per independent row/domain and never derive pointer offsets from the mutated
 *   variable or decrement twice.
 *
 * @return Returns a vector_bool enabling the leading min(value, 64) b32 lanes (trailing lanes 0; all-zero mask when
 *   value == 0), and decrements value in place by 64 (clamping to 0).
 */
__simd_callee__ inline vector_bool asc_update_mask_b32(uint32_t& value);

/**
 * @ingroup simd_c_api.reg_compute.reg_mask
 * @brief Reads the b16 mask value from the SPR and returns it as a 256-bit mask register with every SPR bit expanded to
 * two bits.
 *
 * @override_id asc_get_mask_spr_b16__z
 * @archs 3510
 *
 * @return Returns the resulting vector_bool mask register.
 */
__simd_callee__ inline vector_bool asc_get_mask_spr_b16();

/**
 * @ingroup simd_c_api.reg_compute.reg_mask
 * @brief Reads the b32 mask value from the SPR and returns it as a 256-bit mask register with every SPR bit expanded to
 * four bits.
 *
 * @override_id asc_get_mask_spr_b32__z
 * @archs 3510
 *
 * @return Returns a 256-bit vector_bool reflecting the current 64-bit hardware mask SPR state (read-only; calling
 *   without prior SPR setup returns stale/uninitialized mask bits — use asc_create_mask_b32(PAT_ALL) or
 *   asc_update_mask_b32(remaining) to initialize).
 */
__simd_callee__ inline vector_bool asc_get_mask_spr_b32();

/**
 * @ingroup simd_c_api.reg_compute.reg_mask
 * @brief Creates a 256-bit b8 vector mask register from a compile-time PAT_* pattern constant.
 *
 * @archs 3510
 * @param [in] pat_mode Compile-time pattern constant (15 valid values): PAT_ALL (all 256 b8 lanes), PAT_ALLF (all 0),
 *   PAT_VL1, PAT_VL2, PAT_VL3, PAT_VL4, PAT_VL8, PAT_VL16, PAT_VL32, PAT_VL64, PAT_VL128 (leading N lanes), PAT_H
 *   (lower half), PAT_Q (lower quarter), PAT_M3 (index % 3 == 0), PAT_M4 (index % 4 == 0). PAT_EVEN, PAT_ODD, and
 *   PAT_HALF do not exist, and raw integer bitmaps are rejected; use asc_update_mask_b8(remaining) for counted/tail
 *   loops.
 *
 * @return Returns a vector_bool mask register initialized to the requested b8 pattern (1 bit per lane).
 */
#define asc_create_mask_b8 pset_b8

/**
 * @ingroup simd_c_api.reg_compute.reg_mask
 * @brief Creates a 256-bit b16 vector mask register from a compile-time PAT_* pattern constant.
 *
 * @archs 3510
 * @param [in] pat_mode Compile-time pattern constant (15 valid values): PAT_ALL (all 128 b16 lanes), PAT_ALLF (all 0),
 *   PAT_VL1, PAT_VL2, PAT_VL3, PAT_VL4, PAT_VL8, PAT_VL16, PAT_VL32, PAT_VL64, PAT_VL128 (leading N lanes), PAT_H
 *   (lower half), PAT_Q (lower quarter), PAT_M3 (index % 3 == 0), PAT_M4 (index % 4 == 0). PAT_EVEN, PAT_ODD, and
 *   PAT_HALF do not exist (for even b16 lanes use asc_create_mask_b32(PAT_ALL); for odd b16 lanes use
 *   asc_not(asc_create_mask_b32(PAT_ALL), asc_create_mask_b16(PAT_ALL))). Raw integer bitmaps are rejected; use
 *   asc_update_mask_b16(remaining) for counted/tail loops.
 *
 * @return Returns a vector_bool mask register initialized to the requested b16 pattern (2 bits per lane, LSB valid).
 */
#define asc_create_mask_b16 pset_b16

/**
 * @ingroup simd_c_api.reg_compute.reg_mask
 * @brief Creates a 256-bit b32 vector mask register from a compile-time PAT_* pattern constant.
 *
 * @archs 3510
 * @param [in] pat_mode Compile-time pattern constant (15 valid values): PAT_ALL (all 64 b32 lanes), PAT_ALLF (all 0),
 *   PAT_VL1, PAT_VL2, PAT_VL3, PAT_VL4, PAT_VL8, PAT_VL16, PAT_VL32, PAT_VL64, PAT_VL128 (leading N lanes), PAT_H
 *   (lower half), PAT_Q (lower quarter), PAT_M3 (index % 3 == 0), PAT_M4 (index % 4 == 0). PAT_EVEN, PAT_ODD, and
 *   PAT_HALF do not exist, and raw integer bitmaps (e.g. 0xFFFFFFFFu or 0xFFFFFFFFFFFFFFFFULL) are rejected; use
 *   asc_update_mask_b32(remaining) for variable/tail element counts.
 *
 * @return Returns a vector_bool mask register initialized to the requested b32 pattern (4 bits per lane, LSB valid).
 */
#define asc_create_mask_b32 pset_b32

#endif

#if defined(UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_REG_COMPUTE_COMPUTE_REG_MASK_H)
#undef ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#undef UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_REG_COMPUTE_COMPUTE_REG_MASK_H
#endif
