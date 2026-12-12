/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef ASCENDC_MODULE_SIMT_MATH_INTERFACE_H
#define ASCENDC_MODULE_SIMT_MATH_INTERFACE_H

#include "simt_api/device_types.h"

namespace AscendC {
namespace Simt {

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use the corresponding C-style absolute-value interface, such as
 * fabsf, labs, llabs, or __habs instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Abs(T x);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_uintdiv instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T UintDiv(T dividend, T magic, T shift);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use fmaf instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Fma(T x, T y, T z);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use the corresponding type-specific C-style maximum interface, such as
 * fmaxf, llmax, or umax instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Max(T x, T y);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use the corresponding type-specific C-style minimum interface, such as
 * fminf, llmin, or umin instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Min(T x, T y);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use fdimf instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Fdim(T x, T y);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use remquof instead.
 */
template <typename T, typename U>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T RemQuo(T x, T y, U* quo);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use fmodf instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Mod(T x, T y);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use remainderf instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Remainder(T x, T y);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use copysignf instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T CopySign(T x, T y);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use nearbyintf instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T NearbyInt(T x);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use nextafterf instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T NextAfter(T x, T y);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use scalbnf instead.
 */
template <typename T, typename U>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T ScaLbn(T x, U n);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use __brev instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Brev(T x);

// count the leading zero bits

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use __clz instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline int32_t Clz(T x);

// count the number of set 1 bit

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use __popc instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline int32_t Popc(T x);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use __byte_perm instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T BytePerm(T x, T y, T s);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use __ffs instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline int32_t Ffs(T x);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use __mulhi instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T MulHi(T x, T y);
} // namespace Simt
} // namespace AscendC

#include "impl/simt_api/cpp/kernel_simt_math_intf_impl.h"
#endif // ASCENDC_MODULE_SIMT_MATH_INTERFACE_H
