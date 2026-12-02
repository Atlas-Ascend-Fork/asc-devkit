/*
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*!
 * \file kernel_operator_hscb_impl.h
 * \brief
 */
#if !defined(__ASCENDC_INCLUDE_INTERNAL_HEADERS__)
#pragma message(                                                                                                     \
    "impl/basic_api/dav_5161/kernel_operator_hscb_impl.h is an internal header file and must not be used directly. " \
    "Functions or variables defined in this file may be removed in the future. "                                     \
    "Please use \"#include \"basic_api/inner_kernel_operator_hscb_intf.h\"\" and use public functions or variables " \
    "defined in interface headers files.")
#define __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#define __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_HSCB_IMPL_H__
#endif

#ifndef ASCENDC_MODULE_OPERATOR_HSCB_IMPL_H
#define ASCENDC_MODULE_OPERATOR_HSCB_IMPL_H

namespace AscendC {
namespace Hscb {
template <typename T, bool async = true>
__aicore__ inline void StoreImpl(uint64_t phyAddr, T value)
{
    static_assert(
        SupportType<T, uint32_t, int32_t, float, uint64_t, int64_t>(),
        "ST HSCB only supports uint32_t/int32_t/float/uint64_t/int64_t on current device!");
    __st_hscb<T, static_cast<bisheng::cce::HscbReqType>(async), 0>(value, phyAddr);
}

template <typename T>
__aicore__ inline T LoadImpl(uint64_t phyAddr)
{
    static_assert(
        SupportType<T, uint32_t, int32_t, float, uint64_t, int64_t>(),
        "LD HSCB only supports uint32_t/int32_t/float/uint64_t/int64_t on current device!");
    return (T)(__ld_hscb<T, 0, false>(phyAddr));
}

template <pipe_t pipe, typename T, bool async = true>
__aicore__ inline void SyncImpl(uint64_t phyAddr, T value)
{
    static_assert(
        SupportType<T, uint8_t, int8_t, uint16_t, int16_t, half, uint32_t, int32_t, float, uint64_t, int64_t>(),
        "SYNC HSCB only support half/int32_t on current device");

    __sync_hscb<pipe, static_cast<bisheng::cce::HscbReqType>(async), T>(value, phyAddr);
}

template <pipe_t pipe>
__aicore__ inline void WaitSprImpl(uint8_t sprID, uint16_t expectedValue)
{
    static_assert(
        pipe == pipe_t::PIPE_S || pipe == pipe_t::PIPE_V || pipe == pipe_t::PIPE_M || pipe == pipe_t::PIPE_MTE1 ||
            pipe == pipe_t::PIPE_MTE2 || pipe == pipe_t::PIPE_MTE3,
        "WaitSpr only supports pipe S/V/M/MTE1/MTE2/MTE3 on current device!");
    return wait_spr(pipe, sprID, expectedValue);
}

template <class T>
__aicore__ inline T AtomicAddImpl(uint64_t phyAddr, T value)
{
    (void)(phyAddr);
    (void)(value);
    ASCENDC_REPORT_NOT_SUPPORT(false, "Atomic does not support on current device!");
    return T();
}

template <class T>
__aicore__ inline T AtomicMinImpl(uint64_t phyAddr, T value)
{
    (void)(phyAddr);
    (void)(value);
    ASCENDC_REPORT_NOT_SUPPORT(false, "Atomic does not support on current device!");
    return T();
}

template <class T>
__aicore__ inline T AtomicMaxImpl(uint64_t phyAddr, T value)
{
    (void)(phyAddr);
    (void)(value);
    ASCENDC_REPORT_NOT_SUPPORT(false, "Atomic does not support on current device!");
    return T();
}

template <class T>
__aicore__ inline T AtomicCasImpl(uint64_t phyAddr, T compare, T value)
{
    (void)(phyAddr);
    (void)(compare);
    (void)(value);
    ASCENDC_REPORT_NOT_SUPPORT(false, "Atomic does not support on current device!");
    return T();
}

template <class T>
__aicore__ inline T AtomicExchImpl(uint64_t phyAddr, T value)
{
    (void)(phyAddr);
    (void)(value);
    ASCENDC_REPORT_NOT_SUPPORT(false, "Atomic does not support on current device!");
    return T();
}

template <class T>
__aicore__ inline void RedAtomicAddImpl(uint64_t phyAddr, T value)
{
    (void)(phyAddr);
    (void)(value);
    ASCENDC_REPORT_NOT_SUPPORT(false, "Atomic does not support on current device!");
}

template <class T>
__aicore__ inline void RedAtomicMaxImpl(uint64_t phyAddr, T value)
{
    (void)(phyAddr);
    (void)(value);
    ASCENDC_REPORT_NOT_SUPPORT(false, "Atomic does not support on current device!");
}

template <class T>
__aicore__ inline void RedAtomicMinImpl(uint64_t phyAddr, T value)
{
    (void)(phyAddr);
    (void)(value);
    ASCENDC_REPORT_NOT_SUPPORT(false, "Atomic does not support on current device!");
}
} // namespace Hscb
} // namespace AscendC
#endif // ASCENDC_MODULE_OPERATOR_HSCB_IMPL_H
#if defined(__UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_HSCB_IMPL_H__)
#undef __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#undef __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_HSCB_IMPL_H__
#endif
