/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef LAYER_NORM_SAMPLE_TILING_H
#define LAYER_NORM_SAMPLE_TILING_H

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include "utils/std/cmath.h"

struct LayerNormConfig {
    uint32_t vector_length;
    uint32_t block_floats;
    uint32_t ub_arena_bytes;
    uint32_t ub_reserved_bytes;
};

struct LayerNormTilingData {
    uint32_t a;
    uint32_t r;
    uint32_t r_align;
    uint32_t block_num;
    uint32_t a_block_factor;
    uint32_t a_factor;
    uint32_t stats_align;
    uint32_t r_head;
    uint16_t repeat1;
    uint16_t repeat2;
    uint16_t repeat3;
    uint16_t tail_count;
    float k2_rec;
    float k2_r_rec;
    float epsilon;
};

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
        if (value == 0 || value > std::numeric_limits<uint32_t>::max()) {
            throw std::invalid_argument("Shape dimension is outside the uint32 range");
        }
        shape.push_back(static_cast<uint32_t>(value));
        if (end == std::string::npos) {
            return shape;
        }
        begin = end + 1;
    }
    throw std::invalid_argument("Shape is empty or has a trailing comma");
}

inline uint32_t checked_product(const std::vector<uint32_t>& shape, size_t begin, size_t end)
{
    uint32_t product = 1;
    for (size_t index = begin; index < end; ++index) {
        if (shape[index] == 0 || product > std::numeric_limits<uint32_t>::max() / shape[index]) {
            throw std::invalid_argument("Shape product is zero or exceeds uint32");
        }
        product *= shape[index];
    }
    return product;
}

inline uint64_t required_floats(uint32_t rows, uint32_t stride, const LayerNormConfig& config)
{
    uint64_t stats = AscendC::Std::ceil_div(rows, config.block_floats) * config.block_floats;
    return 2ULL * stride + 4ULL * rows * stride + 5 * stats + 4ULL * config.vector_length;
}

inline LayerNormTilingData make_tiling(
    const std::vector<uint32_t>& shape, const std::vector<uint32_t>& normalized_shape, uint32_t cores,
    uint64_t ub_bytes, const LayerNormConfig& config, float epsilon)
{
    if (normalized_shape.empty() || shape.size() < normalized_shape.size() || cores == 0 || config.vector_length == 0 ||
        config.block_floats == 0 || !std::isfinite(epsilon) || epsilon <= 0 ||
        ub_bytes < static_cast<uint64_t>(config.ub_arena_bytes) + config.ub_reserved_bytes) {
        throw std::invalid_argument("Invalid rank, core count, epsilon or UB capacity (232 KiB required)");
    }
    size_t prefix = shape.size() - normalized_shape.size();
    if (!std::equal(normalized_shape.begin(), normalized_shape.end(), shape.begin() + prefix)) {
        throw std::invalid_argument("Gamma and beta must match the normalized trailing dimensions of x");
    }
    LayerNormTilingData td{};
    td.a = checked_product(shape, 0, prefix);
    td.r = checked_product(normalized_shape, 0, normalized_shape.size());
    if (td.r > config.ub_arena_bytes / (6 * sizeof(float))) {
        throw std::invalid_argument("The complete row does not fit the FP32 Two Pass UB layout");
    }
    td.r_align = AscendC::Std::ceil_div(td.r, config.block_floats) * config.block_floats;
    td.a_block_factor = AscendC::Std::ceil_div(td.a, cores);
    td.block_num = AscendC::Std::ceil_div(td.a, td.a_block_factor);
    uint32_t low = 1;
    uint32_t high = std::min(td.a_block_factor, static_cast<uint32_t>(UINT16_MAX));
    while (low <= high) {
        uint32_t mid = low + (high - low) / 2;
        if (required_floats(mid, td.r_align, config) * sizeof(float) <= config.ub_arena_bytes) {
            td.a_factor = mid;
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    if (td.a_factor == 0) {
        throw std::invalid_argument("The complete row does not fit the FP32 Two Pass UB layout");
    }
    td.stats_align = AscendC::Std::ceil_div(td.a_factor, config.block_floats) * config.block_floats;
    td.r_head = config.vector_length;
    while (td.r_head * 2 <= td.r)
        td.r_head *= 2;
    uint32_t overflow = td.r_head < td.r ? td.r_head * 2 : td.r_head;
    td.k2_rec = 1.0f / overflow;
    td.k2_r_rec = static_cast<float>(overflow) / td.r;
    uint32_t partial_count = td.r > 128 ? td.r_head / 128 : 1;
    if (partial_count > config.vector_length)
        throw std::invalid_argument("Partial reduction exceeds one vector");
    if (td.r > 128) {
        uint32_t tail = td.r - td.r_head;
        td.repeat1 = AscendC::Std::ceil_div(tail, config.vector_length) / 2;
        td.tail_count = td.repeat1 * 128 > tail ? 0 : tail % 128;
        td.repeat2 = AscendC::Std::ceil_div(static_cast<uint32_t>(td.tail_count), config.vector_length);
        td.repeat3 = (td.r_head - (td.repeat1 + td.repeat2) * 128) / 128;
    }
    td.epsilon = epsilon;
    return td;
}

#endif
