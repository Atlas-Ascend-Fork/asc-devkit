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
#define ASC_LLT_REG_RUNTIME
#if __NPU_ARCH__ == 1001 || __NPU_ARCH__ == 2002 || __NPU_ARCH__ == 3002 || __NPU_ARCH__ == 3102
#define ASC_LLT_LEGACY_ARCH
#endif
#include "kernel_fp16.h"
#ifdef ASC_LLT_BASIC_PV
#include "k3_pvwrap.h"
#endif
#include "stub_fun.h"
#include <csignal>
#include <tuple>
namespace AscendC {
constexpr int MIX_TYPE = 0;
#if __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201
enum { AIC_TYPE = 1, AIV_TYPE = 2 };
#endif
struct KernelRaise {
    static KernelRaise& GetInstance()
    {
        static KernelRaise instance;
        return instance;
    }
    void SetRaiseMode(bool enabled) { enabled_ = enabled; }
    uint64_t GetRaiseCount() const { return count_; }
    void Raise(int signal)
    {
        ++count_;
        if (enabled_) {
            std::raise(signal);
        }
    }

private:
    bool enabled_ = true;
    uint64_t count_ = 0;
};
void SetGCoreType(int);
} // namespace AscendC

namespace llt {
inline void Record(const char* name)
{
    ++instructionCount;
    lastInstruction = name;
}
inline void CopyRows(void* dst, const void* src, size_t count, size_t bytes, size_t srcPitch, size_t dstPitch)
{
    auto* out = static_cast<uint8_t*>(dst);
    const auto* in = static_cast<const uint8_t*>(src);
    for (size_t i = 0; i < count; ++i) {
        std::memmove(out + i * dstPitch, in + i * srcPitch, bytes);
    }
}
} // namespace llt
__attribute__((noinline)) inline void copy_ubuf_to_gm_align_v2(
    void* dst, void* src, uint8_t, uint32_t count, uint32_t bytes, uint8_t, uint64_t dstPitch, uint32_t srcPitch)
{
    llt::CopyRows(dst, src, count, bytes, srcPitch, dstPitch);
}
template <class... Args>
void copy_gm_to_ubuf_align_v2(Args... args)
{
    static_assert(sizeof...(Args) >= 11 && sizeof...(Args) <= 13);
    constexpr size_t pitch = sizeof...(Args) == 11 ? 9 : 10;
    auto values = std::tie(args...);
    llt::CopyRows(
        std::get<0>(values), std::get<1>(values), std::get<3>(values), std::get<4>(values), std::get<pitch>(values),
        std::get<pitch + 1>(values));
}
template <class... Args>
void copy_gm_to_cbuf_align_v2(Args... args)
{
    copy_gm_to_ubuf_align_v2(args...);
}
template <class... Args>
vector_address VagCpuSim(size_t size, Args... args)
{
    auto [index, stride] = std::make_tuple(args...);
    return {static_cast<int32_t>(index * stride * size)};
}
namespace llt {
struct LocalMemory {
    uintptr_t base;
    size_t bytes;
};
inline thread_local std::array<LocalMemory, 256> localMemory{};
inline void ClearLocalMemory(uintptr_t address, size_t size)
{
    // TSCM may use a logical device address. Only clear registered host storage.
    for (const auto& region : llt::localMemory) {
        if (region.base && address >= region.base && size <= region.bytes &&
            address - region.base <= region.bytes - size) {
            std::memset(reinterpret_cast<void*>(address), 0, size);
            break;
        }
    }
}
} // namespace llt
template <class... Args>
void AscendCBufAbsAddr(Args... args)
{
    auto [type, addr, bytes] = std::make_tuple(args...);
    llt::localMemory.at(type) = {addr, static_cast<size_t>(bytes)};
    if (addr && bytes)
        std::memset(reinterpret_cast<void*>(addr), 0, bytes);
    llt::Record("AscendCBufAbsAddr");
}
template <class... Args>
void AscendCBufAlloc(Args... args)
{
    auto [type, position, address, size] = std::make_tuple(args...);
    llt::ClearLocalMemory(address, size);
    llt::Record("AscendCBufAlloc");
}
template <class... Args>
void AscendCBufDeque(Args...)
{
    llt::Record("AscendCBufDeque");
}
template <class... Args>
void AscendCBufEnque(Args...)
{
    llt::Record("AscendCBufEnque");
}
template <class... Args>
void AscendCBufFree(Args...)
{
    llt::Record("AscendCBufFree");
}
template <class... Args>
void AscendCBufInit(Args... args)
{
    auto [pos, isBuffer, count, address, size] = std::make_tuple(args...);
    if (isBuffer) {
        llt::ClearLocalMemory(address, size);
    }
    llt::Record("AscendCBufInit");
}
template <class... Args>
void AscendCQueCreate(Args...)
{
    llt::Record("AscendCQueCreate");
}
template <class... Args>
void AscendCTBufPoolResetCheck(Args...)
{
    llt::Record("AscendCTBufPoolResetCheck");
}
template <class... Args>
void AscendCUpdateTbufPoolStatus(Args...)
{
    llt::Record("AscendCUpdateTbufPoolStatus");
}
template <class R, class M>
void vexp(R&, R&, M&, CpuMode)
{
    llt::Record("vexp");
}
template <class R, class M>
void vadd(R&, R&, R&, M&, CpuMode)
{
    llt::Record("vadd");
}
template <class R, class M>
void vmax(R&, R&, R&, M&, CpuMode)
{
    llt::Record("vmax");
}
template <class R, class M>
void vmin(R&, R&, R&, M&, CpuMode)
{
    llt::Record("vmin");
}
template <class R, class T, class M>
void vshl(R&, R&, T&, M&, CpuMode)
{
    llt::Record("vshl");
}
template <class R, class T, class M>
void vshr(R&, R&, T&, M&, CpuMode)
{
    llt::Record("vshr");
}
template <class R, class T, class M>
void vshls(R&, R&, T, M&, CpuMode)
{
    llt::Record("vshls");
}
template <class R, class T, class M>
void vshrs(R&, R&, T, M&, CpuMode)
{
    llt::Record("vshrs");
}
template <class... Args>
void AscendCBufGet(Args...)
{
    llt::Record("AscendCBufGet");
}
template <class... Args>
void copy_gm_to_cbuf_multi_nd2nz(Args...)
{
    llt::Record("copy_gm_to_cbuf_multi_nd2nz");
}
template <class... Args>
void copy_ubuf_to_ubuf(Args... args)
{
    static_assert(sizeof...(Args) == 6 || sizeof...(Args) == 7);
    auto [dst, src, sid, count, blocks, srcGap, dstGap] = std::apply(
        [](auto d, auto s, auto... rest) {
            if constexpr (sizeof...(rest) == 4)
                return std::make_tuple(d, s, 0, rest...);
            else
                return std::make_tuple(d, s, rest...);
        },
        std::make_tuple(args...));
    llt::CopyRows(dst, src, count, blocks * 32, (blocks + srcGap) * 32, (blocks + dstGap) * 32);
}

#if __NPU_ARCH__ == 2201 || defined(ASC_LLT_LEGACY_ARCH)
#include "basic_syntax.h"
inline void trap(uint64_t) { llt::Record("trap_with_code"); }

template <class... Args>
void copy_gm_to_cbuf(Args... args)
{
    // CUBE LLTs can pass a logical device address. It is not a host pointer.
    llt::Record("copy_gm_to_cbuf");
}
template <class... Args>
void copy_gm_to_ubuf(Args... args)
{
    copy_ubuf_to_ubuf(args...);
}
template <class... Args>
void copy_ubuf_to_gm(Args... args)
{
    copy_ubuf_to_ubuf(args...);
}
template <class... Args>
void copy_gm_to_cbuf_multi_nd2nz_b16(Args...)
{
    llt::Record("copy_gm_to_cbuf_multi_nd2nz_b16");
}
template <class... Args>
void copy_gm_to_cbuf_multi_nd2nz_b32s(Args...)
{
    llt::Record("copy_gm_to_cbuf_multi_nd2nz_b32s");
}
template <class... Args>
void copy_gm_to_cbuf_multi_nd2nz_b8(Args...)
{
    llt::Record("copy_gm_to_cbuf_multi_nd2nz_b8");
}
template <class... Args>
void load_cbuf_to_ca(Args...)
{
    llt::Record("load_cbuf_to_ca");
}
template <class... Args>
void load_cbuf_to_ca_transpose(Args...)
{
    llt::Record("load_cbuf_to_ca_transpose");
}
template <class... Args>
void load_cbuf_to_cb(Args...)
{
    llt::Record("load_cbuf_to_cb");
}

#ifdef ASC_LLT_LEGACY_ARCH
template <class... Args>
void copy_cbuf_to_gm(Args...)
{
    llt::Record("copy_cbuf_to_gm");
}
#endif
template <class... Args>
void set_cmpmask(Args...)
{
    llt::Record("set_cmpmask");
}
template <class... Args>
void vadd(Args...)
{
    llt::Record("vadd");
}
template <class... Args>
void vbitsort(Args...)
{
    llt::Record("vbitsort");
}
template <class... Args>
void vconv_f162f32(Args...)
{
    llt::Record("vconv_f162f32");
}
template <class... Args>
void vconv_f162s8(Args...)
{
    llt::Record("vconv_f162s8");
}
template <class... Args>
void vconv_f162s8a(Args...)
{
    llt::Record("vconv_f162s8a");
}
template <class... Args>
void vconv_f162s8c(Args...)
{
    llt::Record("vconv_f162s8c");
}
template <class... Args>
void vconv_f162s8f(Args...)
{
    llt::Record("vconv_f162s8f");
}
template <class... Args>
void vconv_f162s8z(Args...)
{
    llt::Record("vconv_f162s8z");
}
template <class... Args>
void vconv_f162u8(Args...)
{
    llt::Record("vconv_f162u8");
}
template <class... Args>
void vconv_f162u8a(Args...)
{
    llt::Record("vconv_f162u8a");
}
template <class... Args>
void vconv_f162u8c(Args...)
{
    llt::Record("vconv_f162u8c");
}
template <class... Args>
void vconv_f162u8f(Args...)
{
    llt::Record("vconv_f162u8f");
}
template <class... Args>
void vconv_f162u8z(Args...)
{
    llt::Record("vconv_f162u8z");
}
template <class... Args>
void vconv_f322f16(Args...)
{
    llt::Record("vconv_f322f16");
}
template <class... Args>
void vconv_f322f16o(Args...)
{
    llt::Record("vconv_f322f16o");
}
template <class... Args>
void vconv_f322s32a(Args...)
{
    llt::Record("vconv_f322s32a");
}
template <class... Args>
void vconv_f322s32c(Args...)
{
    llt::Record("vconv_f322s32c");
}
template <class... Args>
void vconv_f322s32f(Args...)
{
    llt::Record("vconv_f322s32f");
}
template <class... Args>
void vconv_f322s32r(Args...)
{
    llt::Record("vconv_f322s32r");
}
template <class... Args>
void vconv_f322s32z(Args...)
{
    llt::Record("vconv_f322s32z");
}
template <class... Args>
void vconv_s162f16(Args...)
{
    llt::Record("vconv_s162f16");
}
template <class... Args>
void vconv_s322f32(Args...)
{
    llt::Record("vconv_s322f32");
}
template <class... Args>
void vconv_s82f16(Args...)
{
    llt::Record("vconv_s82f16");
}
template <class... Args>
void vconv_u82f16(Args...)
{
    llt::Record("vconv_u82f16");
}
#if defined(ASC_LLT_ADV_TRACE) || (__NPU_ARCH__ != 1001 && __NPU_ARCH__ != 2002)
template <class... Args>
void vector_dup(Args...)
{
    llt::Record("vector_dup");
}
template <class... Args>
void vexp(Args...)
{
    llt::Record("vexp");
}
#endif
template <class... Args>
void vmax(Args...)
{
    llt::Record("vmax");
}
#endif
#ifdef ASC_LLT_LEGACY_ARCH
inline void set_atomic_add() { llt::Record("set_atomic_add"); }
inline void set_atomic_s32() { llt::Record("set_atomic_s32"); }
inline void set_atomic_s16() { llt::Record("set_atomic_s16"); }
inline void set_atomic_f32() { llt::Record("set_atomic_f32"); }
inline void set_atomic_f16() { llt::Record("set_atomic_f16"); }
inline uint64_t get_vms4_sr() { return 0; }
#endif
#ifdef ASC_LLT_LEGACY_ARCH
inline uint64_t sbitset0(uint64_t v, int64_t i) { return v & ~(1ULL << (i & 63)); }
inline uint64_t sbitset1(uint64_t v, int64_t i) { return v | (1ULL << (i & 63)); }
template <class... Args>
void copy_cbuf_to_ubuf(Args...)
{
    llt::Record("copy_cbuf_to_ubuf");
}
#endif
#if __NPU_ARCH__ == 2002 || __NPU_ARCH__ == 1001
inline uint64_t get_status() { return 0; }
inline void preload(const void* ptr) { __builtin_prefetch(ptr); }
#endif
#if __NPU_ARCH__ == 2002 || __NPU_ARCH__ == 1001
template <class... Args>
void broadcast_ub_to_cc(Args...)
{
    llt::Record("broadcast_ub_to_cc");
}
template <class... Args>
void copy_matrix_cc_to_ubuf(Args...)
{
    llt::Record("copy_matrix_cc_to_ubuf");
}
template <class... Args>
void copy_matrix_ubuf_to_cc(Args...)
{
    llt::Record("copy_matrix_ubuf_to_cc");
}
template <class... Args>
void copy_vector_cc_to_ubuf(Args...)
{
    llt::Record("copy_vector_cc_to_ubuf");
}
template <class... Args>
void copy_vector_ubuf_to_cc(Args...)
{
    llt::Record("copy_vector_ubuf_to_cc");
}
template <class... Args>
void create_ca_matrix(Args...)
{
    llt::Record("create_ca_matrix");
}
template <class... Args>
void create_cb_matrix(Args...)
{
    llt::Record("create_cb_matrix");
}
template <class... Args>
void mad(Args...)
{
    llt::Record("mad");
}
template <class... Args>
void set_deqscale(Args...)
{
    llt::Record("set_deqscale");
}
template <class... Args>
void v4dtrans(Args...)
{
    llt::Record("v4dtrans");
}
template <class... Args>
void vcmpvs_eq(Args...)
{
    llt::Record("vcmpvs_eq");
}
template <class... Args>
void vcmpvs_ge(Args...)
{
    llt::Record("vcmpvs_ge");
}
template <class... Args>
void vcmpvs_gt(Args...)
{
    llt::Record("vcmpvs_gt");
}
template <class... Args>
void vcmpvs_le(Args...)
{
    llt::Record("vcmpvs_le");
}
template <class... Args>
void vcmpvs_lt(Args...)
{
    llt::Record("vcmpvs_lt");
}
template <class... Args>
void vcmpvs_ne(Args...)
{
    llt::Record("vcmpvs_ne");
}
template <class... Args>
void vconv_f162s16r(Args...)
{
    llt::Record("vconv_f162s16r");
}
#endif
#if __NPU_ARCH__ == 2002 || __NPU_ARCH__ == 1001
inline void vcadd(float* dst, const float* src, int repeat, int dstStride, int blockStride, int srcStride)
{
    // A repeat reads eight 32-byte blocks. Each output is a single float.
    for (int r = 0; r < repeat; ++r) {
        float sum = 0;
        for (int i = 0; i < 64; ++i) {
            const bool active = llt::countMode ? r * 64 + i < llt::mask[1] : ((llt::mask[1] >> i) & 1U);
            if (active) {
                sum += src[r * srcStride * 8 + (i / 8) * blockStride * 8 + i % 8];
            }
        }
        dst[r * dstStride] = sum;
    }
    llt::Record("vcadd");
}
#endif

extern int32_t g_coreType;
namespace AscendC {
using ::GmAlloc;
using ::GmFree;
inline void SetKernelMode(KernelMode mode) { g_kernelMode = mode; }
void CheckSyncState();
} // namespace AscendC
namespace bisheng::cce {
using std::abs;
using std::sqrt;
} // namespace bisheng::cce
inline thread_local uint64_t conditionRegister, conditionFlag;
inline void set_cond(uint64_t value) { conditionRegister = value; }
inline uint64_t get_cond() { return conditionRegister; }
inline void set_condition_flag(uint64_t value) { conditionFlag = value; }
inline uint64_t get_condition_flag() { return conditionFlag; }
template <class T>
T set_ub_addr_upper_bound(T addr, size_t)
{
    return addr;
}
inline void test_encoding()
{
    if (float(fp8_e4m3fn_t(1.0f)) != 1.0f || float(fp8_e5m2_t(1.0f)) != 1.0f)
        throw std::logic_error("FP8 encoding mismatch");
}
#if __NPU_ARCH__ == 2201 || __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201
inline void set_block_dim(int dim) { block_num = ((dim + 7) / 8) * 8; }
inline int get_process_num() { return block_num * (g_kernelMode == KernelMode::MIX_MODE ? 3 : 1); }
inline void set_core_type(int index)
{
    bool mix = g_kernelMode == KernelMode::MIX_MODE;
    bool cube = mix ? index % 3 == 0 : g_kernelMode == KernelMode::AIC_MODE;
    block_idx = mix ? index / 3 : index;
    sub_block_idx = mix && !cube ? index % 3 - 1 : 0;
    g_taskRation = mix ? 2 : 1;
    g_coreType = cube ? AscendC::AIC_TYPE : AscendC::AIV_TYPE;
}
#endif
#if __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201
using float8_e5m2_t = fp8_e5m2_t;
using float8_e4m3_t = fp8_e4m3fn_t;
using float8_e8m0_t = fp8_e8m0_t;
using float4_e1m2x2_t = fp4x2_e1m2_t;
inline uint32_t get_shmem_sz() { return 256 * 1024; }
template <class D, class A, class B>
void mad(D*, A*, B*, uint64_t, uint16_t, uint16_t, uint16_t, uint8_t, bool, bool, bool)
{
    llt::Record("mad");
}
#endif

#if __NPU_ARCH__ == 2201 || __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201
namespace AscendC {
constexpr int GetMaxCoreNum() { return __NPU_ARCH__ == 2201 ? 25 : 36; }
constexpr int MIX_IN_GROUP_CORE_NUM = 3;
constexpr int AIV_IN_GROUP_CORE_NUM = MIX_IN_GROUP_CORE_NUM - 1;
constexpr int FLAG_NUM = 32;
constexpr int FFTS_COUNTER_NUM = 1;
using FlagRow = uint8_t[FLAG_NUM];
inline FlagRow* g_syncCounterFfts = nullptr;
inline FlagRow g_syncCounterEachcore[GetMaxCoreNum() * MIX_IN_GROUP_CORE_NUM]{};
void CheckNumBlocksForFfts(int blocks);
} // namespace AscendC
void set_ffts_base_addr(uint64_t address);
#endif
#if __NPU_ARCH__ == 2201
template <class Event>
void hset_flag(pipe_t a, pipe_t b, Event e, mem_t, bool)
{
    set_flag(a, b, e);
}
template <class Event>
void hwait_flag(pipe_t a, pipe_t b, Event e, mem_t, bool)
{
    wait_flag(a, b, e);
}
#endif

#if __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201 || __NPU_ARCH__ == 2201
void wait_flag_dev(int64_t);
template <class... Args>
void wait_flag_dev(Args... args)
{
    wait_flag_dev(static_cast<int64_t>(std::get<sizeof...(Args) - 1>(std::make_tuple(args...))));
}
#else
template <class... Args>
void wait_flag_dev(Args...)
{
    llt::Record("wait_flag_dev");
}
#endif
template <class... Args>
void AscendCRecordPoolHierarchy(Args...)
{
    llt::Record("AscendCRecordPoolHierarchy");
}
template <class... Args>
void AscendCTBufPoolInit(Args...)
{
    llt::Record("AscendCTBufPoolInit");
}
#if __NPU_ARCH__ == 2201
template <class... Args>
void create_ca_matrix(Args...)
{
    llt::Record("create_ca_matrix");
}
template <class... Args>
void mad(Args...)
{
    llt::Record("mad");
}
template <class... Args>
void vaddrelu(Args...)
{
    llt::Record("vaddrelu");
}
template <class... Args>
void vmaddrelu(Args...)
{
    llt::Record("vmaddrelu");
}
template <class... Args>
void vmin(Args...)
{
    llt::Record("vmin");
}
template <class... Args>
void vmla(Args...)
{
    llt::Record("vmla");
}
template <class... Args>
void vrec(Args...)
{
    llt::Record("vrec");
}
template <class... Args>
void vrsqrt(Args...)
{
    llt::Record("vrsqrt");
}
template <class... Args>
void vsubrelu(Args...)
{
    llt::Record("vsubrelu");
}
#endif
#if __NPU_ARCH__ != 3510 && __NPU_ARCH__ != 5102 && __NPU_ARCH__ != 9201
inline half conv_f322f16o(float v) { return half(v); }
inline int32_t SaturateInt32(double value)
{
    if (std::isnan(value))
        return 0;
    if (value >= INT32_MAX)
        return INT32_MAX;
    if (value <= INT32_MIN)
        return INT32_MIN;
    return static_cast<int32_t>(value);
}
inline int32_t conv_f322s32a(float v) { return SaturateInt32(std::round(v)); }
inline int32_t conv_f322s32c(float v) { return SaturateInt32(std::ceil(v)); }
inline int32_t conv_f322s32f(float v) { return SaturateInt32(std::floor(v)); }
inline int32_t conv_f322s32r(float v) { return SaturateInt32(std::nearbyint(v)); }
#endif
#if __NPU_ARCH__ == 2201
template <class... Args>
void get_cmpmask(Args...)
{
    llt::Record("get_cmpmask");
}
template <class... Args>
void vconv_f162s16r(Args...)
{
    llt::Record("vconv_f162s16r");
}
template <class... Args>
void vconv_f162s32a(Args...)
{
    llt::Record("vconv_f162s32a");
}
template <class... Args>
void vconv_f162s32c(Args...)
{
    llt::Record("vconv_f162s32c");
}
template <class... Args>
void vconv_f162s32f(Args...)
{
    llt::Record("vconv_f162s32f");
}
template <class... Args>
void vconv_f162s32r(Args...)
{
    llt::Record("vconv_f162s32r");
}
template <class... Args>
void vconv_f162s32z(Args...)
{
    llt::Record("vconv_f162s32z");
}
template <class... Args>
void vconv_f162s4(Args...)
{
    llt::Record("vconv_f162s4");
}
template <class... Args>
void vld_va_reg(Args...)
{
    llt::Record("vld_va_reg");
}
#endif
#if __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201
template <class... Args>
void load_gm_to_cbuf_2dv2(Args...)
{
    llt::Record("load_gm_to_cbuf_2dv2");
}
template <class... Args>
void load_gm_to_cbuf_2dv2_s4(Args...)
{
    llt::Record("load_gm_to_cbuf_2dv2_s4");
}
#endif

#if __NPU_ARCH__ == 3002 || __NPU_ARCH__ == 3102
namespace float8_e5m2 {
using Fp8e5m2T = fp8_e5m2_t;
}
namespace float8_e4m3 {
using Fp8e4m3T = fp8_e4m3fn_t;
}
#define LLT_VEC_BINARY(name)                                            \
    template <class T>                                                  \
    __attribute__((noinline)) void name(T&, T, T, vector_bool, Literal) \
    {                                                                   \
        llt::Record(#name);                                             \
    }
#define LLT_VEC_UNARY(name)                                          \
    template <class T>                                               \
    __attribute__((noinline)) void name(T&, T, vector_bool, Literal) \
    {                                                                \
        llt::Record(#name);                                          \
    }
LLT_VEC_BINARY(vsub)
LLT_VEC_BINARY(vmul)
LLT_VEC_BINARY(vdiv)
LLT_VEC_BINARY(vor)
LLT_VEC_BINARY(vand)
LLT_VEC_BINARY(vmadd)
LLT_VEC_BINARY(vmula)
LLT_VEC_UNARY(vexp)
LLT_VEC_UNARY(vln)
LLT_VEC_UNARY(vrec)
LLT_VEC_UNARY(vsqrt)
LLT_VEC_UNARY(vrsqrt)
LLT_VEC_UNARY(vabs)
LLT_VEC_UNARY(vnot)
LLT_VEC_UNARY(vrelu)
#undef LLT_VEC_BINARY
#undef LLT_VEC_UNARY
#endif
#if __NPU_ARCH__ == 2002 || __NPU_ARCH__ == 3002 || __NPU_ARCH__ == 3102 || __NPU_ARCH__ == 5102
template <class... Args>
void mad_s4(Args...)
{
    llt::Record("mad_s4");
}
template <class... Args>
void mad_s8s4(Args...)
{
    llt::Record("mad_s8s4");
}
#if __NPU_ARCH__ != 3102
template <class... Args>
void copy_gm_to_cbuf_align(Args...)
{
    llt::Record("copy_gm_to_cbuf_align");
}
#endif
template <class... Args>
void create_ca_matrix_bf16(Args...)
{
    llt::Record("create_ca_matrix_bf16");
}
template <class... Args>
void create_cb_matrix_bf16(Args...)
{
    llt::Record("create_cb_matrix_bf16");
}
template <class... Args>
void vconv_deqs162b8(Args...)
{
    llt::Record("vconv_deqs162b8");
}
template <class... Args>
void vsubreluconv_s162s8(Args...)
{
    llt::Record("vsubreluconv_s162s8");
}
template <class... Args>
void vsubreluconv_f162s8(Args...)
{
    llt::Record("vsubreluconv_f162s8");
}
template <class... Args>
void vaddreluconv_s162s8(Args...)
{
    llt::Record("vaddreluconv_s162s8");
}
template <class... Args>
void vaddreluconv_f162s8(Args...)
{
    llt::Record("vaddreluconv_f162s8");
}
#endif
#if __NPU_ARCH__ == 5102
template <class... Args>
void copy_cbuf_to_ubuf(Args...)
{
    llt::Record("copy_cbuf_to_ubuf");
}
#endif

#ifdef ASC_LLT_LEGACY_ARCH
inline uint64_t bcnt1(uint64_t v) { return __builtin_popcountll(v); }
inline uint64_t clz(uint64_t v) { return v ? __builtin_clzll(v) : 64; }
template <class... Args>
uint64_t get_max_min_cnt(Args...)
{
    return 0;
}
#define LLT_KERNEL_TRACE(name) \
    template <class... Args>   \
    void name(Args...)         \
    {                          \
        llt::Record(#name);    \
    }
#if __NPU_ARCH__ != 3102
LLT_KERNEL_TRACE(copy_cbuf_to_gm_align)
#endif
#if __NPU_ARCH__ == 3002 || __NPU_ARCH__ == 3102
template <class... Args>
void copy_gm_to_ubuf_align(Args... args)
{
    auto [dst, src, sid, count, bytes, left, right, srcGap, dstGap] = std::make_tuple(args...);
    const size_t padded = bytes + (left + right) * sizeof(*dst);
    const size_t pitch = (padded + 31) / 32 * 32 + dstGap * 32;
    llt::CopyRows(dst + left, src, count, bytes, bytes + srcGap, pitch);
}
template <class... Args>
void copy_ubuf_to_gm_align(Args... args)
{
    auto [dst, src, sid, count, bytes, srcGap, dstGap] = std::make_tuple(args...);
    const size_t pitch = (bytes + 31) / 32 * 32 + srcGap * 32;
    llt::CopyRows(dst, src, count, bytes, pitch, bytes + dstGap);
}
#if __NPU_ARCH__ == 3102
template <class... Args>
void copy_gm_to_cbuf_align(Args... args)
{
    copy_gm_to_ubuf_align(args...);
}
template <class... Args>
void copy_cbuf_to_gm_align(Args... args)
{
    copy_ubuf_to_gm_align(args...);
}
#endif
#else
LLT_KERNEL_TRACE(copy_gm_to_ubuf_align)
LLT_KERNEL_TRACE(copy_ubuf_to_gm_align)
#endif
LLT_KERNEL_TRACE(get_cmpmask)
LLT_KERNEL_TRACE(img2col_cbuf_to_ca)
LLT_KERNEL_TRACE(img2col_cbuf_to_cb)
LLT_KERNEL_TRACE(img2col_cbuf_to_ub)
LLT_KERNEL_TRACE(img2colv2_cbuf_to_ca_s4)
LLT_KERNEL_TRACE(img2colv2_cbuf_to_cb_s4)
LLT_KERNEL_TRACE(img2colv2_cbuf_to_ub)
LLT_KERNEL_TRACE(load_gm_to_ca)
LLT_KERNEL_TRACE(load_gm_to_ca_2dv2)
LLT_KERNEL_TRACE(load_gm_to_ca_2dv2_s4)
LLT_KERNEL_TRACE(load_gm_to_cb)
LLT_KERNEL_TRACE(load_gm_to_cb_2dv2)
LLT_KERNEL_TRACE(load_gm_to_cb_2dv2_s4)
LLT_KERNEL_TRACE(load_gm_to_cb_unzip)
LLT_KERNEL_TRACE(load_gm_to_cbuf)
LLT_KERNEL_TRACE(load_gm_to_cbuf_2dv2)
LLT_KERNEL_TRACE(load_gm_to_cbuf_2dv2_s4)
LLT_KERNEL_TRACE(load_gm_to_cbuf_unzip)
LLT_KERNEL_TRACE(load_image_to_cbuf)
LLT_KERNEL_TRACE(load_unzip_index_from_gm)
LLT_KERNEL_TRACE(set_l1_3d_size)
LLT_KERNEL_TRACE(set_nd_para)
LLT_KERNEL_TRACE(vadddeqrelu)
LLT_KERNEL_TRACE(vaddrelu)
LLT_KERNEL_TRACE(vaddreluconv_f322f16)
LLT_KERNEL_TRACE(vbi)
LLT_KERNEL_TRACE(vcbd_s322s16)
LLT_KERNEL_TRACE(vcmpv_eq)
LLT_KERNEL_TRACE(vcmpv_ge)
LLT_KERNEL_TRACE(vcmpv_gt)
LLT_KERNEL_TRACE(vcmpv_le)
LLT_KERNEL_TRACE(vcmpv_lt)
LLT_KERNEL_TRACE(vcmpv_ne)
LLT_KERNEL_TRACE(vconcat)
LLT_KERNEL_TRACE(vconv_deq)
LLT_KERNEL_TRACE(vconv_f162s32a)
LLT_KERNEL_TRACE(vconv_f162s32c)
LLT_KERNEL_TRACE(vconv_f162s32f)
LLT_KERNEL_TRACE(vconv_f162s32r)
LLT_KERNEL_TRACE(vconv_f162s32z)
LLT_KERNEL_TRACE(vconv_f162s4)
LLT_KERNEL_TRACE(vconv_vdeqs162b8)
LLT_KERNEL_TRACE(vextract)
LLT_KERNEL_TRACE(vgather)
LLT_KERNEL_TRACE(vld_va_reg)
LLT_KERNEL_TRACE(vmaddrelu)
LLT_KERNEL_TRACE(vmin)
LLT_KERNEL_TRACE(vmla)
LLT_KERNEL_TRACE(vmulconv_f162s8)
LLT_KERNEL_TRACE(vmulconv_f162u8)
LLT_KERNEL_TRACE(vpadding)
LLT_KERNEL_TRACE(vrec)
LLT_KERNEL_TRACE(vreduce)
LLT_KERNEL_TRACE(vrsqrt)
LLT_KERNEL_TRACE(vshls)
LLT_KERNEL_TRACE(vshrs)
LLT_KERNEL_TRACE(vsubrelu)
LLT_KERNEL_TRACE(vsubreluconv_f322f16)
#if __NPU_ARCH__ == 3102 || __NPU_ARCH__ == 3002
LLT_KERNEL_TRACE(mad)
LLT_KERNEL_TRACE(create_ca_matrix)
LLT_KERNEL_TRACE(create_cb_matrix)
#endif
#undef LLT_KERNEL_TRACE
namespace AscendC {
template <class... Args>
void __sync_all_stub(Args...)
{
    llt::Record("__sync_all_stub");
}
} // namespace AscendC
#endif

#if __NPU_ARCH__ == 9201
#include "runtime_9201.h"
#endif
