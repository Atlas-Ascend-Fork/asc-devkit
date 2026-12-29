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
 * \file step6_scale_coalesce.h
 * \brief Step 6 scale coalescing: one scale window covers 8 data chunks.
 *
 * What changes compared with Step 5: tiling and the scale window size.
 *
 * scaleA/scaleB carry one byte per 32 K elements, so a single block is tiny.
 * With baseM=baseN=128, baseK=512 one scale block is
 *
 *   128 * (512 / 32) = 2048 bytes,
 *
 * far below the 20KB granularity MTE2 handles efficiently. Step 6 sets
 * scale_reuse=8: one scale window covers 8 * k_l1 = 8192 K elements, i.e.
 * 128 * (8192 / 32) = 32768 bytes per scale matrix. Inside the window the 8
 * data chunks reuse the same scales; only A/B keep rolling.
 *
 * This step targets memory-bound shapes such as 128 x 8192 x 4096.
 */

#ifndef MX_SCENARIO6_SCALE_COALESCE_H
#define MX_SCENARIO6_SCALE_COALESCE_H

#include "mx_matmul_common.h"

namespace mx_tutorial {
namespace scenario6 {

// ---- tiling ----
constexpr uint32_t base_m = 128U;
constexpr uint32_t base_n = 128U;
constexpr uint32_t base_k = 512U;
constexpr uint32_t stepK = 2U;        // L0 iterations per L1 data chunk
constexpr uint32_t scale_reuse = 8U;  // data chunks per L1 scale window
constexpr uint32_t tail_split_n = 2U; // N split ratio of last-round tiles

// ---- derived sizes ----
constexpr uint32_t k_l1 = base_k * stepK;
constexpr uint32_t scale_k_l1 = base_k * stepK * scale_reuse;
constexpr uint32_t a_l1_bytes = base_m * k_l1 / 2U;
constexpr uint32_t b_l1_bytes = k_l1 * base_n / 2U;
constexpr uint32_t as_l1_bytes = base_m * (scale_k_l1 / mx_scale_group_k);
constexpr uint32_t bs_l1_bytes = (scale_k_l1 / mx_scale_group_k) * base_n;
constexpr uint32_t l0_a_objects = base_m * base_k / 2U;
constexpr uint32_t l0_b_objects = base_k * base_n / 2U;
constexpr uint32_t l0c_bytes = base_m * base_n * 4U;

// ---- shape handled by this scenario ----
constexpr uint32_t shape_m = 128U;
constexpr uint32_t shape_k = 8192U;
constexpr uint32_t shape_n = 4096U;
constexpr uint32_t k_pad = (shape_k + mx_k_align - 1U) / mx_k_align * mx_k_align;
constexpr uint32_t scale_k = k_pad / mx_scale_group_k;

// L1 byte layout: ping set in the first half, pong set in the second half.
//
//   first half:   A_ping | scaleA_ping | B_ping | scaleB_ping
//   second half:  A_pong | scaleA_pong | B_pong | scaleB_pong
struct L1Layout {
    uint32_t a[2] = {0U, 0U};
    uint32_t as[2] = {0U, 0U};
    uint32_t b[2] = {0U, 0U};
    uint32_t bs[2] = {0U, 0U};
};

__aicore__ inline L1Layout MakeL1Layout()
{
    L1Layout layout;
    for (uint32_t slot = 0U; slot < 2U; ++slot) {
        const uint32_t base = mx_l1_half * slot;
        layout.a[slot] = base;
        layout.as[slot] = base + a_l1_bytes;
        layout.b[slot] = layout.as[slot] + as_l1_bytes;
        layout.bs[slot] = layout.b[slot] + b_l1_bytes;
    }
    return layout;
}

// SWAT window schedule.
//
// window_len M rows form one window. Inside a window tile_idx walks M first
// (m_core_num_ tiles), then N; when the window advances the N direction flips.
class BlockScheduler {
public:
    __aicore__ inline BlockScheduler(const MatmulShape& shape)
    {
        m_cnt_ = ceil_div_u32(shape.m, base_m);
        n_cnt_ = ceil_div_u32(shape.n, base_n);
        total_cnt_ = m_cnt_ * n_cnt_;
        round_ = (total_cnt_ > 0U) ? ceil_div_u32(total_cnt_, block_num) : 0U;
        end_block_idx_ = (total_cnt_ > 0U) ? ((total_cnt_ - 1U) % block_num) : 0U;
        if (block_idx > end_block_idx_ && total_cnt_ > 0U) {
            round_ -= 1U;
        }
        // A window covers min(4, m_cnt_) M rows.
        m_core_num_ = (m_cnt_ < window_len) ? m_cnt_ : window_len;
        main_row_ = (m_core_num_ > 0U) ? (m_cnt_ / m_core_num_ - 1U) : 0U;
        m_tail_core_num_ = m_cnt_ - m_core_num_ * main_row_;
        shape_ = shape;

        // ---- last-round load balance: split each tile 1 x 2 along N ----
        const uint32_t tail_cnt = total_cnt_ % block_num;
        if (tail_cnt != 0U && tail_cnt * tail_m_tile * tail_n_tile <= block_num) {
            m_tile_ = tail_m_tile;
            n_tile_ = tail_n_tile;
            total_tail_tile_ = m_tile_ * n_tile_;
            const uint32_t new_end_block = (end_block_idx_ + 1U) * total_tail_tile_ - 1U;
            if (block_idx > end_block_idx_ && block_idx <= new_end_block) {
                round_ += 1U;
            }
            if (block_idx > new_end_block) {
                m_tile_ = 1U;
                n_tile_ = 1U;
                total_tail_tile_ = 1U;
            }
            end_block_idx_ = new_end_block;
        }
    }

    __aicore__ inline bool GetNextTile(Tile& tile)
    {
        if (round_idx_ >= round_) {
            return false;
        }
        const bool is_last_round = (round_idx_ + 1U == round_);
        // In the last round several cores share one logical tile; each takes a
        // different sub-tile selected by block_idx % total_tail_tile_.
        const uint32_t logical_block = is_last_round ? (block_idx / total_tail_tile_) : block_idx;
        const uint32_t tile_idx = logical_block + round_idx_ * block_num;
        round_idx_ += 1U;
        if (tile_idx >= total_cnt_) {
            return false;
        }

        // ---- SWAT: locate the tile inside the current M window ----
        const uint32_t window_tiles = m_core_num_ * n_cnt_;
        uint32_t row_idx = tile_idx / window_tiles;
        uint32_t m_tile_idx = 0U;
        uint32_t n_tile_idx = 0U;
        if (row_idx < main_row_) {
            const uint32_t local_tile = tile_idx - row_idx * window_tiles;
            m_tile_idx = row_idx * m_core_num_ + local_tile % m_core_num_;
            n_tile_idx = (local_tile / m_core_num_) % n_cnt_;
        } else {
            row_idx = main_row_;
            const uint32_t tail_tile = tile_idx - main_row_ * window_tiles;
            m_tile_idx = main_row_ * m_core_num_ + tail_tile % m_tail_core_num_;
            n_tile_idx = (tail_tile / m_tail_core_num_) % n_cnt_;
        }
        // Zigzag: reverse N in every second window.
        if ((row_idx & 1U) != 0U) {
            n_tile_idx = n_cnt_ - 1U - n_tile_idx;
        }

        tile.m_offset = m_tile_idx * base_m;
        tile.n_offset = n_tile_idx * base_n;
        tile.m = min_u32(base_m, shape_.m - tile.m_offset);
        tile.n = min_u32(base_n, shape_.n - tile.n_offset);

        // ---- last round: shrink to the sub-tile owned by this core ----
        if (is_last_round && total_tail_tile_ > 1U) {
            const uint32_t split_idx = block_idx % total_tail_tile_;
            const uint32_t m_split_idx = split_idx % m_tile_;
            const uint32_t n_split_idx = split_idx / m_tile_;
            const uint32_t m_split_size = ceil_div_u32(tile.m, m_tile_);
            const uint32_t n_split_size = ceil_div_u32(tile.n, n_tile_);
            const uint32_t m_delta = m_split_idx * m_split_size;
            const uint32_t n_delta = n_split_idx * n_split_size;
            if (m_delta >= tile.m || n_delta >= tile.n) {
                tile.m = 0U;
                tile.n = 0U;
            } else {
                tile.m_offset += m_delta;
                tile.n_offset += n_delta;
                tile.m = min_u32(tile.m - m_delta, m_split_size);
                tile.n = min_u32(tile.n - n_delta, n_split_size);
            }
        }
        return tile.m != 0U && tile.n != 0U;
    }

private:
    static constexpr uint32_t window_len = 4U;
    static constexpr uint32_t tail_m_tile = 1U;
    static constexpr uint32_t tail_n_tile = tail_split_n;

    uint32_t m_cnt_ = 0U;
    uint32_t n_cnt_ = 0U;
    uint32_t total_cnt_ = 0U;
    uint32_t round_idx_ = 0U;
    uint32_t round_ = 0U;
    uint32_t end_block_idx_ = 0U;
    uint32_t m_core_num_ = 1U;
    uint32_t m_tail_core_num_ = 1U;
    uint32_t main_row_ = 0U;
    uint32_t m_tile_ = 1U;
    uint32_t n_tile_ = 1U;
    uint32_t total_tail_tile_ = 1U;
    MatmulShape shape_;
};

// ---------------------------------------------------------------------------
// The whole Step 0 data path, written flat.
// ---------------------------------------------------------------------------
// Loop structure and data flow:
//
//   Process()
//     |
//     +-- for each output tile assigned to this core        (SWAT window schedule)
//     |     |
//     |     +-- allocate L0C, take the software L0C mutex
//     |     |
//     |     +-- DOUBLE BUFFER: prefetch scale chunk 0 and data chunk 0
//     |     |
//     |     +-- for each K chunk (k_l1 = baseK * 2)
//     |     |     |
//     |     |     +-- [MTE2] GM ---> L1 (slot = chunk & 1)
//     |     |     |     prefetch the NEXT chunk into the other slot
//     |     |     |     A/B/scaleA/scaleB, ND --> NZ / DN --> ZN / ND --> ZZ / DN --> NN
//     |     |     |
//     |     |     +-- for each of the 2 L0 blocks in this chunk
//     |     |     |     |
//     |     |     |     +-- [MTE1] L1 ---> L0A / L0B / L0ScaleA / L0ScaleB
//     |     |     |     |     slot alternates with the iteration counter
//     |     |     |     |
//     |     |     |     +-- [MMAD] L0A x L0B ---> L0C   (accumulate over K)
//     |     |     |
//     |     +-- release the software L0C mutex
//     |     |
//     |     +-- [FIX] L0C ---> GM   (float --> bfloat16, NZ --> ND)
//     |
//     +-- next tile
//
template <typename GmA, typename GmB, typename GmAs, typename GmBs, typename GmC>
class MxMatmulOp {
public:
    __aicore__ inline MxMatmulOp(
        const GmA& a, const GmB& b, const GmAs& as, const GmBs& bs, const GmC& c, const MatmulShape& shape)
        : gm_a_(a), gm_b_(b), gm_as_(as), gm_bs_(bs), gm_c_(c), shape_(shape)
    {
        l1_ = MakeL1Layout();
    }

    // ================= DOUBLE BUFFER helpers =================
    // Only the GM->L1 transfers stay in helper functions: they are issued from
    // two places (preload + in-loop prefetch) and are identical in both.
    __aicore__ inline void LoadDataChunk(uint32_t chunk, uint32_t slot)
    {
        using namespace asc::te;
        const uint32_t k_begin = chunk * k_l1;
        const uint32_t k_len = min_u32(k_l1, shape_.k_pad - k_begin);

        mutex<PIPE_MTE2> guard(mutex_l1_data + slot);
        guard.lock();
        auto l1_a = make_tensor(
            make_mem_ptr<location::l1, fp4x2_e1m2_t>(l1_.a[slot]),
            make_frame_layout<nz_layout_ptn, mx_c0_element_b4>(tile_.m, k_len));
        copy(gm2l1_, l1_a, gm_a_.slice(make_coord(tile_.m_offset, k_begin), make_shape(tile_.m, k_len)));
        auto l1_b = make_tensor(
            make_mem_ptr<location::l1, fp4x2_e1m2_t>(l1_.b[slot]),
            make_frame_layout<zn_layout_ptn, mx_c0_element_b4>(k_len, tile_.n));
        copy(gm2l1_, l1_b, gm_b_.slice(make_coord(k_begin, tile_.n_offset), make_shape(k_len, tile_.n)));
        guard.unlock();
    }

    __aicore__ inline void LoadScaleChunk(uint32_t scale_chunk)
    {
        using namespace asc::te;
        const uint32_t slot = scale_chunk & 1U;
        const uint32_t k_begin = scale_chunk * scale_k_l1;
        const uint32_t k_len = min_u32(scale_k_l1, shape_.k_pad - k_begin);
        const uint32_t scale_len = k_len / mx_scale_group_k;

        mutex<PIPE_MTE2> guard(mutex_l1_scale + slot);
        guard.lock();
        auto l1_as = make_tensor(
            make_mem_ptr<location::l1, fp8_e8m0_t>(l1_.as[slot]),
            make_frame_layout<zz_layout_ptn, mx_c0_element_scale>(tile_.m, scale_len));
        copy(
            gm2l1_, l1_as,
            gm_as_.slice(make_coord(tile_.m_offset, k_begin / mx_scale_group_k), make_shape(tile_.m, scale_len)));
        auto l1_bs = make_tensor(
            make_mem_ptr<location::l1, fp8_e8m0_t>(l1_.bs[slot]),
            make_frame_layout<nn_layout_ptn, mx_c0_element_scale>(scale_len, tile_.n));
        copy(
            gm2l1_, l1_bs,
            gm_bs_.slice(make_coord(k_begin / mx_scale_group_k, tile_.n_offset), make_shape(scale_len, tile_.n)));
        guard.unlock();
    }

    __aicore__ inline void Process()
    {
        using namespace asc::te;
        __ca__ fp4x2_e1m2_t l0_a_buf[2U * l0_a_objects];
        __cb__ fp4x2_e1m2_t l0_b_buf[2U * l0_b_objects];

        BlockScheduler scheduler(shape_);
        Tile tile;
        while (scheduler.GetNextTile(tile)) {
            tile_ = tile;

            // One L0C buffer per tile; float accumulation, bfloat16 on write-back.
            __cc__ float l0c_buf[l0c_bytes / 4U];
            auto l0c_tensor = make_tensor(
                make_mem_ptr(l0c_buf), make_frame_layout<nz_layout_ptn, mx_c0_element_l0c>(tile_.m, tile_.n));

            // ================= DOUBLE BUFFER: preload chunk 0 =================
            // Both scale and data of the first chunk must be in L1 before the
            // first MTE1 read. Later chunks are prefetched inside the loop.
            const uint32_t data_chunk_count = ceil_div_u32(shape_.k_pad, k_l1);
            LoadScaleChunk(0U);
            LoadDataChunk(0U, 0U);

            for (uint32_t chunk = 0U; chunk < data_chunk_count; ++chunk) {
                const uint32_t data_slot = chunk & 1U;
                const uint32_t scale_slot = (chunk / scale_reuse) & 1U;
                const uint32_t k_begin = chunk * k_l1;
                const uint32_t k_len = min_u32(k_l1, shape_.k_pad - k_begin);

                // ================= DOUBLE BUFFER: prefetch the next chunk =================
                // MTE2 fills the other slot while MTE1/MMAD consume this one.
                if (chunk + 1U < data_chunk_count && (chunk + 1U) % scale_reuse == 0U) {
                    LoadScaleChunk((chunk + 1U) / scale_reuse);
                }
                if (chunk + 1U < data_chunk_count) {
                    LoadDataChunk(chunk + 1U, (chunk + 1U) & 1U);
                }

                // MTE1 owns this scale slot until the chunk is consumed.
                mutex<PIPE_MTE1> scale_guard(mutex_l1_scale + scale_slot);
                scale_guard.lock();
                // MTE1 owns this data slot until every L0 block is read.
                mutex<PIPE_MTE1> data_guard(mutex_l1_data + data_slot);
                data_guard.lock();

                // L1 views of the current slot (built here so the loop body
                // below reads like Step 0, only the slot index differs).
                auto l1_a = make_tensor(
                    make_mem_ptr<location::l1, fp4x2_e1m2_t>(l1_.a[data_slot]),
                    make_frame_layout<nz_layout_ptn, mx_c0_element_b4>(tile_.m, k_len));
                auto l1_b = make_tensor(
                    make_mem_ptr<location::l1, fp4x2_e1m2_t>(l1_.b[data_slot]),
                    make_frame_layout<zn_layout_ptn, mx_c0_element_b4>(k_len, tile_.n));
                // The L1 scale slot holds a whole scale window (scale_reuse data chunks).
                // Its K extent is scale_k_l1 (clipped to k_pad), not the per-chunk k_len.
                const uint32_t scale_window_begin = (chunk / scale_reuse) * scale_k_l1;
                const uint32_t scale_window_len =
                    min_u32(scale_k_l1, shape_.k_pad - scale_window_begin) / mx_scale_group_k;
                auto l1_as = make_tensor(
                    make_mem_ptr<location::l1, fp8_e8m0_t>(l1_.as[scale_slot]),
                    make_frame_layout<zz_layout_ptn, mx_c0_element_scale>(tile_.m, scale_window_len));
                auto l1_bs = make_tensor(
                    make_mem_ptr<location::l1, fp8_e8m0_t>(l1_.bs[scale_slot]),
                    make_frame_layout<nn_layout_ptn, mx_c0_element_scale>(scale_window_len, tile_.n));

                const uint32_t l0_count = ceil_div_u32(k_len, base_k);
                for (uint32_t iter = 0U; iter < l0_count; ++iter) {
                    const uint32_t k_offset = k_begin + iter * base_k;
                    const uint32_t cur_k = min_u32(base_k, shape_.k_pad - k_offset);
                    const uint32_t cur_scale_k = cur_k / mx_scale_group_k;
                    const uint32_t k_in_chunk = k_offset - k_begin;
                    // Scale column offset inside the current scale window.
                    const uint32_t scale_k_in_window =
                        (chunk % scale_reuse) * k_l1 / mx_scale_group_k + k_in_chunk / mx_scale_group_k;

                    // ================= MTE1: L1 -> L0 =================
                    // DOUBLE BUFFER: the L0 slot alternates with the iteration.
                    const uint32_t l0_slot = l0_counter_ & 1U;
                    l0_counter_ += 1U;
                    auto* l0_a_base = l0_a_buf + l0_slot * l0_a_objects;
                    auto* l0_b_base = l0_b_buf + l0_slot * l0_b_objects;

                    mutex<PIPE_MTE1> l0_writer(mutex_l0 + l0_slot);
                    mutex<PIPE_M> l0_reader(mutex_l0 + l0_slot);
                    l0_writer.lock();

                    auto l0_a_tensor = make_tensor(
                        make_mem_ptr<location::l0a, fp4x2_e1m2_t>(reinterpret_cast<uint64_t>(l0_a_base)),
                        make_frame_layout<nz_layout_ptn, mx_c0_element_b4>(tile_.m, cur_k));
                    auto l0_b_tensor = make_tensor(
                        make_mem_ptr<location::l0b, fp4x2_e1m2_t>(reinterpret_cast<uint64_t>(l0_b_base)),
                        make_frame_layout<zn_layout_ptn, mx_c0_element_b4>(cur_k, tile_.n));
                    auto l0_as_tensor = make_tensor(
                        make_mem_ptr<location::l0scalea, fp8_e8m0_t>(reinterpret_cast<uint64_t>(l0_a_base) / 16U),
                        make_frame_layout<zz_layout_ptn, mx_c0_element_scale>(tile_.m, cur_scale_k));
                    auto l0_bs_tensor = make_tensor(
                        make_mem_ptr<location::l0scaleb, fp8_e8m0_t>(reinterpret_cast<uint64_t>(l0_b_base) / 16U),
                        make_frame_layout<nn_layout_ptn, mx_c0_element_scale>(cur_scale_k, tile_.n));

                    copy(
                        l12l0a_, l0_a_tensor, l1_a, make_coord(0U, 0U), make_coord(0U, k_in_chunk),
                        make_shape(tile_.m, cur_k));
                    copy(
                        l12l0b_, l0_b_tensor, l1_b, make_coord(0U, 0U), make_coord(k_in_chunk, 0U),
                        make_shape(cur_k, tile_.n));
                    copy(
                        l12l0scalea_, l0_as_tensor,
                        l1_as.slice(make_coord(0U, scale_k_in_window), make_shape(tile_.m, cur_scale_k)));
                    copy(
                        l12l0scaleb_, l0_bs_tensor,
                        l1_bs.slice(make_coord(scale_k_in_window, 0U), make_shape(cur_scale_k, tile_.n)));

                    l0_writer.unlock();

                    // ================= MMAD =================
                    const bool is_last_mmad = (chunk + 1U == data_chunk_count) && (iter + 1U == l0_count);
                    l0_reader.lock();
                    if (iter != 0U && ((tile_.m / 16U) * (tile_.n / 16U) < small_mmad_threshold)) {
                        sync_pipe(PIPE_M);
                    }
                    mmad_params params;
                    params.m = static_cast<uint16_t>(tile_.m);
                    params.n = static_cast<uint16_t>(tile_.n);
                    params.k = static_cast<uint16_t>(cur_k);
                    // Clear L0C on the very first MMAD of the tile, accumulate after.
                    params.init_with_zero = (chunk == 0U && iter == 0U);
                    params.unit_flag = is_last_mmad ? unit_flag_mode::enable_update : unit_flag_mode::enable_keep;
                    mmad(mmad_atom_.with(params), l0c_tensor, l0_a_tensor, l0_b_tensor);
                    l0_reader.unlock();
                }
                data_guard.unlock();
                scale_guard.unlock();
            }
            // ================= FIX: L0C -> GM =================
            // UnitFlag keeps MMAD and FIXPIPE in step at 512B granularity.
            l0c_to_gm_params fix_params;
            fix_params.unit_flag = unit_flag_mode::enable_update;
            copy(
                l0c2gm_.with(fix_params),
                gm_c_.slice(make_coord(tile_.m_offset, tile_.n_offset), make_shape(tile_.m, tile_.n)), l0c_tensor);
        }
    }

private:
    const GmA& gm_a_;
    const GmB& gm_b_;
    const GmAs& gm_as_;
    const GmBs& gm_bs_;
    const GmC& gm_c_;
    MatmulShape shape_;
    L1Layout l1_;
    Tile tile_;
    uint32_t l0_counter_ = 0U;

    static constexpr uint32_t small_mmad_threshold = 10U;

    static constexpr auto gm2l1_ = asc::te::make_copy(asc::te::copy_gm_to_l1{});
    static constexpr auto l12l0a_ = asc::te::make_copy(asc::te::copy_l1_to_l0a{});
    static constexpr auto l12l0b_ = asc::te::make_copy(asc::te::copy_l1_to_l0b{});
    static constexpr auto l12l0scalea_ = asc::te::make_copy(asc::te::copy_l1_to_l0scalea{});
    static constexpr auto l12l0scaleb_ = asc::te::make_copy(asc::te::copy_l1_to_l0scaleb{});
    static constexpr auto l0c2gm_ = asc::te::make_copy(asc::te::copy_l0c_to_gm{});
    static constexpr auto mmad_atom_ = asc::te::make_mmad(asc::te::mmad_operation{}, MmadTraitMX{});
};

// Deduction helper: MxMatmulOp is a class template, so its GM tensor types
// cannot be deduced from a constructor call.
template <typename GmA, typename GmB, typename GmAs, typename GmBs, typename GmC>
__aicore__ inline auto MakeMxMatmulOp(
    const GmA& a, const GmB& b, const GmAs& as, const GmBs& bs, const GmC& c, const MatmulShape& shape)
{
    return MxMatmulOp<GmA, GmB, GmAs, GmBs, GmC>(a, b, as, bs, c, shape);
}

} // namespace scenario6
} // namespace mx_tutorial

// ---------------------------------------------------------------------------
// Kernel entry
// ---------------------------------------------------------------------------
__aicore__ inline void MxScenario6ScaleCoalesceKernel(
    __gm__ uint8_t* a, __gm__ uint8_t* b, __gm__ uint8_t* as, __gm__ uint8_t* bs, __gm__ uint8_t* c)
{
    using namespace asc::te;
    init_soc_state();
    using mx_tutorial::scenario6::k_pad;
    using mx_tutorial::scenario6::scale_k;
    using mx_tutorial::scenario6::shape_m;
    using mx_tutorial::scenario6::shape_n;

    MatmulShape shape;
    shape.m = shape_m;
    shape.n = shape_n;
    shape.k_pad = k_pad;
    shape.scale_k = scale_k;

    auto gm_a = make_tensor(
        make_mem_ptr(reinterpret_cast<__gm__ fp4x2_e1m2_t*>(a)), make_frame_layout<nd_ext_layout_ptn>(shape_m, k_pad));
    auto gm_b = make_tensor(
        make_mem_ptr(reinterpret_cast<__gm__ fp4x2_e1m2_t*>(b)), make_frame_layout<dn_ext_layout_ptn>(k_pad, shape_n));
    auto gm_as = make_tensor(
        make_mem_ptr(reinterpret_cast<__gm__ fp8_e8m0_t*>(as)),
        make_frame_layout<scalea_nd_layout_ptn>(shape_m, scale_k));
    auto gm_bs = make_tensor(
        make_mem_ptr(reinterpret_cast<__gm__ fp8_e8m0_t*>(bs)),
        make_frame_layout<scaleb_dn_layout_ptn>(scale_k, shape_n));
    auto gm_c = make_tensor(
        make_mem_ptr(reinterpret_cast<__gm__ bfloat16_t*>(c)), make_frame_layout<nd_ext_layout_ptn>(shape_m, shape_n));

    auto op = mx_tutorial::scenario6::MakeMxMatmulOp(gm_a, gm_b, gm_as, gm_bs, gm_c, shape);
    op.Process();

    sync_pipe(PIPE_ALL);
}

#endif // MX_SCENARIO6_SCALE_COALESCE_H
