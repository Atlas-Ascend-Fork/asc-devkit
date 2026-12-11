/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef HCOMM_EXCEPTION_DL_H
#define HCOMM_EXCEPTION_DL_H

#include "dlsym_common.h"
#include "mc2_asccomm_err_types.h"

#ifdef __cplusplus
extern "C" {
#endif

// asccomm 错误通知注册桥
bool Mc2HcommExceptionIsSupported(void);
int32_t Mc2HcommExceptionRegister(AsccommErrNotifyCallback cb);
int32_t Mc2HcommExceptionUnregister(AsccommErrNotifyCallback cb);

void HcommExceptionDlInit(const void* libHandle);

#ifdef UT_TEST
void Mc2HcommExceptionSetTestFunctions(
    int32_t (*registerCb)(AsccommErrNotifyCallback), int32_t (*unregisterCb)(AsccommErrNotifyCallback));
void Mc2HcommExceptionResetTestFunctions(void);
#endif

#ifdef __cplusplus
}
#endif

#endif // HCOMM_EXCEPTION_DL_H
