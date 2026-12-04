/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

// asccomm 错误报告契约镜像：与 asc-comm 仓 asccomm_err_notify.h 同步，字段变更须两仓同步。
#ifndef MC2_ASCCOMM_ERR_TYPES_H
#define MC2_ASCCOMM_ERR_TYPES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// 错误事件（与 asc-comm asccomm_err_notify.h 的 AsccommExcEvent 对应）
struct Mc2HcommForeignErrEvent {
    uint32_t sqId;
    uint32_t taskId;
    uint32_t errorCode;
    uint8_t errorType;
    uint8_t sqeType;
};

// 任务账目（与 asc-comm asccomm_task_ledger.h 的 AsccommTaskRecord 对应）
struct Mc2AsccommTaskRecord {
    uint32_t sqId;
    uint32_t taskId;
    uint8_t taskKind;
    uint8_t reduceOp;
    uint32_t notifyId;
    uint64_t srcAddr;
    uint64_t dstAddr;
    uint64_t size;
    uint32_t jettyId;
};

// 错误报告（与 asc-comm AsccommErrReport 对应）
struct Mc2AsccommErrReport {
    struct Mc2HcommForeignErrEvent event;
    uint8_t taskFound;
    uint8_t reserved[3];
    struct Mc2AsccommTaskRecord task;
};

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
// 错误通知回调
using AsccommErrNotifyCallback = void (*)(const struct Mc2AsccommErrReport* report);
#endif

#endif // MC2_ASCCOMM_ERR_TYPES_H
