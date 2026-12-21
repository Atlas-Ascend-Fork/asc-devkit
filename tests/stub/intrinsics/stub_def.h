/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef TESTS_STUB_INTRINSICS_STUB_DEF_H
#define TESTS_STUB_INTRINSICS_STUB_DEF_H

#include <array>
#include <cstdint>
#include <cstring>

#define __aicore__
#define __host__
#define __host_aicore__
#define __gm__
#define __ubuf__
#define __cbuf__
#define __ca__
#define __cb__
#define __cc__
#define __biasbuf__
#define __fbuf__
#define __ssbuf__
#define ASCENDC_HOST_AICORE

#define __simd_callee__

#ifndef ASC_LLT_HEADER_CHECK
using half = _Float16;
#endif
struct bfloat16_t {
    float ToFloat() const
    {
#if defined(ASC_LLT_REG_RUNTIME) && __NPU_ARCH__ == 2201
        if ((bits & 0x7fffU) == 0x7fffU) {
            const uint32_t raw = (uint32_t(bits) << 16) | 0xffff;
            float result;
            std::memcpy(&result, &raw, sizeof(result));
            return result;
        }
#endif
        return static_cast<float>(*this);
    }
    union {
        uint16_t bits;
        uint16_t val;
    };
#if defined(ASC_LLT_REG_RUNTIME) && __NPU_ARCH__ == 2201
    bfloat16_t& operator+=(bfloat16_t rhs)
    {
        if ((bits & 0x7fffU) == 0x7f80 || (rhs.bits & 0x7fffU) == 0x7f80) {
            bits = 0x7c00;
        } else {
            *this = ToFloat() + rhs.ToFloat();
        }
        return *this;
    }
#endif
    bfloat16_t& operator-=(bfloat16_t rhs) { return *this = ToFloat() - rhs.ToFloat(); }
    bfloat16_t() = default;
    bfloat16_t(float value)
    {
        uint32_t word;
        std::memcpy(&word, &value, sizeof(word));
        bits = static_cast<uint16_t>(word >> 16U);
#ifdef ASC_LLT_SIMT_CAST
        if ((word & 0x7fffffffU) > 0x7f800000U) {
            bits |= 0x40U;
        } else {
            bits = static_cast<uint16_t>((word + 0x7fffU + (bits & 1U)) >> 16U);
        }
#endif
    }
    operator float() const
    {
        uint32_t word = static_cast<uint32_t>(bits) << 16U;
        float value;
        std::memcpy(&value, &word, sizeof(value));
        return value;
    }
};

#include "../simt/fp8_scalar.h"
struct fp8_e4m3fn_t {
    union {
        uint8_t bits;
        uint8_t val;
    };
#ifdef ASC_LLT_REG_RUNTIME
    explicit fp8_e4m3fn_t(float value) : bits(simt_host::Fp8<3>(value).bits) {}
    float ToFloat() const
    {
        simt_host::Fp8<3> value;
        value.bits = bits;
        return static_cast<float>(value);
    }
    explicit operator float() const { return ToFloat(); }
#endif
    fp8_e4m3fn_t() = default;
    explicit fp8_e4m3fn_t(int value) : bits(static_cast<uint8_t>(value)) {}
    bool operator==(const fp8_e4m3fn_t& other) const { return bits == other.bits; }
};
struct fp8_e5m2_t {
    union {
        uint8_t bits;
        uint8_t val;
    };
#ifdef ASC_LLT_REG_RUNTIME
    explicit fp8_e5m2_t(float value) : bits(simt_host::Fp8<2>(value).bits) {}
    float ToFloat() const
    {
        simt_host::Fp8<2> value;
        value.bits = bits;
        return static_cast<float>(value);
    }
    explicit operator float() const { return ToFloat(); }
#endif
    fp8_e5m2_t() = default;
    explicit fp8_e5m2_t(int value) : bits(static_cast<uint8_t>(value)) {}
    bool operator==(const fp8_e5m2_t& other) const { return bits == other.bits; }
};
struct fp8_e6m2_t {
    uint8_t bits;
    fp8_e6m2_t() = default;
    explicit fp8_e6m2_t(int value) : bits(static_cast<uint8_t>(value)) {}
    bool operator==(const fp8_e6m2_t& other) const { return bits == other.bits; }
};
struct fp8_e8m0_t {
    uint8_t bits;
    fp8_e8m0_t() = default;
    fp8_e8m0_t(int value) : bits(static_cast<uint8_t>(value)) {}
    bool operator==(const fp8_e8m0_t& other) const { return bits == other.bits; }
};
struct fp4x2_e1m2_t {
    union {
        uint8_t bits;
        uint8_t val;
    };
    fp4x2_e1m2_t() = default;
#ifdef ASC_LLT_REG_RUNTIME
    static constexpr float levels[] = {0, .25f, .5f, .75f, 1, 1.25f, 1.5f, 1.75f};
    explicit operator bfloat16_t() const { return (bits & 8 ? -1 : 1) * levels[bits & 7]; }
    explicit fp4x2_e1m2_t(bfloat16_t value)
    {
        const float x = std::abs(value.ToFloat());
        unsigned best = 0;
        for (unsigned i = 1; i < 8; ++i) {
            const float delta = std::abs(x - levels[i]) - std::abs(x - levels[best]);
            if (delta < 0 || (delta == 0 && !(i & 1)))
                best = i;
        }
        bits = best | (std::signbit(value.ToFloat()) ? 8 : 0);
    }
#endif
    explicit fp4x2_e1m2_t(int value) : bits(static_cast<uint8_t>(value)) {}
    bool operator==(const fp4x2_e1m2_t& other) const { return bits == other.bits; }
};
struct fp4x2_e2m1_t {
    union {
        uint8_t bits;
        uint8_t val;
    };
    fp4x2_e2m1_t() = default;
#ifdef ASC_LLT_REG_RUNTIME
    static constexpr float levels[] = {0, .5f, 1, 1.5f, 2, 3, 4, 6};
    explicit operator bfloat16_t() const { return (bits & 8 ? -1 : 1) * levels[bits & 7]; }
    explicit fp4x2_e2m1_t(bfloat16_t value)
    {
        const float x = std::abs(value.ToFloat());
        unsigned best = 0;
        for (unsigned i = 1; i < 8; ++i) {
            const float delta = std::abs(x - levels[i]) - std::abs(x - levels[best]);
            if (delta < 0 || (delta == 0 && !(i & 1)))
                best = i;
        }
        bits = best | (std::signbit(value.ToFloat()) ? 8 : 0);
    }
#endif
    explicit fp4x2_e2m1_t(int value) : bits(static_cast<uint8_t>(value)) {}
    bool operator==(const fp4x2_e2m1_t& other) const { return bits == other.bits; }
};
struct hifloat8_t {
    union {
        uint8_t bits;
        uint8_t val;
    };
#ifdef ASC_LLT_REG_RUNTIME
    explicit hifloat8_t(float value) : bits(simt_host::HiF8(value).bits) {}
    float ToFloat() const
    {
        simt_host::HiF8 value;
        value.bits = bits;
        return static_cast<float>(value);
    }
    explicit operator float() const { return ToFloat(); }
#endif
    hifloat8_t() = default;
    explicit hifloat8_t(int value) : bits(static_cast<uint8_t>(value)) {}
    bool operator==(const hifloat8_t& other) const { return bits == other.bits; }
};
struct hifloat4x2_t {
    uint8_t bits;
    hifloat4x2_t() = default;
    explicit hifloat4x2_t(int value) : bits(static_cast<uint8_t>(value)) {}
    bool operator==(const hifloat4x2_t& other) const { return bits == other.bits; }
};
struct int4x2_t {
    uint8_t data;
};

template <typename Element>
using HostVector = std::array<Element, 256 / sizeof(Element)>;

using vector_u8 = HostVector<uint8_t>;
using vector_s8 = HostVector<int8_t>;
using vector_u16 = HostVector<uint16_t>;
using vector_s16 = HostVector<int16_t>;
using vector_u32 = HostVector<uint32_t>;
using vector_s32 = HostVector<int32_t>;
using vector_u64 = HostVector<uint64_t>;
using vector_s64 = HostVector<int64_t>;
using vector_bf16 = HostVector<bfloat16_t>;
using vector_f16 = HostVector<half>;
using vector_f32 = HostVector<float>;
using vector_f8e4m3 = HostVector<fp8_e4m3fn_t>;
using vector_f8e5m2 = HostVector<fp8_e5m2_t>;
using vector_f8e6m2 = HostVector<fp8_e6m2_t>;
using vector_f8e8m0 = HostVector<fp8_e8m0_t>;
using vector_f4e1m2x2 = HostVector<fp4x2_e1m2_t>;
using vector_f4e2m1x2 = HostVector<fp4x2_e2m1_t>;
using vector_hif8 = HostVector<hifloat8_t>;
using vector_hif4x2 = HostVector<hifloat4x2_t>;
using vector_s4x2 = HostVector<int4x2_t>;
using vector_bool = uint16_t;
struct vector_address {
    int32_t offset = 0;
    operator int32_t() const { return offset; }
};
struct vector_align {};
using vector_store_unalign = vector_align;
enum QuantMode_t : uint64_t {
    NoQuant,
    DEQF16,
    F322BF16,
    F322F16,
    QF322B8_PRE,
    QF322BF16_PRE,
    QF322F16_PRE,
    QF322F32_PRE,
    QF322FP8_PRE,
    QF322HIF8_PRE,
    QF322HIF8_PRE_HYBRID,
    QS322BF16_PRE,
    REQ8,
    VDEQF16,
    VQF322B8_PRE,
    VQF322BF16_PRE,
    VQF322F16_PRE,
    VQF322F32_PRE,
    VQF322FP8_PRE,
    VQF322HIF8_PRE,
    VQF322HIF8_PRE_HYBRID,
    VQS322BF16_PRE,
    VREQ8
};
enum QuantMode_post : uint64_t { NoConv };
enum pipe_t { PIPE_ALL, PIPE_FIX, PIPE_M, PIPE_MTE1, PIPE_MTE2, PIPE_MTE3, PIPE_S, PIPE_V };
#ifdef ASC_LLT_HEADER_CHECK
enum event_t { EVENT_ID0, EVENT_ID1, EVENT_ID2, EVENT_ID3, EVENT_ID4, EVENT_ID5 };
#else
enum class event_t { EVENT_ID0, EVENT_ID1, EVENT_ID2, EVENT_ID3, EVENT_ID4, EVENT_ID5 };
#endif
enum class mem_dsb_t { DSB_ALL, DSB_DDR, DSB_SEQ, DSB_UB };
enum cache_line_t : uint64_t { SINGLE_CACHE_LINE, ENTIRE_DATA_CACHE };
enum dcci_dst_t : uint64_t { CACHELINE_ALL, CACHELINE_UB, CACHELINE_OUT, CACHELINE_ATOMIC };
enum ub_addr8_t { VA0, VA1, VA2, VA3, VA4, VA5, VA6, VA7 };
enum class atomic_type_t { ATOMIC_NONE, ATOMIC_BF16, ATOMIC_F32, ATOMIC_F16, ATOMIC_S32, ATOMIC_S16 };
enum class atomic_op_t { ATOMIC_SUM };
enum Literal {
    Bin_N0,
    Bin_N1,
    DEC_ORDER,
    DINTLV_B16,
    DINTLV_B32,
    DINTLV_B8,
    HIGHER,
    INC_ORDER,
    INTLV_B16,
    INTLV_B32,
    INTLV_B8,
    LOWER,
    MODE_MERGING,
    MODE_NO_STORED,
    MODE_STORED,
    MODE_UNKNOWN,
    MODE_ZEROING,
    NORM_B16,
    NORM_B32,
    NORM_B8,
    ONEPT_B16,
    ONEPT_B32,
    ONEPT_B8,
    PART_EVEN,
    PART_ODD,
    PART_P0,
    PART_P1,
    PART_P2,
    PART_P3,
    PAT_ALL,
    PK,
    PK4_B32,
    PK_B16,
    PK_B32,
    PK_B64,
    POS_HIGHEST,
    POS_LOWEST,
    ROUND_A,
    ROUND_C,
    ROUND_F,
    ROUND_H,
    ROUND_O,
    ROUND_R,
    ROUND_Z,
    RS_DISABLE,
    RS_ENABLE,
    SPR_AR,
    BLK,
    BRC_B16,
    BRC_B32,
    BRC_B8,
    DS,
    DS_B16,
    DS_B8,
    E2B_B16,
    E2B_B32,
    NORM,
    POST_UPDATE,
    UNPK4_B8,
    UNPK_B16,
    UNPK_B32,
    UNPK_B8,
    PAT_ALLF,
    PAT_H,
    PAT_M3,
    PAT_M4,
    PAT_Q,
    PAT_VL1,
    PAT_VL128,
    PAT_VL2,
    PAT_VL3,
    PAT_VL32,
    PAT_VL4,
    PAT_VL64,
    PAT_VL8,
    US,
    US_B16,
    US_B8,
    PAT_VL16,
    LD_VST,
    ST_VLD,
    ST_VST,
    SV_ALL,
    VLD_ST,
    VLD_VST,
    VST_LD,
    VST_ST,
    VST_VLD,
    VST_VST,
    VS_ALL,
    VV_ALL,
#if __NPU_ARCH__ != 2201
    inc,
#endif
};

#endif
