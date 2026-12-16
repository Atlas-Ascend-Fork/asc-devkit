/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef ASCENDC_MODULE_SIMT_ATOMIC_INTERFACE_H
#define ASCENDC_MODULE_SIMT_ATOMIC_INTERFACE_H

#include "simt_api/device_types.h"

namespace AscendC {
namespace Simt {

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_add instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicAdd(__ubuf__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_add instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicAdd(__gm__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_sub instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicSub(__ubuf__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_sub instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicSub(__gm__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_exch instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicExch(__ubuf__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_exch instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicExch(__gm__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_max instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicMax(__ubuf__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_max instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicMax(__gm__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_min instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicMin(__ubuf__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_min instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicMin(__gm__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_inc instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicInc(__ubuf__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_inc instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicInc(__gm__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_dec instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicDec(__ubuf__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_dec instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicDec(__gm__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_cas instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicCas(__ubuf__ T* address, T compare, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_cas instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicCas(__gm__ T* address, T compare, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_and instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicAnd(__ubuf__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_and instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicAnd(__gm__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_or instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicOr(__ubuf__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_or instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicOr(__gm__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_xor instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicXor(__ubuf__ T* address, T val);

/*
 * This is an experimental interface.
 * It will soon be marked as deprecated in CANN 9.3.0 and removed one year later.
 * Please use asc_atomic_xor instead.
 */
template <typename T>
__SIMT_DEVICE_FUNCTIONS_DECL__ inline T AtomicXor(__gm__ T* address, T val);
} // namespace Simt
} // namespace AscendC

#include "impl/simt_api/cpp/kernel_simt_atomic_intf_impl.h"
#endif // ASCENDC_MODULE_SIMT_ATOMIC_INTERFACE_H
