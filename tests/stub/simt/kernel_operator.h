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
#include <stdexcept>
struct int1 {
    int x;
};
struct long1 {
    long x;
};
struct float1 {
    float x;
};
#define ASCENDC_ASSERT(expr, ...)            \
    do {                                     \
        if (!(expr))                         \
            throw std::runtime_error(#expr); \
    } while (false)
#define ASCENDC_MODULE_UTILS_H
#include "simt_stub.h"
inline bool __isinf(half x) { return std::isinf(float(x)); }
template <>
inline int32_t __cvt_int32_t<CAST_TRUNC, RS_ENABLE_VALUE>(float x)
{
    if (std::isnan(x))
        return 0;
    if (x >= float(INT32_MAX))
        return INT32_MAX;
    if (x <= float(INT32_MIN))
        return INT32_MIN;
    return static_cast<int32_t>(x);
}
template <>
inline float __cvt_float<CAST_RINT, RS_DISABLE_VALUE>(int x)
{
    return static_cast<float>(x);
}
inline bfloat16_t& operator+=(bfloat16_t& a, float b) { return a = float(a) + b; }
inline bfloat16_t& operator-=(bfloat16_t& a, float b) { return a = float(a) - b; }
namespace AscendC {
template <class...>
struct Tuple {};
} // namespace AscendC
namespace AscendC {
enum class RoundMode { CAST_NONE, CAST_CEIL, CAST_EVEN, CAST_FLOOR, CAST_ZERO };
}
#include "simt_api/asc_bf16.h"
namespace AscendC::Simt {
inline int RintIntrinsicsImpl(int x) { return x; }
inline long RintIntrinsicsImpl(long x) { return x; }
} // namespace AscendC::Simt
#include "simt_api/cpp/kernel_simt_common_intf.h"
#include "simt_api/cpp/kernel_simt_cmp_intf.h"
#include "impl/simt_api/cpp/dav_3510/kernel_simt_cast_impl.h"
#include "simt_api/cpp/kernel_simt_math_intf.h"
#include "simt_api/cpp/kernel_simt_transcendental_intf.h"
#include "simt_api/cpp/kernel_simt_bessel_intf.h"

#if __NPU_ARCH__ == 5102
#include "mc62.h"
#endif
