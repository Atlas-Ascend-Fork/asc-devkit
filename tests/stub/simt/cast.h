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
#include <limits>

namespace simt_host {
template <class D, ROUND R, class T>
D integerCast(T value)
{
    long double x = static_cast<long double>(value);
    if (std::isnan(x))
        return 0;
    if constexpr (R == CAST_FLOOR)
        x = std::floor(x);
    if constexpr (R == CAST_CEIL)
        x = std::ceil(x);
    if constexpr (R == CAST_RINT)
        x = std::nearbyint(x);
    if constexpr (R == CAST_ROUND)
        x = std::round(x);
    if (x >= std::numeric_limits<D>::max())
        return std::numeric_limits<D>::max();
    if (x <= std::numeric_limits<D>::lowest())
        return std::numeric_limits<D>::lowest();
    return static_cast<D>(x);
}
} // namespace simt_host
template <ROUND R, RoundingSaturation S, class T>
int32_t __cvt_int32_t(T v)
{
    return simt_host::integerCast<int32_t, R>(v);
}
template <ROUND R, RoundingSaturation S, class T>
uint32_t __cvt_uint32_t(T v)
{
    return simt_host::integerCast<uint32_t, R>(v);
}
template <ROUND R, RoundingSaturation S, class T>
int64_t __cvt_int64_t(T v)
{
    return simt_host::integerCast<int64_t, R>(v);
}
template <ROUND R, RoundingSaturation S, class T>
uint64_t __cvt_uint64_t(T v)
{
    return simt_host::integerCast<uint64_t, R>(v);
}
template <ROUND R, RoundingSaturation S, class T>
float __cvt_float(T v)
{
    return float(v);
}
template <ROUND R, RoundingSaturation S, class T>
half __cvt_half(T v)
{
    return half(float(v));
}
template <ROUND R, RoundingSaturation S, class T>
bfloat16_t __cvt_bfloat16_t(T v)
{
    const float value = static_cast<float>(v);
    uint32_t word;
    std::memcpy(&word, &value, sizeof(word));
    bfloat16_t result;
    result.bits = static_cast<uint16_t>(word >> 16U);
    if (std::isnan(value)) {
        result.bits |= 0x40U;
        return result;
    }
    const uint32_t tail = word & 0xffffU;
    const bool negative = std::signbit(value);
    const bool increment = (R == CAST_RINT && (tail > 0x8000U || (tail == 0x8000U && (result.bits & 1)))) ||
                           (R == CAST_ROUND && tail >= 0x8000U) ||
                           (tail && (R == CAST_FLOOR ? negative : R == CAST_CEIL && !negative));
    if (increment)
        ++result.bits;
    if (S == RS_ENABLE_VALUE && (result.bits & 0x7fffU) == 0x7f80U)
        --result.bits;
    return result;
}
template <ROUND R, RoundingSaturation S, class T>
bfloat16x2_t __cvt_bfloat16x2_t(T v)
{
    return {__cvt_bfloat16_t<R, S>(v.x), __cvt_bfloat16_t<R, S>(v.y)};
}
static inline float2 __half22float2(half2 v) { return {float(v.x), float(v.y)}; }
template <class T>
SimtPair<T> operator+(SimtPair<T> a, SimtPair<T> b)
{
    return {T(a.x + b.x), T(a.y + b.y)};
}
template <class T>
SimtPair<T> operator-(SimtPair<T> a, SimtPair<T> b)
{
    return {T(a.x - b.x), T(a.y - b.y)};
}
template <class T>
SimtPair<T> operator*(SimtPair<T> a, SimtPair<T> b)
{
    return {T(a.x * b.x), T(a.y * b.y)};
}
template <class T>
SimtPair<T> operator/(SimtPair<T> a, SimtPair<T> b)
{
    return {T(a.x / b.x), T(a.y / b.y)};
}
template <class T>
SimtPair<T> operator-(SimtPair<T> a)
{
    return {T(-a.x), T(-a.y)};
}
