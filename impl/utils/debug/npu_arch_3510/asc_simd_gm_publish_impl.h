/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef IMPL_UTILS_DEBUG_NPU_ARCH_3510_ASC_SIMD_GM_PUBLISH_IMPL_H
#define IMPL_UTILS_DEBUG_NPU_ARCH_3510_ASC_SIMD_GM_PUBLISH_IMPL_H
#include "impl/utils/debug/asc_simd_gm_types.h"

namespace __asc_aicore {
__aicore__ inline bool valid_gm_debug_range(uint64_t address, uint32_t bytes)
{
    return address != 0 && bytes != 0 && address <= UINT64_MAX - bytes;
}

// Sources are trusted readable C strings. The FIFO budget bounds scanning, not address validity.
__aicore__ inline bool measure_gm_cstring(uint64_t address, uint32_t budget, uint32_t& bytes)
{
    if (address == 0 || budget == 0) {
        return false;
    }
    auto* text = reinterpret_cast<__gm__ const uint8_t*>(address);
    for (uint32_t i = 0; i < budget; ++i) {
        if (address > UINT64_MAX - i) {
            return false;
        }
        if (text[i] == 0) {
            bytes = i + 1;
            return true;
        }
    }
    return false;
}

// Both views must preserve the distance between the anchor and each image string.
// Normalize in place once so FIFO space retries cannot apply the adjustment twice.
__aicore__ inline bool relocate_gm_strings(__ubuf__ __asc_simd_vf::GmPrintRecord* rec, uint32_t bytes)
{
    using namespace __asc_simd_vf;
    if (rec->formatIsRelative > 1 || rec->argCount > (bytes - sizeof(GmPrintRecord)) / sizeof(GmPrintArg)) {
        return false;
    }
    const uint64_t anchor = reinterpret_cast<uint64_t>(gmPrintAnchor);
    if (rec->vfAnchor > anchor) {
        return false;
    }
    const uint64_t base = anchor - rec->vfAnchor;
    bool anchored = rec->formatIsRelative != 0;
    if (anchored) {
        if (rec->fmtByteLen != 0 || rec->fmtAddress == 0 || rec->fmtAddress > UINT64_MAX - base) {
            return false;
        }
        rec->fmtAddress += base;
    }
    auto* args = reinterpret_cast<__ubuf__ GmPrintArg*>(rec + 1);
    for (uint32_t i = 0; i < rec->argCount; ++i) {
        if (args[i].kind != GmPrintArgKind::VF_CSTRING) {
            continue;
        }
        if (args[i].byteLen != 0 || args[i].value == 0 || args[i].value > UINT64_MAX - base) {
            return false;
        }
        args[i].value += base;
        args[i].kind = GmPrintArgKind::GM_CSTRING;
        anchored = true;
    }
    if (!anchored) {
        return false;
    }
    rec->vfAnchor = 0;
    rec->formatIsRelative = 0;
    rec->type = GmPrintRecordType::STRING_LENGTHS_PENDING;
    return true;
}

// Validate all descriptors before GM reads. The producer cannot reuse this UB until readLen advances.
// Cache resolved lengths in UB so FIFO retries can skip the GM scans.
__aicore__ inline bool prepare_gm_print_record(
    __ubuf__ uint8_t* src, uint32_t bytes, uint32_t capacity, uint32_t& outputBytes)
{
    using namespace __asc_simd_vf;
    if (bytes < sizeof(GmPrintRecord) || capacity < 8) {
        return false;
    }
    auto* rec = reinterpret_cast<__ubuf__ GmPrintRecord*>(src);
    if (rec->type == GmPrintRecordType::VF_STRING_RELOCATION_PENDING && !relocate_gm_strings(rec, bytes)) {
        return false;
    }
    const bool resolved = rec->type == GmPrintRecordType::STRING_LENGTHS_RESOLVED;
    if (resolved && rec->fmtByteLen == 0) {
        return false;
    }
    // For assertions the first descriptor extends the format, not the runtime parameter list.
    const bool isAssert = rec->outputType == static_cast<uint32_t>(DumpType::DUMP_ASSERT);
    if (!isAssert && rec->outputType != static_cast<uint32_t>(DumpType::DUMP_SCALAR)) {
        return false;
    }
    if (rec->fmtAddress == 0 || rec->formatIsRelative != 0 || rec->vfAnchor != 0 ||
        rec->argCount > (bytes - sizeof(GmPrintRecord)) / sizeof(GmPrintArg)) {
        return false;
    }
    const uint32_t inlineStart = sizeof(GmPrintRecord) + rec->argCount * sizeof(GmPrintArg);
    if (rec->inlineBytes > bytes - inlineStart ||
        ((uint64_t(inlineStart) + rec->inlineBytes + 7) & ~uint64_t(7)) != bytes) {
        return false;
    }
    const uint32_t inlineEnd = inlineStart + rec->inlineBytes;
    // align_up(raw, 8) + 8 <= capacity, including the legacy eight-byte string gap.
    const uint32_t maxRaw = (capacity & ~7U) - 8;
    uint64_t raw = sizeof(PrintTlv) + uint64_t(rec->argCount) * sizeof(uint64_t) + rec->fmtByteLen;
    if (rec->fmtByteLen != 0 && !valid_gm_debug_range(rec->fmtAddress, rec->fmtByteLen)) {
        return false;
    }
    auto* args = reinterpret_cast<__ubuf__ GmPrintArg*>(src + sizeof(GmPrintRecord));
    if (isAssert) {
        // Message format, file, line, function and expression precede any user arguments.
        if (rec->argCount < 5 || args[0].kind == GmPrintArgKind::SCALAR64 || args[1].kind == GmPrintArgKind::SCALAR64 ||
            args[2].kind != GmPrintArgKind::SCALAR64 || args[3].kind == GmPrintArgKind::SCALAR64 ||
            args[4].kind == GmPrintArgKind::SCALAR64) {
            return false;
        }
        raw -= sizeof(uint64_t) + 1; // Drop the format slot and prefix terminator.
    }
    for (uint32_t i = 0; i < rec->argCount; ++i) {
        const auto kind = args[i].kind;
        const uint32_t len = args[i].byteLen;
        const uint64_t value = args[i].value;
        if (kind == GmPrintArgKind::SCALAR64) {
            if (len != 0) {
                return false;
            }
        } else if (kind == GmPrintArgKind::GM_CSTRING) {
            if (resolved || len != 0 || value == 0) {
                return false;
            }
        } else if (kind == GmPrintArgKind::GM_STRING) {
            if (!valid_gm_debug_range(value, len)) {
                return false;
            }
            raw += len;
        } else if (kind == GmPrintArgKind::INLINE_STRING) {
            if (len == 0 || value < inlineStart || value > inlineEnd || len > inlineEnd - value ||
                src[value + len - 1] != 0) {
                return false;
            }
            raw += len;
        } else {
            return false;
        }
    }
    if (raw > maxRaw) {
        return false;
    }
    if (rec->fmtByteLen == 0) {
        uint32_t measured = 0;
        if (!measure_gm_cstring(rec->fmtAddress, maxRaw - static_cast<uint32_t>(raw), measured)) {
            return false;
        }
        rec->fmtByteLen = measured;
        raw += measured;
    }
    for (uint32_t i = 0; i < rec->argCount; ++i) {
        if (args[i].kind != GmPrintArgKind::GM_CSTRING) {
            continue;
        }
        uint32_t measured = 0;
        if (!measure_gm_cstring(args[i].value, maxRaw - static_cast<uint32_t>(raw), measured)) {
            return false;
        }
        args[i].byteLen = measured;
        args[i].kind = GmPrintArgKind::GM_STRING;
        raw += measured;
    }
    rec->type = GmPrintRecordType::STRING_LENGTHS_RESOLVED;
    outputBytes = static_cast<uint32_t>(((raw + 7) & ~uint64_t(7)) + 8);
    return true;
}

__aicore__ inline void copy_gm_print_string(
    __gm__ uint8_t* dst, __ubuf__ const uint8_t* src, __ubuf__ const __asc_simd_vf::GmPrintArg* arg)
{
    for (uint32_t j = 0; j < arg->byteLen; ++j) {
        dst[j] = arg->kind == __asc_simd_vf::GmPrintArgKind::GM_STRING ?
                     reinterpret_cast<__gm__ const uint8_t*>(arg->value)[j] :
                     src[arg->value + j];
    }
}

// Caller owns FIFO space and commits/flushed writeInfo only after all bytes have been written.
__aicore__ inline void write_gm_print_record(__gm__ uint8_t* dst, __ubuf__ const uint8_t* src, uint32_t outputBytes)
{
    using namespace __asc_simd_vf;
    auto* rec = reinterpret_cast<__ubuf__ const GmPrintRecord*>(src);
    auto* args = reinterpret_cast<__ubuf__ const GmPrintArg*>(src + sizeof(GmPrintRecord));
    for (uint32_t i = 0; i < outputBytes; ++i) {
        dst[i] = 0;
    }
    auto* output = reinterpret_cast<__gm__ PrintTlv*>(dst);
    output->type = rec->outputType;
    output->length = outputBytes - 8;
    output->blockIdx = rec->blockIdx;
    output->resv = 0;
    const bool isAssert = rec->outputType == static_cast<uint32_t>(DumpType::DUMP_ASSERT);
    const uint32_t paramCount = rec->argCount - (isAssert ? 1 : 0);
    output->fmtOffset = (uint64_t(paramCount) + 1) * sizeof(uint64_t);
    __gm__ uint8_t* params = dst + sizeof(PrintTlv);
    __gm__ uint8_t* fmt = params + paramCount * sizeof(uint64_t);
    for (uint32_t i = 0; i < rec->fmtByteLen; ++i) {
        fmt[i] = reinterpret_cast<__gm__ const uint8_t*>(rec->fmtAddress)[i];
    }
    // Keep the existing eight-byte gap before string arguments (relative to paramAddr).
    uint32_t stringOffset = static_cast<uint32_t>(output->fmtOffset) + rec->fmtByteLen;
    if (isAssert) {
        copy_gm_print_string(fmt + rec->fmtByteLen - 1, src, args);
        stringOffset += args->byteLen - 1;
        ++args;
    }
    for (uint32_t i = 0; i < paramCount; ++i) {
        auto* slot = reinterpret_cast<__gm__ uint64_t*>(params) + i;
        if (args[i].kind == GmPrintArgKind::SCALAR64) {
            *slot = args[i].value;
            continue;
        }
        *slot = stringOffset - i * sizeof(uint64_t);
        copy_gm_print_string(params + stringOffset, src, args + i);
        stringOffset += args[i].byteLen;
    }
}
} // namespace __asc_aicore
#endif
