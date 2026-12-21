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
#include "stub_def.h"
#include <cmath>
#include <cfenv>
#define __simt_callee__
template <class T>
struct alignas(2 * sizeof(T)) SimtPair {
    T x, y;
};
template <class T>
struct SimtTriple {
    T x, y, z;
};
template <class T>
struct alignas(4 * sizeof(T)) SimtQuad {
    T x, y, z, w;
};
using half2 = SimtPair<half>;
using bfloat16x2_t = SimtPair<bfloat16_t>;
using char2 = SimtPair<signed char>;
using char3 = SimtTriple<signed char>;
using char4 = SimtQuad<signed char>;
using uchar2 = SimtPair<unsigned char>;
using uchar3 = SimtTriple<unsigned char>;
using uchar4 = SimtQuad<unsigned char>;
using short2 = SimtPair<short>;
using short3 = SimtTriple<short>;
using short4 = SimtQuad<short>;
using ushort2 = SimtPair<unsigned short>;
using ushort3 = SimtTriple<unsigned short>;
using ushort4 = SimtQuad<unsigned short>;
using int2 = SimtPair<int>;
using int3 = SimtTriple<int>;
using int4 = SimtQuad<int>;
using uint2 = SimtPair<unsigned int>;
using uint3 = SimtTriple<unsigned int>;
using uint4 = SimtQuad<unsigned int>;
using long2 = SimtPair<long>;
using long3 = SimtTriple<long>;
using long4 = SimtQuad<long>;
using ulong2 = SimtPair<unsigned long>;
using ulong3 = SimtTriple<unsigned long>;
using ulong4 = SimtQuad<unsigned long>;
using longlong2 = SimtPair<long long>;
using longlong3 = SimtTriple<long long>;
using longlong4 = SimtQuad<long long>;
using ulonglong2 = SimtPair<unsigned long long>;
using ulonglong3 = SimtTriple<unsigned long long>;
using ulonglong4 = SimtQuad<unsigned long long>;
using float2 = SimtPair<float>;
using float3 = SimtTriple<float>;
using float4 = SimtQuad<float>;

// Device headers also reference warp and atomic intrinsics. Unsupported calls fail at link time.
constexpr int warpSize = 32;
#include "tests/api/simt_api/common_simt/atomic_ops.h"
template <class T>
T atomicAdd(T* address, T value)
{
    return AtomicAddCPU(address, value);
}
template <class T>
T atomicAnd(T* address, T value)
{
    return AtomicAndCPU(address, value);
}
template <class T>
T atomicCAS(T* address, T compare, T value)
{
    return AtomicCasCPU(address, compare, value);
}
template <class T>
T atomicDec(T* address, T value)
{
    return AtomicDecCPU(address, value);
}
template <class T>
T atomicExch(T* address, T value)
{
    return AtomicExchCPU(address, value);
}
template <class T>
T atomicInc(T* address, T value)
{
    return AtomicIncCPU(address, value);
}
template <class T>
T atomicMax(T* address, T value)
{
    return AtomicMaxCPU(address, value);
}
template <class T>
T atomicMin(T* address, T value)
{
    return AtomicMinCPU(address, value);
}
template <class T>
T atomicOr(T* address, T value)
{
    return AtomicOrCPU(address, value);
}
template <class T>
T atomicSub(T* address, T value)
{
    return AtomicSubCPU(address, value);
}
template <class T>
T atomicXOr(T* address, T value)
{
    return AtomicXorCPU(address, value);
}
void __sync_workitems();
void __threadfence();
void __threadfence_block();
int32_t __all(int32_t predicate);
int32_t __any(int32_t predicate);
int32_t __uni(int32_t predicate);
uint32_t __ballot(int32_t predicate);
uint32_t __activemask();
int32_t __reduce_add(int32_t val);
uint32_t __reduce_add(uint32_t val);
float __reduce_add(float val);
int32_t __reduce_max(int32_t val);
uint32_t __reduce_max(uint32_t val);
float __reduce_max(float val);
int32_t __reduce_min(int32_t val);
uint32_t __reduce_min(uint32_t val);
float __reduce_min(float val);
float __expf(float x);
float __logf(float x);
float __sqrtf(float x);
bool __isfinite(float x);
bool __isnan(float x);
bool __isinf(float x);
float __powf(float x, float y);
int64_t max(const long long int x, const long long int y);
uint64_t max(const unsigned long long int x, const unsigned long long int y);
uint32_t max(const unsigned int x, const unsigned int y);
int64_t min(const long long int x, const long long int y);
uint64_t min(const unsigned long long int x, const unsigned long long int y);
uint32_t min(const unsigned int x, const unsigned int y);
int signbitf(float x);
float __fmaxf(float x, float y);
float __fminf(float x, float y);
float __roundf(float x);
float __rintf(float x);
float __floorf(float x);
float __ceilf(float x);
float __fma(float x, float y, float z);
bool __isnan(half x);
bool __isinf(half x);
half __fma(half x, half y, half z);
#include "simt_round.h"
template <ROUND, RoundingSaturation, class T>
float __cvt_float(T);
template <ROUND, RoundingSaturation, class T>
int32_t __cvt_int32_t(T);
template <ROUND, RoundingSaturation, class T>
uint32_t __cvt_uint32_t(T);
template <ROUND, RoundingSaturation, class T>
int64_t __cvt_int64_t(T);
template <ROUND, RoundingSaturation, class T>
uint64_t __cvt_uint64_t(T);
enum class L1CacheType { CACHEABLE, NON_CACHEABLE };
enum class LD_L2CacheType { L2_CACHE_HINT_NORMAL_FV };
enum class ST_L2CacheType { L2_CACHE_HINT_NORMAL_FV };

// Model scalar and vector memory transfers without simulating cache policy.
template <LD_L2CacheType, L1CacheType, class T>
T __ldg(T* address)
{
    T value;
    std::memcpy(&value, address, sizeof(T));
    return value;
}

template <ST_L2CacheType, L1CacheType, class T>
void __stg(T* address, T value)
{
    std::memcpy(address, &value, sizeof(T));
}

void dcci(void*, int);
void __nop();

static inline int __popc(unsigned int x) { return __builtin_popcount(x); }
static inline int __ffs(int x) { return __builtin_ffs(x); }
static inline int __clz(int x) { return x == 0 ? 32 : __builtin_clz(static_cast<unsigned int>(x)); }

static inline unsigned long long __umul64hi(unsigned long long x, unsigned long long y)
{
    return static_cast<unsigned long long>((static_cast<unsigned __int128>(x) * y) >> 64U);
}

static inline unsigned int __byte_perm(unsigned int x, unsigned int y, unsigned int selector)
{
    const uint64_t bytes = (static_cast<uint64_t>(y) << 32U) | x;
    unsigned int result = 0;
    for (unsigned int i = 0; i < 4; ++i) {
        const unsigned int index = (selector >> (4U * i)) & 7U;
        result |= static_cast<unsigned int>((bytes >> (index * 8U)) & 0xffU) << (8U * i);
    }
    return result;
}
#include "tests/api/simt_api/common_simt/kernel_simt_cpu.h"
#if __NPU_ARCH__ == 5102
namespace cce {
template <auto F>
inline constexpr bool needsWarp = false;

template <auto F, class... Args>
void async_invoke(dim3 dims, Args&&... args)
{
    const auto oldDim = blockDim;
    const auto oldIdx = threadIdx;
    blockDim = dims;
    auto& block = AscendC::Simt::ThreadBlock::GetBlockInstance();
    block.Init(dims.x * dims.y * dims.z);
    if constexpr (needsWarp<F>) {
        using namespace AscendC::Simt;
        for (uint32_t first = 0; first < dims.x; first += THREAD_PER_WARP) {
            auto& warp = block.warps_[first / THREAD_PER_WARP];
            auto count = std::min(THREAD_PER_WARP, dims.x - first);
            warp.SetActiveThreads(count);
            for (uint32_t lane = 0; lane < count; ++lane) {
                warp.Schedule(
                    [&, id = first + lane] {
                        threadIdx = dim3(id, 0, 0);
                        F(args...);
                    },
                    first / THREAD_PER_WARP, lane);
            }
            warp.Done();
        }
    } else {
        for (threadIdx.z = 0; threadIdx.z < dims.z; ++threadIdx.z) {
            for (threadIdx.y = 0; threadIdx.y < dims.y; ++threadIdx.y) {
                for (threadIdx.x = 0; threadIdx.x < dims.x; ++threadIdx.x)
                    F(args...);
            }
        }
    }
    block.FinishJobs();
    threadIdx = oldIdx;
    blockDim = oldDim;
}
} // namespace cce
#else
namespace cce {
template <auto F, class... Args>
void async_invoke(dim3, Args...);
}
#endif
template <ROUND, RoundingSaturation, class T>
half __cvt_half(T);
template <ROUND, RoundingSaturation, class T>
half2 __cvt_half2(T);
template <ROUND, RoundingSaturation, class T>
bfloat16_t __cvt_bfloat16_t(T);
template <ROUND, RoundingSaturation, class T>
bfloat16x2_t __cvt_bfloat16x2_t(T);
template <ROUND, RoundingSaturation, class T>
float2 __cvt_float2(T);
template <class T>
T __max(T, T);
template <class T>
T __min(T, T);
half2 __sqrtf(half2);
half __reduce_add(half);
half __reduce_min(half);
half __reduce_max(half);
template <class T>
SimtPair<T> operator+(SimtPair<T>, SimtPair<T>);
template <class T>
SimtPair<T> operator-(SimtPair<T>, SimtPair<T>);
template <class T>
SimtPair<T> operator*(SimtPair<T>, SimtPair<T>);
template <class T>
SimtPair<T> operator/(SimtPair<T>, SimtPair<T>);
template <class T>
bool operator==(SimtPair<T>, SimtPair<T>);
template <class T>
bool operator<(SimtPair<T>, SimtPair<T>);
template <class T>
bool operator>(SimtPair<T>, SimtPair<T>);
template <class T>
SimtPair<T> operator-(SimtPair<T>);

inline bool __isnan(half value) { return std::isnan(static_cast<float>(value)); }
inline half __fma(half a, half b, half c)
{
    return static_cast<half>(std::fma(static_cast<float>(a), static_cast<float>(b), static_cast<float>(c)));
}
template <>
inline bfloat16_t __max(bfloat16_t a, bfloat16_t b)
{
    return std::fmax(float(a), float(b));
}
template <>
inline bfloat16_t __min(bfloat16_t a, bfloat16_t b)
{
    return std::fmin(float(a), float(b));
}

#define ASC_DECLARE_SHUFFLE(T)          \
    T __shfl(T, int32_t, int32_t);      \
    T __shfl_up(T, int32_t, int32_t);   \
    T __shfl_down(T, int32_t, int32_t); \
    T __shfl_xor(T, int32_t, int32_t)
ASC_DECLARE_SHUFFLE(uint32_t);
ASC_DECLARE_SHUFFLE(int32_t);
ASC_DECLARE_SHUFFLE(uint64_t);
ASC_DECLARE_SHUFFLE(int64_t);
ASC_DECLARE_SHUFFLE(float);
ASC_DECLARE_SHUFFLE(half);
ASC_DECLARE_SHUFFLE(half2);
ASC_DECLARE_SHUFFLE(bfloat16_t);
ASC_DECLARE_SHUFFLE(bfloat16x2_t);
#undef ASC_DECLARE_SHUFFLE

// Match the existing single-lane SIMT host model used by cooperative groups.
static inline int32_t laneid() { return 0; }
static inline int32_t lanemask_lt() { return -1; }
static inline unsigned int __brev(unsigned int value)
{
    unsigned int result = 0;
    for (unsigned int bit = 0; bit < 32; ++bit) {
        result = (result << 1U) | ((value >> bit) & 1U);
    }
    return result;
}

#ifdef ASC_LLT_SIMT_CAST
#include "fp8.h"
#include "cast.h"
#endif
