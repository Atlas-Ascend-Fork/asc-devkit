/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#if !defined(ASCENDC_TENSOR_API_INCLUDE_COMPILER_INTERNAL_HEADERS)
#warning \
    "impl/tensor_api/utils/print_tensor_debug_bus_impl.h is an internal header file and must not be used directly. Functions or variables defined in this file may be removed in the future. Please use "#include "tensor_api/utils/print.h"" and use public functions or variables defined in interface headers files."
#define ASCENDC_TENSOR_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#define UNDEF_ASCENDC_TENSOR_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC_PRINT_TENSOR_DEBUG_BUS_IMPL_H
#endif

/*!
 * \file print_tensor_debug_bus_impl.h
 * \brief Tensor API debug-bus tensor reader implementation.
 */
#ifndef IMPL_TENSOR_API_UTILS_PRINT_TENSOR_DEBUG_BUS_IMPL_H
#define IMPL_TENSOR_API_UTILS_PRINT_TENSOR_DEBUG_BUS_IMPL_H

#include "impl/tensor_api/utils/print_value_impl.h"

namespace asc {
namespace te {
namespace detail {

#if defined(__DAV_CUBE__) && (__NPU_ARCH__ == 3510 || __NPU_ARCH__ == 9201)
constexpr uint32_t bits_per_byte = 8U;
constexpr uint32_t bits_per_byte_shift = 3U;
constexpr uint32_t bits_per_byte_mask = 7U;
constexpr uint32_t bytes_per_word_shift = 2U;
constexpr uint32_t bytes_per_word_mask = 3U;
constexpr uint32_t uint64_bits = 64U;
constexpr uint32_t b4_element_bits = 4U;

constexpr uint32_t DEBUG_BUS_MAX_WAIT_COUNT = 5U;
constexpr uint32_t DEBUG_BUS_READY_MASK = 0x80000000U;
constexpr uint64_t DEBUG_BUS_WAIT_CYCLES = 100U;
constexpr uint32_t DEBUG_BUS_UNLOCK_OFFSET = 0x078U;
constexpr uint32_t DEBUG_BUS_CTRL_OFFSET = 0x100U;
constexpr uint32_t DEBUG_BUS_ADDR_LOW_OFFSET = 0x108U;
constexpr uint32_t DEBUG_BUS_MODEL_BASE_OFFSET = 0x10CU;
constexpr uint32_t DEBUG_BUS_DATA_OFFSET = 0x110U;
constexpr uint32_t DEBUG_BUS_BUSY_OFFSET = 0x130U;
constexpr uint32_t DEBUG_BUS_UNLOCK_VALUE = 0x19101920U;
constexpr uint32_t DEBUG_BUS_READ_MASK = 0x2U;

constexpr uint32_t DEBUG_BUS_BIAS_FIXBUF_LOOP_STEPLEN = 8U;
constexpr uint32_t DEBUG_BUS_DEFAULT_LOOP_STEPLEN = 32U;
constexpr uint32_t DEBUG_BUS_L1_LOCAL_ADDR_SHIFT = 5U;
constexpr uint32_t DEBUG_BUS_DATA_WORD_STRIDE = 4U;

template <AscendC::Hardware Hardware>
__aicore__ inline constexpr uint32_t get_debug_bus_model_base()
{
    if constexpr (Hardware == AscendC::Hardware::L1) {
        return 0x620000U;
    } else if constexpr (Hardware == AscendC::Hardware::L0A) {
        return 0x410000U;
    } else if constexpr (Hardware == AscendC::Hardware::L0B) {
        return 0x420000U;
    } else if constexpr (Hardware == AscendC::Hardware::L0C) {
        return 0x430000U;
    } else if constexpr (Hardware == AscendC::Hardware::BIAS || Hardware == AscendC::Hardware::FIXBUF) {
        return 0x480000U;
    } else {
        return 0U;
    }
}

constexpr uint32_t DEBUG_BUS_WORD0_INDEX = 0U;
constexpr uint32_t DEBUG_BUS_WORD1_INDEX = 1U;
constexpr uint32_t DEBUG_BUS_WORD2_INDEX = 2U;
constexpr uint32_t DEBUG_BUS_WORD3_INDEX = 3U;
constexpr uint32_t DEBUG_BUS_WORD4_INDEX = 4U;
constexpr uint32_t DEBUG_BUS_WORD5_INDEX = 5U;
constexpr uint32_t DEBUG_BUS_WORD6_INDEX = 6U;

struct debug_bus_chunk {
    uint32_t word0 = 0U;
    uint32_t word1 = 0U;
    uint32_t word2 = 0U;
    uint32_t word3 = 0U;
    uint32_t word4 = 0U;
    uint32_t word5 = 0U;
    uint32_t word6 = 0U;
    uint32_t word7 = 0U;

    __aicore__ inline uint32_t word(uint32_t index) const
    {
        switch (index) {
            case DEBUG_BUS_WORD0_INDEX:
                return word0;
            case DEBUG_BUS_WORD1_INDEX:
                return word1;
            case DEBUG_BUS_WORD2_INDEX:
                return word2;
            case DEBUG_BUS_WORD3_INDEX:
                return word3;
            case DEBUG_BUS_WORD4_INDEX:
                return word4;
            case DEBUG_BUS_WORD5_INDEX:
                return word5;
            case DEBUG_BUS_WORD6_INDEX:
                return word6;
            default:
                return word7;
        }
    }

    __aicore__ inline uint64_t bits(uint32_t bit_offset, uint32_t bit_count) const
    {
        uint64_t value = 0U;
        uint32_t byte_offset = bit_offset >> bits_per_byte_shift;
        uint32_t byte_count = (bit_count + bits_per_byte_mask) >> bits_per_byte_shift;
        for (uint32_t i = 0; i < byte_count; ++i) {
            uint32_t byte_index = byte_offset + i;
            uint32_t byte_value = (word(byte_index >> bytes_per_word_shift) >>
                                   ((byte_index & bytes_per_word_mask) << bits_per_byte_shift)) &
                                  0xFFU;
            value |= static_cast<uint64_t>(byte_value) << (i << bits_per_byte_shift);
        }
        return (value >> (bit_offset & bits_per_byte_mask)) &
               (bit_count == uint64_bits ? ~0ULL : ((static_cast<uint64_t>(1U) << bit_count) - 1U));
    }
};

template <AscendC::Hardware Hardware>
__aicore__ inline constexpr uint64_t get_debug_bus_loop_steplen()
{
    if constexpr (Hardware == AscendC::Hardware::BIAS || Hardware == AscendC::Hardware::FIXBUF) {
        return DEBUG_BUS_BIAS_FIXBUF_LOOP_STEPLEN;
    } else {
        return DEBUG_BUS_DEFAULT_LOOP_STEPLEN;
    }
}

template <AscendC::Hardware Hardware>
__aicore__ inline constexpr uint32_t get_debug_bus_local_addr_shift()
{
    if constexpr (Hardware == AscendC::Hardware::L1) {
        return DEBUG_BUS_L1_LOCAL_ADDR_SHIFT;
    } else {
        return 0U;
    }
}

__aicore__ inline void tensor_api_debug_bus_write_reg(uint64_t debug_bus_address, uint16_t offset, uint32_t value)
{
#if defined(UT_TEST)
    __asc_aicore::debug_bus_write_reg(debug_bus_address, offset, value);
#else
    dsb((mem_dsb_t)0U);
    st_dev(value, (__gm__ uint32_t*)(debug_bus_address + offset), 0);
    dsb((mem_dsb_t)0U);
#endif
}

__aicore__ inline volatile uint32_t tensor_api_debug_bus_read_reg(uint64_t debug_bus_address, uint16_t offset)
{
#if defined(UT_TEST)
    return __asc_aicore::debug_bus_read_reg(debug_bus_address, offset);
#else
    dsb((mem_dsb_t)0U);
    volatile uint32_t value = ld_dev((__gm__ uint32_t*)(debug_bus_address + offset), 0);
    dsb((mem_dsb_t)0U);
    return value;
#endif
}

__aicore__ inline uint64_t tensor_api_get_debug_bus_addr()
{
#if defined(UT_TEST)
    return __asc_aicore::get_debug_bus_addr_impl();
#else
    auto* block_info = __asc_aicore::get_block_info();
    return block_info == nullptr ? 0U : block_info->debugBusAddr;
#endif
}

template <AscendC::Hardware Hardware>
__aicore__ inline uint32_t get_debug_bus_local_offset(uint64_t local_address)
{
    return static_cast<uint32_t>(local_address >> get_debug_bus_local_addr_shift<Hardware>());
}

template <AscendC::Hardware Hardware>
__aicore__ inline void configure_debug_bus_read(uint64_t debug_bus_address, uint64_t local_address)
{
    __asc_aicore::sync_all();
    tensor_api_debug_bus_write_reg(debug_bus_address, DEBUG_BUS_UNLOCK_OFFSET, DEBUG_BUS_UNLOCK_VALUE);
    tensor_api_debug_bus_write_reg(
        debug_bus_address, DEBUG_BUS_ADDR_LOW_OFFSET, get_debug_bus_local_offset<Hardware>(local_address));
    tensor_api_debug_bus_write_reg(
        debug_bus_address, DEBUG_BUS_MODEL_BASE_OFFSET, get_debug_bus_model_base<Hardware>());
    tensor_api_debug_bus_write_reg(debug_bus_address, DEBUG_BUS_CTRL_OFFSET, DEBUG_BUS_READ_MASK);
}

template <AscendC::Hardware Hardware>
__aicore__ inline void read_debug_bus_data(uint64_t debug_bus_address, debug_bus_chunk& chunk)
{
    chunk.word0 = tensor_api_debug_bus_read_reg(debug_bus_address, DEBUG_BUS_DATA_OFFSET);
    chunk.word1 = tensor_api_debug_bus_read_reg(debug_bus_address, DEBUG_BUS_DATA_OFFSET + DEBUG_BUS_DATA_WORD_STRIDE);
    if constexpr (get_debug_bus_loop_steplen<Hardware>() == DEBUG_BUS_DEFAULT_LOOP_STEPLEN) {
        chunk.word2 =
            tensor_api_debug_bus_read_reg(debug_bus_address, DEBUG_BUS_DATA_OFFSET + 2U * DEBUG_BUS_DATA_WORD_STRIDE);
        chunk.word3 =
            tensor_api_debug_bus_read_reg(debug_bus_address, DEBUG_BUS_DATA_OFFSET + 3U * DEBUG_BUS_DATA_WORD_STRIDE);
        chunk.word4 =
            tensor_api_debug_bus_read_reg(debug_bus_address, DEBUG_BUS_DATA_OFFSET + 4U * DEBUG_BUS_DATA_WORD_STRIDE);
        chunk.word5 =
            tensor_api_debug_bus_read_reg(debug_bus_address, DEBUG_BUS_DATA_OFFSET + 5U * DEBUG_BUS_DATA_WORD_STRIDE);
        chunk.word6 =
            tensor_api_debug_bus_read_reg(debug_bus_address, DEBUG_BUS_DATA_OFFSET + 6U * DEBUG_BUS_DATA_WORD_STRIDE);
        chunk.word7 =
            tensor_api_debug_bus_read_reg(debug_bus_address, DEBUG_BUS_DATA_OFFSET + 7U * DEBUG_BUS_DATA_WORD_STRIDE);
    }
}

template <AscendC::Hardware Hardware>
__aicore__ inline bool read_debug_bus_chunk(uint64_t local_address, debug_bus_chunk& chunk)
{
    uint64_t debug_bus_address = tensor_api_get_debug_bus_addr();
    if (debug_bus_address == 0U) {
        return false;
    }

    configure_debug_bus_read<Hardware>(debug_bus_address, local_address);

    uint32_t debug_status = 0U;
    for (uint32_t counter = 0U; counter <= DEBUG_BUS_MAX_WAIT_COUNT; ++counter) {
        __asc_aicore::ringbuf_wait_rts_sync();
        __asc_aicore::sync_all();
        debug_status = tensor_api_debug_bus_read_reg(debug_bus_address, DEBUG_BUS_BUSY_OFFSET);
        if ((debug_status & DEBUG_BUS_READY_MASK) != 0U) {
            break;
        }
    }
    if ((debug_status & DEBUG_BUS_READY_MASK) == 0U) {
        return false;
    }

    __asc_aicore::ringbuf_wait_rts_sync<DEBUG_BUS_WAIT_CYCLES>();
    read_debug_bus_data<Hardware>(debug_bus_address, chunk);
    __asc_aicore::sync_all();
    return true;
}

template <typename Data>
__aicore__ inline Data debug_value_from_bits(uint64_t bits)
{
    if constexpr (sizeof(Data) == 1U) {
        return __builtin_bit_cast(Data, static_cast<uint8_t>(bits));
    } else if constexpr (sizeof(Data) == 2U) {
        return __builtin_bit_cast(Data, static_cast<uint16_t>(bits));
    } else if constexpr (sizeof(Data) == 4U) {
        return __builtin_bit_cast(Data, static_cast<uint32_t>(bits));
    } else {
        return __builtin_bit_cast(Data, bits);
    }
}

template <typename Data, typename Tensor, AscendC::Hardware Hardware>
struct debug_bus_tensor_reader {
    const Tensor& tensor;
    debug_bus_chunk chunk;
    uint64_t cached_chunk_address = ~0ULL;
    bool read_succeeded = true;

    template <typename Coord>
    __aicore__ inline void emit(print_session& session, const Coord& coord)
    {
        constexpr uint32_t ELEMENT_BITS = is_b4_type<Data> ? b4_element_bits : sizeof(Data) * bits_per_byte;
        constexpr uint64_t CHUNK_BYTES = get_debug_bus_loop_steplen<Hardware>();
        uint64_t element_index = static_cast<uint64_t>(tensor.layout()(coord));
        uint64_t bit_address =
            reinterpret_cast<uint64_t>(tensor.data().get()) * bits_per_byte + element_index * ELEMENT_BITS;
        uint64_t chunk_address = (bit_address >> bits_per_byte_shift) & ~(CHUNK_BYTES - 1U);
        if (chunk_address != cached_chunk_address) {
            read_succeeded = read_debug_bus_chunk<Hardware>(chunk_address, chunk);
            cached_chunk_address = chunk_address;
        }
        if (!read_succeeded) {
            print_fragment(session, (__gm__ const char*)"?  ");
            return;
        }
        uint32_t bit_offset = static_cast<uint32_t>(bit_address - chunk_address * bits_per_byte);
        emit_element_as<Data>(session, debug_value_from_bits<Data>(chunk.bits(bit_offset, ELEMENT_BITS)));
    }
};

__aicore__ inline uint64_t l0c_element_byte_offset(
    int64_t batch, int64_t row, int64_t column, int64_t row_count, int64_t column_count)
{
    constexpr int64_t FRACTAL_ROW = 16;
    constexpr int64_t FRACTAL_COL = 16;
    constexpr int64_t FRACTAL_BYTES = 1024;
    const int64_t row_blocks = (row_count + FRACTAL_ROW - 1) / FRACTAL_ROW;
    const int64_t column_blocks = (column_count + FRACTAL_COL - 1) / FRACTAL_COL;
    const int64_t fractal_index =
        batch * row_blocks * column_blocks + row / FRACTAL_ROW + (column / FRACTAL_COL) * row_blocks;
    const int64_t in_row = row % FRACTAL_ROW;
    const int64_t in_column = column % FRACTAL_COL;
    const int64_t in_fractal_offset =
        128 * (in_row / 2) + 32 * (in_column / 4) + 16 * (in_row % 2) + 4 * (in_column % 4);
    return static_cast<uint64_t>(fractal_index * FRACTAL_BYTES + in_fractal_offset);
}

// Reader dedicated to L0C. It reuses the debug-bus chunk helpers and only replaces the coordinate
// to byte offset mapping, because the L0C result layout differs from the NZ layout used for L1.
template <typename Data, typename Tensor>
struct l0c_debug_bus_tensor_reader {
    const Tensor& tensor;
    debug_bus_chunk chunk;
    uint64_t cached_chunk_address = ~0ULL;
    bool read_succeeded = true;

    // Row-major index over the leading batch axes: ((b0 * n1 + b1) * n2 + b2) ...
    template <typename Coord, size_t... BatchIs>
    __aicore__ inline int64_t batch_index(const Coord& coord, std::index_sequence<BatchIs...>) const
    {
        // Fold from the last batch axis backwards so each leading axis is multiplied by the
        // extent of the axes that follow it: index = (b0 * n1 + b1) * n2 + b2 ...
        return batch_index_impl(coord, std::index_sequence<BatchIs...>{});
    }

    template <typename Coord>
    __aicore__ inline int64_t batch_index_impl(const Coord&, std::index_sequence<>) const
    {
        return 0;
    }

    template <typename Coord, size_t First, size_t... Rest>
    __aicore__ inline int64_t batch_index_impl(const Coord& coord, std::index_sequence<First, Rest...>) const
    {
        const int64_t tail = batch_index_impl(coord, std::index_sequence<Rest...>{});
        const int64_t leading = static_cast<int64_t>(Std::get<First>(coord));
        int64_t trailing_extent = 1;
        ((trailing_extent *= static_cast<int64_t>(size<Rest>(tensor.layout()))), ...);
        return leading * trailing_extent + tail;
    }

    template <typename Coord>
    __aicore__ inline uint64_t bit_address(const Coord& coord) const
    {
        constexpr size_t COORD_RANK = Std::tuple_size_v<Std::remove_cvref_t<Coord>>;
        // A rank-1 L0C tensor has no matrix axes; keep the generic layout index for it.
        if constexpr (COORD_RANK < 2) {
            return reinterpret_cast<uint64_t>(tensor.data().get()) * bits_per_byte +
                   static_cast<uint64_t>(tensor.layout()(coord)) * sizeof(Data) * bits_per_byte;
        } else {
            const auto& layout = tensor.layout();
            // An L0C tensor is either ((row), (column)) or (batch..., ((row), (column))): the
            // matrix is always the last shape element and the leading elements are batch axes.
            // Printing flattens the matrix into one row-major coordinate, so the last coordinate
            // is split back into (row, column) and every leading coordinate is folded into the
            // batch index.
            // The last top-level shape entry holds one matrix axis without batch axes, i.e.
            // (c0, n1) whose nesting depth is 2. With batch axes the matrix stays whole in that
            // entry, i.e. ((m0, m1), (n0, n1)) whose nesting depth is 4. Note nesting_depth is a
            // recursive sum, so comparing it against 2 tells the two cases apart.
            constexpr size_t LAST_AXIS = Tensor::layout_type::rank_size - 1;
            using last_shape_type = Std::remove_cvref_t<decltype(tensor.layout().template shape<LAST_AXIS>())>;
            constexpr bool HAS_BATCH = nesting_depth_v<last_shape_type> > 2;
            int64_t batch = 0;
            int64_t row = 0;
            int64_t column = 0;
            int64_t row_count = 0;
            int64_t column_count = 0;
            if constexpr (HAS_BATCH) {
                batch = batch_index(coord, std::make_index_sequence<COORD_RANK - 1>{});
                const int64_t row_major = static_cast<int64_t>(Std::get<COORD_RANK - 1>(coord));
                row_count = static_cast<int64_t>(size<1, 0>(layout));
                column_count = static_cast<int64_t>(size<1, 1>(layout));
                // The flattened matrix coordinate arrives in the digit order crd2idx_itt expects
                // (the leading axes form the row), so the row is the remainder and the column the
                // quotient.
                row = row_major % row_count;
                column = row_major / row_count;
            } else {
                row = static_cast<int64_t>(Std::get<0>(coord));
                column = static_cast<int64_t>(Std::get<1>(coord));
                row_count = static_cast<int64_t>(size<0>(layout));
                column_count = static_cast<int64_t>(size<1>(layout));
            }
            return reinterpret_cast<uint64_t>(tensor.data().get()) * bits_per_byte +
                   l0c_element_byte_offset(batch, row, column, row_count, column_count) * bits_per_byte;
        }
    }

    template <typename Coord>
    __aicore__ inline void emit(print_session& session, const Coord& coord)
    {
        constexpr uint32_t ELEMENT_BITS = is_b4_type<Data> ? b4_element_bits : sizeof(Data) * bits_per_byte;
        constexpr uint64_t CHUNK_BYTES = get_debug_bus_loop_steplen<AscendC::Hardware::L0C>();
        constexpr size_t COORD_RANK = Std::tuple_size_v<Std::remove_cvref_t<Coord>>;
        const uint64_t element_bit_address = bit_address(coord);
        uint64_t chunk_address = (element_bit_address >> bits_per_byte_shift) & ~(CHUNK_BYTES - 1U);
        if (chunk_address != cached_chunk_address) {
            read_succeeded = read_debug_bus_chunk<AscendC::Hardware::L0C>(chunk_address, chunk);
            cached_chunk_address = chunk_address;
        }
        if (!read_succeeded) {
            print_fragment(session, (__gm__ const char*)"?  ");
            return;
        }
        uint32_t bit_offset = static_cast<uint32_t>(element_bit_address - chunk_address * bits_per_byte);
        emit_element_as<Data>(session, debug_value_from_bits<Data>(chunk.bits(bit_offset, ELEMENT_BITS)));
    }
};

#endif

} // namespace detail
} // namespace te
} // namespace asc

#endif // IMPL_TENSOR_API_UTILS_PRINT_TENSOR_DEBUG_BUS_IMPL_H

#if defined(UNDEF_ASCENDC_TENSOR_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC_PRINT_TENSOR_DEBUG_BUS_IMPL_H)
#undef ASCENDC_TENSOR_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#undef UNDEF_ASCENDC_TENSOR_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC_PRINT_TENSOR_DEBUG_BUS_IMPL_H
#endif
