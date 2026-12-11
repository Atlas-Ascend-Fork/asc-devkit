/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef MC2_SERVER_EXCEPTION_STATE_H
#define MC2_SERVER_EXCEPTION_STATE_H

#include <stdint.h>

#include "hcomm_exception_dl.h"

namespace mc2_server_expt {

// MC2 失败标志：asc-comm 错误回调置位，server 消息边界轮询消费。
// 显式初始化：APU 加载域 .bss 清零不可信。
struct Mc2ExceptionFailState {
    volatile uint32_t failed; // 0=无失败；1=有异常
    uint32_t retCode;         // 原始 CQE errorCode
    uint64_t thread;          // 预留
    uint32_t taskId;          // 出错任务 32 位 taskId
    uint32_t starsErrcode;    // CQE errorType
    uint32_t sqeType;         // 出错 SQE 类型
    uint32_t statusMerged;    // 预留
};

extern Mc2ExceptionFailState g_mc2ExceptionFailState;

// 命中则清标志并回填快照（一次性消费）。
bool ConsumeExceptionFailure(Mc2ExceptionFailState& snapshot);

// 注册/注销（CommKfcDispatcher::Run 首尾调用），幂等，失败降级 no-op。
void Mc2RegisterHcommExceptionCallback(void);
void Mc2UnregisterHcommExceptionCallback(void);

} // namespace mc2_server_expt

#ifdef UT_TEST
namespace mc2_server_expt {
void Mc2OnAsccommErrForTest(const Mc2AsccommErrReport* report);
}
#endif

#endif // MC2_SERVER_EXCEPTION_STATE_H
