/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef RMS_NORM_COMMON_H
#define RMS_NORM_COMMON_H

#include <cstdint>
#include "tensor_api/tensor.h"
#include "tensor_api/experimental/vector_ops.h"

constexpr uint32_t ROWS = 4096;
constexpr uint32_t COLS = 8192;
constexpr uint32_t LANES = 64;
constexpr uint16_t GROUPS = COLS / LANES;
constexpr float INV_COLS = 1.0F / COLS;
constexpr float EPSILON = 1e-6F;
constexpr uint32_t UB_BYTES = 248 * 1024;
constexpr uint32_t CORE_NUM = 64;
constexpr uint32_t CORE_ROWS = ROWS / CORE_NUM;
static_assert(GROUPS == 128 && GROUPS * LANES == COLS);
static_assert(ROWS % CORE_NUM == 0 && CORE_ROWS == 64);

constexpr asc::te::experimental::cast_options TO_FLOAT = {
    asc::te::experimental::cast_layout::zero, asc::te::experimental::cast_round_mode::unknown,
    asc::te::experimental::cast_sat_mode::unknown};
constexpr asc::te::experimental::cast_options TO_HALF = {
    asc::te::experimental::cast_layout::zero, asc::te::experimental::cast_round_mode::rint,
    asc::te::experimental::cast_sat_mode::not_sat};

template <uint32_t N>
__aicore__ inline auto FixedLayout()
{
    return asc::te::make_layout(asc::te::make_shape(AscendC::Std::Int<N>{}));
}

template <typename H, typename F>
__simd_vf__ inline void CastRow(H src, F dst)
{
    auto mask = asc::te::experimental::all_mask<float>();
    for (uint16_t i = 0; i < GROUPS; ++i) {
        auto pos = asc::te::make_coord(i * LANES);
        auto raw =
            asc::te::experimental::load<asc::te::experimental::load_sideband_mode::unpack>(src, pos).with_mask(mask);
        asc::te::experimental::store(dst, pos, asc::te::experimental::cast<float, TO_FLOAT>(raw));
    }
}

#endif // RMS_NORM_COMMON_H
