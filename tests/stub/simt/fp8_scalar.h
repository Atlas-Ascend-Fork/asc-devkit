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
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace simt_host {
// Positive finite codes are monotonic in both OCP formats. Quantize in units
// of the local spacing, including the constant spacing below the first normal.
template <int M>
struct Fp8 {
    static constexpr int bias = M == 3 ? 7 : 15;
    static constexpr int last = M == 3 ? 126 : 123;
    uint8_t bits;

    Fp8() = default;
    Fp8(float x, bool saturate = false)
    {
        const int sign = std::signbit(x) ? 128 : 0;
        const float magnitude = std::fabs(x);
        if (std::isnan(x)) {
            bits = sign | 127;
            return;
        }
        if (magnitude == 0) {
            bits = sign;
            return;
        }
        if (magnitude > (M == 3 ? 512.0f : 65536.0f)) {
            bits = sign | (saturate ? last : last + 1);
            return;
        }
        const int exp = std::max(1 - bias, std::ilogb(magnitude));
        const float scaled = std::ldexp(magnitude, M - exp);
        int mantissa = static_cast<int>(scaled);
        const float remainder = scaled - mantissa;
        if (remainder > 0.5f || (remainder == 0.5f && (mantissa & 1)))
            ++mantissa;
        const int code = ((exp + bias - 1) << M) + mantissa;
        bits = sign | std::min(code, saturate ? last : last + 1);
    }
    operator float() const
    {
        const int code = bits & 127;
        const float sign = bits & 128 ? -1.0f : 1.0f;
        if (M == 2 && code == 124)
            return sign * INFINITY;
        if (code > last)
            return NAN;
        const int exp = code >> M;
        const int fraction = code & ((1 << M) - 1);
        return sign * std::ldexp(float(fraction + (exp ? 1 << M : 0)), std::max(exp, 1) - bias - M);
    }
};

// HiF8 uses variable-length exponent fields. See the matmul_hif8 example's hif8.py.
struct HiF8 {
    uint8_t bits;
    HiF8() = default;
    HiF8(float value, bool saturate = false, bool hybrid = false)
    {
        const int sign = value < 0 ? 128 : 0;
        const float x = std::fabs(value);
        if (std::isnan(x)) {
            bits = saturate ? 0 : 128;
            return;
        }
        if (x >= 40960) {
            bits = sign | (saturate ? 110 : 111);
            return;
        }
        if (x < 0x1.8p-23f) {
            bits = 0;
            return;
        }
        int e = std::ilogb(x);
        int width = precision(e);
        const float scaled = std::ldexp(x, width - e);
        int m = static_cast<int>(scaled);
        const float tail = scaled - m;
        bool carry = tail >= 0.5f;
        if (hybrid && std::abs(e) >= 4 && tail != 0) {
            const auto discarded = static_cast<uint32_t>(std::ldexp(tail, 23 - width));
            carry = (discarded >> (9 - width)) >= (discarded & 0x3fffU);
        }
        m += carry;
        if (m == (2 << width)) {
            width = precision(++e);
            m = 1 << width;
        }
        int code = e + 23;
        if (e >= -15) {
            const int a = std::abs(e);
            const int group = a >= 8 ? 8 : a >= 4 ? 4 : a >= 2 ? 2 : a;
            const int prefix = group == 8 ? 96 : group == 4 ? 64 : group == 2 ? 32 : group == 1 ? 16 : 8;
            code = prefix + ((e < 0 ? a : a - group) << width) + m - (1 << width);
        }
        bits = sign | code;
    }
    static int precision(int e) { return e < -15 ? 0 : std::abs(e) >= 8 ? 1 : std::abs(e) >= 4 ? 2 : 3; }
    float ToFloat() const
    {
        if (bits == 128)
            return NAN;
        const int code = bits & 127;
        const float sign = bits & 128 ? -1.0f : 1.0f;
        if (code == 111)
            return sign * INFINITY;
        if (code < 8)
            return code ? sign * std::ldexp(1.0f, code - 23) : 0.0f;
        const int width = code >= 96 ? 1 : code >= 64 ? 2 : 3;
        const int group = code >= 96 ? 8 : code >= 64 ? 4 : code >= 32 ? 2 : code >= 16 ? 1 : 0;
        const int field = group ? (code >> width) & (2 * group - 1) : 0;
        const int exp = field >= group ? -field : group + field;
        return sign * std::ldexp(float((1 << width) + (code & ((1 << width) - 1))), exp - width);
    }
    operator float() const { return ToFloat(); }
};
} // namespace simt_host
