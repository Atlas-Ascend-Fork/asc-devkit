/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCL_CCU_REDUCE_SCATTER_SEQUENCE_ADAPTER_H
#define HCCL_CCU_REDUCE_SCATTER_SEQUENCE_ADAPTER_H

#include "ccu_fixture.h"
#include "ccu_kernel_proxy.h"
#include "ccu_kernel_kfc_reduce_scatter_mesh1d_mem2mem.h"
#include "ccu_kernel_kfc_reduce_scatter_sequence_nhr1d_mem2mem.h"

#include <array>
#include <map>
#include <vector>

namespace HcclSim {
namespace CcuSt {

// mission0（框内 mesh）与共享 CcuReduceScatterMesh1DMem2MemKernel 的 21 个形参一一对应
constexpr uint32_t RS_SEQ_INTRA_TASK_ARG_COUNT = 22;
// mission1（框间薄包装）与 CcuKfcReduceScatterSequenceNHR1DMem2MemKernel 的 10 个形参一一对应
constexpr uint32_t RS_SEQ_INTER_TASK_ARG_COUNT = 17;

// 框内 kernelArg（CcuKernelArgKfcRsSequenceMesh1DMem2Mem）重建的 sim 配置
struct ReduceScatterSeqIntraKernelConfig {
    uint32_t rankSizeLevel0{0}; // L0
    uint32_t rankIdxLevel0{0};  // idx0
    uint32_t rankSizeLevel1{0}; // L1
    uint32_t globalRank{0};     // sim Program 校验用（kernel 形参仍传组内维度）
    uint32_t globalRankSize{0};
    HcclDataType dataType{HCCL_DATA_TYPE_FP16};
    HcclDataType outputType{HCCL_DATA_TYPE_FP16};
    HcclReduceOp reduceType{HCCL_REDUCE_SUM};
    std::vector<ChannelHandle> channels; // 框内 fullmesh（L0-1 条）
};

// 框间 kernelArg（CcuKernelArgKfcReduceScatterNHR1DMultiJettyMem2Mem）重建的 sim 配置
struct ReduceScatterSeqInterKernelConfig {
    uint32_t rankSize{0}; // L1（同位组）
    uint32_t rankId{0};   // idx1（框号）
    uint32_t globalRank{0};
    uint32_t globalRankSize{0};
    HcclDataType dataType{HCCL_DATA_TYPE_FP16};
    HcclDataType outputType{HCCL_DATA_TYPE_FP16};
    HcclReduceOp reduceType{HCCL_REDUCE_SUM};
    std::vector<ChannelHandle> channels;
    std::vector<mc2_ops_hccl::KfcNhrStepInfo> stepInfoVector;
    std::map<uint32_t, uint32_t> rank2ChannelIdx;
};

// AIV prepare / dispatch 派生口径的 launch 参数（mission0：21 槽按 kernel 形参序）
struct ReduceScatterSeqIntraLaunchConfig {
    uint64_t inputAddress{0};
    uint64_t transitAddress{0};
    uint64_t token{0};
    uint64_t landingAddress{0};
    uint64_t sliceInputOffset{0};    // idx0*sliceSize（读对端 input 定位自己份）
    uint64_t repeatNumInv{0};        // UINT64_MAX - L1（窗口数）
    uint64_t inputRepeatStride{0};   // L0*sliceSize（全局 slice 维窗口步进）
    uint64_t outputRepeatStride{0};  // sliceSize（transit 紧凑槽步进）
    uint64_t scratchRepeatStride{0}; // L0*chunkSize（landing 槽步进）
    uint64_t chunkSize{0};
    uint64_t chunkLoopNum{0}; // UINT64_MAX - chunkCount（含尾，mesh 语义）
    uint64_t tailSize{0};
    std::array<uint64_t, 4> fullGoSize{};
    std::array<uint64_t, 4> tailGoSize{};
    uint64_t doneFlagAddress{0};
};

// mission1：10 槽按薄包装形参序
struct ReduceScatterSeqInterLaunchConfig {
    uint64_t transitAddress{0};
    uint64_t outputAddress{0};
    uint64_t token{0};
    uint64_t sliceSize{0};
    uint64_t chunkSize{0};
    uint64_t fullChunkLoopNum{0}; // UINT64_MAX - fullChunkCount（不含尾）
    uint64_t tailOffset{0};       // fullChunkCount*chunkSize（transit 与 output 同值）
    uint64_t tailSize{0};
    uint64_t doneFlagAddress{0};
    std::array<uint64_t, 4> fullGo{}; // NHR 收尾 GroupCopy 的 goSize（CalcGoSize(chunkSize, 8, 32K)）
    std::array<uint64_t, 4> tailGo{}; // 同上，按 tailSize
};

Result CaptureCcuKfcReduceScatterSeqIntraKernel(void* kernelArg);
Result CaptureCcuKfcReduceScatterSeqInterKernel(void* kernelArg);
std::array<uint64_t, 4> CalculateReduceScatterSeqGoSize(uint64_t size);
std::vector<uint64_t> PrepareReduceScatterSeqIntraTaskArgs(const ReduceScatterSeqIntraLaunchConfig& config);
std::vector<uint64_t> PrepareReduceScatterSeqInterTaskArgs(const ReduceScatterSeqInterLaunchConfig& config);
ScenarioData BuildReduceScatterSequenceScenario(
    const CcuStScenario& scenario, const std::vector<KernelHandle>& handles);

} // namespace CcuSt
} // namespace HcclSim

#endif // HCCL_CCU_REDUCE_SCATTER_SEQUENCE_ADAPTER_H
