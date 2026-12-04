/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "hcomm_exception_dl.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>

// asccomm 错误通知注册桥
using AsccommErrNotifyRegisterFunc = int32_t (*)(AsccommErrNotifyCallback);

static AsccommErrNotifyRegisterFunc g_AsccommErrNotifyRegister = nullptr;

#ifdef UT_TEST
extern "C" void Mc2HcommExceptionSetTestFunctions(
    AsccommErrNotifyRegisterFunc registerCb, AsccommErrNotifyRegisterFunc unregisterCb)
{
    (void)unregisterCb;
    g_AsccommErrNotifyRegister = registerCb;
}

extern "C" void Mc2HcommExceptionResetTestFunctions(void) { g_AsccommErrNotifyRegister = nullptr; }
#endif

extern "C" bool Mc2HcommExceptionIsSupported(void) { return g_AsccommErrNotifyRegister != nullptr; }

extern "C" int32_t Mc2HcommExceptionRegister(AsccommErrNotifyCallback cb)
{
    if (!Mc2HcommExceptionIsSupported()) {
        HCCL_ERROR("[Mc2AsccommErrNotifyWrapper] asccomm_err_notify_register not supported");
        return HCCL_E_NOT_SUPPORT;
    }
    return g_AsccommErrNotifyRegister(cb);
}

extern "C" int32_t Mc2HcommExceptionUnregister(AsccommErrNotifyCallback cb)
{
    (void)cb;
    HCCL_INFO("[Mc2AsccommErrNotifyWrapper] asccomm_err_notify_register has no unregister interface");
    return HCCL_SUCCESS;
}

void HcommExceptionDlInit(const void* libHandle)
{
    (void)libHandle;
    dlerror();
    g_AsccommErrNotifyRegister =
        reinterpret_cast<AsccommErrNotifyRegisterFunc>(dlsym(RTLD_DEFAULT, "asccomm_err_notify_register"));
    const char* registerError = dlerror();
    if (g_AsccommErrNotifyRegister == nullptr || registerError != nullptr) {
        g_AsccommErrNotifyRegister = nullptr;
    }
    HCCL_DEBUG(
        "[Mc2AsccommErrNotifyWrapper][DlInit] supported[%d], register[%p], regErr[%s].",
        static_cast<int>(Mc2HcommExceptionIsSupported()), reinterpret_cast<void*>(g_AsccommErrNotifyRegister),
        registerError == nullptr ? "none" : registerError);
}
