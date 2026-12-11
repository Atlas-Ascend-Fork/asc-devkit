/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef HCOMM_COMM_STATUS_DL_H
#define HCOMM_COMM_STATUS_DL_H

#include "dlsym_common.h"
#include <hccl/hccl_types.h>

#ifdef __cplusplus
extern "C" {
#endif

// HcclCommGetStatus 探测桥：须在 Acquire 之后调用（依赖 thread_local currentComm_）。
bool Mc2HcommCommStatusIsSupported(void);
HcclResult Mc2HcclCommGetStatus(const char* commId, HcclCommStatus* status);

void HcommCommStatusDlInit(void* libHcommHandle);

#ifdef UT_TEST
// UT 注入缝：注入假 HcclCommGetStatus；nullptr = 模拟接口缺失的降级路径。
void Mc2HcommCommStatusSetTestFunctions(HcclResult (*getStatus)(const char*, HcclCommStatus*));
void Mc2HcommCommStatusResetTestFunctions(void);
#endif

#ifdef __cplusplus
}
#endif

#endif // HCOMM_COMM_STATUS_DL_H
