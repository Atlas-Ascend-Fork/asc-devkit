/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef CCU_ST_ALL_TO_ALL_V_MULTILINK_ADAPTER_H
#define CCU_ST_ALL_TO_ALL_V_MULTILINK_ADAPTER_H

#include "ccu_kernel_proxy.h"
#include "ccu_fixture.h"

#include <cstdint>
#include <vector>

namespace HcclSim {
namespace CcuSt {

// sim 里 server kernel 的 opId 取固定值，与帧首字对齐（与 A2A MultiLink 适配器同值）
constexpr uint64_t ALL_TO_ALL_V_MULTILINK_KFC_OP_ID = 1U;

Result CaptureAllToAllVMultiLinkKfcKernel(void* kernelArg);
uint64_t CalcA2avMultiLinkDie0SliceSize(uint64_t fullSize, uint64_t permille, uint64_t alignUnit);
// 双 mission（每 die 一个 mission）：mission0 / mission1 读同一份帧与同一张 msgExt 表
ScenarioData BuildAllToAllVMultiLinkScenario(const CcuStScenario& scenario, const std::vector<KernelHandle>& handles);

} // namespace CcuSt
} // namespace HcclSim

#endif // CCU_ST_ALL_TO_ALL_V_MULTILINK_ADAPTER_H
