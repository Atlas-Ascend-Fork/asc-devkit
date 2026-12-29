/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCL_CCU_REDUCE_SCATTER_MESH1D_2DIE_ADAPTER_H
#define HCCL_CCU_REDUCE_SCATTER_MESH1D_2DIE_ADAPTER_H

#include "ccu_fixture.h"
#include "ccu_kernel_proxy.h"

#include <array>
#include <vector>

namespace HcclSim {
namespace CcuSt {

// 与 CcuKfcReduceScatterMesh1D2DieMem2MemKernel 的 19 个 ccu::Variable 形参一一对应
// （token 亦占一槽，KFC 直调模式下由 taskArgs 提供；双 mission 共帧共用同一组）。
constexpr uint32_t REDUCE_SCATTER_MESH_2DIE_TASK_ARG_COUNT = 19;

struct ReduceScatterMesh2DieKernelConfig {
    uint32_t rankId{0};
    uint32_t rankSize{0};
    bool isReduceToOutput{false}; // 部分和落点：true 写 output，false 写中段槽
    bool isMerger{false};         // 收尾职责：true 等旗标后合并，false 置旗标
    HcclDataType dataType{HCCL_DATA_TYPE_FP16};
    HcclDataType outputType{HCCL_DATA_TYPE_FP16};
    HcclReduceOp reduceType{HCCL_REDUCE_SUM};
    std::vector<ChannelHandle> channels; // 按组成员顺序（跳过自身）
    std::vector<uint32_t> subRankGroup;  // 本 die 组成员表
};

struct ReduceScatterMesh2DieLaunchConfig {
    uint64_t inputAddress{0};
    uint64_t outputAddress{0};
    uint64_t token{0};
    uint64_t scratchAddress{0};
    uint64_t currentRankSliceInputOffset{0};
    uint64_t inputSliceStride{0};
    uint64_t sliceSize{0};
    uint64_t inputRepeatStride{0};
    uint64_t outputRepeatStride{0};
    uint64_t repeatNumVar{0};
    uint64_t isInputOutputEqual{0};
    std::array<uint64_t, 4> goSizeNormal{};
    std::array<uint64_t, 4> goSizeLast{};
};

Result CaptureCcuKfcReduceScatterMesh2DieKernel(void* kernelArg);
std::vector<uint64_t> PrepareReduceScatterMesh2DieTaskArgs(const ReduceScatterMesh2DieLaunchConfig& config);
ScenarioData BuildReduceScatterMesh2DieScenario(
    const CcuStScenario& scenario, const std::vector<KernelHandle>& handles);

} // namespace CcuSt
} // namespace HcclSim

#endif // HCCL_CCU_REDUCE_SCATTER_MESH1D_2DIE_ADAPTER_H
