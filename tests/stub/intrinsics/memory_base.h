/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#pragma once
enum addr_cal_mode_t { inc };
enum pad_t { PAD_NONE, PAD_MODE1, PAD_MODE2, PAD_MODE3, PAD_MODE4, PAD_MODE5, PAD_MODE6, PAD_MODE7, PAD_MODE8 };
#ifdef ASC_LLT_REG_RUNTIME
inline int64_t bcnt1(uint64_t x) { return __builtin_popcountll(x); }
#else
ASC_LLT_MOCK(int64_t, bcnt1, uint64_t)
#endif
#ifdef ASC_LLT_REG_RUNTIME
inline int64_t clz(uint64_t n) { return n ? __builtin_clzll(n) : 64; }
#else
ASC_LLT_MOCK(int64_t, clz, uint64_t)
#endif
#ifdef ASC_LLT_REG_RUNTIME
namespace llt {
inline thread_local int64_t accumulator = 0;
}
inline int64_t get_acc_val() { return llt::accumulator; }
inline int64_t get_rsvd_cnt() { return llt::reservedCount; }
#else
ASC_LLT_MOCK(int64_t, get_acc_val)
ASC_LLT_MOCK(int64_t, get_rsvd_cnt)
#endif
#ifdef ASC_LLT_REG_RUNTIME
inline int64_t get_block_idx() { return block_idx; }
inline int64_t get_block_num() { return block_num; }
#else
ASC_LLT_MOCK(int64_t, get_block_idx)
ASC_LLT_MOCK(int64_t, get_block_num)
#endif
ASC_LLT_MOCK(int64_t, get_coreid)
ASC_LLT_MOCK(int64_t, get_ffts_base_addr)
ASC_LLT_MOCK(int64_t, get_fpc)
#ifdef ASC_LLT_REG_RUNTIME
inline int64_t get_max_min_cnt() { return llt::reservedCount; }
#else
ASC_LLT_MOCK(int64_t, get_max_min_cnt)
#endif
ASC_LLT_MOCK(int64_t, get_smmu_tag_ver)
ASC_LLT_MOCK(int64_t, get_stack_phy_base)
ASC_LLT_MOCK(int64_t, get_status)
ASC_LLT_MOCK(int64_t, get_subblockdim)
ASC_LLT_MOCK(int64_t, get_subblockid)
ASC_LLT_MOCK(int64_t, get_sys_cnt)
ASC_LLT_MOCK(int64_t, get_sys_va_base)
#ifdef ASC_LLT_REG_RUNTIME
inline int64_t get_vms4_sr() { return 0; }
#else
ASC_LLT_MOCK(int64_t, get_vms4_sr)
#endif
ASC_LLT_MOCK(uint64_t, get_overflow_status)
__attribute__((noinline)) inline uint64_t sbitset0(uint64_t value, int64_t pos)
{
    return value & ~(uint64_t{1} << (pos & 63));
}
__attribute__((noinline)) inline uint64_t sbitset1(uint64_t value, int64_t pos)
{
    return value | (uint64_t{1} << (pos & 63));
}
ASC_LLT_TRACE(void, copy_cbuf_to_bt, uint64_t, void*, uint16_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, copy_cbuf_to_fbuf, void*, void*, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, copy_cbuf_to_gm, void*, void*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_MOCK(void, copy_gm_to_cbuf, void*, void*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t, pad_t)
ASC_LLT_MOCK(
    void, copy_gm_to_cbuf_multi_nd2nz_b16, bfloat16_t*, bfloat16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t,
    uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_MOCK(
    void, copy_gm_to_cbuf_multi_nd2nz_b16, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t, uint16_t,
    uint16_t, uint16_t, uint16_t)
ASC_LLT_MOCK(
    void, copy_gm_to_cbuf_multi_nd2nz_b16, int16_t*, int16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t,
    uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_MOCK(
    void, copy_gm_to_cbuf_multi_nd2nz_b32s, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t, uint16_t,
    uint16_t, uint16_t, uint16_t)
ASC_LLT_MOCK(
    void, copy_gm_to_cbuf_multi_nd2nz_b32s, int32_t*, int32_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t,
    uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_MOCK(
    void, copy_gm_to_cbuf_multi_nd2nz_b32s, uint32_t*, uint32_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t,
    uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_MOCK(
    void, copy_gm_to_cbuf_multi_nd2nz_b8, int8_t*, int8_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t, uint16_t,
    uint16_t, uint16_t, uint16_t)
ASC_LLT_MOCK(
    void, copy_gm_to_cbuf_multi_nd2nz_b8, uint8_t*, uint8_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t, uint16_t,
    uint16_t, uint16_t, uint16_t)
ASC_LLT_MOCK(void, copy_gm_to_ubuf, void*, void*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
#ifdef ASC_LLT_REG_RUNTIME
inline void copy_gm_to_ubuf_align_b8(
    void* dst, void* src, uint8_t, uint16_t count, uint32_t bytes, uint8_t left, uint8_t right, uint32_t srcGap,
    uint32_t dstGap)
{
    constexpr size_t width = 1;
    auto* out = static_cast<uint8_t*>(dst);
    auto* in = static_cast<uint8_t*>(src);
    const size_t aligned = (bytes + (left + right) * width + 31U) / 32U * 32U;
    for (unsigned i = 0; i < count; ++i) {
        std::memmove(out + i * (aligned + dstGap * 32) + left * width, in + i * (bytes + srcGap), bytes);
    }
}
inline void copy_gm_to_ubuf_align_b16(
    void* dst, void* src, uint8_t, uint16_t count, uint32_t bytes, uint8_t left, uint8_t right, uint32_t srcGap,
    uint32_t dstGap)
{
    constexpr size_t width = 2;
    auto* out = static_cast<uint8_t*>(dst);
    auto* in = static_cast<uint8_t*>(src);
    const size_t aligned = (bytes + (left + right) * width + 31U) / 32U * 32U;
    for (unsigned i = 0; i < count; ++i) {
        std::memmove(out + i * (aligned + dstGap * 32) + left * width, in + i * (bytes + srcGap), bytes);
    }
}
inline void copy_gm_to_ubuf_align_b32(
    void* dst, void* src, uint8_t, uint16_t count, uint32_t bytes, uint8_t left, uint8_t right, uint32_t srcGap,
    uint32_t dstGap)
{
    constexpr size_t width = 4;
    auto* out = static_cast<uint8_t*>(dst);
    auto* in = static_cast<uint8_t*>(src);
    const size_t aligned = (bytes + (left + right) * width + 31U) / 32U * 32U;
    for (unsigned i = 0; i < count; ++i) {
        std::memmove(out + i * (aligned + dstGap * 32) + left * width, in + i * (bytes + srcGap), bytes);
    }
}
#else
ASC_LLT_TRACE(
    void, copy_gm_to_ubuf_align_b16, void*, void*, uint8_t, uint16_t, uint32_t, uint8_t, uint8_t, uint32_t, uint32_t)
ASC_LLT_TRACE(
    void, copy_gm_to_ubuf_align_b32, void*, void*, uint8_t, uint16_t, uint32_t, uint8_t, uint8_t, uint32_t, uint32_t)
ASC_LLT_TRACE(
    void, copy_gm_to_ubuf_align_b8, void*, void*, uint8_t, uint16_t, uint32_t, uint8_t, uint8_t, uint32_t, uint32_t)
#endif
ASC_LLT_TRACE(void, copy_matrix_cbuf_to_cc, bfloat16_t*, bfloat16_t*, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, copy_matrix_cbuf_to_cc, bfloat16_t*, float*, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, copy_matrix_cbuf_to_cc, float*, float*, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, copy_matrix_cbuf_to_cc, half*, float*, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, copy_matrix_cbuf_to_cc, half*, half*, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, copy_matrix_cbuf_to_cc, int32_t*, int32_t*, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, copy_matrix_cbuf_to_cc, uint32_t*, uint32_t*, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_cbuf, bfloat16_t*, float*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t,
    QuantMode_t, uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_cbuf, half*, float*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t, QuantMode_t,
    uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_cbuf, half*, int32_t*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t,
    QuantMode_t, uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_cbuf, int16_t*, int32_t*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t,
    QuantMode_t, uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_cbuf, int8_t*, float*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t,
    QuantMode_t, uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_cbuf, int8_t*, int32_t*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t,
    QuantMode_t, uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_cbuf, uint8_t*, int32_t*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t,
    QuantMode_t, uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_cbuf_b4, void*, float*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t,
    QuantMode_t, uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_cbuf_b4, void*, int32_t*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t,
    QuantMode_t, uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_gm, bfloat16_t*, float*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t,
    QuantMode_t, uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_gm, float*, float*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t, QuantMode_t,
    uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_gm, half*, float*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t, QuantMode_t,
    uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_gm, half*, int32_t*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t, QuantMode_t,
    uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_gm, int16_t*, int32_t*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t,
    QuantMode_t, uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_gm, int32_t*, int32_t*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t,
    QuantMode_t, uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_gm, int8_t*, float*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t, QuantMode_t,
    uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_gm, int8_t*, int32_t*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t,
    QuantMode_t, uint8_t, bool, bool)
ASC_LLT_TRACE(
    void, copy_matrix_cc_to_gm, uint8_t*, float*, uint8_t, uint16_t, uint16_t, uint32_t, uint16_t, uint8_t, QuantMode_t,
    uint8_t, bool, bool)
ASC_LLT_MOCK(void, copy_ubuf_to_gm, void*, void*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
#ifdef ASC_LLT_REG_RUNTIME
inline void copy_ubuf_to_gm_align_b8(
    void* dst, void* src, uint8_t, uint16_t count, uint32_t bytes, uint8_t left, uint8_t right, uint32_t srcGap,
    uint32_t dstGap)
{
    constexpr size_t width = 1;
    auto* out = static_cast<uint8_t*>(dst);
    auto* in = static_cast<uint8_t*>(src);
    const size_t aligned = (bytes + (left + right) * width + 31U) / 32U * 32U;
    for (unsigned i = 0; i < count; ++i) {
        std::memmove(out + i * (bytes + dstGap), in + i * (aligned + srcGap * 32), bytes);
    }
}
inline void copy_ubuf_to_gm_align_b16(
    void* dst, void* src, uint8_t, uint16_t count, uint32_t bytes, uint8_t left, uint8_t right, uint32_t srcGap,
    uint32_t dstGap)
{
    constexpr size_t width = 2;
    auto* out = static_cast<uint8_t*>(dst);
    auto* in = static_cast<uint8_t*>(src);
    const size_t aligned = (bytes + (left + right) * width + 31U) / 32U * 32U;
    for (unsigned i = 0; i < count; ++i) {
        std::memmove(out + i * (bytes + dstGap), in + i * (aligned + srcGap * 32), bytes);
    }
}
inline void copy_ubuf_to_gm_align_b32(
    void* dst, void* src, uint8_t, uint16_t count, uint32_t bytes, uint8_t left, uint8_t right, uint32_t srcGap,
    uint32_t dstGap)
{
    constexpr size_t width = 4;
    auto* out = static_cast<uint8_t*>(dst);
    auto* in = static_cast<uint8_t*>(src);
    const size_t aligned = (bytes + (left + right) * width + 31U) / 32U * 32U;
    for (unsigned i = 0; i < count; ++i) {
        std::memmove(out + i * (bytes + dstGap), in + i * (aligned + srcGap * 32), bytes);
    }
}
#else
ASC_LLT_TRACE(
    void, copy_ubuf_to_gm_align_b16, void*, void*, uint8_t, uint16_t, uint32_t, uint8_t, uint8_t, uint32_t, uint32_t)
ASC_LLT_TRACE(
    void, copy_ubuf_to_gm_align_b32, void*, void*, uint8_t, uint16_t, uint32_t, uint8_t, uint8_t, uint32_t, uint32_t)
ASC_LLT_TRACE(
    void, copy_ubuf_to_gm_align_b8, void*, void*, uint8_t, uint16_t, uint32_t, uint8_t, uint8_t, uint32_t, uint32_t)
#endif
ASC_LLT_TRACE(void, create_ca_matrix, float*, int64_t, half)
ASC_LLT_TRACE(void, create_ca_matrix, float*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_ca_matrix, half*, int64_t, half)
ASC_LLT_TRACE(void, create_ca_matrix, half*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_ca_matrix, int16_t*, int64_t, half)
ASC_LLT_TRACE(void, create_ca_matrix, int16_t*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_ca_matrix, int32_t*, int64_t, half)
ASC_LLT_TRACE(void, create_ca_matrix, int32_t*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_ca_matrix, uint16_t*, int64_t, half)
ASC_LLT_TRACE(void, create_ca_matrix, uint16_t*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_ca_matrix, uint32_t*, int64_t, half)
ASC_LLT_TRACE(void, create_ca_matrix, uint32_t*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_cb_matrix, float*, int64_t, half)
ASC_LLT_TRACE(void, create_cb_matrix, float*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_cb_matrix, half*, int64_t, half)
ASC_LLT_TRACE(void, create_cb_matrix, half*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_cb_matrix, int16_t*, int64_t, half)
ASC_LLT_TRACE(void, create_cb_matrix, int16_t*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_cb_matrix, int32_t*, int64_t, half)
ASC_LLT_TRACE(void, create_cb_matrix, int32_t*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_cb_matrix, uint16_t*, int64_t, half)
ASC_LLT_TRACE(void, create_cb_matrix, uint16_t*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_cb_matrix, uint32_t*, int64_t, half)
ASC_LLT_TRACE(void, create_cb_matrix, uint32_t*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_cbuf_matrix, float*, int64_t, half)
ASC_LLT_TRACE(void, create_cbuf_matrix, float*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_cbuf_matrix, half*, int64_t, half)
ASC_LLT_TRACE(void, create_cbuf_matrix, half*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_cbuf_matrix, int16_t*, int64_t, half)
ASC_LLT_TRACE(void, create_cbuf_matrix, int16_t*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_cbuf_matrix, int32_t*, int64_t, half)
ASC_LLT_TRACE(void, create_cbuf_matrix, int32_t*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_cbuf_matrix, uint16_t*, int64_t, half)
ASC_LLT_TRACE(void, create_cbuf_matrix, uint16_t*, int64_t, uint32_t)
ASC_LLT_TRACE(void, create_cbuf_matrix, uint32_t*, int64_t, half)
ASC_LLT_TRACE(void, create_cbuf_matrix, uint32_t*, int64_t, uint32_t)
ASC_LLT_TRACE(void, get_cmpmask, void*)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca, bfloat16_t*, bfloat16_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool,
    addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca, float*, float*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca, half*, half*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca, int32_t*, int32_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca, int8_t*, int8_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca, uint32_t*, uint32_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca, uint8_t*, uint8_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca_s4, void*, void*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca_transpose, bfloat16_t*, bfloat16_t*, uint16_t, uint8_t, uint16_t, uint16_t, bool, uint16_t)
ASC_LLT_TRACE(void, load_cbuf_to_ca_transpose, float*, float*, uint16_t, uint8_t, uint16_t, uint16_t, bool, uint16_t)
ASC_LLT_TRACE(void, load_cbuf_to_ca_transpose, half*, half*, uint16_t, uint8_t, uint16_t, uint16_t, bool, uint16_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca_transpose, int32_t*, int32_t*, uint16_t, uint8_t, uint16_t, uint16_t, bool, uint16_t)
ASC_LLT_TRACE(void, load_cbuf_to_ca_transpose, int8_t*, int8_t*, uint16_t, uint8_t, uint16_t, uint16_t, bool, uint16_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca_transpose, uint32_t*, uint32_t*, uint16_t, uint8_t, uint16_t, uint16_t, bool, uint16_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca_transpose, uint8_t*, uint8_t*, uint16_t, uint8_t, uint16_t, uint16_t, bool, uint16_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb, bfloat16_t*, bfloat16_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool,
    addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb, float*, float*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb, half*, half*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb, int32_t*, int32_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb, int8_t*, int8_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb, uint32_t*, uint32_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb, uint8_t*, uint8_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb_s4, void*, void*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, bool, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_cbuf_to_cb_sp, int8_t* dst, int8_t* src, uint16_t start_index, uint8_t repeat)
ASC_LLT_TRACE(void, load_cbuf_to_cb_transpose, float*, float*, uint16_t, uint8_t, uint16_t, uint16_t, bool, uint16_t)
ASC_LLT_TRACE(void, load_cbuf_to_cb_transpose, half*, half*, uint16_t, uint8_t, uint16_t, uint16_t, bool, uint16_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb_transpose, int32_t*, int32_t*, uint16_t, uint8_t, uint16_t, uint16_t, bool, uint16_t)
ASC_LLT_TRACE(void, load_cbuf_to_cb_transpose, int8_t*, int8_t*, uint16_t, uint8_t, uint16_t, uint16_t, bool, uint16_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb_transpose, uint32_t*, uint32_t*, uint16_t, uint8_t, uint16_t, uint16_t, bool, uint16_t)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb_transpose, uint8_t*, uint8_t*, uint16_t, uint8_t, uint16_t, uint16_t, bool, uint16_t)
ASC_LLT_TRACE(
    void, load_gm_to_ca, bfloat16_t*, bfloat16_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_gm_to_ca, float*, float*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_gm_to_ca, half*, half*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_gm_to_ca, int32_t*, int32_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_gm_to_ca, int8_t*, int8_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_gm_to_ca, uint32_t*, uint32_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_gm_to_ca, uint8_t*, uint8_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_gm_to_cb, bfloat16_t*, bfloat16_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_gm_to_cb, float*, float*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_gm_to_cb, half*, half*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_gm_to_cb, int32_t*, int32_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_gm_to_cb, int8_t*, int8_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_gm_to_cb, uint32_t*, uint32_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_gm_to_cb, uint8_t*, uint8_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_MOCK(void, load_gm_to_cb_s4, void*, void*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_gm_to_cbuf, bfloat16_t*, bfloat16_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_gm_to_cbuf, float*, float*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_gm_to_cbuf, half*, half*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_gm_to_cbuf, int32_t*, int32_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(void, load_gm_to_cbuf, int8_t*, int8_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_gm_to_cbuf, uint32_t*, uint32_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_gm_to_cbuf, uint8_t*, uint8_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint8_t, addr_cal_mode_t)
ASC_LLT_TRACE(
    void, load_image_to_cbuf, half*, uint16_t, uint16_t, uint16_t, uint16_t, uint16_t, uint8_t, uint8_t, uint16_t,
    uint16_t, uint8_t)
ASC_LLT_TRACE(
    void, load_image_to_cbuf, int8_t*, uint16_t, uint16_t, uint16_t, uint16_t, uint16_t, uint8_t, uint8_t, uint16_t,
    uint16_t, uint8_t)
ASC_LLT_MOCK(void, mad_s4, int32_t*, void*, void*, uint16_t, uint16_t, uint16_t, uint8_t, bool, bool, bool)
ASC_LLT_TRACE(
    void, mad_sp, int32_t* c, int8_t* a, int8_t* b, uint16_t m, uint16_t k, uint16_t n, uint8_t unit_flag,
    bool cmatrix_source, bool cmatrix_init_val)
ASC_LLT_TRACE(void, scatter_vnchwconv_b16, ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, scatter_vnchwconv_b32, ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, scatter_vnchwconv_b8, ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t, bool, bool)
ASC_LLT_TRACE(void, set_atomic_add)
ASC_LLT_TRACE(void, set_atomic_bf16)
ASC_LLT_TRACE(void, set_atomic_f16)
ASC_LLT_TRACE(void, set_atomic_f32)
ASC_LLT_TRACE(void, set_atomic_max)
ASC_LLT_TRACE(void, set_atomic_min)
ASC_LLT_TRACE(void, set_atomic_s16)
ASC_LLT_TRACE(void, set_atomic_s32)
ASC_LLT_TRACE(void, set_atomic_s8)
ASC_LLT_TRACE(void, set_cmpmask, void* src)
ASC_LLT_TRACE(void, set_deqscale, half)
ASC_LLT_TRACE(void, set_deqscale, uint64_t)
#ifdef ASC_LLT_REG_RUNTIME
void set_ffts_base_addr(uint64_t);
#else
ASC_LLT_MOCK(void, set_ffts_base_addr, uint64_t)
#endif
ASC_LLT_TRACE(void, set_fmatrix, uint64_t)
ASC_LLT_TRACE(void, set_fmatrix_b, uint64_t)
ASC_LLT_REGISTER(set_fpc)
ASC_LLT_TRACE(void, set_l1_3d_size, uint64_t)
__attribute__((noinline)) inline void set_l3d_rpt(uint64_t repeat) { llt::repeat = repeat; }
ASC_LLT_MOCK(void, set_lrelu_alpha, float)
ASC_LLT_MOCK(void, set_lrelu_alpha, half)
ASC_LLT_TRACE(void, set_mov_pad_val, uint64_t)
ASC_LLT_TRACE(void, set_nd_para, uint64_t)
ASC_LLT_TRACE(void, set_quant_pre, uint64_t)
ASC_LLT_TRACE(void, set_va_reg_sb, ub_addr8_t, uint64_t*)
ASC_LLT_TRACE(void, vabs, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vabs, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vadd, float*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vadd, half*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vadd, int16_t*, int16_t*, int16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vadd, int32_t*, int32_t*, int32_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vaddrelu, float*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vaddrelu, half*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(
    void, vaddrelu, int16_t*, int16_t*, int16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(
    void, vaddreluconv_f162s8, int8_t*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t,
    bool)
ASC_LLT_TRACE(
    void, vaddreluconv_f322f16, half*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t,
    bool)
ASC_LLT_TRACE(
    void, vaddreluconv_s162s8, int8_t*, int16_t*, int16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t,
    uint8_t, bool)
#if !defined(ASC_LLT_REG_RUNTIME) || defined(ASC_LLT_ADV_TRACE)
ASC_LLT_TRACE(void, vadds, float*, float*, float, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vadds, half*, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vadds, int16_t*, int16_t*, int16_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vadds, int32_t*, int32_t*, int32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
#endif
ASC_LLT_TRACE(void, vand, int16_t*, int16_t*, int16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(
    void, vand, uint16_t*, uint16_t*, uint16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vaxpy, float*, float*, float, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vaxpy, float*, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vaxpy, half*, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vbitsort, float*, float*, uint32_t*, uint64_t)
ASC_LLT_TRACE(void, vbitsort, half*, half*, uint32_t*, uint64_t)
ASC_LLT_TRACE(void, vbrcb, uint16_t*, uint16_t*, uint16_t, uint16_t, uint8_t)
ASC_LLT_TRACE(void, vbrcb, uint32_t*, uint32_t*, uint16_t, uint16_t, uint8_t)
ASC_LLT_TRACE(void, vcadd, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, bool)
ASC_LLT_TRACE(void, vcadd, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t, bool)
ASC_LLT_TRACE(void, vcgadd, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcgadd, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcgmax, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcgmax, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcgmin, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcgmin, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t)
#ifndef ASC_LLT_REG_RUNTIME
ASC_LLT_TRACE(void, vcmax, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, Order_t)
ASC_LLT_TRACE(void, vcmax, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t, Order_t)
ASC_LLT_TRACE(void, vcmin, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, Order_t)
ASC_LLT_TRACE(void, vcmin, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t, Order_t)
#endif
ASC_LLT_TRACE(void, vcmp_eq, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmp_eq, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmp_ge, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmp_ge, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmp_gt, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmp_gt, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmp_le, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmp_le, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmp_lt, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmp_lt, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmp_ne, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmp_ne, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmpv_eq, uint8_t*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmpv_eq, uint8_t*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmpv_ge, uint8_t*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmpv_ge, uint8_t*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmpv_gt, uint8_t*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmpv_gt, uint8_t*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmpv_le, uint8_t*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmpv_le, uint8_t*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmpv_lt, uint8_t*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmpv_lt, uint8_t*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmpv_ne, uint8_t*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmpv_ne, uint8_t*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcmpvs_eq, uint8_t*, float*, float, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcmpvs_eq, uint8_t*, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcmpvs_eq, uint8_t*, int32_t*, int32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcmpvs_ge, uint8_t*, float*, float, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcmpvs_ge, uint8_t*, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcmpvs_gt, uint8_t*, float*, float, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcmpvs_gt, uint8_t*, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcmpvs_le, uint8_t*, float*, float, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcmpvs_le, uint8_t*, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcmpvs_lt, uint8_t*, float*, float, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcmpvs_lt, uint8_t*, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcmpvs_ne, uint8_t*, float*, float, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcmpvs_ne, uint8_t*, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_bf162f32, float*, bfloat16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_bf162s32a, int32_t*, bfloat16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_bf162s32c, int32_t*, bfloat16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_bf162s32f, int32_t*, bfloat16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_bf162s32r, int32_t*, bfloat16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_bf162s32z, int32_t*, bfloat16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_deq, half*, int32_t*, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vconv_deqs162b8h, int8_t*, int16_t*, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vconv_deqs162b8h, uint8_t*, int16_t*, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vconv_deqs162b8l, int8_t*, int16_t*, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vconv_deqs162b8l, uint8_t*, int16_t*, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vconv_f162f32, float*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s16a, int16_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s16c, int16_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s16f, int16_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s16r, int16_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s16z, int16_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s32a, int32_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s32c, int32_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s32f, int32_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s32r, int32_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s32z, int32_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s4, void*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s4a, void*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s4c, void*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s4f, void*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s4r, void*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s4z, void*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s8, int8_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s8a, int8_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s8c, int8_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s8f, int8_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s8r, int8_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162s8z, int8_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162u8, uint8_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162u8a, uint8_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162u8c, uint8_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162u8f, uint8_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162u8r, uint8_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f162u8z, uint8_t*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322bf16a, bfloat16_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322bf16c, bfloat16_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322bf16f, bfloat16_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322bf16r, bfloat16_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322bf16z, bfloat16_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322f16, half*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322f16a, half*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322f16c, half*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322f16f, half*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322f16o, half*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322f16r, half*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322f16z, half*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322f32a, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322f32c, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322f32f, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322f32r, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322f32z, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s16a, int16_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s16c, int16_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s16f, int16_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s16r, int16_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s16z, int16_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s32a, int32_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s32c, int32_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s32f, int32_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s32r, int32_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s32z, int32_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s64a, int64_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s64c, int64_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s64f, int64_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s64r, int64_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_f322s64z, int64_t*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s162f16, half*, int16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s162f16a, half*, int16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s162f16c, half*, int16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s162f16f, half*, int16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s162f16r, half*, int16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s162f16z, half*, int16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s162f32, float*, int16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s322f32, float*, int32_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s322f32a, float*, int32_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s322f32c, float*, int32_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s322f32f, float*, int32_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s322f32r, float*, int32_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s322f32z, float*, int32_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s322s16, int16_t*, int32_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s322s64, int64_t*, int32_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s42f16, half*, void*, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vconv_s642f32a, float*, int64_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s642f32c, float*, int64_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s642f32f, float*, int64_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s642f32r, float*, int64_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s642f32z, float*, int64_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s642s32, int32_t*, int64_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_s82f16, half*, int8_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_u82f16, half*, uint8_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vconv_vdeqs162b8h, int8_t*, int16_t*, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vconv_vdeqs162b8h, uint8_t*, int16_t*, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vconv_vdeqs162b8l, int8_t*, int16_t*, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vconv_vdeqs162b8l, uint8_t*, int16_t*, uint8_t, uint16_t, uint16_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vcopy, int16_t*, int16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcopy, int32_t*, int32_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcopy, uint16_t*, uint16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcopy, uint32_t*, uint32_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcpadd, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vcpadd, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vdiv, float*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vdiv, half*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vector_dup, float*, float, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vector_dup, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vector_dup, int16_t*, int16_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vector_dup, int32_t*, int32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vector_dup, uint16_t*, uint16_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vector_dup, uint32_t*, uint32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vexp, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vexp, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vgather, uint16_t*, uint32_t*, uint32_t, uint16_t, uint8_t)
ASC_LLT_TRACE(void, vgather, uint32_t*, uint32_t*, uint32_t, uint16_t, uint8_t)
ASC_LLT_TRACE(void, vgatherb, uint16_t*, uint32_t*, uint32_t, uint16_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vgatherb, uint32_t*, uint32_t*, uint32_t, uint16_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vln, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vln, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vlrelu, float*, float*, float, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vlrelu, half*, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vmadd, float*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmadd, half*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmaddrelu, float*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmaddrelu, half*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmax, float*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmax, half*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmax, int16_t*, int16_t*, int16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmax, int32_t*, int32_t*, int32_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmaxs, float*, float*, float, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vmaxs, half*, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vmaxs, int16_t*, int16_t*, int16_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vmaxs, int32_t*, int32_t*, int32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vmin, float*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmin, half*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmin, int16_t*, int16_t*, int16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmin, int32_t*, int32_t*, int32_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmins, float*, float*, float, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vmins, half*, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vmins, int16_t*, int16_t*, int16_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vmins, int32_t*, int32_t*, int32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vmla, float*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmla, float*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmla, half*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmrgsort4, float*, float**, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t, bool, uint8_t)
ASC_LLT_TRACE(void, vmrgsort4, half*, half**, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t, bool, uint8_t)
ASC_LLT_TRACE(void, vmul, float*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmul, half*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmul, int16_t*, int16_t*, int16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vmul, int32_t*, int32_t*, int32_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(
    void, vmulconv_f162s8, int8_t*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(
    void, vmulconv_f162u8, uint8_t*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
#if !defined(ASC_LLT_REG_RUNTIME) || defined(ASC_LLT_ADV_TRACE)
ASC_LLT_TRACE(void, vmuls, float*, float*, float, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vmuls, half*, half*, half, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vmuls, int16_t*, int16_t*, int16_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vmuls, int32_t*, int32_t*, int32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
#endif
ASC_LLT_TRACE(void, vnot, int16_t*, int16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vnot, uint16_t*, uint16_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vor, int16_t*, int16_t*, int16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vor, uint16_t*, uint16_t*, uint16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vrec, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vrec, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(
    void, vreduce, uint16_t*, uint16_t*, uint16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(
    void, vreduce, uint32_t*, uint32_t*, uint32_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vreducev2, uint16_t*, uint16_t*, uint16_t*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t)
ASC_LLT_TRACE(void, vreducev2, uint32_t*, uint32_t*, uint32_t*, uint16_t, uint8_t, uint8_t, uint16_t, uint8_t)
ASC_LLT_TRACE(void, vrelu, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vrelu, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vrelu, int32_t*, int32_t*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vrsqrt, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vrsqrt, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vsel, float*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vsel, half*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vshl, int16_t*, int16_t*, uint32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vshl, int32_t*, int32_t*, uint32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vshl, uint16_t*, uint16_t*, uint32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vshl, uint32_t*, uint32_t*, uint32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vshr, int16_t*, int16_t*, int32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t, bool)
ASC_LLT_TRACE(void, vshr, int32_t*, int32_t*, int32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t, bool)
ASC_LLT_TRACE(void, vshr, uint16_t*, uint16_t*, uint32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t, bool)
ASC_LLT_TRACE(void, vshr, uint32_t*, uint32_t*, uint32_t, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t, bool)
ASC_LLT_TRACE(void, vsqrt, float*, float*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vsqrt, half*, half*, uint8_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_TRACE(void, vsub, float*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vsub, half*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vsub, int16_t*, int16_t*, int16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vsub, int32_t*, int32_t*, int32_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vsubrelu, float*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(void, vsubrelu, half*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(
    void, vsubrelu, int16_t*, int16_t*, int16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
ASC_LLT_TRACE(
    void, vsubreluconv_f162s8, int8_t*, half*, half*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t,
    bool)
ASC_LLT_TRACE(
    void, vsubreluconv_f322f16, half*, float*, float*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t,
    bool)
ASC_LLT_TRACE(
    void, vsubreluconv_s162s8, int8_t*, int16_t*, int16_t*, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t,
    uint8_t, bool)
ASC_LLT_TRACE(void, vtranspose, int16_t*, int16_t*)
ASC_LLT_TRACE(void, vtranspose, uint16_t*, uint16_t*)
template <typename Destination, typename Source, typename... Params>
inline void img2colv2_cbuf_to_ca_s4(Destination* dst, Source* src, Params... params)
{
    RecordTransfer("img2colv2_cbuf_to_ca_s4", dst, src, params...);
}
#ifdef ASC_LLT_REG_RUNTIME
inline int64_t get_pc() { return reinterpret_cast<int64_t>(__builtin_return_address(0)); }
#else
ASC_LLT_MOCK(int64_t, get_pc)
#endif
void load_gm_to_ca_s4(...);
void mad(...);
void mad_s4(...);
void load_gm_to_ca(...);
void vcmpv_eq(...);
void vector_dup(...);
ASC_LLT_TRACE(void, create_ca_matrix_bf16, bfloat16_t*, int64_t, bfloat16_t)
ASC_LLT_TRACE(void, create_cb_matrix_bf16, bfloat16_t*, int64_t, bfloat16_t)
ASC_LLT_TRACE(void, create_cbuf_matrix_bf16, bfloat16_t*, int64_t, bfloat16_t)
