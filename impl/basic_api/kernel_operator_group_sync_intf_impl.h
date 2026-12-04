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
 * \file kernel_operator_group_sync_intf_impl.h
 * \brief
 */
#if !defined(__ASCENDC_INCLUDE_INTERNAL_HEADERS__)
#pragma message(                                                                                                       \
    "impl/basic_api/kernel_operator_group_sync_intf_impl.h is an internal header file and must not be used directly. " \
    "Functions or variables defined in this file may be removed in the future. Please use "                            \
    "\"#include \"basic_api/kernel_operator_group_sync_intf.h\"\" and use public functions or variables defined in "   \
    "interface headers files.")
#define __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#define __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_GROUP_SYNC_INTF_IMPL_H__
#endif
#ifndef ASCENDC_MODULE_OPERATOR_GROUP_SYNC_INTF_IMPL_H
#define ASCENDC_MODULE_OPERATOR_GROUP_SYNC_INTF_IMPL_H

#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 9201)) && !defined(ASCENDC_CPU_DEBUG)
#include "dav_9201/kernel_operator_group_sync_impl_arch_9201.h"
#endif

namespace AscendC {
template <uint8_t scb_id>
__aicore__ inline GroupSync<scb_id>::GroupSync(uint32_t groupID, uint32_t memNum)
{
#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 9201)) && !defined(ASCENDC_CPU_DEBUG)
    GroupSyncConstructorImpl(groupID, memNum);
#endif
}

template <uint8_t scb_id>
template <pipe_t pipe>
__aicore__ inline void GroupSync<scb_id>::Arrive()
{
#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 9201)) && !defined(ASCENDC_CPU_DEBUG)
    ArriveImpl<pipe>(recordAddr, arrivePayload);
#endif
}

template <uint8_t scb_id>
template <pipe_t pipe>
__aicore__ inline void GroupSync<scb_id>::Init()
{
#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 9201)) && !defined(ASCENDC_CPU_DEBUG)
    InitImpl<pipe, scb_id>(waitAddr, recordAddr, clearPayload, arrivePayload);
#endif
}

template <uint8_t scb_id>
template <pipe_t pipe, uint8_t short_reg_id>
__aicore__ inline void GroupSync<scb_id>::WaitAndClear()
{
#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 9201)) && !defined(ASCENDC_CPU_DEBUG)
    WaitAndClearImpl<pipe, short_reg_id, scb_id>(waitAddr, waitAndClearPaylod);
#endif
}

template <uint8_t scb_id>
template <pipe_t pipe, uint8_t short_reg_id>
__aicore__ inline void GroupSync<scb_id>::Wait()
{
#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 9201)) && !defined(ASCENDC_CPU_DEBUG)
    WaitImpl<pipe, short_reg_id, scb_id>(waitAddr, waitPayload);
#endif
}

template <uint8_t scb_id>
template <pipe_t pipe, uint8_t short_reg_id>
__aicore__ inline void GroupSync<scb_id>::Sync()
{
#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 9201)) && !defined(ASCENDC_CPU_DEBUG)
    SyncImpl<pipe, short_reg_id, scb_id>(waitAddr, recordAddr, waitAndClearPaylod, arrivePayload);
#endif
}
} // namespace AscendC

#endif // ASCENDC_MODULE_OPERATOR_GROUP_SYNC_INTF_IMPL_H
#if defined(__UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_GROUP_SYNC_INTF_IMPL_H__)
#undef __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#undef __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_GROUP_SYNC_INTF_IMPL_H__
#endif
