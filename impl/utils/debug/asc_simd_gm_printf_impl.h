/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef IMPL_UTILS_DEBUG_ASC_SIMD_GM_PRINTF_IMPL_H
#define IMPL_UTILS_DEBUG_ASC_SIMD_GM_PRINTF_IMPL_H
#include "impl/utils/debug/asc_simd_gm_types.h"

namespace __asc_simd_vf {
struct GmStringAddress {
    uint32_t low;
    uint32_t high;
};

__simd_callee__ inline GmStringAddress split_gm_address(uint64_t address)
{
    return {static_cast<uint32_t>(address), static_cast<uint32_t>(address >> 32)};
}

__simd_callee__ inline void store_gm_string_address(__ubuf__ uint64_t* dst, GmStringAddress address)
{
    auto* words = reinterpret_cast<__ubuf__ uint32_t*>(dst);
    words[0] = address.low;
    words[1] = address.high;
}

// Bounded by available inline space. A bare UB pointer still requires a readable, terminated source.
__simd_callee__ inline bool gm_print_string_size(__ubuf__ const char* str, uint32_t limit, uint32_t& length)
{
    if (str == nullptr) {
        return false;
    }
    for (uint32_t i = 0; i < limit; ++i) {
        if (str[i] == '\0') {
            length = i + 1;
            return true;
        }
    }
    return false;
}

__simd_callee__ inline bool append_gm_print_arg(
    __ubuf__ uint8_t* base, uint32_t index, uint32_t& inlineEnd, uint32_t capacity, __ubuf__ const char* value)
{
    uint32_t length = 0;
    if (!gm_print_string_size(value, capacity - inlineEnd, length)) {
        return false;
    }
    auto* arg = reinterpret_cast<__ubuf__ GmPrintArg*>(base + sizeof(GmPrintRecord)) + index;
    arg->kind = GmPrintArgKind::INLINE_STRING;
    arg->byteLen = length;
    arg->value = inlineEnd;
    for (uint32_t i = 0; i < length; ++i) {
        base[inlineEnd + i] = value[i];
    }
    inlineEnd += length;
    return true;
}

__simd_callee__ inline bool append_gm_print_arg(
    __ubuf__ uint8_t* base, uint32_t index, uint32_t& inlineEnd, uint32_t capacity, __ubuf__ char* value)
{
    return append_gm_print_arg(base, index, inlineEnd, capacity, (__ubuf__ const char*)value);
}

__simd_callee__ inline bool append_gm_print_arg(
    __ubuf__ uint8_t* base, uint32_t index, uint32_t& inlineEnd, uint32_t capacity, __gm__ const char* value)
{
    const auto address = split_gm_address(reinterpret_cast<uint64_t>(value));
    if ((address.low | address.high) == 0) {
        return false;
    }
    auto* arg = reinterpret_cast<__ubuf__ GmPrintArg*>(base + sizeof(GmPrintRecord)) + index;
    arg->kind = GmPrintArgKind::VF_CSTRING;
    arg->byteLen = 0;
    store_gm_string_address(&arg->value, address);
    return true;
}

__simd_callee__ inline bool append_gm_print_arg(
    __ubuf__ uint8_t* base, uint32_t index, uint32_t& inlineEnd, uint32_t capacity, __gm__ char* value)
{
    return append_gm_print_arg(base, index, inlineEnd, capacity, (__gm__ const char*)value);
}

template <typename T>
__simd_callee__ inline bool append_gm_print_arg(
    __ubuf__ uint8_t* base, uint32_t index, uint32_t& inlineEnd, uint32_t capacity, T value)
{
    auto* arg = reinterpret_cast<__ubuf__ GmPrintArg*>(base + sizeof(GmPrintRecord)) + index;
    arg->kind = GmPrintArgKind::SCALAR64;
    arg->byteLen = 0;
    set_scalar_param_vf_impl(reinterpret_cast<__ubuf__ uint8_t*>(&arg->value), 0, value);
    return true;
}

// Drain before encoding: dynamic UB strings are snapshotted once, never referenced after publication.
// One record per drain avoids an extra temporary buffer / second scan of mutable UB strings.
template <DumpType OutputType, typename... Args>
__simd_callee__ inline void gm_scalar_printf_impl(GmStringAddress fmt, Args&&... args)
{
#if !(defined(ASCENDC_DUMP) && ASCENDC_DUMP == 0)
    auto* info = get_printf_ubuf_addr(0);
    if (info->flag != 0) {
        return;
    }
    constexpr uint32_t count = sizeof...(Args);
    constexpr uint64_t fixedBytes = sizeof(GmPrintRecord) + uint64_t(count) * sizeof(GmPrintArg);
    if ((fmt.low | fmt.high) == 0 || info->length > ASCENDC_SIMD_VF_PRINTF_UBUF_MAX_SIZE || fixedBytes > info->length) {
        info->flag = 1;
        return;
    }
    wait_vf_debug_buffer_drained_and_reset(info);
    if (info->flag != 0) {
        return;
    }
    auto* base = info->buffer;
    auto* rec = reinterpret_cast<__ubuf__ GmPrintRecord*>(base);
    uint32_t inlineEnd = static_cast<uint32_t>(fixedBytes);
    uint32_t index = 0;
    // Fold && short-circuits after a malformed/oversized argument.
    const bool valid = (append_gm_print_arg(base, index++, inlineEnd, info->length, args) && ...);
    const uint32_t bytes = (inlineEnd + 7U) & ~7U;
    if (!valid || bytes > info->length) {
        info->flag = 1;
        return;
    }
    for (uint32_t i = inlineEnd; i < bytes; ++i) {
        base[i] = 0;
    }
    rec->type = GmPrintRecordType::VF_STRING_RELOCATION_PENDING;
    rec->length = bytes - 8;
    rec->outputType = static_cast<uint32_t>(OutputType);
    rec->blockIdx = info->blockIdx;
    rec->argCount = count;
    rec->inlineBytes = inlineEnd - static_cast<uint32_t>(fixedBytes);
    store_gm_string_address(&rec->fmtAddress, fmt);
    rec->fmtByteLen = 0;
    rec->formatIsRelative = 1;
    store_gm_string_address(&rec->vfAnchor, split_gm_address(reinterpret_cast<uint64_t>(gmPrintAnchor)));
    info->writeLen = bytes;
#endif
}

inline __gm__ const char gmAssertDefault[] = "[ASSERT] %s:%u: %s: Assertion '%s' failed.\n";
inline __gm__ const char gmAssertPrefix[] = "[ASSERT] %s:%u: %s: Assertion '%s' failed. ";

__simd_callee__ inline void printf_impl_assert(
    __gm__ const char* assertion, __gm__ const char* file, unsigned int line, __gm__ const char* function)
{
#if !(defined(ASCENDC_DUMP) && ASCENDC_DUMP == 0)
    enable_asc_assert();
    // The first descriptor is the message format, empty for a plain assertion.
    gm_scalar_printf_impl<DumpType::DUMP_ASSERT>(
        split_gm_address(reinterpret_cast<uint64_t>(gmAssertDefault)), "", file, line, function, assertion);
#endif
}

template <class... Args>
__simd_callee__ inline void printf_impl_assert_msg(
    __gm__ const char* assertion, __gm__ const char* file, unsigned int line, __gm__ const char* function,
    __gm__ const char* fmt, Args&&... args)
{
#if !(defined(ASCENDC_DUMP) && ASCENDC_DUMP == 0)
    enable_asc_assert();
    gm_scalar_printf_impl<DumpType::DUMP_ASSERT>(
        split_gm_address(reinterpret_cast<uint64_t>(gmAssertPrefix)), fmt, file, line, function, assertion, args...);
#endif
}

template <class... Args>
__ASC_USE_RESERVED_UBUF__(3510, "printf requires reserved UB")
__simd_callee__ inline void printf(__gm__ const char* fmt, Args&&... args)
{
#if !(defined(ASCENDC_DUMP) && ASCENDC_DUMP == 0)
    enable_asc_diagnostics();
    gm_scalar_printf_impl<DumpType::DUMP_SCALAR>(split_gm_address(reinterpret_cast<uint64_t>(fmt)), args...);
#endif
}
} // namespace __asc_simd_vf
#endif
