/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the License).
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#if !defined(__ASCENDC_INCLUDE_INTERNAL_HEADERS__) && !defined(ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS)
#warning "impl/utils/base/compat_utils.h is an internal header. " \
    "Use the public interface headers instead."
#define __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#define __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_UTILS_BASE_COMPAT_UTILS_H__
#endif

#ifndef IMPL_UTILS_BASE_COMPAT_UTILS_H
#define IMPL_UTILS_BASE_COMPAT_UTILS_H

#include <cstdint>

namespace AscendC {
struct CompatibleCoreIdInfo {
    uint8_t cubeCoreId;
    uint8_t vectorCoreId;
};

struct CompatibleMetaDataMessage {
    uint64_t srcGmAddr;
    uint64_t dstL1Addr;
    uint32_t srcBlockId;
    uint32_t dstBlockId;
    uint32_t blockCount;
    uint32_t blockLen;
    uint32_t srcGap;
    uint32_t dstGap;
    uint32_t flag;
};

// Compile-only placeholders for compatibility helpers, not the device workspace layout.
constexpr uint64_t COMPATIBLE_COREID_MAP_REGION_OFFSET = 0;
constexpr uint32_t COMPATIBLE_COREID_MAP_SLOT_SIZE = 0;
constexpr uint64_t COMPATIBLE_L1_REGION_OFFSET = 0;
constexpr uint64_t COMPATIBLE_L1_SLOT_SIZE = 0;
constexpr uint64_t COMPATIBLE_METADATA_HEADTAIL_REGION_OFFSET = 0;
constexpr uint32_t COMPATIBLE_METADATA_HEADTAIL_SLOT_SIZE = 0;
constexpr uint64_t COMPATIBLE_METADATA_QUEUE_REGION_OFFSET = 0;
constexpr uint32_t COMPATIBLE_METADATA_QUEUE_DEPTH = 64;
constexpr uint32_t COMPATIBLE_METADATA_MSG_STRUCT_SIZE = 0;
constexpr uint64_t COMPATIBLE_SYNC_COUNTER_REGION_OFFSET = 0;
constexpr uint64_t COMPATIBLE_SYNC_MODE4_COUNTER_REGION_OFFSET = 0;
constexpr uint32_t COMPATIBLE_SYNC_SLOT_SIZE = 0;
// Keep this placeholder nonzero for compatibility code that uses it as a divisor.
constexpr uint32_t COMPATIBLE_MAX_PHY_CORE_NUM = 1;
constexpr uint64_t COMPATIBLE_FIXPIPE_ODD_REGION_OFFSET = 0;
constexpr uint32_t COMPATIBLE_FIXPIPE_ODD_SLOT_SIZE = 0;
} // namespace AscendC

inline __gm__ uint8_t* g_sysCV11CompatCV12WorkSpace = nullptr;

#endif // IMPL_UTILS_BASE_COMPAT_UTILS_H

#if defined(__UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_UTILS_BASE_COMPAT_UTILS_H__)
#undef __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#undef __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_UTILS_BASE_COMPAT_UTILS_H__
#endif
