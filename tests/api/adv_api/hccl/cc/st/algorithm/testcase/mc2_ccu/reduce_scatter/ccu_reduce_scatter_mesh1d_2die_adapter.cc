/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_reduce_scatter_mesh1d_2die_adapter.h"

#include "ccu_reduce_scatter.h"
#include "ccu_reduce_scatter_mesh1d_adapter.h"
#include "ccu_primitives_stub.h"
#include "ccu_temp_kfc_reduce_scatter_mesh1d_2die_mem2mem.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <map>
#include <mutex>

namespace HcclSim {
namespace CcuSt {
namespace {

// 产品kernelArg（CcuKernelArgKfcReduceScatterMesh1D2Die）→ ST运行配置，并按 mission 归档：
// mesh mission 的组成员表含自身（模板 myRank_ 追加 meshDie 组尾），据此区分两侧（槽 0=mesh/1=clos）。
// 归档供后注册的 mission 合并编译双 mission 程序（真实 KFC 双 die 并行，kernel 内的跨 mission
// 事件在同一 program 内顺序消费，是并行执行的一个合法线性化）。
std::mutex g_mesh2DieStoreMutex;
std::map<uint32_t, std::array<ReduceScatterMesh2DieKernelConfig, 2U>> g_mesh2DieStore; // rank -> {mesh, clos}

ReduceScatterMesh2DieKernelConfig MakeConfig(const void* productArg)
{
    const auto* source = static_cast<const mc2_ops_hccl::CcuKernelArgKfcReduceScatterMesh1D2Die*>(productArg);
    ReduceScatterMesh2DieKernelConfig config;
    config.rankId = source->rankId;
    config.rankSize = source->rankSize;
    config.isReduceToOutput = source->isReduceToOutput;
    config.isMerger = source->isMerger;
    config.dataType = source->opParam.DataDes.dataType;
    config.outputType = source->opParam.DataDes.outputType == HcclDataType::HCCL_DATA_TYPE_RESERVED ?
                            source->opParam.DataDes.dataType :
                            source->opParam.DataDes.outputType;
    config.reduceType = source->opParam.reduceType;
    config.subRankGroup = source->subRankGroup;
    for (uint32_t member : config.subRankGroup) {
        if (member != config.rankId) {
            config.channels.push_back(MakeChannel(config.rankId, member));
        }
    }
    return config;
}

bool MissionIsMesh(const ReduceScatterMesh2DieKernelConfig& config)
{
    return std::find(config.subRankGroup.begin(), config.subRankGroup.end(), config.rankId) !=
           config.subRankGroup.end();
}

void* ConvertReduceScatterMesh2DieArg(const void* productArg, uint32_t)
{
    if (productArg == nullptr) {
        return nullptr;
    }
    ReduceScatterMesh2DieKernelConfig config = MakeConfig(productArg);
    const bool isMesh = MissionIsMesh(config);
    {
        std::lock_guard<std::mutex> lock(g_mesh2DieStoreMutex);
        g_mesh2DieStore[config.rankId][isMesh ? 0U : 1U] = config;
    }
    return new ReduceScatterMesh2DieKernelConfig(config);
}

bool ValidateConfig(const ReduceScatterMesh2DieKernelConfig& config)
{
    const uint32_t nonSelfCount =
        static_cast<uint32_t>(config.subRankGroup.size()) -
        static_cast<uint32_t>(std::count(config.subRankGroup.begin(), config.subRankGroup.end(), config.rankId));
    return config.rankSize >= 2U && config.rankId < config.rankSize && !config.subRankGroup.empty() &&
           nonSelfCount == config.channels.size() && config.subRankGroup.size() <= 16U;
}

CcuResult CallMesh2DieKernel(
    const std::array<AscendC::ccu::variable, REDUCE_SCATTER_MESH_2DIE_TASK_ARG_COUNT>& arguments,
    const ReduceScatterMesh2DieKernelConfig& config)
{
    AscendC::ccu::variable goSizeNormal[4] = {arguments[11], arguments[12], arguments[13], arguments[14]};
    AscendC::ccu::variable goSizeLast[4] = {arguments[15], arguments[16], arguments[17], arguments[18]};
    const HcclDataType dataType = config.dataType;
    const HcclDataType outputType = config.outputType;
    const HcclReduceOp reduceType = config.reduceType;
    return mc2_ops_hccl::CcuKfcReduceScatterMesh1D2DieMem2MemKernel(
        arguments[0], arguments[1], arguments[2], arguments[3], arguments[4], arguments[5], arguments[6], arguments[7],
        arguments[8], arguments[9], arguments[10], goSizeNormal, goSizeLast, config.channels.data(),
        static_cast<uint32_t>(config.channels.size()), config.rankSize, config.rankId, dataType, outputType, reduceType,
        config.subRankGroup.data(), static_cast<uint32_t>(config.subRankGroup.size()), config.isReduceToOutput,
        config.isMerger);
}

bool g_registered = []() {
    RegisterCaptureFunction(
        "CcuKernelKfcReduceScatterMesh1D2DieMem2Mem", CaptureCcuKfcReduceScatterMesh2DieKernel,
        ConvertReduceScatterMesh2DieArg,
        [](void* pointer) { delete static_cast<ReduceScatterMesh2DieKernelConfig*>(pointer); });
    CcuStReduceScatter::RegisterVariant("CcuSchedReduceScatterSoleMesh2Die", BuildReduceScatterMesh2DieScenario);
    return true;
}();

} // namespace

// 双 mission 各注册一个 handle；clos 侧（后注册）取归档的两侧 config 合并编译为单 program：
// 置位侧（isMerger=false，产物落盘后 record 事件）在前、合并侧（isMerger=true，等事件后并入
// output）在后。mesh 侧 handle 的 program 只编译自身 mission（builder 不发射）。注册顺序为产品
// dieIdOrder {meshDieId, closDieId}，故 builder 取每 rank 的末位 handle。
Result CaptureCcuKfcReduceScatterMesh2DieKernel(void* kernelArg)
{
    if (kernelArg == nullptr) {
        return Result::PARAM_ERROR;
    }
    const auto& config = *static_cast<ReduceScatterMesh2DieKernelConfig*>(kernelArg);
    if (!ValidateConfig(config)) {
        return Result::PARAM_ERROR;
    }
    std::array<AscendC::ccu::variable, REDUCE_SCATTER_MESH_2DIE_TASK_ARG_COUNT> arguments;
    for (uint32_t index = 0; index < arguments.size(); ++index) {
        if (AscendC::ccu::load_arg(arguments[index], index) != Result::SUCCESS) {
            return Result::CONTRACT_ERROR;
        }
    }

    bool isMesh = MissionIsMesh(config);
    ReduceScatterMesh2DieKernelConfig peerConfig;
    bool peerFound = false;
    {
        std::lock_guard<std::mutex> lock(g_mesh2DieStoreMutex);
        const auto entry = g_mesh2DieStore.find(config.rankId);
        if (entry != g_mesh2DieStore.end()) {
            peerConfig = entry->second[isMesh ? 1U : 0U];
            peerFound = !peerConfig.subRankGroup.empty();
        }
    }

    std::vector<ChannelHandle> channels = config.channels;
    CcuResult result;
    if (isMesh || !peerFound) {
        CompilerContext::Current().ConfigureProgram(config.rankId, config.rankSize, channels);
        result = CallMesh2DieKernel(arguments, config);
    } else {
        // 合并 program 通道取两侧并集（channelVariables 按对端懒注册，双侧 mission 均需占位）
        channels.insert(channels.end(), peerConfig.channels.begin(), peerConfig.channels.end());
        CompilerContext::Current().ConfigureProgram(config.rankId, config.rankSize, channels);
        // kernel PreSync 交换 scratch 变量（SCRATCH_XN_ID=1）但对端 InitResource 只 get_res input/token，
        // 桩世界远端占位按 get_res 懒注册——为并集通道补 scratch 占位（对端关系对称，双侧齐全）
        constexpr uint32_t MESH_2DIE_SCRATCH_XN_ID = 1U;
        for (ChannelHandle channel : channels) {
            CompilerContext::Current().GetChannelVariable(channel, MESH_2DIE_SCRATCH_XN_ID);
        }
        const bool thisIsSigner = !config.isMerger;
        const ReduceScatterMesh2DieKernelConfig& signer = thisIsSigner ? config : peerConfig;
        const ReduceScatterMesh2DieKernelConfig& merger = thisIsSigner ? peerConfig : config;
        result = CallMesh2DieKernel(arguments, signer);
        if (result == CCU_SUCCESS) {
            result = CallMesh2DieKernel(arguments, merger);
        }
    }
    return result == CCU_SUCCESS ? Result::SUCCESS : Result::CONTRACT_ERROR;
}

// 19 个 taskArgs 按 kernel 形参顺序排列，模拟 AIV 侧 CcuPrepareForReduceScatterMesh1D2DieM2M
// 写入 HBM、KFC dispatch 逐槽转发的参数（双 mission 共帧）：
// [0]=input [1]=output [2]=token [3]=scratch [4]=currentRankSliceInputOffset
// [5]=inputSliceStride [6]=sliceSize [7]=inputRepeatStride [8]=outputRepeatStride
// [9]=repeatNumVar [10]=isInputOutputEqual [11..14]=goSizeNormal [15..18]=goSizeLast
std::vector<uint64_t> PrepareReduceScatterMesh2DieTaskArgs(const ReduceScatterMesh2DieLaunchConfig& config)
{
    return {
        config.inputAddress,
        config.outputAddress,
        config.token,
        config.scratchAddress,
        config.currentRankSliceInputOffset,
        config.inputSliceStride,
        config.sliceSize,
        config.inputRepeatStride,
        config.outputRepeatStride,
        config.repeatNumVar,
        config.isInputOutputEqual,
        config.goSizeNormal[0],
        config.goSizeNormal[1],
        config.goSizeNormal[2],
        config.goSizeNormal[3],
        config.goSizeLast[0],
        config.goSizeLast[1],
        config.goSizeLast[2],
        config.goSizeLast[3]};
}

namespace {

// 逐元素编码小整数（1..5）为各 dtype 的精确可表示常规幅值位模式（避开 denormal 的偏差）
uint64_t EncodeMesh2DieElement(HcclDataType dataType, uint32_t value)
{
    switch (dataType) {
        case HCCL_DATA_TYPE_FP16: {
            static const uint16_t fp16Table[6] = {0, 0x3C00, 0x4000, 0x4200, 0x4400, 0x4500};
            return fp16Table[value];
        }
        case HCCL_DATA_TYPE_BFP16: {
            static const uint16_t bfp16Table[6] = {0, 0x3F80, 0x4000, 0x4040, 0x4080, 0x40A0};
            return bfp16Table[value];
        }
        case HCCL_DATA_TYPE_FP32: {
            const float f = static_cast<float>(value);
            uint32_t bits = 0;
            std::memcpy(&bits, &f, sizeof(bits));
            return bits;
        }
        default:
            return value;
    }
}

} // namespace

ScenarioData BuildReduceScatterMesh2DieScenario(const CcuStScenario& scenario, const std::vector<KernelHandle>& handles)
{
    (void)handles; // 双 mission 合并 program 挂在每 rank 末位 handle（clos，后注册），经 LastHandleGroups 获取
    const uint32_t rankSize = CcuStFixture::CountRanks(scenario.topoMeta);
    const uint64_t typeSize = DATATYPE_SIZE_TABLE[scenario.dataType];
    const uint64_t sliceSize = scenario.count * typeSize;
    // AIV prepare（CcuPrepareForReduceScatterMesh1D2DieM2M）同口径：strideCount 元素数换算字节
    const uint64_t sliceStride = scenario.strideCount == 0 ? sliceSize : scenario.strideCount * typeSize;
    const uint64_t totalSize = sliceSize * rankSize; // scratch 槽布局恒紧凑（槽号 = 全局 rank，每槽 sliceSize）
    constexpr uint64_t guard = 32;

    ScenarioData data;
    data.memories.resize(rankSize);
    data.launches.resize(rankSize);
    data.srcOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, 0));
    data.dstOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, 0));
    data.reduceOp = scenario.reduceType;

    for (uint32_t rank = 0; rank < rankSize; ++rank) {
        RankMemory& memory = data.memories[rank];
        // 输入按带间距布局：段起点 = slice × sliceStride，gap 区留 0x5a 垃圾（偏移错即读穿，对拍出红）
        // strideCount 小于 count 时按 count 占位，避免写入越界
        memory.input.assign(guard + std::max(sliceStride, sliceSize) * rankSize, 0x5a);
        memory.output.assign(guard + sliceSize, 0xa5);
        // scratch：rankSize 槽 × sliceSize（槽号 = 全局 rank），含中段槽（rankSize/2）
        const uint64_t scratchBytes = totalSize;
        const uint64_t scratchWords = (scratchBytes + sizeof(uint64_t) - 1) / sizeof(uint64_t);
        memory.parameter.resize(scratchWords);

        for (uint32_t slice = 0; slice < rankSize; ++slice) {
            data.srcOffsets[rank][slice] = guard + slice * sliceStride;
            data.dstOffsets[rank][slice] = guard;
            for (uint64_t elem = 0; elem < scenario.count; ++elem) {
                const uint64_t base = guard + slice * sliceStride + elem * typeSize;
                const uint64_t encoded =
                    EncodeMesh2DieElement(scenario.dataType, 1U + ((rank * 3U + slice * 5U + elem) % 5U));
                for (uint64_t byte = 0; byte < typeSize; ++byte) {
                    memory.input[base + byte] = static_cast<uint8_t>((encoded >> (byte * 8U)) & 0xFFU);
                }
            }
        }

        // 与 AIV prepare 同口径：CalcGoSize(sliceSize, 16, 4096)、单轮（repeatNumVar=UINT64_MAX-1）、
        // currentRankSliceInputOffset = sliceStride * rankId（GeneArgs 修复口径，紧凑布局时退化 sliceSize×rankId）、
        // 双 repeat stride=0
        ReduceScatterMesh2DieLaunchConfig config;
        config.inputAddress = memory.InputAddress() + guard;
        config.outputAddress = memory.OutputAddress() + guard;
        config.token = 0x1000U + rank;
        config.scratchAddress = memory.ParameterAddress();
        config.currentRankSliceInputOffset = rank * sliceStride;
        config.inputSliceStride = sliceStride;
        config.sliceSize = sliceSize;
        config.inputRepeatStride = 0;
        config.outputRepeatStride = 0;
        config.repeatNumVar = std::numeric_limits<uint64_t>::max() - 1U;
        config.isInputOutputEqual = 0;
        const std::array<uint64_t, 4> goSize = CalculateReduceScatterMeshGoSize(sliceSize);
        config.goSizeNormal = goSize;
        config.goSizeLast = goSize;
        const auto& rankHandles = CcuStFixture::LastHandleGroups()[rank];
        data.launches[rank] = RankLaunch{rankHandles.back(), PrepareReduceScatterMesh2DieTaskArgs(config), &memory};
    }
    return data;
}

} // namespace CcuSt
} // namespace HcclSim
