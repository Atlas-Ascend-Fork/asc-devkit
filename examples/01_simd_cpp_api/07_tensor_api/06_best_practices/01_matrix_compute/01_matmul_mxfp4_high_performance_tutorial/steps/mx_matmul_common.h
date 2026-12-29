/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*!
 * \file mx_matmul_common.h
 * \brief Shared building blocks of the MxFP4 Matmul Tensor API sample.
 *
 * Every scenario header (steps/scenarioN_*.h) defines its own tiling, scheduler,
 * L1 layout and complete kernel. This file only contains the constants and
 * helper types shared by all steps (MatmulShape, Tile, mutex id ranges, etc.).
 *
 * Reading guide: open the step header first. It states what the step changes,
 * then includes this file for the shared data path.
 */

#ifndef MX_MATMUL_COMMON_H
#define MX_MATMUL_COMMON_H

#include "acl/acl.h"
#include "c_api/asc_simd.h"
#include "basic_api/kernel_operator_mm_intf.h"
#include "basic_api/kernel_operator_sys_var_intf.h"
#include "tensor_api/tensor.h"
#include "../data_utils.h"

#include <cstdint>
#include <cstdio>

// ---------------------------------------------------------------------------
// Scenario configuration
// ---------------------------------------------------------------------------

// Each scenario header defines its tiling with plain constexpr constants:
//
//   base_m/base_n/base_k   tile size and K length of one MMAD
//   stepK        L0 iterations per L1 data chunk
//   scale_reuse            data chunks per L1 scale window
//   tail_split_n           N split ratio of last-round tiles (Scenario 3+)
//
// The derived buffer sizes (k_l1, a_l1_bytes, l0c_bytes, ...) are also written
// in each scenario header, next to the tiling they come from. This file only
// holds constants and helpers that are identical for all scenarios.
//

// Fixed hardware and data-format constants shared by every step.
constexpr uint32_t mx_scale_group_k = 32U;
constexpr uint32_t mx_k_align = 64U;
constexpr uint32_t mx_c0_element_b4 = 64U;
constexpr uint32_t mx_c0_element_scale = 2U;
constexpr uint32_t mx_c0_element_l0c = 16U;
constexpr uint32_t mx_l1_capacity = 512U * 1024U;
constexpr uint32_t mx_l1_half = mx_l1_capacity / 2U;

// Mutex id ranges: L1 data [0,2), L1 scale [4,6), L0 [8,10), L0C [16,17).
constexpr uint32_t mutex_l1_data = 0U;
constexpr uint32_t mutex_l1_scale = 4U;
constexpr uint32_t mutex_l0 = 8U;
constexpr uint32_t mutex_l0c = 16U;

__aicore__ __inline__ constexpr uint32_t ceil_div_u32(uint32_t value, uint32_t divisor)
{
    return (value + divisor - 1U) / divisor;
}

__aicore__ __inline__ constexpr uint32_t min_u32(uint32_t left, uint32_t right)
{
    return (left < right) ? left : right;
}

constexpr asc::te::mmad_trait mx_mmad_trait = asc::te::mmad_trait{0, false, false, true, asc::te::mmad_type::mx};
struct MmadTraitMX {
    using TraitType = asc::te::mmad_trait;
    static constexpr const TraitType value = mx_mmad_trait;
};

struct MatmulShape {
    uint32_t m = 0;
    uint32_t n = 0;
    uint32_t k_pad = 0;
    uint32_t scale_k = 0;
};

struct Tile {
    uint32_t m_offset = 0;
    uint32_t n_offset = 0;
    uint32_t m = 0;
    uint32_t n = 0;
};

// ---------------------------------------------------------------------------
// Shared helpers end here
// ---------------------------------------------------------------------------
// Everything below this point is step specific and lives in steps/scenarioN_*.h:
// GM tensor construction, L1 layout, tile scheduling and the
// GM->L1->L0->MMAD->L0C->GM data path. Keep this file limited to constants,
// small helpers and type definitions so that each scenario stays readable on its
// own.

#endif // MX_MATMUL_COMMON_H
