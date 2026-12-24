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
#warning "impl/c_api/reg_base_impl/npu_arch_9201/compat_utils_impl.h is an internal header. " \
    "Include c_api/asc_simd.h and use public interfaces instead."
#define ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#define UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_COMPAT_UTILS_IMPL_H
#endif

#ifndef IMPL_C_API_REG_BASE_IMPL_NPU_ARCH_9201_COMPAT_UTILS_IMPL_H
#define IMPL_C_API_REG_BASE_IMPL_NPU_ARCH_9201_COMPAT_UTILS_IMPL_H

#include <cstdint>
#include "c_api/defs/defs.h"
#include "impl/utils/base/compat_utils.h"

constexpr uint64_t C_API_COMPATIBLE_COREID_MAP_REGION_OFFSET = AscendC::COMPATIBLE_COREID_MAP_REGION_OFFSET;

constexpr uint32_t C_API_COMPATIBLE_COREID_MAP_SLOT_SIZE = AscendC::COMPATIBLE_COREID_MAP_SLOT_SIZE;

constexpr uint64_t C_API_COMPATIBLE_L1_REGION_OFFSET = AscendC::COMPATIBLE_L1_REGION_OFFSET;

constexpr uint64_t C_API_COMPATIBLE_L1_SLOT_SIZE = AscendC::COMPATIBLE_L1_SLOT_SIZE;

constexpr uint64_t C_API_COMPATIBLE_METADATA_HEADTAIL_REGION_OFFSET =
    AscendC::COMPATIBLE_METADATA_HEADTAIL_REGION_OFFSET;

constexpr uint32_t C_API_COMPATIBLE_METADATA_HEADTAIL_SLOT_SIZE = AscendC::COMPATIBLE_METADATA_HEADTAIL_SLOT_SIZE;

constexpr uint64_t C_API_COMPATIBLE_METADATA_QUEUE_REGION_OFFSET = AscendC::COMPATIBLE_METADATA_QUEUE_REGION_OFFSET;

constexpr uint32_t C_API_COMPATIBLE_METADATA_QUEUE_DEPTH = AscendC::COMPATIBLE_METADATA_QUEUE_DEPTH;

constexpr uint32_t C_API_COMPATIBLE_METADATA_MSG_STRUCT_SIZE = AscendC::COMPATIBLE_METADATA_MSG_STRUCT_SIZE;

constexpr uint64_t C_API_COMPATIBLE_SYNC_COUNTER_REGION_OFFSET = AscendC::COMPATIBLE_SYNC_COUNTER_REGION_OFFSET;

constexpr uint64_t C_API_COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET =
    AscendC::COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET;

constexpr uint32_t C_API_COMPATIBLE_SYNC_SLOT_SIZE = AscendC::COMPATIBLE_SYNC_SLOT_SIZE;

constexpr uint32_t C_API_COMPATIBLE_MAX_PHY_CORE_NUM = AscendC::COMPATIBLE_MAX_PHY_CORE_NUM;

constexpr uint64_t C_API_COMPATIBLE_FIXPIPE_ODD_REGION_OFFSET = AscendC::COMPATIBLE_FIXPIPE_ODD_REGION_OFFSET;

constexpr uint32_t C_API_COMPATIBLE_FIXPIPE_ODD_SLOT_SIZE = AscendC::COMPATIBLE_FIXPIPE_ODD_SLOT_SIZE;

using asc_compatible_core_id_info = AscendC::CompatibleCoreIdInfo;

using asc_compatible_meta_data_message = AscendC::CompatibleMetaDataMessage;

// compatible to 3510 mix 1:2 mode
__aicore__ inline bool asc_is_compatible_to_3510()
{
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 9201) && defined(ASCEND_OP_COMPATIBILITY_MODE) && \
    ASCEND_OP_COMPATIBILITY_MODE == 1
#if defined(ASCENDC_ACLNN_COMPILE) && (ASCENDC_ACLNN_COMPILE == 1)
    return true;
#else
    constexpr int compatibleModeTaskRatio = 2;
    return __get_mix_vector_num() == compatibleModeTaskRatio;
#endif
#else
    return false;
#endif
}

#endif // IMPL_C_API_REG_BASE_IMPL_NPU_ARCH_9201_COMPAT_UTILS_IMPL_H

#if defined(UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_COMPAT_UTILS_IMPL_H)
#undef ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#undef UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_COMPAT_UTILS_IMPL_H
#endif
