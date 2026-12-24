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
    "impl/c_api/reg_base_impl/cube_compute_intf_impl.h is an internal header file and must not be used directly. Functions or variables defined in this file maybe removed in the future. Please use "#include "c_api/asc_simd.h"" and use public functions or variables defined in interface headers files."
#define ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#define UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC
#endif

#ifndef IMPL_C_API_REG_BASE_IMPL_CUBE_COMPUTE_INTF_IMPL_H
#define IMPL_C_API_REG_BASE_IMPL_CUBE_COMPUTE_INTF_IMPL_H

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510)
#include "impl/c_api/reg_base_impl/npu_arch_3510/cube_compute_intf_impl.h"
#elif defined(__NPU_ARCH__) && (__NPU_ARCH__ == 9201)
#include "impl/c_api/reg_base_impl/npu_arch_9201/cube_compute_intf_impl.h"
#endif

#include "impl/c_api/reg_base_impl/utils_impl.h"

__aicore__ inline void asc_enable_hf32()
{
    constexpr int32_t HF32_MODE_BIT = 46;
    set_ctrl(sbitset1(get_ctrl(), HF32_MODE_BIT));
}

__aicore__ inline void asc_set_hf32_round_mode(asc_hf32_round_mode hf32_round_mode)
{
    constexpr int32_t HF32_TRANS_MODE_BIT = 47;
    if (hf32_round_mode == asc_hf32_round_mode::NEAREST_AWAY) {
        set_ctrl(sbitset1(get_ctrl(), HF32_TRANS_MODE_BIT));
    } else {
        set_ctrl(sbitset0(get_ctrl(), HF32_TRANS_MODE_BIT));
    }
}

ASC_DEPRECATED(9.2.0, "2027/09/07", asc_set_hf32_round_mode)
__aicore__ inline void asc_enable_hf32_trans(uint32_t mode)
{
    constexpr int32_t HF32_TRANS_MODE_BIT = 47;
    if (mode) {
        set_ctrl(sbitset1(get_ctrl(), HF32_TRANS_MODE_BIT));
    } else {
        set_ctrl(sbitset0(get_ctrl(), HF32_TRANS_MODE_BIT));
    }
}

ASC_DEPRECATED(9.2.0, "2027/09/07", asc_disable_hf32)
__aicore__ inline void asc_set_fp32_mode()
{
    constexpr int32_t HF32_MODE_BIT = 46;
    set_ctrl(sbitset0(get_ctrl(), HF32_MODE_BIT));
}

__aicore__ inline void asc_disable_hf32()
{
    constexpr int32_t HF32_MODE_BIT = 46;
    set_ctrl(sbitset0(get_ctrl(), HF32_MODE_BIT));
}

__aicore__ inline void asc_enable_hif8()
{
    constexpr int32_t HIF8_MODE_BIT = 45;
    set_ctrl(sbitset1(get_ctrl(), HIF8_MODE_BIT));
}

__aicore__ inline void asc_disable_hif8()
{
    constexpr int32_t HIF8_MODE_BIT = 45;
    set_ctrl(sbitset0(get_ctrl(), HIF8_MODE_BIT));
}

ASC_DEPRECATED(9.2.0, "2027/09/07", asc_disable_hif8)
__aicore__ inline void asc_enable_fp8()
{
    constexpr int32_t HIF8_MODE_BIT = 45;
    set_ctrl(sbitset0(get_ctrl(), HIF8_MODE_BIT));
}

__aicore__ inline void asc_set_mmad_direction_m()
{
    constexpr int32_t capi_mm_layout_mode_bit = 51;
    set_ctrl(sbitset0(get_ctrl(), capi_mm_layout_mode_bit));
}

__aicore__ inline void asc_set_mmad_direction_n()
{
    constexpr int32_t capi_mm_layout_mode_bit = 51;
    set_ctrl(sbitset1(get_ctrl(), capi_mm_layout_mode_bit));
}

#endif

#if defined(UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC)
#undef ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#undef UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC
#endif
