/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "acl/acl_rt.h"
#include "dtype_common.h"
#include "hccl_types.h"
#include "stub/ccu_launch_test_stub.h"

namespace mc2_ops_hccl {

aclrtBinHandle g_binKernelHandle = reinterpret_cast<aclrtBinHandle>(0x1);

HcclResult LoadAICPUKernel(void) { return HCCL_SUCCESS; }

int32_t HcclLaunchDPUKernel(uint64_t ptr, int32_t size)
{
    static_cast<void>(ptr);
    static_cast<void>(size);
    return static_cast<int32_t>(HCCL_SUCCESS);
}

HcclResult haclrtMemcpy(void* dst, size_t destMax, const void* src, size_t count, aclrtMemcpyKind kind)
{
    if (dst == nullptr || src == nullptr) {
        return HCCL_E_PTR;
    }
    if (count == 0) {
        return HCCL_SUCCESS;
    }
    // 与真实 adapter_acl 实现对齐：内部经 aclrtMemcpy 完成拷贝，
    // 复用桩侧计数与故障注入，保证 UT 对 D2H 拷贝路径可观测、可注入
    aclError aclRet = aclrtMemcpy(dst, destMax, src, count, kind);
    if (aclRet != ACL_SUCCESS) {
        return HCCL_E_RUNTIME;
    }
    return HCCL_SUCCESS;
}

HcclResult haclrtGetCaptureInfo(aclrtStream stream, aclmdlRICaptureStatus& captureStatus, u64& modelId, bool& isCapture)
{
    static_cast<void>(stream);
    const auto& state = GetCcuLaunchTestStubState();
    captureStatus = state.isCapture ? ACL_MODEL_RI_CAPTURE_STATUS_ACTIVE : ACL_MODEL_RI_CAPTURE_STATUS_NONE;
    modelId = 0;
    isCapture = state.isCapture;
    return state.captureResult;
}

} // namespace mc2_ops_hccl

#include <cstdio>

extern "C" {
void Mc2HcommDlInit(void) {}

int Mc2GetHcommVersion(void) { return 90000009; }

bool Mc2HcommIsProfilingSupported() { return true; }

bool Mc2HcommIsExportThreadSupported() { return true; }
}
