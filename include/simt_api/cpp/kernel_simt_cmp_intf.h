/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef ASCENDC_MODULE_SIMT_CMP_INTERFACE_H
#define ASCENDC_MODULE_SIMT_CMP_INTERFACE_H

#include "simt_api/device_types.h"

namespace AscendC {
namespace Simt {

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use isfinite instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline bool IsFinite(T x);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use isnan instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline bool IsNan(T x);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use isinf instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline bool IsInf(T x);
} // namespace Simt
} // namespace AscendC

#include "impl/simt_api/cpp/kernel_simt_cmp_intf_impl.h"
#endif // ASCENDC_MODULE_SIMT_CMP_INTERFACE_H
