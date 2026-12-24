/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef TESTS_STUB_INTRINSICS_STUB_FUN_H
#define TESTS_STUB_INTRINSICS_STUB_FUN_H
#include "stub_def.h"

#include <stdexcept>
#include <tuple>
#include <type_traits>

#if defined(ASC_LLT_TENSOR) || defined(ASC_LLT_REG_RUNTIME)
namespace llt {
inline thread_local const char* lastInstruction = nullptr;
inline thread_local uint64_t instructionCount = 0;
} // namespace llt
#define ASC_LLT_TRACE(result, instruction, ...)                      \
    __attribute__((noinline)) inline result instruction(__VA_ARGS__) \
    {                                                                \
        llt::lastInstruction = #instruction;                         \
        ++llt::instructionCount;                                     \
    }
#else
#define ASC_LLT_TRACE ASC_LLT_MOCK
#endif

#define ASC_LLT_MOCK(result, instruction, ...)                       \
    __attribute__((noinline)) inline result instruction(__VA_ARGS__) \
    {                                                                \
        throw std::logic_error("Unmocked intrinsic " #instruction);  \
    }

#if __NPU_ARCH__ == 2201 || __NPU_ARCH__ == 3510 || defined(ASC_LLT_REG_RUNTIME)
#if __NPU_ARCH__ == 3510 || ((__NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201) && defined(ASC_LLT_REG_RUNTIME))
void mad_mx(...);
void load_gm_to_cbuf_2dv2(...);
void copy_gm_to_cbuf_align_v2(...);
void copy_gm_to_cbuf_multi_dn2nz(...);
void copy_gm_to_cbuf_multi_nd2nz(...);
void nddma_out_to_ub_b8(...);
void nddma_out_to_ub_b16(...);
void nddma_out_to_ub_b32(...);
void vshr(...);
void vshrs(...);
void vshl(...);
void vshls(...);
void set_pad_val_outtoub(...);
int64_t get_block_num();
int64_t get_block_idx();
#endif
ASC_LLT_TRACE(void, dcci, void*, uint64_t)
ASC_LLT_TRACE(void, dcci, void*, uint64_t, uint64_t)
ASC_LLT_MOCK(void, dci)
ASC_LLT_TRACE(void, dc_preload, uint64_t*, int64_t)
ASC_LLT_TRACE(void, preload, const void*, int64_t)
#ifdef ASC_LLT_REG_RUNTIME
inline int64_t get_icache_prl_st() { return 0; }
#else
ASC_LLT_MOCK(int64_t, get_icache_prl_st)
#endif
#else
void dcci(...);
void dci(...);
void dc_preload(...);
void preload(...);
uint64_t get_icache_prl_st(...);
#endif

inline uint64_t get_imm(uint64_t offset) { return offset; }
namespace llt {
#define ASC_LLT_REGISTER(name)                     \
    inline thread_local uint64_t name##_value = 0; \
    __attribute__((noinline)) inline void name(uint64_t value) { name##_value = value; }

inline thread_local uint64_t atomicConfig = 0;
inline thread_local uint64_t control = 0;
inline thread_local bool countMode = false;
inline thread_local std::array<uint64_t, 2> mask{};
inline thread_local uint64_t repeat = 0;
inline thread_local std::array<uint32_t, 8> barriers{};
} // namespace llt

__attribute__((noinline)) inline int64_t get_ctrl() { return llt::control; }
__attribute__((noinline)) inline int64_t get_st_atomic_cfg() { return llt::atomicConfig; }
ASC_LLT_TRACE(
    void, load_cbuf_to_ca, bfloat16_t*, bfloat16_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(void, load_cbuf_to_ca, float*, float*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca, fp8_e4m3fn_t*, fp8_e4m3fn_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca, fp8_e5m2_t*, fp8_e5m2_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(void, load_cbuf_to_ca, half*, half*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca, hifloat8_t*, hifloat8_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(void, load_cbuf_to_ca, int32_t*, int32_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(void, load_cbuf_to_ca, int16_t*, int16_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(void, load_cbuf_to_ca, int8_t*, int8_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(void, load_cbuf_to_ca, uint8_t*, uint8_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca, uint32_t*, uint32_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca, uint16_t*, uint16_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca_s4, fp4x2_e1m2_t*, fp4x2_e1m2_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t,
    bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_ca_s4, fp4x2_e2m1_t*, fp4x2_e2m1_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t,
    bool)
ASC_LLT_TRACE(void, load_cbuf_to_ca_s4, void*, void*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb, bfloat16_t*, bfloat16_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(void, load_cbuf_to_cb, float*, float*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb, fp8_e4m3fn_t*, fp8_e4m3fn_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb, fp8_e5m2_t*, fp8_e5m2_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(void, load_cbuf_to_cb, half*, half*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb, hifloat8_t*, hifloat8_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(void, load_cbuf_to_cb, int32_t*, int32_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(void, load_cbuf_to_cb, int16_t*, int16_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(void, load_cbuf_to_cb, int8_t*, int8_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(void, load_cbuf_to_cb, uint8_t*, uint8_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb, uint32_t*, uint32_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb, uint16_t*, uint16_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb_s4, fp4x2_e1m2_t*, fp4x2_e1m2_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t,
    bool)
ASC_LLT_TRACE(
    void, load_cbuf_to_cb_s4, fp4x2_e2m1_t*, fp4x2_e2m1_t*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t,
    bool)
ASC_LLT_TRACE(void, load_cbuf_to_cb_s4, void*, void*, uint16_t, uint16_t, uint8_t, uint8_t, int16_t, uint16_t, bool)
ASC_LLT_MOCK(
    void, load_gm_to_cbuf_2dv2, fp8_e8m0_t*, fp8_e8m0_t*, uint32_t, uint32_t, uint16_t, uint16_t, uint16_t, uint8_t,
    uint8_t, bool, uint8_t)
ASC_LLT_TRACE(void, mad, float*, bfloat16_t*, bfloat16_t*, uint16_t, uint16_t, uint16_t, uint8_t, bool, bool, bool)
ASC_LLT_TRACE(void, mad, float*, float*, float*, uint16_t, uint16_t, uint16_t, uint8_t, bool, bool, bool)
ASC_LLT_TRACE(void, mad, float*, fp8_e4m3fn_t*, fp8_e4m3fn_t*, uint16_t, uint16_t, uint16_t, uint8_t, bool, bool, bool)
ASC_LLT_TRACE(void, mad, float*, fp8_e4m3fn_t*, fp8_e5m2_t*, uint16_t, uint16_t, uint16_t, uint8_t, bool, bool, bool)
ASC_LLT_TRACE(void, mad, float*, fp8_e5m2_t*, fp8_e4m3fn_t*, uint16_t, uint16_t, uint16_t, uint8_t, bool, bool, bool)
ASC_LLT_TRACE(void, mad, float*, fp8_e5m2_t*, fp8_e5m2_t*, uint16_t, uint16_t, uint16_t, uint8_t, bool, bool, bool)
ASC_LLT_TRACE(void, mad, float*, half*, half*, uint16_t, uint16_t, uint16_t, uint8_t, bool, bool, bool)
ASC_LLT_TRACE(void, mad, float*, hifloat8_t*, hifloat8_t*, uint16_t, uint16_t, uint16_t, uint8_t, bool, bool, bool)
ASC_LLT_TRACE(void, mad, int32_t*, int8_t*, int8_t*, uint16_t, uint16_t, uint16_t, uint8_t, bool, bool, bool)
__attribute__((noinline)) inline vector_bool pset_b16(Literal pattern)
{
    switch (pattern) {
        case PAT_VL1:
            return 1;
        case PAT_VL2:
            return 3;
        case PAT_VL3:
            return 7;
        case PAT_VL4:
            return 15;
        case PAT_VL8:
            return 255;
        case PAT_ALLF:
            return 0;
        case PAT_M3:
            return 0x9249;
        case PAT_M4:
            return 0x1111;
        default:
            return 0xffff;
    }
}
#if __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 9201 || (__NPU_ARCH__ == 5102 && defined(ASC_LLT_REG_RUNTIME))
__attribute__((noinline)) inline vector_bool pset_b32(Literal pattern) { return pset_b16(pattern); }
#endif
__attribute__((noinline)) inline void set_atomic_none() { llt::atomicConfig = 0; }
__attribute__((noinline)) inline void set_ctrl(uint64_t ctrl)
{
    llt::control = ctrl;
    llt::countMode = (ctrl >> 56) & 1;
}
ASC_LLT_REGISTER(set_loop_size_outtol1)
ASC_LLT_REGISTER(set_loop_size_outtoub)
ASC_LLT_REGISTER(set_loop_size_ubtoout)
__attribute__((noinline)) inline void set_mask_norm()
{
    llt::countMode = false;
    llt::control &= ~(1ULL << 56);
}
ASC_LLT_TRACE(void, set_pad_val_outtol1, uint64_t)
#if defined(ASC_LLT_REG_RUNTIME) && (__NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201)
inline thread_local uint16_t set_padding_value;
__attribute__((noinline)) inline void set_padding(uint16_t value) { set_padding_value = value; }
#else
ASC_LLT_REGISTER(set_padding)
#endif
#if defined(ASC_LLT_REG_RUNTIME) && (__NPU_ARCH__ == 3002 || __NPU_ARCH__ == 2201)
inline void set_st_atomic_cfg(atomic_type_t type, atomic_op_t op)
{
    llt::atomicConfig = static_cast<uint64_t>(type) | (static_cast<uint64_t>(op) << (__NPU_ARCH__ == 2201 ? 3 : 4));
}
#else
ASC_LLT_MOCK(void, set_st_atomic_cfg, atomic_type_t, atomic_op_t)
#endif
__attribute__((noinline)) inline void set_st_atomic_cfg(uint64_t config) { llt::atomicConfig = config; }
__attribute__((noinline)) inline void set_vector_mask(uint64_t high, uint64_t low) { llt::mask = {high, low}; }
ASC_LLT_TRACE(void, vadd, vector_bf16&, vector_bf16, vector_bf16, uint16_t, Literal)
ASC_LLT_TRACE(void, vadd, vector_f32&, vector_f32, vector_f32, uint16_t, Literal)
ASC_LLT_TRACE(void, vadd, vector_f16&, vector_f16, vector_f16, uint16_t, Literal)
ASC_LLT_TRACE(void, vadd, vector_s32&, vector_s32, vector_s32, uint16_t, Literal)
ASC_LLT_TRACE(void, vadd, vector_s16&, vector_s16, vector_s16, uint16_t, Literal)
ASC_LLT_TRACE(void, vadd, vector_s8&, vector_s8, vector_s8, uint16_t, Literal)
ASC_LLT_TRACE(void, vadd, vector_u8&, vector_u8, vector_u8, uint16_t, Literal)
ASC_LLT_TRACE(void, vadd, vector_u32&, vector_u32, vector_u32, uint16_t, Literal)
ASC_LLT_TRACE(void, vadd, vector_u16&, vector_u16, vector_u16, uint16_t, Literal)

ASC_LLT_TRACE(void, vdup, vector_f16&, half, uint16_t, Literal)
ASC_LLT_TRACE(void, vexp, vector_f32&, vector_f32, uint16_t, Literal)
ASC_LLT_TRACE(void, vexp, vector_f16&, vector_f16, uint16_t, Literal)
ASC_LLT_TRACE(void, vexpdif, vector_f16&, vector_f16, vector_f16, uint16_t, int32_t)
ASC_LLT_TRACE(void, vgather2, vector_f8e5m2&, fp8_e5m2_t*, vector_u16, uint16_t)
ASC_LLT_TRACE(void, vgatherb, vector_f8e5m2&, fp8_e5m2_t*, vector_u32)
ASC_LLT_TRACE(void, vgatherb, vector_f8e5m2&, fp8_e5m2_t*, vector_u32, uint16_t)
ASC_LLT_TRACE(void, vmax, vector_bf16&, vector_bf16, vector_bf16, uint16_t, Literal)
ASC_LLT_TRACE(void, vmax, vector_f32&, vector_f32, vector_f32, uint16_t, Literal)
ASC_LLT_TRACE(void, vmax, vector_f16&, vector_f16, vector_f16, uint16_t, Literal)
ASC_LLT_TRACE(void, vmax, vector_s32&, vector_s32, vector_s32, uint16_t, Literal)
ASC_LLT_TRACE(void, vmax, vector_s16&, vector_s16, vector_s16, uint16_t, Literal)
ASC_LLT_TRACE(void, vmax, vector_s8&, vector_s8, vector_s8, uint16_t, Literal)
ASC_LLT_TRACE(void, vmax, vector_u8&, vector_u8, vector_u8, uint16_t, Literal)
ASC_LLT_TRACE(void, vmax, vector_u32&, vector_u32, vector_u32, uint16_t, Literal)
ASC_LLT_TRACE(void, vmax, vector_u16&, vector_u16, vector_u16, uint16_t, Literal)
ASC_LLT_TRACE(void, vmin, vector_bf16&, vector_bf16, vector_bf16, uint16_t, Literal)
ASC_LLT_TRACE(void, vmin, vector_f32&, vector_f32, vector_f32, uint16_t, Literal)
ASC_LLT_TRACE(void, vmin, vector_f16&, vector_f16, vector_f16, uint16_t, Literal)
ASC_LLT_TRACE(void, vmin, vector_s32&, vector_s32, vector_s32, uint16_t, Literal)
ASC_LLT_TRACE(void, vmin, vector_s16&, vector_s16, vector_s16, uint16_t, Literal)
ASC_LLT_TRACE(void, vmin, vector_s8&, vector_s8, vector_s8, uint16_t, Literal)
ASC_LLT_TRACE(void, vmin, vector_u8&, vector_u8, vector_u8, uint16_t, Literal)
ASC_LLT_TRACE(void, vmin, vector_u32&, vector_u32, vector_u32, uint16_t, Literal)
ASC_LLT_TRACE(void, vmin, vector_u16&, vector_u16, vector_u16, uint16_t, Literal)
ASC_LLT_TRACE(void, vsel, vector_f16&, vector_f16, vector_f16, uint16_t)

struct ConversionRecord {
    uint16_t mask;
    std::array<int32_t, 4> modes;
    uint32_t calls;
};

inline thread_local ConversionRecord lastConversion{};

#if __NPU_ARCH__ == 9201
template <class T>
constexpr int32_t ConversionMode(T mode)
{
    return static_cast<int32_t>(mode);
}
template <class T, T value>
constexpr int32_t ConversionMode(std::integral_constant<T, value>)
{
    return static_cast<int32_t>(value);
}

template <
    typename Destination, typename Source, typename... Modes,
    std::enable_if_t<!std::is_same_v<Destination, vector_s8>, int> = 0>
inline void vcvt(Destination&, Source, uint16_t mask, Modes... modes)
{
    lastConversion = {mask, {ConversionMode(modes)...}, lastConversion.calls + 1};
}

#endif

__attribute__((noinline)) inline void vcvt(vector_s8&, vector_f16, uint16_t mask, int a, int b, int c, int d)
{
    lastConversion = {mask, {a, b, c, d}, lastConversion.calls + 1};
}

__attribute__((noinline)) inline void vcvt_f162s4(
    vector_s4x2&, vector_f16, uint16_t mask, int rounding, int saturation, int position, int mode)
{
    lastConversion = {mask, {rounding, saturation, position, mode}, lastConversion.calls + 1};
}

struct TransferRecord {
    const char* instruction = nullptr;
    const void* destination = nullptr;
    const void* source = nullptr;
    std::array<uint64_t, 32> arguments{};
    uint32_t calls = 0;
};

inline thread_local TransferRecord lastTransfer;

template <typename... Params>
inline void RecordTransfer(const char* instruction, const void* dst, const void* src, Params... params)
{
    lastTransfer = {instruction, dst, src, {static_cast<uint64_t>(params)...}, lastTransfer.calls + 1};
}

__attribute__((noinline)) inline void copy_gm_to_cbuf_align_v2(
    fp8_e8m0_t* dst, fp8_e8m0_t* src, uint8_t sid, uint32_t count, uint32_t length, uint8_t left, uint8_t right,
    bool padding, bool control, uint8_t cache, uint64_t srcStride, uint32_t dstStride)
{
    RecordTransfer(
        "copy_gm_to_cbuf_align_v2", dst, src, sid, count, length, left, right, padding, control, cache, srcStride,
        dstStride);
}

__attribute__((noinline)) inline void copy_gm_to_cbuf_multi_dn2nz(
    fp8_e8m0_t* dst, fp8_e8m0_t* src, uint8_t sid, uint64_t srcStride, uint8_t cache, uint16_t rows, uint32_t cols,
    uint64_t stride, bool small, bool control)
{
    RecordTransfer("copy_gm_to_cbuf_multi_dn2nz", dst, src, sid, srcStride, cache, rows, cols, stride, small, control);
}

__attribute__((noinline)) inline void copy_gm_to_cbuf_multi_nd2nz(
    fp8_e8m0_t* dst, fp8_e8m0_t* src, uint8_t sid, uint64_t srcStride, uint8_t cache, uint16_t rows, uint32_t cols,
    uint64_t stride, bool small, bool control)
{
    RecordTransfer("copy_gm_to_cbuf_multi_nd2nz", dst, src, sid, srcStride, cache, rows, cols, stride, small, control);
}

inline void copy_ubuf_to_cbuf(
    void* dst, void* src, uint8_t sid, uint16_t count, uint16_t length, uint16_t srcGap, uint16_t dstGap)
{
    RecordTransfer("copy_ubuf_to_cbuf", dst, src, sid, count, length, srcGap, dstGap);
}

inline void copy_ubuf_to_ubuf(
    void* dst, void* src, uint8_t sid, uint16_t count, uint16_t length, uint16_t srcGap, uint16_t dstGap)
{
    RecordTransfer("copy_ubuf_to_ubuf", dst, src, sid, count, length, srcGap, dstGap);
}

#if __NPU_ARCH__ != 2201
template <typename Destination, typename Source, typename... Params>
inline void copy_matrix_cc_to_gm(Destination* dst, Source* src, Params... params)
{
#if defined(ASC_LLT_REG_RUNTIME) && __NPU_ARCH__ == 3102
    if constexpr (std::is_same_v<Destination, Source> && sizeof(Source) == 4 && sizeof...(Params) == 12) {
        auto config = std::make_tuple(params...);
        const size_t columns = std::get<1>(config);
        const size_t rows = std::get<2>(config);
        const size_t dstPitch = std::get<3>(config) * sizeof(Destination);
        const size_t srcPitch = std::get<4>(config) * 16 * sizeof(Source);
        // Unquantized NZ uses groups of 16 columns in both L0C and GM.
        if (!std::get<10>(config) && !std::get<9>(config) && columns % 16 == 0) {
            for (size_t group = 0; group < columns / 16; ++group) {
                std::memmove(
                    reinterpret_cast<uint8_t*>(dst) + group * dstPitch,
                    reinterpret_cast<const uint8_t*>(src) + group * srcPitch, rows * 16 * sizeof(Source));
            }
        }
    }
#endif
    RecordTransfer("copy_matrix_cc_to_gm", dst, src, params...);
}

template <typename Destination, typename Source, typename... Params>
inline void copy_matrix_cc_to_cbuf(Destination* dst, Source* src, Params... params)
{
    RecordTransfer("copy_matrix_cc_to_cbuf", dst, src, params...);
#ifdef ASC_LLT_BASIC_PV
    // PV uses scope 4 for L0C and scope 1 for L1. Relay the actual tile addresses.
    pv_mem_write(4, 0, sizeof(Source), reinterpret_cast<uint8_t*>(src), 0);
    pv_mem_read(1, 0, sizeof(Destination), reinterpret_cast<uint8_t*>(dst), 0);
#endif
}
#endif

template <typename Destination, typename Source, typename... Params>
inline void img2colv2_cbuf_to_ca(Destination* dst, Source* src, Params... params)
{
    RecordTransfer("img2colv2_cbuf_to_ca", dst, src, params...);
}

template <typename Destination, typename Source, typename... Params>
inline void img2colv2_cbuf_to_cb(Destination* dst, Source* src, Params... params)
{
    RecordTransfer("img2colv2_cbuf_to_cb", dst, src, params...);
}

#if __NPU_ARCH__ == 2201 || __NPU_ARCH__ == 3510 || defined(ASC_LLT_REG_RUNTIME)
inline thread_local std::array<std::array<std::array<unsigned, 16>, 8>, 8> pendingEvents{};

inline void TracePipeEvent(const char* instruction, pipe_t src, pipe_t dst, event_t event)
{
#if defined(ASC_LLT_REG_RUNTIME) && __NPU_ARCH__ == 2002
    extern int32_t logLevel __attribute__((weak));
    if (&logLevel && logLevel == 0) {
        constexpr const char* names[] = {"PIPE_ALL",  "PIPE_FIX",  "PIPE_M", "PIPE_MTE1",
                                         "PIPE_MTE2", "PIPE_MTE3", "PIPE_S", "PIPE_V"};
        std::printf("%s(%s, %s, %d);\n", instruction, names[src], names[dst], static_cast<int>(event));
        std::fflush(stdout);
    }
#endif
}

inline void set_flag(pipe_t src, pipe_t dst, event_t event)
{
    ++pendingEvents.at(src).at(dst).at(static_cast<unsigned>(event));
    TracePipeEvent("set_flag", src, dst, event);
}

inline void wait_flag(pipe_t src, pipe_t dst, event_t event)
{
    auto& pending = pendingEvents.at(src).at(dst).at(static_cast<unsigned>(event));
    if (!pending) {
        throw std::logic_error("wait_flag without set_flag");
    }
    --pending;
    TracePipeEvent("wait_flag", src, dst, event);
}

#if defined(ASC_LLT_REG_RUNTIME) && __NPU_ARCH__ == 2002
// TQueSync passes TEventID, which is an int8_t rather than event_t.
inline void set_flag(pipe_t src, pipe_t dst, int8_t id) { set_flag(src, dst, static_cast<event_t>(id)); }
inline void wait_flag(pipe_t src, pipe_t dst, int8_t id) { wait_flag(src, dst, static_cast<event_t>(id)); }
#endif

#endif
#if __NPU_ARCH__ == 2201 || (defined(ASC_LLT_REG_RUNTIME) && (__NPU_ARCH__ == 1001 || __NPU_ARCH__ == 2002))
enum class Order_t { INDEX_VALUE, ONLY_INDEX, ONLY_VALUE, VALUE_INDEX };
#ifdef ASC_LLT_REG_RUNTIME
#include "reduce_extremum.h"
#ifndef ASC_LLT_ADV_TRACE
#include "vector_scalar.h"
#endif
#endif
#endif
#if __NPU_ARCH__ == 2201
#include "memory_base.h"
__attribute__((noinline)) inline void set_mask_count()
{
    llt::countMode = true;
    llt::control |= 1ULL << 56;
}
#endif
#if __NPU_ARCH__ == 2201 || __NPU_ARCH__ == 3510 || defined(ASC_LLT_REG_RUNTIME)
#ifdef ASC_LLT_REG_RUNTIME
inline int64_t sff0(uint64_t value) { return ~value ? __builtin_ctzll(~value) : -1; }
inline int64_t sff1(uint64_t value) { return value ? __builtin_ctzll(value) : -1; }
#else
ASC_LLT_MOCK(int64_t, sff0, uint64_t)
ASC_LLT_MOCK(int64_t, sff1, uint64_t)
#endif
#ifdef ASC_LLT_REG_RUNTIME
inline int64_t sflbits(int64_t x) { return __builtin_clrsbll(x); }
#else
ASC_LLT_MOCK(int64_t, sflbits, int64_t)
#endif
#ifdef ASC_LLT_REG_RUNTIME
inline int64_t bcnt0(uint64_t x) { return 64 - __builtin_popcountll(x); }
#else
ASC_LLT_MOCK(int64_t, bcnt0, uint64_t)
#endif
ASC_LLT_TRACE(void, dsb, mem_dsb_t)
__attribute__((noinline)) inline void pipe_barrier(pipe_t pipe) { ++llt::barriers.at(pipe); }
#ifdef ASC_LLT_REG_RUNTIME
void ffts_cross_core_sync(pipe_t, uint64_t);
#else
ASC_LLT_TRACE(void, ffts_cross_core_sync, pipe_t, uint64_t)
#endif
#if __NPU_ARCH__ == 2201
#ifdef ASC_LLT_REG_RUNTIME
void wait_flag_dev(int64_t);
#else
ASC_LLT_MOCK(void, wait_flag_dev, int64_t)
#endif
#endif
#else
#if __NPU_ARCH__ != 3510 && !((__NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201) && defined(ASC_LLT_REG_RUNTIME))
#if __NPU_ARCH__ == 9201
#ifdef ASCEND_OP_COMPATIBILITY_MODE
// The C API test header defines g_coreType after including the sync helpers.
extern int32_t g_coreType;
ASC_LLT_MOCK(void, copy_cbuf_to_fbuf, void*, void*, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_MOCK(void, copy_cbuf_to_bt, uint64_t, void*, uint16_t, uint16_t, uint16_t, uint16_t, uint16_t)
ASC_LLT_MOCK(
    void, mad_mx, float*, int, fp8_e4m3fn_t*, uint64_t, fp8_e4m3fn_t*, uint64_t, uint16_t, uint16_t, uint16_t, uint8_t,
    bool, bool, bool)
#endif
#ifndef ASC_LLT_HEADER_CHECK
constexpr event_t EVENT_ID5 = event_t::EVENT_ID5;
#endif
ASC_LLT_MOCK(int64_t, get_block_num)
ASC_LLT_MOCK(int64_t, get_block_idx)
ASC_LLT_MOCK(int64_t, get_coreid)
ASC_LLT_MOCK(int64_t, get_only_coreid)
ASC_LLT_MOCK(int64_t, get_acsqid)
ASC_LLT_MOCK(void, get_buf, pipe_t, uint8_t, bool)
ASC_LLT_MOCK(void, rls_buf, pipe_t, uint8_t, bool)
ASC_LLT_MOCK(void, set_flag, pipe_t, pipe_t, event_t)
ASC_LLT_MOCK(void, wait_flag, pipe_t, pipe_t, event_t)
ASC_LLT_MOCK(void, set_intra_block, pipe_t, uint64_t)
ASC_LLT_MOCK(void, wait_intra_block, pipe_t, uint64_t)
ASC_LLT_MOCK(void, ffts_cross_core_sync, pipe_t, uint64_t)
ASC_LLT_MOCK(void, wait_flag_dev, pipe_t, int64_t)
ASC_LLT_MOCK(uint64_t, ld_dev, uint8_t*, int16_t)
ASC_LLT_MOCK(uint64_t, ld_dev, uint16_t*, int16_t)
ASC_LLT_MOCK(uint64_t, ld_dev, uint32_t*, int16_t)
ASC_LLT_MOCK(uint64_t, ld_dev, uint64_t*, int16_t)
ASC_LLT_MOCK(void, st_dev, uint16_t, uint16_t*, int16_t)
ASC_LLT_MOCK(void, st_dev, uint32_t, uint32_t*, int16_t)
ASC_LLT_MOCK(void, st_dev, uint64_t, uint64_t*, int16_t)
ASC_LLT_MOCK(void, dsb, mem_dsb_t)
ASC_LLT_MOCK(void, dcci, void*, uint64_t, uint64_t)
ASC_LLT_MOCK(uint32_t, atomicAdd, uint32_t*, uint32_t)
ASC_LLT_MOCK(int32_t, atomicAdd, int32_t*, int32_t)
#else
uint64_t get_coreid(...);
#endif
uint64_t get_smmu_tag_ver(...);
uint64_t get_stack_phy_base(...);
uint64_t get_status(...);
uint64_t get_subblockdim(...);
uint64_t get_subblockid(...);
uint64_t get_sys_cnt(...);
uint64_t get_sys_va_base(...);
uint64_t get_vms4_sr(...);
void set_atomic_add(...);
void set_atomic_bf16(...);
void set_atomic_f16(...);
void set_atomic_f32(...);
void set_atomic_max(...);
void set_atomic_min(...);
void set_atomic_s16(...);
void set_atomic_s32(...);
void set_atomic_s8(...);
#endif
uint64_t sff0(...);
uint64_t sff1(...);
uint64_t sflbits(...);
uint64_t bcnt0(...);
#if __NPU_ARCH__ == 9201
void dsb(...);
#endif
void pipe_barrier(...);
void ffts_cross_core_sync(...);
#endif
#if __NPU_ARCH__ == 3510 || ((__NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201) && defined(ASC_LLT_REG_RUNTIME))
#include "reg_base.h"
#endif
#undef ASC_LLT_REGISTER
#undef ASC_LLT_TRACE
#undef ASC_LLT_MOCK

uint64_t atomicAdd(...);
uint64_t atomicAnd(...);
uint64_t atomicCAS(...);
uint64_t atomicDec(...);
uint64_t atomicExch(...);
uint64_t atomicInc(...);
uint64_t atomicMax(...);
uint64_t atomicMin(...);
uint64_t atomicOr(...);
uint64_t atomicSub(...);
uint64_t atomicXOr(...);
uint64_t bcnt1(...);
void chistv2(...);
uint64_t clz(...);
int32_t conv_f322f16o(...);
int32_t conv_f322s32a(...);
int32_t conv_f322s32c(...);
int32_t conv_f322s32f(...);
int32_t conv_f322s32r(...);
void copy_cbuf_to_bt(...);
void copy_cbuf_to_fbuf(...);
void create_cbuf_matrix(...);
void create_cbuf_matrix_bf16(...);
void dhistv2(...);
#if __NPU_ARCH__ != 3510 && !((__NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201) && defined(ASC_LLT_REG_RUNTIME))
uint64_t get_ar(...);
#endif
#if __NPU_ARCH__ == 9201 && !defined(ASC_LLT_REG_RUNTIME)
uint64_t get_pc(...);
#endif
uint64_t ld_dev(...);
void load_cbuf_to_ca_mx(...);
void load_cbuf_to_cb_mx(...);
#if __NPU_ARCH__ != 3510 && !((__NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201) && defined(ASC_LLT_REG_RUNTIME))
vector_bool movp_b16(...);
vector_bool movp_b32(...);
#endif
void movvp(...);
vector_bool pand(...);
void pdintlv_b16(...);
void pdintlv_b32(...);
void pdintlv_b8(...);
void pintlv_b16(...);
void pintlv_b32(...);
void pintlv_b8(...);
void pld(...);
void plds(...);
vector_bool plt_b16(...);
vector_bool plt_b32(...);
vector_bool plt_b8(...);
vector_bool pmov(...);
vector_bool pnot(...);
vector_bool por(...);
vector_bool ppack(...);
vector_bool psel(...);
void pst(...);
vector_bool punpack(...);
vector_bool pxor(...);
uint64_t sbitset0(...);
uint64_t sbitset1(...);
void scatter_vnchwconv_b16(...);
void scatter_vnchwconv_b32(...);
void scatter_vnchwconv_b8(...);
void set_channel_para(...);
void set_flag(...);
void set_fmatrix(...);
void set_fmatrix_b(...);
void set_fpc(...);
void set_l3d_rpt(...);
void set_l3d_rpt_b(...);
void set_loop0_stride_nddma(...);
void set_loop1_stride_nddma(...);
void set_loop1_stride_outtol1(...);
void set_loop1_stride_outtoub(...);
void set_loop1_stride_ubtoout(...);
void set_loop2_stride_nddma(...);
void set_loop2_stride_outtol1(...);
void set_loop2_stride_outtoub(...);
void set_loop2_stride_ubtoout(...);
void set_loop3_para(...);
void set_loop3_stride_nddma(...);
void set_loop4_stride_nddma(...);
void set_lrelu_alpha(...);
void set_mov_pad_val(...);
void set_mte2_nz_para(...);
void set_pad_cnt_nddma(...);
void set_pad_val_nddma(...);
void set_padding_b(...);
void set_quant_post(...);
void set_quant_pre(...);
void set_relu_alpha(...);
void set_va_reg_sb(...);
void sprclr(...);
void st_dev(...);
void vabs(...);
void vabsdif(...);
void vaddc(...);
void vaddcs(...);
void vadds(...);
vector_address vag_b16(...);
vector_address vag_b32(...);
vector_address vag_b8(...);
void vand(...);
void vaxpy(...);
void vcadd(...);
void vcgmax(...);
void vcgmin(...);
void vci(...);
void vcmax(...);
void vcmin(...);
void vcmp_eq(...);
void vcmp_ge(...);
void vcmp_gt(...);
void vcmp_le(...);
void vcmp_lt(...);
void vcmp_ne(...);
void vcmps_eq(...);
void vcmps_ge(...);
void vcmps_gt(...);
void vcmps_le(...);
void vcmps_lt(...);
void vcmps_ne(...);
void vcpadd(...);
void vcvt_s42bf16(...);
void vcvt_s42f16(...);
void vcvt_s42s16(...);
void vdiv(...);
void vln(...);
void vlrelu(...);
void vmaxs(...);
void vmins(...);
void vmov(...);
void vmul(...);
void vmula(...);
void vmull(...);
void vmuls(...);
void vmulscvt(...);
void vneg(...);
void vnot(...);
void vor(...);
void vprelu(...);
void vrelu(...);
void vselr(...);
void vsqrt(...);
void vsqz(...);
void vsub(...);
void vsubc(...);
void vsubcs(...);
void vtranspose(...);
void vtrc(...);
void vunpack(...);
void vusqz(...);
void vxor(...);
void wait_flag(...);
void wait_intra_block(pipe_t, uint64_t);
void set_intra_block(pipe_t, uint64_t);
void copy_matrix_cc_to_cbuf(...);
void copy_matrix_cc_to_cbuf_s4(...);
void copy_matrix_cc_to_gm(...);
void copy_matrix_cc_to_gm_s4(...);
void copy_matrix_cc_to_ub(...);
void copy_matrix_cc_to_ub_s4(...);
void load_cbuf_to_cb_transpose(...);
void load_cbuf_to_cb_transpose_s4(...);
void vbs(...);
void vgatherb(...);
void vld(...);
void vlds(...);
void vldus(...);
void vmrgsort4(...);
void vsldb(...);
void vldu(...);
void vlda(...);
void vldas(...);
void vsts(...);
void vst(...);
void vsstb(...);
void vstus(...);
void vstu(...);
void vstas(...);
void vsta(...);
void vscatter(...);
void vintlv(...);
void vdintlv(...);
void vcvt(...);
void psts(...);
void vbr(...);
void vcgadd(...);
void vdup(...);
void vexpdif(...);
void vgather2(...);
void vmadd(...);
void vpack(...);
void vsel(...);
void vstar(...);
void vstur(...);
void pstu(...);
#endif
