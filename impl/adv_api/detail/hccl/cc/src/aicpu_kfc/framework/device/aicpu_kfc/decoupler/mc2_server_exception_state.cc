/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "mc2_server_exception_state.h"

#include "hcomm_exception_dl.h"
#include "log.h"

namespace mc2_server_expt {

// 显式初始化：APU 加载域 .bss 清零不可信
Mc2ExceptionFailState g_mc2ExceptionFailState = {0U, 0U, 0ULL, 0U, 0U, 0U, 0U};

// asccomm 错误报告回调：账本命中（taskFound）则填快照并置失败标志
static void Mc2OnAsccommErr(const Mc2AsccommErrReport* report)
{
    if (report == nullptr) {
        return;
    }
    if (report->taskFound == 0U) {
        HCCL_DEBUG("[MC2_EXCEPTION_CB] asccomm report not in ledger, ignore.");
        return;
    }
    g_mc2ExceptionFailState.retCode = report->event.errorCode;
    g_mc2ExceptionFailState.thread = 0ULL;
    g_mc2ExceptionFailState.taskId = report->event.taskId;
    g_mc2ExceptionFailState.starsErrcode = report->event.errorType;
    g_mc2ExceptionFailState.sqeType = report->event.sqeType;
    g_mc2ExceptionFailState.statusMerged = 0U;
    // 置位在最后，保证数据先于标志可见
    g_mc2ExceptionFailState.failed = 1U;
    HCCL_ERROR(
        "[MC2_EXCEPTION_CB] asccomm err report received: sqId[%u], taskId[%u], taskKind[%u], "
        "errorCode[%u], srcAddr[%#llx], dstAddr[%#llx], size[%llu].",
        report->event.sqId, report->event.taskId, report->task.taskKind, report->event.errorCode,
        static_cast<unsigned long long>(report->task.srcAddr), static_cast<unsigned long long>(report->task.dstAddr),
        static_cast<unsigned long long>(report->task.size));
}

bool ConsumeExceptionFailure(Mc2ExceptionFailState& snapshot)
{
    if (g_mc2ExceptionFailState.failed == 0U) {
        return false;
    }
    snapshot = g_mc2ExceptionFailState;
    g_mc2ExceptionFailState.failed = 0U;
    return true;
}

void Mc2RegisterHcommExceptionCallback(void)
{
    if (!Mc2HcommExceptionIsSupported()) {
        HCCL_INFO("[MC2_EXCEPTION_CB] asccomm_err_notify_register unavailable, exception subscribe degrades to "
                  "no-op (old asc-comm pkg?).");
        return;
    }
    int32_t ret = Mc2HcommExceptionRegister(&Mc2OnAsccommErr);
    if (ret != HCCL_SUCCESS) {
        HCCL_ERROR("[MC2_EXCEPTION_CB] asccomm_err_notify_register failed, ret[%d].", ret);
        return;
    }
    HCCL_INFO("[MC2_EXCEPTION_CB] asccomm err notify callback registered.");
}

void Mc2UnregisterHcommExceptionCallback(void)
{
    HCCL_INFO("[MC2_EXCEPTION_CB] asccomm_err_notify_register has no unregister interface, skip.");
}

} // namespace mc2_server_expt

#ifdef UT_TEST
namespace mc2_server_expt {
void Mc2OnAsccommErrForTest(const Mc2AsccommErrReport* report) { Mc2OnAsccommErr(report); }
} // namespace mc2_server_expt
#endif
