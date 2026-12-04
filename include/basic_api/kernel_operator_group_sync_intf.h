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
 * \file kernel_operator_group_sync_intf.h
 * \brief
 */
#if !defined(__ASCENDC_INCLUDE_INTERNAL_HEADERS__)
#define __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#define __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_GROUP_SYNC_INTF_H__
#endif

#ifndef ASCENDC_MODULE_OPERATOR_GROUP_SYNC_INTF_H
#define ASCENDC_MODULE_OPERATOR_GROUP_SYNC_INTF_H

namespace AscendC {
template <uint8_t scb_id = 13>
class GroupSync {
public:
    __aicore__ inline GroupSync(uint32_t groupID, uint32_t memNum);

    template <pipe_t pipe = PIPE_S, uint8_t short_reg_id = scb_id>
    __aicore__ inline void Sync();

    template <pipe_t pipe = PIPE_S>
    __aicore__ inline void Arrive();

    template <pipe_t pipe = PIPE_S, uint8_t short_reg_id = scb_id>
    __aicore__ inline void WaitAndClear();

    template <pipe_t pipe = PIPE_S, uint8_t short_reg_id = scb_id>
    __aicore__ inline void Wait();

    template <pipe_t pipe = PIPE_S>
    __aicore__ inline void Init();

private:
    __aicore__ inline GroupSync(const GroupSync&) = delete;
    __aicore__ inline GroupSync& operator=(const GroupSync&) = delete;
    __aicore__ inline void GroupSyncConstructorImpl(uint32_t groupID, uint32_t memNum);

    uint64_t waitAddr;
    uint64_t recordAddr;
    uint64_t waitAndClearPaylod;
    uint64_t waitPayload;
    uint64_t arrivePayload;
    uint64_t clearPayload;
};
} // namespace AscendC

#include "../../impl/basic_api/kernel_operator_group_sync_intf_impl.h"

#endif // ASCENDC_MODULE_OPERATOR_GROUP_SYNC_INTF_H

#if defined(__UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_GROUP_SYNC_INTF_H__)
#undef __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#undef __UNDEF_ASCENDC_INCLUDE_INTERNAL_HEADERS_KERNEL_OPERATOR_GROUP_SYNC_INTF_H__
#endif
