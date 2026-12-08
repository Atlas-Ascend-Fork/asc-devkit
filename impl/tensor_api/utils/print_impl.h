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
    "impl/tensor_api/utils/print_impl.h is an internal header file and must not be used directly. Functions or variables defined in this file may be removed in the future. Please use "#include "tensor_api/utils/print.h"" and use public functions or variables defined in interface headers files."
#define ASCENDC_TENSOR_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#define UNDEF_ASCENDC_TENSOR_API_INCLUDE_COMPILER_INTERNAL_HEADERS_IMPL_TENSOR_API_UTILS_PRINT_IMPL_H
#endif

/*!
 * \file print_impl.h
 * \brief Tensor API debug print helpers implementation.
 */
#ifndef IMPL_TENSOR_API_UTILS_PRINT_IMPL_H
#define IMPL_TENSOR_API_UTILS_PRINT_IMPL_H

#include "impl/tensor_api/utils/print_value_impl.h"
#include "impl/tensor_api/utils/print_tensor_debug_bus_impl.h"

namespace asc {
namespace te {
namespace detail {

// Re-encodes a row-major flat index into the digit order crd2idx_itt applies to a bare integer.
// Declared up front because print_layout, which is defined before the implementation, uses it.
template <typename Shape>
__aicore__ inline int encode_coord_index(const Shape& shape, int row_major);

template <typename Data, typename Tensor>
struct addressable_tensor_reader {
    const Tensor& tensor;

    template <typename Coord>
    __aicore__ inline void emit(print_session& session, const Coord& coord)
    {
        emit_element_as<Data>(session, tensor[coord]);
    }
};

template <typename T>
__aicore__ inline void emit_layout_table(print_session& session, const T& layout)
{
    static_assert(is_layout_v<T>, "print_layout expects a Tensor API layout.");
    static_assert(Std::remove_cvref_t<T>::rank_size == 2, "print_layout only supports rank-2 layouts.");

    int idx_width = num_digits(static_cast<long long>(cosize(layout))) + 2;
    emit_value(session, layout);
    print_fragment(session, (__gm__ const char*)"\n");

    print_fragment(session, (__gm__ const char*)"    ");
    for (int n = 0; n < static_cast<int>(size<1>(layout)); ++n) {
        print_fragment(session, (__gm__ const char*)"  ");
        emit_padded_int(session, n, idx_width - 2);
        print_fragment(session, (__gm__ const char*)" ");
    }
    print_fragment(session, (__gm__ const char*)"\n");

    for (int m = 0; m < static_cast<int>(size<0>(layout)); ++m) {
        print_fragment(session, (__gm__ const char*)"    ");
        for (int n = 0; n < static_cast<int>(size<1>(layout)); ++n) {
            print_fragment(session, (__gm__ const char*)"+");
            for (int i = 0; i < idx_width; ++i) {
                print_fragment(session, (__gm__ const char*)"-");
            }
        }
        print_fragment(session, (__gm__ const char*)"+\n");

        emit_padded_int(session, m, 2);
        print_fragment(session, (__gm__ const char*)"  ");
        for (int n = 0; n < static_cast<int>(size<1>(layout)); ++n) {
            print_fragment(session, (__gm__ const char*)"| ");
            emit_padded_int(
                session,
                static_cast<long long>(layout(make_coord(
                    encode_coord_index(layout.template shape<0>(), m),
                    encode_coord_index(layout.template shape<1>(), n)))),
                idx_width - 2);
            print_fragment(session, (__gm__ const char*)" ");
        }
        print_fragment(session, (__gm__ const char*)"|\n");
    }

    print_fragment(session, (__gm__ const char*)"    ");
    for (int n = 0; n < static_cast<int>(size<1>(layout)); ++n) {
        print_fragment(session, (__gm__ const char*)"+");
        for (int i = 0; i < idx_width; ++i) {
            print_fragment(session, (__gm__ const char*)"-");
        }
    }
    print_fragment(session, (__gm__ const char*)"+\n");
}

__aicore__ inline void emit_tensor_separator(print_session& session, int width, __gm__ const char* separator)
{
    for (int i = 0; i < width; ++i) {
        print_fragment(session, separator);
    }
    print_fragment(session, (__gm__ const char*)"\n");
}

// A print layout has at most four top-level entries and each entry nests a small number of axes,
// so a fixed-size buffer holds every leaf extent without dynamic allocation.
constexpr int PRINT_MAX_LEAVES = 16;

// Collects the extents of all leaf axes in shape order, e.g. ((m0, m1), (n0, n1)) fills
// [m0, m1, n0, n1].
template <typename Shape, size_t... Is>
__aicore__ inline void collect_leaf_extents_impl(const Shape& shape, int* out, int& count, Std::index_sequence<Is...>);

template <typename Shape>
__aicore__ inline void collect_leaf_extents(const Shape& shape, int* out, int& count)
{
    if constexpr (Std::is_tuple_v<Shape>) {
        collect_leaf_extents_impl(shape, out, count, Std::make_index_sequence<Std::tuple_size_v<Shape>>{});
    } else {
        out[count++] = static_cast<int>(shape);
    }
}

template <typename Shape, size_t... Is>
__aicore__ inline void collect_leaf_extents_impl(const Shape& shape, int* out, int& count, Std::index_sequence<Is...>)
{
    (collect_leaf_extents(Std::get<Is>(shape), out, count), ...);
}

// Assembles per-leaf digits in the order crd2idx_itt expects: the first shape entry occupies the
// low digits and later entries the high ones. Returns the encoded index and the number of leaves
// consumed so the caller can continue with the remaining entries.
struct coord_encode_result {
    int index;
    int leaves;
};

template <typename Shape>
__aicore__ inline coord_encode_result assemble_coord(const Shape& shape, const int* digits, int pos);

template <typename Shape, size_t I, size_t... Is>
__aicore__ inline coord_encode_result assemble_coord_impl(
    const Shape& shape, const int* digits, int pos, Std::index_sequence<I, Is...>);

template <typename Shape, size_t I, size_t... Is>
__aicore__ inline coord_encode_result assemble_coord_impl(
    const Shape& shape, const int* digits, int pos, Std::index_sequence<I, Is...>)
{
    const auto first = assemble_coord(Std::get<I>(shape), digits, pos);
    if constexpr (sizeof...(Is) == 0) {
        return first;
    } else {
        const auto rest = assemble_coord_impl(shape, digits, pos + first.leaves, Std::index_sequence<Is...>{});
        const int scale = static_cast<int>(product{}(Std::get<I>(shape)));
        return {first.index + scale * rest.index, first.leaves + rest.leaves};
    }
}

template <typename Shape>
__aicore__ inline coord_encode_result assemble_coord(const Shape& shape, const int* digits, int pos)
{
    if constexpr (Std::is_tuple_v<Shape>) {
        return assemble_coord_impl(shape, digits, pos, Std::make_index_sequence<Std::tuple_size_v<Shape>>{});
    } else {
        return {digits[pos], 1};
    }
}

// Re-encodes a row-major flat index into the digit order crd2idx_itt applies to a bare integer.
// crd2idx_itt gives the first shape entry the low digits, while the print traversal walks the
// leaves in row-major order with the last one varying fastest, so the two orders differ whenever a
// shape entry nests more than one axis. The conversion follows the shape nesting only and is the
// exact inverse of crd2idx_itt, so it applies to any nesting depth and any layout pattern.
template <typename Shape>
__aicore__ inline int encode_coord_index(const Shape& shape, int row_major)
{
    // A single-direction entry such as (c0, n1) already has its first leaf in the low digits, so
    // crd2idx_itt decodes it in row-major order. A whole matrix entry such as ((m0, m1), (n0, n1))
    // nests both directions, and there the leaf order has to be re-encoded.
    if constexpr (!Std::is_tuple_v<Shape> || nesting_depth_v<Shape> <= 2) {
        return row_major;
    } else {
        int extents[PRINT_MAX_LEAVES] = {};
        int digits[PRINT_MAX_LEAVES] = {};
        int count = 0;
        collect_leaf_extents(shape, extents, count);
        // Row-major: the first leaf carries the highest weight, i.e. the product of all the
        // extents that follow it, and the last leaf varies fastest.
        for (int i = 0; i < count; ++i) {
            int weight = 1;
            for (int j = i + 1; j < count; ++j) {
                weight *= extents[j];
            }
            digits[i] = (row_major / weight) % extents[i];
        }
        return assemble_coord(shape, digits, 0).index;
    }
}

// Splits a row-major flat index of a whole matrix entry into (row, column). This is the decoding
// side of encode_coord_index: the leading axes of the entry form the row and the trailing ones the
// column, both in row-major order within their own extent.
template <typename Shape>
__aicore__ inline int coord_row_count(const Shape& shape)
{
    if constexpr (Std::is_tuple_v<Shape> && Std::tuple_size_v<Shape> > 1) {
        return static_cast<int>(product{}(Std::get<0>(shape)));
    } else {
        return 1;
    }
}

template <typename Reader, typename T>
__aicore__ inline void emit_rank_one_tensor(print_session& session, const T& tensor, Reader& reader)
{
    for (int m = 0; m < static_cast<int>(size<0>(tensor.layout())); ++m) {
        reader.emit(session, make_coord(m));
        print_fragment(session, (__gm__ const char*)"\n");
    }
}

template <typename Reader, typename T>
__aicore__ inline void emit_rank_two_tensor(print_session& session, const T& tensor, Reader& reader)
{
    for (int m = 0; m < static_cast<int>(size<0>(tensor.layout())); ++m) {
        for (int n = 0; n < static_cast<int>(size<1>(tensor.layout())); ++n) {
            reader.emit(
                session, make_coord(
                             encode_coord_index(tensor.layout().template shape<0>(), m),
                             encode_coord_index(tensor.layout().template shape<1>(), n)));
        }
        print_fragment(session, (__gm__ const char*)"\n");
    }
}

template <typename Reader, typename T>
__aicore__ inline void emit_rank_three_plane(print_session& session, const T& tensor, Reader& reader, int k)
{
    for (int m = 0; m < static_cast<int>(size<0>(tensor.layout())); ++m) {
        for (int n = 0; n < static_cast<int>(size<1>(tensor.layout())); ++n) {
            reader.emit(
                session, make_coord(
                             encode_coord_index(tensor.layout().template shape<0>(), m),
                             encode_coord_index(tensor.layout().template shape<1>(), n), k));
        }
        print_fragment(session, (__gm__ const char*)"\n");
    }
}

template <typename Reader, typename T>
__aicore__ inline void emit_rank_three_tensor(print_session& session, const T& tensor, Reader& reader)
{
    int separator_width = 5 * static_cast<int>(size<1>(tensor.layout()));
    for (int k = 0; k < static_cast<int>(size<2>(tensor.layout())); ++k) {
        if (k != 0) {
            emit_tensor_separator(session, separator_width, (__gm__ const char*)"-");
        }
        emit_rank_three_plane(session, tensor, reader, k);
    }
}

template <typename Reader, typename T>
__aicore__ inline void emit_rank_four_plane(print_session& session, const T& tensor, Reader& reader, int k, int p)
{
    for (int m = 0; m < static_cast<int>(size<0>(tensor.layout())); ++m) {
        for (int n = 0; n < static_cast<int>(size<1>(tensor.layout())); ++n) {
            reader.emit(
                session, make_coord(
                             encode_coord_index(tensor.layout().template shape<0>(), m),
                             encode_coord_index(tensor.layout().template shape<1>(), n), k, p));
        }
        print_fragment(session, (__gm__ const char*)"\n");
    }
}

template <typename Reader, typename T>
__aicore__ inline void emit_rank_four_tensor(print_session& session, const T& tensor, Reader& reader)
{
    int separator_width = 5 * static_cast<int>(size<1>(tensor.layout()));
    for (int p = 0; p < static_cast<int>(size<3>(tensor.layout())); ++p) {
        if (p != 0) {
            emit_tensor_separator(session, separator_width, (__gm__ const char*)"=");
        }
        for (int k = 0; k < static_cast<int>(size<2>(tensor.layout())); ++k) {
            if (k != 0) {
                emit_tensor_separator(session, separator_width, (__gm__ const char*)"-");
            }
            emit_rank_four_plane(session, tensor, reader, k, p);
        }
    }
}

template <typename Location>
__aicore__ inline void emit_unsupported_tensor_location(print_session& session)
{
    print_fragment(session, (__gm__ const char*)"[print_tensor] tensor elements cannot be printed from ");
    if constexpr (Std::is_same_v<Location, location::l1>) {
        print_fragment(session, (__gm__ const char*)"L1 (__cbuf__)");
    } else if constexpr (Std::is_same_v<Location, location::l0a>) {
        print_fragment(session, (__gm__ const char*)"L0A (__ca__)");
    } else if constexpr (Std::is_same_v<Location, location::l0b>) {
        print_fragment(session, (__gm__ const char*)"L0B (__cb__)");
    } else if constexpr (Std::is_same_v<Location, location::l0c>) {
        print_fragment(session, (__gm__ const char*)"L0C (__cc__)");
    } else if constexpr (Std::is_same_v<Location, location::l0scalea>) {
        print_fragment(session, (__gm__ const char*)"L0ScaleA");
    } else if constexpr (Std::is_same_v<Location, location::l0scaleb>) {
        print_fragment(session, (__gm__ const char*)"L0ScaleB");
    } else if constexpr (Std::is_same_v<Location, location::bias>) {
        print_fragment(session, (__gm__ const char*)"BiasTable (__biasbuf__)");
    } else if constexpr (Std::is_same_v<Location, location::fixbuf>) {
        print_fragment(session, (__gm__ const char*)"FixBuf (__fbuf__)");
    } else if constexpr (Std::is_same_v<Location, location::ssbuf>) {
        print_fragment(session, (__gm__ const char*)"SSBuf (__ssbuf__)");
    } else if constexpr (Std::is_same_v<Location, Std::ignore_t>) {
        print_fragment(session, (__gm__ const char*)"ordinary local memory");
    } else {
        print_fragment(session, (__gm__ const char*)"this memory location");
    }
#if defined(__DAV_CUBE__) && (__NPU_ARCH__ == 3510 || __NPU_ARCH__ == 9201)
    print_fragment(session, (__gm__ const char*)"; only GM, UB, L1, L0C, and BiasTable are supported.\n");
#else
    print_fragment(session, (__gm__ const char*)"; only GM and UB are supported.\n");
#endif
}

template <typename Reader, typename T>
__aicore__ inline void emit_tensor_with_reader(print_session& session, const T& tensor, Reader& reader)
{
    using layout_type = typename Std::remove_cvref_t<T>::layout_type;
    if constexpr (layout_type::rank_size == 1) {
        emit_rank_one_tensor(session, tensor, reader);
    } else if constexpr (layout_type::rank_size == 2) {
        emit_rank_two_tensor(session, tensor, reader);
    } else if constexpr (layout_type::rank_size == 3) {
        emit_rank_three_tensor(session, tensor, reader);
    } else if constexpr (layout_type::rank_size == 4) {
        emit_rank_four_tensor(session, tensor, reader);
    }
}

template <typename Data, typename T>
__aicore__ inline void emit_addressable_tensor_content(print_session& session, const T& tensor)
{
    addressable_tensor_reader<Data, T> reader{tensor};
    emit_tensor_with_reader(session, tensor, reader);
}

#if defined(__DAV_CUBE__) && (__NPU_ARCH__ == 3510 || __NPU_ARCH__ == 9201)
template <typename Data, AscendC::Hardware Hardware, typename T>
__aicore__ inline void emit_debug_bus_tensor_content(print_session& session, const T& tensor)
{
    debug_bus_tensor_reader<Data, T, Hardware> reader{tensor};
    emit_tensor_with_reader(session, tensor, reader);
}

// L0C has its own result layout, so it uses a dedicated reader instead of the generic one above.
template <typename Data, typename T>
__aicore__ inline void emit_l0c_tensor_content(print_session& session, const T& tensor)
{
    l0c_debug_bus_tensor_reader<Data, T> reader{tensor};
    emit_tensor_with_reader(session, tensor, reader);
}
#endif

template <typename T>
__aicore__ inline void emit_tensor_content(print_session& session, const T& tensor, bool print_type)
{
    static_assert(is_attr_tensor_v<T>, "print_tensor expects a Tensor API tensor created by make_tensor.");
    using tensor_type = Std::remove_cvref_t<T>;
    using layout_type = typename tensor_type::layout_type;
    using element_type = typename tensor_type::element_type;
    using data_type = get_attribute_element_type<element_type*>;
    using tensor_location = get_mem_location<tensor_type>;
    static_assert(
        layout_type::rank_size >= 1 && layout_type::rank_size <= 4, "print_tensor only supports rank 1 to 4 tensors.");

    if (print_type) {
        emit_value(session, tensor);
        print_fragment(session, (__gm__ const char*)":\n");
    }
    if constexpr (Std::is_same_v<tensor_location, location::gm> || Std::is_same_v<tensor_location, location::ub>) {
        emit_addressable_tensor_content<data_type>(session, tensor);
#if defined(__DAV_CUBE__) && (__NPU_ARCH__ == 3510 || __NPU_ARCH__ == 9201)
    } else if constexpr (Std::is_same_v<tensor_location, location::l1>) {
        emit_debug_bus_tensor_content<data_type, AscendC::Hardware::L1>(session, tensor);
    } else if constexpr (Std::is_same_v<tensor_location, location::l0c>) {
        emit_l0c_tensor_content<data_type>(session, tensor);
    } else if constexpr (Std::is_same_v<tensor_location, location::bias>) {
        emit_debug_bus_tensor_content<data_type, AscendC::Hardware::BIAS>(session, tensor);
#endif
    } else {
        emit_unsupported_tensor_location<tensor_location>(session);
    }
}

} // namespace detail

__aicore__ inline void print(__gm__ const char* fmt) { detail::print_format(fmt); }

template <typename Arg0, typename... Args>
__aicore__ inline void print(__gm__ const char* fmt, Arg0&& arg0, Args&&... args)
{
    detail::print_format(fmt, static_cast<Arg0&&>(arg0), static_cast<Args&&>(args)...);
}

template <typename Value, typename Std::enable_if_t<!detail::is_print_string_v<Value>, int>>
__aicore__ inline void print(const Value& value)
{
#if !(defined(ASCENDC_DUMP) && (ASCENDC_DUMP == 0))
    detail::print_session session;
    detail::emit_value(session, value);
    detail::print_fragment(session, (__gm__ const char*)"\n");
#else
    (void)value;
#endif
}

template <typename Layout>
__aicore__ inline void print_layout(const Layout& layout)
{
#if !(defined(ASCENDC_DUMP) && (ASCENDC_DUMP == 0))
    detail::print_session session;
    detail::emit_layout_table(session, layout);
#else
    (void)layout;
#endif
}

template <typename Tensor>
__aicore__ inline void print_tensor(const Tensor& tensor, bool print_type)
{
#if !(defined(ASCENDC_DUMP) && (ASCENDC_DUMP == 0))
    detail::print_session session;
    detail::emit_tensor_content(session, tensor, print_type);
#else
    (void)tensor;
    (void)print_type;
#endif
}

} // namespace te
} // namespace asc

#endif // IMPL_TENSOR_API_UTILS_PRINT_IMPL_H

#if defined(UNDEF_ASCENDC_TENSOR_API_INCLUDE_COMPILER_INTERNAL_HEADERS_IMPL_TENSOR_API_UTILS_PRINT_IMPL_H)
#undef ASCENDC_TENSOR_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#undef UNDEF_ASCENDC_TENSOR_API_INCLUDE_COMPILER_INTERNAL_HEADERS_IMPL_TENSOR_API_UTILS_PRINT_IMPL_H
#endif
