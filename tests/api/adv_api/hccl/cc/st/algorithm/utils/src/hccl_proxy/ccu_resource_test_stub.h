/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef CCU_RESOURCE_TEST_STUB_H
#define CCU_RESOURCE_TEST_STUB_H

#include <functional>
#include <map>
#include <utility>
#include <vector>
#include "acl/acl_rt.h"
#include "hccl_res.h"
#include "runtime/stream.h"

struct CcuCaptureInfoStub {
    aclError result = ACL_SUCCESS;
    aclmdlRICaptureStatus status = ACL_MODEL_RI_CAPTURE_STATUS_NONE;
    aclmdlRI model = nullptr;
};

struct CcuResourceTestStubState {
    bool enabled = false;
    std::map<aclrtStream, CcuCaptureInfoStub> captureInfo;
    std::vector<std::pair<aclrtStream, aclmdlRI>> addedStreams;
    rtError_t addStreamResult = RT_ERROR_NONE;
    std::function<HcclResult(HcclComm, ThreadHandle, void*, uint32_t, void**)> threadResQuery;
    HcclResult createContextResult = HCCL_SUCCESS;
    bool nullCreatedContext = false;
    HcclResult getBufferResult = HCCL_SUCCESS;
};

CcuResourceTestStubState& GetCcuResourceTestStubState();
void ResetCcuResourceTestStubState();

#endif // CCU_RESOURCE_TEST_STUB_H
