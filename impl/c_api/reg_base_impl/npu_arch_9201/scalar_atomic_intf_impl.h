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
    "impl/c_api/reg_base_impl/npu_arch_9201/scalar_atomic_intf_impl.h is an internal header file and must not be used directly. Functions or variables defined in this file maybe removed in the future. Please use "#include "c_api/asc_simd.h"" and use public functions or variables defined in interface headers files."
#define ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#define UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC
#endif

#ifndef IMPL_C_API_REG_BASE_IMPL_NPU_ARCH_9201_SCALAR_ATOMIC_INTF_IMPL_H
#define IMPL_C_API_REG_BASE_IMPL_NPU_ARCH_9201_SCALAR_ATOMIC_INTF_IMPL_H

#include "impl/c_api/reg_base_impl/npu_arch_9201/compat_utils_impl.h"

namespace __asc_aicore {
// Both physical Cube blocks execute the logical block. Only the even block performs the atomic add.
__aicore__ inline bool asc_skip_compatible_atomic_add()
{
    if ASC_IS_AIC {
        constexpr int64_t compatibleBlockPairSize = 2;
        return asc_is_compatible_to_3510() && get_block_idx() % compatibleBlockPairSize != 0;
    }
    return false;
}

__aicore__ inline int32_t asc_atomic_add(__gm__ int32_t* address, int32_t val)
{
    if (asc_skip_compatible_atomic_add()) {
        return 0;
    }
    return atomicAdd(address, val);
}

__aicore__ inline uint32_t asc_atomic_add(__gm__ uint32_t* address, uint32_t val)
{
    if (asc_skip_compatible_atomic_add()) {
        return 0;
    }
    return atomicAdd(address, val);
}

__aicore__ inline float asc_atomic_add(__gm__ float* address, float val)
{
    if (asc_skip_compatible_atomic_add()) {
        return 0;
    }
    return atomicAdd(address, val);
}

__aicore__ inline int64_t asc_atomic_add(__gm__ int64_t* address, int64_t val)
{
    if (asc_skip_compatible_atomic_add()) {
        return 0;
    }
    return atomicAdd(address, val);
}

__aicore__ inline uint64_t asc_atomic_add(__gm__ uint64_t* address, uint64_t val)
{
    if (asc_skip_compatible_atomic_add()) {
        return 0;
    }
    return atomicAdd(address, val);
}
} // namespace __asc_aicore

/// \deprecated Use asc_atomic_add for atomic add operation instead.
ASC_DEPRECATED(9.1.0, "2027/09/07", asc_atomic_add)
__aicore__ inline void asc_set_store_atomic_config_v2(uint16_t, uint16_t) {}

/// \deprecated Use asc_atomic_add for atomic add operation instead.
ASC_DEPRECATED(9.1.0, "2027/09/07", asc_atomic_add)
__aicore__ inline void asc_get_store_atomic_config(asc_store_atomic_config&) {}

#endif

#if defined(UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC)
#undef ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#undef UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC
#endif
