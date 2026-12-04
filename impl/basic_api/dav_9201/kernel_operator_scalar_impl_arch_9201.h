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
 * \file kernel_operator_scalar_impl_arch_9201.h
 * \brief
 */
#if !defined(__ASCENDC_INCLUDE_INTERNAL_HEADERS__)
#pragma message(                                                                                                  \
    "impl/basic_api/dav_9201/kernel_operator_scalar_impl_arch_9201.h is an internal header file and must not be " \
    "used directly. Functions or variables defined in this file may be removed in the future. Please use "        \
    "\"#include \"basic_api/kernel_operator_scalar_intf.h\"\" and use public functions or variables defined in "  \
    "interface headers files.")
#define __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#define __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_SCALAR_IMPL_ARCH_9201_H__
#endif

#ifndef ASCENDC_MODULE_OPERATOR_SCALAR_IMPL_ARCH_9201_H
#define ASCENDC_MODULE_OPERATOR_SCALAR_IMPL_ARCH_9201_H

namespace AscendC {

namespace Internal {

template <uint8_t id>
struct IpcRegAccessor;

template <uint8_t id>
struct IpcScbAccessor;

#define ASCENDC_DEFINE_IPC_REG_ACCESSOR(id)                                                           \
    template <>                                                                                       \
    struct IpcRegAccessor<id> {                                                                       \
        static __aicore__ inline void Set(uint64_t value) { set_ipc_reg_##id(value); }                \
        static __aicore__ inline uint64_t Get() { return static_cast<uint64_t>(get_ipc_reg_##id()); } \
    }

ASCENDC_DEFINE_IPC_REG_ACCESSOR(0);
ASCENDC_DEFINE_IPC_REG_ACCESSOR(1);
ASCENDC_DEFINE_IPC_REG_ACCESSOR(2);
ASCENDC_DEFINE_IPC_REG_ACCESSOR(3);
ASCENDC_DEFINE_IPC_REG_ACCESSOR(4);
ASCENDC_DEFINE_IPC_REG_ACCESSOR(5);
ASCENDC_DEFINE_IPC_REG_ACCESSOR(6);
ASCENDC_DEFINE_IPC_REG_ACCESSOR(7);

#undef ASCENDC_DEFINE_IPC_REG_ACCESSOR

#define ASCENDC_DEFINE_IPC_SCB_ACCESSOR(id)                                                                  \
    template <>                                                                                              \
    struct IpcScbAccessor<id> {                                                                              \
        static __aicore__ inline void Set(uint16_t value) { set_ipc_scb_##id(static_cast<int64_t>(value)); } \
        static __aicore__ inline uint16_t Get() { return static_cast<uint16_t>(get_ipc_scb_##id()); }        \
    }

ASCENDC_DEFINE_IPC_SCB_ACCESSOR(0);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(1);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(2);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(3);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(4);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(5);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(6);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(7);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(8);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(9);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(10);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(11);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(12);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(13);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(14);
ASCENDC_DEFINE_IPC_SCB_ACCESSOR(15);

#undef ASCENDC_DEFINE_IPC_SCB_ACCESSOR

} // namespace Internal

template <uint8_t id>
__aicore__ inline void SetIpcRegImpl(uint64_t value)
{
    static_assert(id < 8, "IPC register id must be in range [0, 7].");
    Internal::IpcRegAccessor<id>::Set(value);
}

template <uint8_t id>
__aicore__ inline uint64_t GetIpcRegImpl()
{
    static_assert(id < 8, "IPC register id must be in range [0, 7].");
    return Internal::IpcRegAccessor<id>::Get();
}

template <uint8_t id>
__aicore__ inline void SetIpcShortRegImpl(uint16_t value)
{
    static_assert(id < 16, "IPC short register id must be in range [0, 15].");
    Internal::IpcScbAccessor<id>::Set(value);
}

template <uint8_t id>
__aicore__ inline uint16_t GetIpcShortRegImpl()
{
    static_assert(id < 16, "IPC short register id must be in range [0, 15].");
    return Internal::IpcScbAccessor<id>::Get();
}

template <pipe_t pipe>
__aicore__ inline void WaitSprImpl(uint8_t scbSprId, uint16_t expValue)
{
    return __wait_ast_scb(scbSprId, expValue, pipe);
}

} // namespace AscendC

#endif // ASCENDC_MODULE_OPERATOR_SCALAR_IMPL_ARCH_9201_H

#if defined(__UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_SCALAR_IMPL_ARCH_9201_H__)
#undef __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#undef __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_SCALAR_IMPL_ARCH_9201_H__
#endif
