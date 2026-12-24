/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCU_LAUNCH_TEST_STUB_H
#define CCU_LAUNCH_TEST_STUB_H

#include <cstddef>
#include <map>
#include <string>
#include <vector>
#include "hccl_types.h"
#include "hcomm_res_defs.h"
#include "acl/acl_rt.h"

namespace mc2_ops_hccl {
extern size_t g_stubFailMallocSize;

struct CcuLaunchTestStubState {
    bool isCapture = false;
    HcclResult captureResult = HCCL_SUCCESS;
    HcclResult captureSlaveResult = HCCL_SUCCESS;
    std::vector<ThreadHandle> capturedThreads;
    uint32_t captureSlaveCalls = 0U;
    HcclResult rankSizeResult = HCCL_SUCCESS;
    HcclResult threadResResult = HCCL_SUCCESS;
    bool nullThreadStream = false;
    std::map<ThreadHandle, aclrtStream> threadStreams;
    std::vector<ThreadHandle> resolvedThreads;
    std::vector<aclrtStream> asccommStreams;
    std::vector<uint64_t> kernelHandles;
    std::vector<ThreadHandle> hcommThreads;
    std::vector<aclrtMemcpyKind> memcpyKinds;
    std::string failCreateTagPrefix;
    bool nullHostContext = false;
};

inline CcuLaunchTestStubState& GetCcuLaunchTestStubState()
{
    static CcuLaunchTestStubState state;
    return state;
}
} // namespace mc2_ops_hccl
#endif // CCU_LAUNCH_TEST_STUB_H
