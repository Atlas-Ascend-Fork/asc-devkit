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
#include "fp8_scalar.h"

using hifloat8x2_t = SimtPair<simt_host::HiF8>;
using float8_e4m3x2_t = SimtPair<simt_host::Fp8<3>>;
using float8_e5m2x2_t = SimtPair<simt_host::Fp8<2>>;
static_assert(sizeof(hifloat8x2_t) == 2 && sizeof(float8_e4m3x2_t) == 2 && sizeof(float8_e5m2x2_t) == 2);

template <ROUND R, RoundingSaturation S, class T>
hifloat8x2_t __cvt_hifloat8x2_t(T v)
{
    return {{float(v.x), S == RS_ENABLE_VALUE, R == CAST_HYBRID}, {float(v.y), S == RS_ENABLE_VALUE, R == CAST_HYBRID}};
}
template <ROUND R, RoundingSaturation S, class T>
float8_e4m3x2_t __cvt_float8_e4m3x2_t(T v)
{
    return {{float(v.x), S == RS_ENABLE_VALUE}, {float(v.y), S == RS_ENABLE_VALUE}};
}
template <ROUND R, RoundingSaturation S, class T>
float8_e5m2x2_t __cvt_float8_e5m2x2_t(T v)
{
    return {{float(v.x), S == RS_ENABLE_VALUE}, {float(v.y), S == RS_ENABLE_VALUE}};
}
template <ROUND R, RoundingSaturation S, class T>
float2 __cvt_float2(T v)
{
    return {float(v.x), float(v.y)};
}
template <ROUND R, RoundingSaturation S>
half2 __cvt_half2(hifloat8x2_t v)
{
    return {half(v.x.ToFloat()), half(v.y.ToFloat())};
}
