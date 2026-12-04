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
 * \file kernel_operator_group_sync_impl_arch_9201.h
 * \brief
 */
#if !defined(__ASCENDC_INCLUDE_INTERNAL_HEADERS__)
#pragma message(                                                                                                      \
    "impl/basic_api/dav_9201/kernel_operator_group_sync_impl_arch_9201.h is an internal header file and must not be " \
    "used directly. Functions or variables defined in this file may be removed in the future. Please use "            \
    "\"#include \"basic_api/kernel_operator_group_sync_intf.h\"\" and use public functions or variables defined in "  \
    "interface headers files.")
#define __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#define __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_GROUP_SYNC_IMPL_ARCH_9201_H__
#endif
#ifndef ASCENDC_MODULE_OPERATOR_GROUP_SYNC_IMPL_ARCH_9201_H
#define ASCENDC_MODULE_OPERATOR_GROUP_SYNC_IMPL_ARCH_9201_H
#include "../../../include/basic_api/kernel_operator_scalar_intf.h"
#include "../../../impl/basic_api/inner_kernel_operator_hscb_intf.h"

namespace AscendC {

namespace Internal {
constexpr uint64_t GROUP_SYNC_AIC_RECORD_ADDR_BASE = 0x00021C000008ULL;
constexpr uint64_t GROUP_SYNC_AIC_WAIT_ADDR_BASE = 0x00021C000000ULL;
constexpr uint64_t GROUP_SYNC_AIV_RECORD_ADDR_BASE = 0x00021C010008ULL;
constexpr uint64_t GROUP_SYNC_AIV_WAIT_ADDR_BASE = 0x00021C010000ULL;
constexpr uint64_t GROUP_SYNC_CORE_ADDR_STRIDE = 0x20000;
constexpr int64_t GROUP_SYNC_NOTIFY_IDX_BASE = 77824;
constexpr int64_t GROUP_SYNC_NOTIFY_IDX_STRIDE = 160;
constexpr uint64_t GROUP_SYNC_ACSQ_ID_MASK = 0x7F;
constexpr uint64_t GROUP_SYNC_ACSQ_ID_SHIFT = 25;
constexpr uint64_t GROUP_SYNC_NOTIFY_IDX_MASK = 0x1FFFF;
constexpr uint64_t GROUP_SYNC_CLEAR_FLAG_SHIFT = 22;
constexpr uint64_t GROUP_SYNC_SHORT_REG_OFFSET = 8;
constexpr uint64_t GROUP_SYNC_SHORT_REG_MASK = 0x1F;
constexpr uint64_t GROUP_SYNC_SHORT_REG_SHIFT = 17;
constexpr uint64_t GROUP_SYNC_EXPECT_NUM_SHIFT = 32;

__aicore__ inline uint64_t CalculateArrivePayload(uint32_t groupID)
{
    int64_t acsqId = get_acsqid();
    uint64_t notifyIdx = groupID + GROUP_SYNC_NOTIFY_IDX_BASE + GROUP_SYNC_NOTIFY_IDX_STRIDE * acsqId;
    return ((static_cast<uint64_t>(acsqId) & GROUP_SYNC_ACSQ_ID_MASK) << GROUP_SYNC_ACSQ_ID_SHIFT) |
           (notifyIdx & GROUP_SYNC_NOTIFY_IDX_MASK);
}

template <uint8_t scb_id>
__aicore__ inline uint64_t CalculateWaitPayload(uint32_t groupID, uint32_t memNum)
{
    int64_t acsqId = get_acsqid();
    uint64_t notifyIdx = groupID + GROUP_SYNC_NOTIFY_IDX_BASE + GROUP_SYNC_NOTIFY_IDX_STRIDE * acsqId;
    return ((static_cast<uint64_t>(acsqId) & GROUP_SYNC_ACSQ_ID_MASK) << GROUP_SYNC_ACSQ_ID_SHIFT) |
           (notifyIdx & GROUP_SYNC_NOTIFY_IDX_MASK) | (1ULL << GROUP_SYNC_CLEAR_FLAG_SHIFT) |
           (((scb_id + GROUP_SYNC_SHORT_REG_OFFSET) & GROUP_SYNC_SHORT_REG_MASK) << GROUP_SYNC_SHORT_REG_SHIFT) |
           (static_cast<uint64_t>(memNum) << GROUP_SYNC_EXPECT_NUM_SHIFT);
}

} // namespace Internal

template <uint8_t scb_id>
__aicore__ inline void GroupSync<scb_id>::GroupSyncConstructorImpl(uint32_t groupID, uint32_t memNum)
{
    if ASCEND_IS_AIC {
        recordAddr =
            Internal::GROUP_SYNC_AIC_RECORD_ADDR_BASE + get_only_coreid() * Internal::GROUP_SYNC_CORE_ADDR_STRIDE;
        waitAddr = Internal::GROUP_SYNC_AIC_WAIT_ADDR_BASE + get_only_coreid() * Internal::GROUP_SYNC_CORE_ADDR_STRIDE;
    } else if ASCEND_IS_AIV {
        recordAddr =
            Internal::GROUP_SYNC_AIV_RECORD_ADDR_BASE + get_only_coreid() * Internal::GROUP_SYNC_CORE_ADDR_STRIDE;
        waitAddr = Internal::GROUP_SYNC_AIV_WAIT_ADDR_BASE + get_only_coreid() * Internal::GROUP_SYNC_CORE_ADDR_STRIDE;
    }
    arrivePayload = Internal::CalculateArrivePayload(groupID);
    waitAndClearPaylod = Internal::CalculateWaitPayload<scb_id>(groupID, memNum);
    waitPayload = waitAndClearPaylod & ~(1ULL << Internal::GROUP_SYNC_CLEAR_FLAG_SHIFT);
    clearPayload = Internal::CalculateWaitPayload<scb_id>(groupID, 1);
    SetIpcShortRegImpl<scb_id>(0);
}

template <pipe_t pipe>
__aicore__ inline void ArriveImpl(uint64_t recordAddr, uint64_t arrivePayload)
{
    if constexpr (pipe == PIPE_S) {
        Hscb::Store<uint64_t, true>(recordAddr, arrivePayload);
    } else {
        Hscb::Sync<pipe, uint64_t, true>(recordAddr, arrivePayload);
    }
}

template <pipe_t pipe, uint8_t short_reg_id, uint8_t scb_id>
__aicore__ inline void WaitAndClearImpl(uint64_t waitAddr, uint64_t waitPayload)
{
    uint64_t payload = waitPayload;
    if constexpr (short_reg_id != scb_id) {
        constexpr uint64_t shortRegMask = Internal::GROUP_SYNC_SHORT_REG_MASK << Internal::GROUP_SYNC_SHORT_REG_SHIFT;
        constexpr uint64_t shortRegField =
            ((short_reg_id + Internal::GROUP_SYNC_SHORT_REG_OFFSET) & Internal::GROUP_SYNC_SHORT_REG_MASK)
            << Internal::GROUP_SYNC_SHORT_REG_SHIFT;
        payload = (waitPayload & ~shortRegMask) | shortRegField;
    }
    if constexpr (pipe == PIPE_S) {
        Hscb::Store<uint64_t, true>(waitAddr, payload);
    } else {
        Hscb::Sync<pipe, uint64_t, true>(waitAddr, payload);
    }
}

template <pipe_t pipe, uint8_t short_reg_id, uint8_t scb_id>
__aicore__ inline void WaitImpl(uint64_t waitAddr, uint64_t waitPayload)
{
    WaitAndClearImpl<pipe, short_reg_id, scb_id>(waitAddr, waitPayload);
}

template <pipe_t pipe, uint8_t short_reg_id, uint8_t scb_id>
__aicore__ inline void SyncImpl(
    uint64_t waitAddr, uint64_t recordAddr, uint64_t waitAndClearPaylod, uint64_t arrivePayload)
{
    WaitAndClearImpl<pipe, short_reg_id, scb_id>(waitAddr, waitAndClearPaylod);
    ArriveImpl<pipe>(recordAddr, arrivePayload);
    WaitSpr<pipe>(short_reg_id, 1);
    SetIpcShortRegImpl<short_reg_id>(0);
}

template <pipe_t pipe, uint8_t scb_id>
__aicore__ inline void InitImpl(uint64_t waitAddr, uint64_t recordAddr, uint64_t clearPaylod, uint64_t arrivePayload)
{
    WaitAndClearImpl<pipe, scb_id, scb_id>(waitAddr, clearPaylod);
    ArriveImpl<pipe>(recordAddr, arrivePayload);
    WaitSpr<pipe>(scb_id, 1);
    SetIpcShortRegImpl<scb_id>(0);
}
} // namespace AscendC
#endif // ASCENDC_MODULE_OPERATOR_GROUP_SYNC_IMPL_ARCH_9201_H
#if defined(__UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_GROUP_SYNC_IMPL_ARCH_9201_H__)
#undef __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#undef __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_GROUP_SYNC_IMPL_ARCH_9201_H__
#endif
