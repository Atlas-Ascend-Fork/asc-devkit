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
#include "LocalTensor.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

// The public Power API and its integer implementation use the host vector model below.
#define ASCENDC_MODULE_BASIC_INTERFACE_H
#define KERNEL_TENSOR_H
#define TIKCFW_IMPL_KERNEL_POP_STACK_BUFFER_H
#define IMPL_COMMON_CHECK_H
#define IMPL_API_CHECK_KERNEL_API_CHECK_H_
#define IMPL_API_CHECK_KERNEL_CHECK_MATH_POWER_POWER_CHECK_H_
#define IMPL_MATH_POWER_POWER_FLOAT_IMPL_H
#define __aicore__
#define __ubuf__
#define __ASC_USE_RESERVED_UBUF__(...)
#define CHECK_FUNC_HIGHLEVEL_API(...)
#define ASCENDC_ASSERT(expr, ...)            \
    do {                                     \
        if (!(expr))                         \
            throw std::runtime_error(#expr); \
    } while (false)
#define ASCEND_IS_AIC (coreType == 1)

namespace AscendC {
using half = _Float16;
inline thread_local int coreType = 0;
inline void SetGCoreType(int core) { coreType = core; }
enum class TPosition { VECCALC, LCM };
enum class CMPMODE { EQ, LT };
enum class RoundMode { CAST_NONE };
enum class SELMODE { VSEL_TENSOR_TENSOR_MODE };
constexpr int PIPE_V = 1, PIPE_ALL = 2;
constexpr int ONE_BLK_SIZE = 32, ONE_REPEAT_BYTE_SIZE = 256;
constexpr int DEFAULT_BLK_STRIDE = 1, DEFAULT_REPEAT_STRIDE = 8, HALF_DEFAULT_REPEAT_STRIDE = 4;
constexpr int MASK_PLACEHOLDER = 0;
struct UnaryRepeatParams {
    UnaryRepeatParams(int = 1, int = 1, int = 8, int = 8) {}
};
struct BinaryRepeatParams {};
template <int Pipe>
void PipeBarrier()
{}
inline size_t DivCeil(size_t x, size_t y) { return (x + y - 1) / y; }

template <TPosition Pos>
struct TBuf {
    std::vector<uint8_t> data;
    template <class T>
    LocalTensor<T> Get()
    {
        return {data.data(), data.size()};
    }
};
struct TPipe {
    template <TPosition Pos>
    void InitBuffer(TBuf<Pos>& buf, size_t bytes)
    {
        buf.data.resize(bytes);
    }
};

template <class T, TPosition Pos>
bool PopStackBuffer(LocalTensor<T>& buffer)
{
    static thread_local uint8_t scratch[1536];
    std::memset(scratch, 0, sizeof(scratch));
    buffer = {scratch, sizeof(scratch)};
    return true;
}
inline void CheckTmpBufferSize(size_t size, size_t min, size_t)
{
    if (size <= min)
        throw std::length_error("power scratch");
}

inline thread_local size_t lanes = 0;
inline thread_local const uint8_t* maskBits = nullptr;
inline void ResetMask()
{
    lanes = 0;
    maskBits = nullptr;
}
inline void SetMaskCount() { ResetMask(); }
inline void SetMaskNorm() { ResetMask(); }
template <class T>
void SetVectorMask(int, size_t count)
{
    lanes = count;
}
template <class T>
void SetCmpMask(LocalTensor<T> value)
{
    if constexpr (sizeof(T) == 8)
        maskBits = reinterpret_cast<const uint8_t*>(value.GetValue(0));
}
template <class T, class U>
void Select(LocalTensor<T>, LocalTensor<U>, LocalTensor<T>, int, BinaryRepeatParams);
template <class T, SELMODE Mode>
void Select(LocalTensor<T> dst, LocalTensor<T> a, LocalTensor<T> b, int, BinaryRepeatParams)
{
    for (size_t i = 0; i < lanes; ++i) {
        auto src = (maskBits[i / 8] & (1U << (i % 8))) ? a : b;
        std::memmove(dst.GetPhyAddr() + i * sizeof(T), src.GetPhyAddr() + i * sizeof(T), sizeof(T));
    }
}

template <class T, class U, bool>
void CompareScalar(LocalTensor<U> mask, LocalTensor<T> src, T scalar, CMPMODE mode, int, int, UnaryRepeatParams)
{
    for (size_t i = 0; i < lanes; ++i) {
        const T x = src.GetValue(i);
        const bool flag = mode == CMPMODE::EQ ? x == scalar : x < scalar;
        U bits = i % 8 ? mask.GetValue(i / 8) : 0;
        mask.SetValue(i / 8, bits | (static_cast<U>(flag) << (i % 8)));
    }
}

template <class T, class U, bool>
void Cast(LocalTensor<T> dst, LocalTensor<U> src, RoundMode, int, int, UnaryRepeatParams)
{
    for (size_t i = 0; i < lanes; ++i)
        dst.SetValue(i, static_cast<T>(src.GetValue(i)));
}
template <class T, bool>
void Duplicate(LocalTensor<T> dst, T v, int, int, int, int)
{
    for (size_t i = 0; i < lanes; ++i)
        dst.SetValue(i, v);
}
template <class T, bool>
void ShiftRight(LocalTensor<T> dst, LocalTensor<T> src, int shift, int, int, UnaryRepeatParams, bool)
{
    for (size_t i = 0; i < lanes; ++i)
        dst.SetValue(i, src.GetValue(i) >> shift);
}
template <class T, bool>
void ReduceSum(LocalTensor<T> dst, LocalTensor<T> src, LocalTensor<T>, size_t count)
{
    T sum = 0;
    for (size_t i = 0; i < count; ++i)
        sum += src.GetValue(i);
    dst.SetValue(0, sum);
}
template <class T, bool>
void Abs(LocalTensor<T> dst, LocalTensor<T> src, int, int, UnaryRepeatParams)
{
    for (size_t i = 0; i < lanes; ++i)
        dst.SetValue(i, std::fabs(src.GetValue(i)));
}

// Perform lane arithmetic modulo 2^32, including INT32_MIN and overflowing products.
template <class T, bool>
void Mul(LocalTensor<T> dst, LocalTensor<T> a, LocalTensor<T> b, int, int, BinaryRepeatParams)
{
    for (size_t i = 0; i < lanes; ++i) {
        dst.SetValue(i, static_cast<uint32_t>(a.GetValue(i)) * static_cast<uint32_t>(b.GetValue(i)));
    }
}
template <class T, bool>
void Sub(LocalTensor<T> dst, LocalTensor<T> a, LocalTensor<T> b, int, int, BinaryRepeatParams)
{
    for (size_t i = 0; i < lanes; ++i) {
        dst.SetValue(i, static_cast<uint32_t>(a.GetValue(i)) - static_cast<uint32_t>(b.GetValue(i)));
    }
}
template <class T, bool>
void Muls(LocalTensor<T> dst, LocalTensor<T> a, T b, int, int, UnaryRepeatParams)
{
    for (size_t i = 0; i < lanes; ++i) {
        dst.SetValue(i, static_cast<uint32_t>(a.GetValue(i)) * static_cast<uint32_t>(b));
    }
}
template <class T, bool>
void Adds(LocalTensor<T> dst, LocalTensor<T> a, T b, int, int, UnaryRepeatParams)
{
    for (size_t i = 0; i < lanes; ++i) {
        dst.SetValue(i, static_cast<uint32_t>(a.GetValue(i)) + static_cast<uint32_t>(b));
    }
}
struct AscPowerFParams;
void InitTmpScalar(LocalTensor<float>);
void CommonPowerF(
    LocalTensor<float>, LocalTensor<float>, LocalTensor<float>, LocalTensor<float>, AscPowerFParams&, uint32_t);
} // namespace AscendC
#include "adv_api/math/power.h"
