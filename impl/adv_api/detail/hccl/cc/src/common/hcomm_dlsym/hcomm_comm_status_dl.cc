/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "hcomm_comm_status_dl.h"
#include "log.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>

using HcclCommGetStatusFunc = HcclResult (*)(const char*, HcclCommStatus*);

static HcclCommGetStatusFunc g_HcclCommGetStatus = nullptr;

#ifdef UT_TEST
extern "C" void Mc2HcommCommStatusSetTestFunctions(HcclCommGetStatusFunc getStatus) { g_HcclCommGetStatus = getStatus; }

extern "C" void Mc2HcommCommStatusResetTestFunctions(void) { Mc2HcommCommStatusSetTestFunctions(nullptr); }
#endif

extern "C" bool Mc2HcommCommStatusIsSupported(void) { return g_HcclCommGetStatus != nullptr; }

extern "C" HcclResult Mc2HcclCommGetStatus(const char* commId, HcclCommStatus* status)
{
    if (g_HcclCommGetStatus == nullptr) {
        HCCL_DEBUG("[Mc2HcommCommStatusWrapper] HcclCommGetStatus not supported");
        return HCCL_E_NOT_SUPPORT;
    }
    return g_HcclCommGetStatus(commId, status);
}

void HcommCommStatusDlInit(void* libHcommHandle)
{
    dlerror();
    g_HcclCommGetStatus = reinterpret_cast<HcclCommGetStatusFunc>(dlsym(libHcommHandle, "HcclCommGetStatus"));
    const char* statusError = dlerror();
    if (g_HcclCommGetStatus == nullptr || statusError != nullptr) {
        g_HcclCommGetStatus = nullptr;
    }
    HCCL_DEBUG(
        "[Mc2HcommCommStatusWrapper][DlInit] supported[%d], getStatus[%p], err[%s].",
        static_cast<int>(Mc2HcommCommStatusIsSupported()), reinterpret_cast<void*>(g_HcclCommGetStatus),
        statusError == nullptr ? "none" : statusError);
}
