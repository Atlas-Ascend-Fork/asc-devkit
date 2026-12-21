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
inline thread_local int64_t reservedCount = 0;
}
template <class T, bool Maximum>
inline void ReduceExtremum(
    T* dst, const T* src, uint8_t repeats, uint16_t dstStride, uint16_t blockStride, uint16_t srcStride, Order_t order)
{
    constexpr unsigned perBlock = 32 / sizeof(T);
    constexpr unsigned lanes = 8 * perBlock;
    using Index = std::conditional_t<sizeof(T) == 2, uint16_t, uint32_t>;
    const unsigned count = llt::countMode ? (llt::mask[1] + lanes - 1) / lanes : repeats;
    for (unsigned r = 0; r < count; ++r) {
        Index index = 0;
        T best{};
        bool found = false;
        for (unsigned i = 0; i < lanes; ++i) {
            bool active = llt::countMode ? r * lanes + i < llt::mask[1] : (llt::mask[1 - i / 64] >> (i % 64)) & 1;
            if (!active)
                continue;
            T value = src[(r * srcStride + i / perBlock * blockStride) * perBlock + i % perBlock];
            if (!found || (Maximum ? value > best : value < best)) {
                found = true;
                best = value;
                index = i;
            }
        }
        if (!found)
            continue;
        const bool pair = order == Order_t::VALUE_INDEX || order == Order_t::INDEX_VALUE;
        T* output = dst + r * dstStride * (pair ? 2 : 1);
        if (order != Order_t::ONLY_INDEX)
            output[order == Order_t::INDEX_VALUE] = best;
        if (order != Order_t::ONLY_VALUE)
            std::memcpy(output + (order == Order_t::VALUE_INDEX), &index, sizeof(index));
        llt::reservedCount = index;
    }
}
template <class T>
inline void vcmax(T* d, T* s, uint8_t r, uint16_t ds, uint16_t bs, uint16_t ss, Order_t o)
{
    ReduceExtremum<T, true>(d, s, r, ds, bs, ss, o);
}
template <class T>
inline void vcmin(T* d, T* s, uint8_t r, uint16_t ds, uint16_t bs, uint16_t ss, Order_t o)
{
    ReduceExtremum<T, false>(d, s, r, ds, bs, ss, o);
}
template <class T>
inline void vcmax(
    T* dst, T* src, uint8_t repeats, uint16_t dstStride, uint16_t blockStride, uint16_t srcStride, uint8_t, uint8_t,
    bool indexFirst)
{
    ReduceExtremum<T, true>(
        dst, src, repeats, dstStride, blockStride, srcStride, indexFirst ? Order_t::INDEX_VALUE : Order_t::VALUE_INDEX);
}
template <class T>
inline void vcmin(
    T* dst, T* src, uint8_t repeats, uint16_t dstStride, uint16_t blockStride, uint16_t srcStride, uint8_t, uint8_t,
    bool indexFirst)
{
    ReduceExtremum<T, false>(
        dst, src, repeats, dstStride, blockStride, srcStride, indexFirst ? Order_t::INDEX_VALUE : Order_t::VALUE_INDEX);
}
