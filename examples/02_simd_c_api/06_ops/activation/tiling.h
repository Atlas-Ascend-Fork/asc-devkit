/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef ACTIVATION_TILING_H
#define ACTIVATION_TILING_H

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "utils/std/cmath.h"

constexpr uint32_t VECTOR_ELEMENTS = 64;
constexpr uint32_t MAX_TILE_ELEMENTS = 8192;
constexpr uint32_t UB_ARENA_BYTES = MAX_TILE_ELEMENTS * 2 * 6;
constexpr uint32_t UB_RESERVED_BYTES = 8192;

enum class Activation : uint32_t { SILU, GELU, SWIGLU, GEGLU };

struct ActivationTilingData {
    uint32_t elements;
    uint32_t used_core_num;
    uint32_t block_elements;
    uint32_t tile_elements;
};

inline Activation parse_activation(const std::string& name)
{
    if (name == "silu")
        return Activation::SILU;
    if (name == "gelu")
        return Activation::GELU;
    if (name == "swiglu")
        return Activation::SWIGLU;
    if (name == "geglu")
        return Activation::GEGLU;
    throw std::invalid_argument("Activation must be silu, gelu, swiglu or geglu");
}

inline std::vector<uint32_t> parse_shape(const std::string& text)
{
    std::vector<uint32_t> shape;
    uint64_t value = 0;
    bool has_digit = false;
    for (char character : text + ",") {
        if (character >= '0' && character <= '9') {
            value = value * 10 + character - '0';
            if (value > INT32_MAX)
                throw std::invalid_argument("Shape dimension overflow");
            has_digit = true;
        } else if (character == ',' && has_digit && value != 0) {
            shape.push_back(static_cast<uint32_t>(value));
            value = 0;
            has_digit = false;
        } else {
            throw std::invalid_argument("Shape must contain positive comma-separated integers");
        }
    }
    return shape;
}

inline ActivationTilingData make_tiling(const std::vector<uint32_t>& shape, uint32_t core_count, uint64_t ub_bytes)
{
    if (shape.empty() || shape.size() > 4 || core_count == 0 || ub_bytes < UB_ARENA_BYTES + UB_RESERVED_BYTES) {
        throw std::invalid_argument("Requires rank 1..4, positive core count and at least 104 KiB UB");
    }
    uint64_t elements = 1;
    for (uint32_t dimension : shape) {
        if (dimension == 0 || elements > INT32_MAX / dimension) {
            throw std::invalid_argument("Shape product must be in [1, INT32_MAX]");
        }
        elements *= dimension;
    }
    uint32_t count = static_cast<uint32_t>(elements);
    uint32_t wanted_cores = std::min(core_count, AscendC::Std::ceil_div(count, 4096u));
    uint32_t vectors = AscendC::Std::ceil_div(count, VECTOR_ELEMENTS);
    uint32_t block = AscendC::Std::ceil_div(vectors, wanted_cores) * VECTOR_ELEMENTS;
    uint32_t used = AscendC::Std::ceil_div(count, block);
    return {count, used, block, std::min(block, MAX_TILE_ELEMENTS)};
}

#endif
