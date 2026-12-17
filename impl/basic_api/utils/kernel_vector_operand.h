/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*!
 * \file kernel_vector_operand.h
 * \brief
 */
#if !defined(__ASCENDC_INCLUDE_INTERNAL_HEADERS__)
#pragma message("impl/basic_api/utils/kernel_vector_operand.h is an internal header file and must not be used " \
                "directly. Functions or variables defined in this file may be removed in the future. Please "   \
                "use \"#include \"basic_api/kernel_tensor.h\"\" and use public functions or variables defined " \
                "in interface headers files.")
#define __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#define __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_VECTOR_OPERAND_H__
#endif
#ifndef ASCENDC_MODULE_UTILS_VECTOR_OPERAND_H
#define ASCENDC_MODULE_UTILS_VECTOR_OPERAND_H

namespace AscendC {
#if ASCENDC_CPU_DEBUG
inline uint8_t* GetBaseAddrCpu(int8_t logicPos);
#endif
template <typename T, typename Src1T, typename Src2T, typename Src3T, typename Src4T>
struct MrgSortSrcList;
namespace Detail {
namespace VectorOperand {
// Select the existing Config/non-Config overload family in the implementation layer.
#if (__NPU_ARCH__ == 3510) || (__NPU_ARCH__ == 5102) || (__NPU_ARCH__ == 5162) || (__NPU_ARCH__ == 9201) || \
    (__NPU_ARCH__ == 9202)
constexpr bool HAS_CONFIG = true;
#else
constexpr bool HAS_CONFIG = false;
#endif

struct DefaultType {};
template <typename T>
struct Identity {
    using Type = T;
};

template <typename T>
struct Traits {
    using Element = void;
    static constexpr bool isPointer = false;
    static constexpr bool isOperand = false;
};

template <typename T>
struct Traits<LocalTensor<T>> {
    using Element = T;
    static constexpr bool isPointer = false;
    static constexpr bool isOperand = true;
};

template <typename T>
struct Traits<__ubuf__ T*> {
    using Element = T;
    static constexpr bool isPointer = true;
    static constexpr bool isOperand = true;
};

template <typename T, unsigned long long N>
struct Traits<__ubuf__ T[N]> {
    using Element = T;
    static constexpr bool isPointer = true;
    static constexpr bool isOperand = true;
};

template <typename Explicit, typename Operand>
struct Resolve {
    using Type = Explicit;
};

template <typename Operand>
struct Resolve<DefaultType, Operand> {
    using Type = typename Traits<Operand>::Element;
};

template <typename Explicit, typename Operand>
using ElementT = typename Resolve<Explicit, Operand>::Type;

template <typename... Operands>
constexpr __aicore__ bool HasPointer()
{
    return (Traits<Operands>::isPointer || ...);
}

template <typename... Operands>
constexpr __aicore__ bool AllOperands()
{
    return (Traits<Operands>::isOperand && ...);
}

template <typename Operand>
using Primitive = PrimT<typename Traits<Operand>::Element>;

template <typename A, typename B>
constexpr __aicore__ bool SameElement()
{
    return Std::is_same<Primitive<A>, Primitive<B>>::value;
}

template <typename Operand, typename Count>
__aicore__ inline bool FitsCount(Operand operand, Count count)
{
    if constexpr (Traits<Operand>::isPointer) {
        return true; // Capacity is a caller precondition for a raw pointer.
    } else {
        return count <= operand.GetSize();
    }
}

template <typename Expected, typename Operand>
constexpr __aicore__ bool Matches()
{
    if constexpr (!Traits<Operand>::isOperand || Std::is_same<Expected, void>::value) {
        return false;
    } else {
        return Std::is_same<
            PrimT<Std::remove_const_t<Expected>>, PrimT<Std::remove_const_t<typename Traits<Operand>::Element>>>::value;
    }
}

template <typename Operand>
constexpr __aicore__ bool IsWritable()
{
    return Traits<Operand>::isOperand && !Std::is_const<typename Traits<Operand>::Element>::value;
}

template <typename First, typename... Rest>
struct FirstOf {
    using Type = First;
};

template <typename Explicit, typename Dst, typename... Srcs>
constexpr __aicore__ bool SameType()
{
    using Elem = ElementT<Explicit, Dst>;
    return HasPointer<Dst, Srcs...>() && Matches<Elem, Dst>() && IsWritable<Dst>() && (Matches<Elem, Srcs>() && ...);
}

template <typename Explicit, typename Dst0, typename Dst1, typename... Srcs>
constexpr __aicore__ bool SameTypeOut2()
{
    using Elem = ElementT<Explicit, Dst0>;
    return HasPointer<Dst0, Dst1, Srcs...>() && Matches<Elem, Dst0>() && IsWritable<Dst0>() && Matches<Elem, Dst1>() &&
           IsWritable<Dst1>() && (Matches<Elem, Srcs>() && ...);
}

template <typename Explicit, typename... Srcs>
constexpr __aicore__ bool SameTypeReadOnly()
{
    using Elem = ElementT<Explicit, typename FirstOf<Srcs...>::Type>;
    return HasPointer<Srcs...>() && (Matches<Elem, Srcs>() && ...);
}

template <typename ExplicitDst, typename ExplicitSrc, typename Dst, typename Src0, typename... Srcs>
constexpr __aicore__ bool MixedType()
{
    using DstElem = ElementT<ExplicitDst, Dst>;
    using SrcElem = ElementT<ExplicitSrc, Src0>;
    return HasPointer<Dst, Src0, Srcs...>() && Matches<DstElem, Dst>() && IsWritable<Dst>() &&
           Matches<SrcElem, Src0>() && (Matches<SrcElem, Srcs>() && ...);
}

template <typename Explicit, typename ScalarT, typename Dst, typename... Srcs>
constexpr __aicore__ bool ScalarType()
{
    if constexpr (!SameType<Explicit, Dst, Srcs...>()) {
        return false;
    } else {
        using Elem = ElementT<Explicit, Dst>;
        return Std::is_same<PrimT<Elem>, ScalarT>::value;
    }
}

template <typename Explicit, typename Dst, typename Src, typename ExtraT, typename ExtraOp, bool ExtraWritable = false>
constexpr __aicore__ bool SameWithExtra()
{
    using Elem = ElementT<Explicit, Dst>;
    using ExtraElem = ElementT<ExtraT, ExtraOp>;
    return HasPointer<Dst, Src, ExtraOp>() && Matches<Elem, Dst>() && IsWritable<Dst>() && Matches<Elem, Src>() &&
           Matches<ExtraElem, ExtraOp>() && (!ExtraWritable || IsWritable<ExtraOp>());
}

template <typename Explicit, typename Dst, typename Src, typename Idx, typename Tmp>
constexpr __aicore__ bool SortType()
{
    using Elem = ElementT<Explicit, Dst>;
    return HasPointer<Dst, Src, Idx, Tmp>() && Matches<Elem, Dst>() && IsWritable<Dst>() && Matches<Elem, Src>() &&
           Matches<uint32_t, Idx>() && Matches<Elem, Tmp>() && IsWritable<Tmp>();
}

template <typename ExplicitDst, typename ExplicitSrc, typename Dst, typename Src>
constexpr __aicore__ bool DistinctMixedType()
{
    if constexpr (!MixedType<ExplicitDst, ExplicitSrc, Dst, Src>()) {
        return false;
    } else {
        using DstElem = ElementT<ExplicitDst, Dst>;
        using SrcElem = ElementT<ExplicitSrc, Src>;
        return !Std::is_same<ExplicitSrc, DefaultType>::value ||
               !Std::is_same<PrimT<Std::remove_const_t<DstElem>>, PrimT<Std::remove_const_t<SrcElem>>>::value;
    }
}

#if defined(ASCENDC_DEBUG) || defined(ASCENDC_CPU_DEBUG) || defined(__MSTX_DFX_REPORT__)
// Diagnostic paths share the existing Tensor checks and MSTX reporting. Raw pointers
// carry no allocation length: only the remaining physical UB range is known here.
// Mixed LocalTensor operands retain their own position, allocation bounds and offsets.
template <typename T, typename U>
__aicore__ inline LocalTensor<T> ToDebugTensor(const LocalTensor<U>& value)
{
    if constexpr (Std::is_same<T, U>::value) {
        return value;
    } else {
        return value.template ReinterpretCast<T>();
    }
}

template <typename T, typename U>
__aicore__ inline LocalTensor<T> ToDebugTensor(__ubuf__ U* value)
{
    TBuffAddr address{};
    address.logicPos = static_cast<uint8_t>(TPosition::VECCALC);
    uint64_t offset = reinterpret_cast<uint64_t>(value);
#if ASCENDC_CPU_DEBUG
    const uint64_t base = reinterpret_cast<uint64_t>(GetBaseAddrCpu(static_cast<int8_t>(TPosition::VECCALC)));
    ASCENDC_DEBUG_ASSERT(
        (offset >= base && offset - base < TOTAL_UB_SIZE),
        KERNEL_LOG_INTERNAL(KERNEL_ERROR, "VECTOR pointer is outside the simulated UB address range."));
    offset -= base;
    address.absAddr = reinterpret_cast<uint8_t*>(const_cast<Std::remove_const_t<U>*>(value));
#endif
    address.bufferAddr = static_cast<uint32_t>(offset);
    address.dataLen = offset < TOTAL_UB_SIZE ? TOTAL_UB_SIZE - static_cast<uint32_t>(offset) : 0;
    LocalTensor<T> tensor;
    tensor.SetAddr(address);
    return tensor;
}

template <typename Operand>
__aicore__ inline auto ToDebugOperand(const Operand& value)
{
    if constexpr (Traits<Operand>::isOperand) {
        return ToDebugTensor<Std::remove_const_t<Primitive<Operand>>>(value);
    } else {
        return value;
    }
}
#endif

template <typename Operand>
__aicore__ inline auto Offset(const Operand& value, uint32_t offset)
{
    if constexpr (Traits<Operand>::isPointer) {
        return value + offset;
    } else {
        return value[offset];
    }
}
} // namespace VectorOperand

using VecDefault = VectorOperand::DefaultType;

template <typename Operand>
using VecElement = Std::remove_const_t<typename VectorOperand::Traits<Operand>::Element>;

template <bool Cond>
using EnableVecIf = typename Std::enable_if<Cond, int>::type;

template <typename T, typename Dst, typename... Srcs>
using EnableVecSame = EnableVecIf<VectorOperand::SameType<T, Dst, Srcs...>()>;

template <bool HasConfig, typename T, typename Dst, typename... Srcs>
using EnableVecSameCfg =
    EnableVecIf<(VectorOperand::HAS_CONFIG == HasConfig) && VectorOperand::SameType<T, Dst, Srcs...>()>;

template <typename T, typename Dst0, typename Dst1, typename... Srcs>
using EnableVecSameOut2 = EnableVecIf<VectorOperand::SameTypeOut2<T, Dst0, Dst1, Srcs...>()>;

template <typename T, typename... Srcs>
using EnableVecReadOnly = EnableVecIf<VectorOperand::SameTypeReadOnly<T, Srcs...>()>;

template <typename DstT, typename SrcT, typename Dst, typename Src0, typename... Srcs>
using EnableVecMixed = EnableVecIf<VectorOperand::MixedType<DstT, SrcT, Dst, Src0, Srcs...>()>;

template <typename DstT, typename SrcT, typename Dst, typename Src0, typename... Srcs>
using EnableVecExplicitMixed =
    EnableVecIf<VectorOperand::MixedType<DstT, SrcT, Dst, Src0, Srcs...>() && !Std::is_same<DstT, VecDefault>::value>;

template <typename DstT, typename SrcT, typename Dst, typename Src>
using EnableVecDistinctMixed = EnableVecIf<VectorOperand::DistinctMixedType<DstT, SrcT, Dst, Src>()>;

template <typename T, typename ScalarT, typename Dst, typename... Srcs>
using EnableVecScalar = EnableVecIf<VectorOperand::ScalarType<T, ScalarT, Dst, Srcs...>()>;

template <typename T, typename Dst, typename Src, typename ExtraT, typename ExtraOp, bool ExtraWritable = false>
using EnableVecExtra = EnableVecIf<VectorOperand::SameWithExtra<T, Dst, Src, ExtraT, ExtraOp, ExtraWritable>()>;

template <typename T, typename Dst, typename Src, typename Idx, typename Tmp>
using EnableVecSort = EnableVecIf<VectorOperand::SortType<T, Dst, Src, Idx, Tmp>()>;

template <typename Explicit, typename Dst, typename SrcList>
struct MrgSortMatcher {
    static constexpr bool value = false;
};

template <
    typename Explicit, typename Dst, typename ListT, typename Src1T, typename Src2T, typename Src3T, typename Src4T>
struct MrgSortMatcher<Explicit, Dst, MrgSortSrcList<ListT, Src1T, Src2T, Src3T, Src4T>> {
    static constexpr __aicore__ bool Check()
    {
        if constexpr (!VectorOperand::SameType<Explicit, Dst, Src1T, Src2T, Src3T, Src4T>()) {
            return false;
        } else {
            return Std::is_same<
                PrimT<VectorOperand::ElementT<Explicit, Dst>>, PrimT<Std::remove_const_t<ListT>>>::value;
        }
    }

    static constexpr bool value = Check();
};

template <typename T, typename Dst, typename SrcList>
using EnableMrgSort = EnableVecIf<MrgSortMatcher<T, Dst, SrcList>::value>;

template <typename T>
__aicore__ inline __ubuf__ T* GetUnderlyingPtr(__ubuf__ T* value)
{
    return value;
}

template <typename T>
__aicore__ inline __ubuf__ PrimT<T>* GetUnderlyingPtr(const LocalTensor<T>& value)
{
    return (__ubuf__ PrimT<T>*)value.GetPhyAddr();
}
} // namespace Detail
} // namespace AscendC
#endif // ASCENDC_MODULE_UTILS_VECTOR_OPERAND_H

#if defined(__UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_VECTOR_OPERAND_H__)
#undef __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#undef __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_VECTOR_OPERAND_H__
#endif
