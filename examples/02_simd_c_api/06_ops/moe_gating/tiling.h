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
#include <cstdint>
#include <stdexcept>

namespace MoeGating {
constexpr uint32_t EXPERTS = 384;
constexpr uint32_t TOP_K = 6;
constexpr uint32_t ROWS = 8;
constexpr uint32_t PITCH = 8;
constexpr uint32_t LANES = 64;
constexpr uint32_t OUTPUT_AREA = ROWS * PITCH + LANES - PITCH;
constexpr uint32_t SLOT = ROWS * EXPERTS + 2 * OUTPUT_AREA;
constexpr uint32_t UB_BYTES = (3 * EXPERTS + 2 * SLOT) * sizeof(float);
static_assert(UB_BYTES == 31104);

struct Tiling {
    uint32_t tokens;
    uint32_t blocks;
    float scale;
};

inline Tiling make_tiling(uint32_t tokens, uint32_t cores, uint64_t ubBytes, float scale = 1.5f)
{
    if (!tokens || !cores || ubBytes < UB_BYTES || !(scale > 0) || !__builtin_isfinite(scale)) {
        throw std::invalid_argument("Invalid token count, AIV count, UB size or scale");
    }
    const uint32_t groups = (tokens - 1) / 4 + 1;
    return {tokens, groups < cores ? groups : cores, scale};
}
} // namespace MoeGating
