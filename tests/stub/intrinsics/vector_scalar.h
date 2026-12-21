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

namespace llt {
template <class Op>
inline void ForVectorLane(
    unsigned elementBytes, uint8_t repeats, uint16_t dstBlock, uint16_t srcBlock, uint16_t dstRepeat,
    uint16_t srcRepeat, Op op)
{
    const unsigned lanes = 256 / elementBytes;
    const unsigned block = 32 / elementBytes;
    const unsigned count = countMode ? (mask[1] + lanes - 1) / lanes : repeats;
    for (unsigned r = 0; r < count; ++r) {
        for (unsigned i = 0; i < lanes; ++i) {
            const bool active = countMode ? r * lanes + i < mask[1] : (mask[1 - i / 64] >> (i % 64)) & 1;
            if (!active) {
                continue;
            }
            const auto in = (r * srcRepeat + i / block * srcBlock) * block + i % block;
            const auto out = (r * dstRepeat + i / block * dstBlock) * block + i % block;
            op(out, in, r, i);
        }
    }
}
template <class T, class Op>
inline void TransformVector(
    T* dst, const T* src, uint8_t repeats, uint16_t db, uint16_t sb, uint16_t dr, uint16_t sr, Op op)
{
    ForVectorLane(sizeof(T), repeats, db, sb, dr, sr, [&](unsigned out, unsigned in, unsigned, unsigned) {
        dst[out] = op(src[in]);
    });
}
} // namespace llt

template <class T>
inline void vadds(T* dst, T* src, T scalar, uint8_t repeats, uint16_t db, uint16_t sb, uint16_t dr, uint16_t sr)
{
    llt::TransformVector(dst, src, repeats, db, sb, dr, sr, [scalar](T x) { return x + scalar; });
}

template <class T>
inline void vmuls(T* dst, T* src, T scalar, uint8_t repeats, uint16_t db, uint16_t sb, uint16_t dr, uint16_t sr)
{
    llt::TransformVector(dst, src, repeats, db, sb, dr, sr, [scalar](T x) { return x * scalar; });
}

inline void vabs(int16_t* dst, int16_t* src, uint8_t repeats, uint16_t db, uint16_t sb, uint16_t dr, uint16_t sr)
{
    llt::TransformVector(dst, src, repeats, db, sb, dr, sr, [](int16_t x) { return x < 0 ? -x : x; });
}

#if __NPU_ARCH__ == 1001 || __NPU_ARCH__ == 2002
template <class T>
inline void vector_dup(T* dst, T scalar, uint8_t repeats, uint16_t db, uint16_t, uint16_t dr, uint16_t)
{
    llt::ForVectorLane(
        sizeof(T), repeats, db, 0, dr, 0, [&](unsigned out, unsigned, unsigned, unsigned) { dst[out] = scalar; });
}

template <class T>
inline void vexp(T* dst, T* src, uint8_t repeats, uint16_t db, uint16_t sb, uint16_t dr, uint16_t sr)
{
    llt::TransformVector(dst, src, repeats, db, sb, dr, sr, [](T x) { return std::exp(static_cast<float>(x)); });
}

template <class T>
inline void vsqrt(T* dst, T* src, uint8_t repeats, uint16_t db, uint16_t sb, uint16_t dr, uint16_t sr)
{
    llt::TransformVector(dst, src, repeats, db, sb, dr, sr, [](T x) { return std::sqrt(static_cast<float>(x)); });
}

template <class T>
inline void vdiv(
    T* dst, T* lhs, T* rhs, uint8_t repeats, uint8_t db, uint8_t lb, uint8_t rb, uint8_t dr, uint8_t lr, uint8_t rr)
{
    constexpr unsigned block = 32 / sizeof(T);
    llt::ForVectorLane(sizeof(T), repeats, db, lb, dr, lr, [&](unsigned out, unsigned in, unsigned r, unsigned i) {
        dst[out] = lhs[in] / rhs[(r * rr + i / block * rb) * block + i % block];
    });
}
#endif
