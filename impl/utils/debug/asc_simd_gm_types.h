/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef IMPL_UTILS_DEBUG_ASC_SIMD_GM_TYPES_H
#define IMPL_UTILS_DEBUG_ASC_SIMD_GM_TYPES_H
#include <cstddef>
#include <cstdint>

namespace __asc_simd_vf {
// UB records share the first word with DumpType. Start above its uint8_t range to avoid collisions.
enum class GmPrintRecordType : uint32_t {
    VF_STRING_RELOCATION_PENDING = 256, // Convert VF-relative string addresses to GM addresses.
    STRING_LENGTHS_PENDING,             // Scan NUL-terminated strings with unknown lengths.
    STRING_LENGTHS_RESOLVED             // Reuse cached lengths on FIFO retries.
};
inline __gm__ int32_t gmPrintAnchor[4];
enum class GmPrintArgKind : uint32_t { SCALAR64 = 0, GM_STRING = 1, INLINE_STRING = 2, GM_CSTRING = 3, VF_CSTRING = 4 };
struct GmPrintRecord {
    GmPrintRecordType type;
    uint32_t length;
    uint32_t outputType;
    uint32_t blockIdx;
    uint32_t argCount;
    uint32_t inlineBytes;
    uint64_t fmtAddress;
    uint32_t fmtByteLen;
    uint32_t formatIsRelative;
    uint64_t vfAnchor;
};
struct GmPrintArg {
    GmPrintArgKind kind;
    uint32_t byteLen;
    uint64_t value;
};
static_assert(sizeof(GmPrintRecord) == 48 && alignof(GmPrintRecord) == 8, "GM record ABI");
static_assert(
    offsetof(GmPrintRecord, outputType) == 8 && offsetof(GmPrintRecord, argCount) == 16 &&
        offsetof(GmPrintRecord, fmtAddress) == 24 && offsetof(GmPrintRecord, fmtByteLen) == 32 &&
        offsetof(GmPrintRecord, vfAnchor) == 40,
    "GM record offsets");
static_assert(sizeof(GmPrintArg) == 16 && offsetof(GmPrintArg, value) == 8, "GM argument ABI");
} // namespace __asc_simd_vf
#endif
