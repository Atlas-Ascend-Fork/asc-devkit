/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef ASCENDC_MODULE_SIMT_CAST_INTERFACE_H
#define ASCENDC_MODULE_SIMT_CAST_INTERFACE_H

#include "simt_api/device_types.h"

namespace AscendC {
namespace Simt {

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use the corresponding type-specific conversion interface instead.
 * eg:
 * __float2half_rn, __float2bfloat16_rn, __int2half_rn, __uint2half_rn,
 * __int2bfloat16_rn, __uint2bfloat16_rn, __half2float, __bfloat162float,
 * __half2bfloat16_rn, __bfloat162half_rn, __float2int_rn, __float2uint_rn,
 * __float2ll_rn, or __float2ull_rn.
 */
template <typename T, typename U, RoundMode roundMode, SatMode satMode = SatMode::NO_SAT>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Cast(U x);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use roundf instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Round(T x);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use rintf instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Rint(T x);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use floorf instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Floor(T x);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use ceilf instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Ceil(T x);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use truncf instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T Trunc(T x);

} // namespace Simt
} // namespace AscendC

#include "impl/simt_api/cpp/kernel_simt_cast_intf_impl.h"
#endif // ASCENDC_MODULE_SIMT_CAST_INTERFACE_H
