/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef RMS_NORM_QUANT_SAMPLE_TILING_H
#define RMS_NORM_QUANT_SAMPLE_TILING_H

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

struct RmsNormQuantConfig {
    uint32_t vector_length;
    uint32_t ub_arena_bytes;
    uint32_t ub_reserved_bytes;
    uint32_t max_row_length;
};

struct RmsNormQuantTiling {
    uint32_t a;
    uint32_t r;
    uint32_t r_align;
    uint32_t used_cores;
    uint32_t block_factor;
    uint32_t ub_factor;
    uint32_t fold_point;
    uint32_t partial_stride;
    uint32_t reduce_mode;
    uint32_t scale_offset;
    uint32_t zero_offset;
    uint32_t x_offset;
    uint32_t y_offset;
    uint32_t partial_offset;
    uint32_t rstd_offset;
    uint32_t used_bytes;
    float average_factor;
    float epsilon;
};

inline uint32_t align_up(uint32_t value, uint32_t alignment) { return (value + alignment - 1) / alignment * alignment; }

inline std::vector<uint32_t> parse_shape(const std::string& text)
{
    std::vector<uint32_t> shape;
    size_t begin = 0;
    while (begin < text.size()) {
        size_t end = text.find(',', begin);
        std::string dim = text.substr(begin, end == std::string::npos ? end : end - begin);
        if (dim.empty() || dim.find_first_not_of("0123456789") != std::string::npos) {
            throw std::invalid_argument("Shape must contain positive comma-separated dimensions");
        }
        uint64_t value = std::stoull(dim);
        if (value == 0 || value > UINT32_MAX) {
            throw std::invalid_argument("Shape dimension exceeds uint32 or is zero");
        }
        shape.push_back(static_cast<uint32_t>(value));
        if (end == std::string::npos)
            return shape;
        begin = end + 1;
    }
    throw std::invalid_argument("Empty shape or trailing comma");
}

inline uint32_t shape_product(const std::vector<uint32_t>& shape, size_t begin, size_t end)
{
    uint32_t product = 1;
    for (size_t index = begin; index < end; ++index) {
        if (shape[index] == 0 || product > UINT32_MAX / shape[index]) {
            throw std::invalid_argument("Shape product exceeds uint32 or is zero");
        }
        product *= shape[index];
    }
    return product;
}

inline void set_layout(RmsNormQuantTiling& tiling, uint32_t rows, uint32_t vector_length)
{
    tiling.ub_factor = rows;
    tiling.scale_offset = tiling.r_align * 2;
    tiling.zero_offset = tiling.scale_offset + 32;
    tiling.x_offset = tiling.zero_offset + 32;
    tiling.y_offset = tiling.x_offset + 2 * rows * tiling.r_align * 2;
    tiling.partial_offset = tiling.y_offset + 2 * rows * tiling.r_align;
    tiling.rstd_offset = tiling.partial_offset + rows * tiling.partial_stride * 4;
    tiling.used_bytes = tiling.rstd_offset + align_up(rows, vector_length) * 4;
}

inline RmsNormQuantTiling make_tiling(
    const std::vector<uint32_t>& shape, const std::vector<uint32_t>& gamma_shape, uint32_t cores, uint64_t ub_bytes,
    const RmsNormQuantConfig& config, float epsilon = 1.0e-6f)
{
    if (gamma_shape.empty() || shape.size() < gamma_shape.size() || cores == 0 || config.vector_length == 0) {
        throw std::invalid_argument("Invalid shape rank, core count or tiling configuration");
    }
    size_t prefix_rank = shape.size() - gamma_shape.size();
    if (!std::equal(gamma_shape.begin(), gamma_shape.end(), shape.begin() + prefix_rank)) {
        throw std::invalid_argument("Gamma must match trailing x dimensions");
    }
    RmsNormQuantTiling tiling{};
    tiling.a = shape_product(shape, 0, prefix_rank);
    tiling.r = shape_product(gamma_shape, 0, gamma_shape.size());
    if (tiling.r > config.max_row_length || ub_bytes <= config.ub_reserved_bytes) {
        throw std::invalid_argument("FullLoad requires R <= 4*V*V and sufficient UB");
    }
    tiling.r_align = align_up(tiling.r, config.vector_length);
    tiling.block_factor = (tiling.a - 1) / cores + 1;
    tiling.used_cores = (tiling.a - 1) / tiling.block_factor + 1;
    tiling.reduce_mode = tiling.r <= config.vector_length ?
                             0 :
                             (tiling.r <= 2 * config.vector_length ?
                                  1 :
                                  (tiling.r <= 2 * config.vector_length * config.vector_length ? 2 : 3));
    uint32_t aligned_half_r = align_up(tiling.r, 16);
    tiling.fold_point = 1;
    while (tiling.fold_point * 2 < aligned_half_r)
        tiling.fold_point *= 2;
    uint32_t partial_count = tiling.reduce_mode < 2 ? 0 : tiling.fold_point / config.vector_length;
    tiling.partial_stride = align_up(partial_count, config.vector_length);
    uint32_t available =
        static_cast<uint32_t>(std::min<uint64_t>(config.ub_arena_bytes, ub_bytes - config.ub_reserved_bytes));
    uint32_t fixed_bytes = tiling.r_align * 2 + 64 + config.vector_length * 4;
    uint32_t row_bytes = 6 * tiling.r_align + tiling.partial_stride * 4 + 4;
    if (fixed_bytes >= available)
        throw std::invalid_argument("Parameters exceed UB capacity");
    uint32_t rows = std::min({tiling.block_factor, (available - fixed_bytes) / row_bytes, uint32_t(UINT16_MAX)});
    if (rows == 0)
        throw std::invalid_argument("A whole row does not fit UB");
    set_layout(tiling, rows, config.vector_length);
    while (tiling.used_bytes > available && rows > 1)
        set_layout(tiling, --rows, config.vector_length);
    if (tiling.used_bytes > available)
        throw std::invalid_argument("A whole row does not fit UB");
    tiling.average_factor = 1.0f / tiling.r;
    tiling.epsilon = epsilon;
    return tiling;
}

#endif
