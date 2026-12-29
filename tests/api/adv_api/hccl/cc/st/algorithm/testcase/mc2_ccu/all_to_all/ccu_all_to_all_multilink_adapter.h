/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef CCU_ST_ALL_TO_ALL_MULTILINK_ADAPTER_H
#define CCU_ST_ALL_TO_ALL_MULTILINK_ADAPTER_H

#include "ccu_kernel_proxy.h"
#include "ccu_fixture.h"

#include <array>
#include <cstdint>
#include <vector>

namespace HcclSim {
namespace CcuSt {

// A2A MultiLink 的帧由 AIV CcuPrepareForAllToAll 写入、KFC dispatch 逐槽转发给 CcuAllToAllMesh2DieKernel，
// 共 11 个 u64 槽（[0]=opId [1]=input [2]=output [3]=sliceSize [4]=srcStride [5]=srcOffset [6]=dstOffset
// [7..10]=goSize）
constexpr uint32_t ALL_TO_ALL_MULTILINK_FRAME_WORDS = 11;
// sim 的 KFC 队列规格（与 ccu_all_gather_kfc_server_adapter 一致）：server 每轮读 32 字、游标步进 64 字
constexpr uint32_t ALL_TO_ALL_MULTILINK_QUEUE_PARAM_WORDS = 64;
constexpr uint32_t ALL_TO_ALL_MULTILINK_QUEUE_ENTRY_COUNT = 2;
constexpr uint32_t ALL_TO_ALL_MULTILINK_CKE_WORD_OFFSET =
    ALL_TO_ALL_MULTILINK_QUEUE_PARAM_WORDS * ALL_TO_ALL_MULTILINK_QUEUE_ENTRY_COUNT;
// server 的 CompArgs 每个 mission 占 wait + record 两个 region（各 CCU_TASK_NUM_MAX 字），
// missionIndex=1 整体后移 2 个 region —— 参数区必须预留 mission 数的整数倍
constexpr uint32_t ALL_TO_ALL_MULTILINK_MISSION_NUM = 2;
constexpr uint32_t ALL_TO_ALL_MULTILINK_CKE_REGION_WORDS = 64;
constexpr uint32_t ALL_TO_ALL_MULTILINK_PARAMETER_WORDS =
    ALL_TO_ALL_MULTILINK_CKE_WORD_OFFSET + ALL_TO_ALL_MULTILINK_MISSION_NUM * 2 * ALL_TO_ALL_MULTILINK_CKE_REGION_WORDS;
// sim 里 server kernel 的 opId 取固定值，与帧首字对齐
constexpr uint64_t ALL_TO_ALL_MULTILINK_KFC_OP_ID = 1U;

// 双 mission（每 die 一个 mission）的 KFC server launch 参数：
// missionIndex 0 → DIE0 组，missionIndex 1 → DIE1 组
Result CaptureAllToAllMultiLinkKfcKernel(void* kernelArg);

// 双 die 两个 mission 的 launch 数据：mission0 / mission1 读同一份帧，rankGroup / withMyRank 的差异由
// 各自 handle 的 kernelArg 决定
ScenarioData BuildAllToAllMultiLinkScenario(const CcuStScenario& scenario, const std::vector<KernelHandle>& handles);

} // namespace CcuSt
} // namespace HcclSim

#endif // CCU_ST_ALL_TO_ALL_MULTILINK_ADAPTER_H
