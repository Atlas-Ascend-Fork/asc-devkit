/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "ccu_reduce_scatter_sequence_adapter.h"
#include "ccu_reduce_scatter.h"

#include "ccu_temp_kfc_reduce_scatter_sequence_intra.h"
#include "ccu_temp_kfc_reduce_scatter_sequence_inter.h"

#include <cstring>
#include <limits>

namespace HcclSim {
namespace CcuSt {

namespace {

// 逐元素编码小整数（1..5）为各 dtype 的精确可表示位模式（与 mesh1d adapter 同款约定）
uint64_t EncodeReduceScatterSeqElement(HcclDataType dataType, uint32_t value)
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

void* ConvertReduceScatterSeqIntraArg(const void* kernelArg, uint32_t)
{
    if (kernelArg == nullptr) {
        return nullptr;
    }
    const auto* source = static_cast<const mc2_ops_hccl::CcuKernelArgKfcRsSequenceMesh1DMem2Mem*>(kernelArg);
    auto* config = new ReduceScatterSeqIntraKernelConfig();
    config->rankSizeLevel0 = source->rankSizeLevel0;
    config->rankIdxLevel0 = source->rankIdxLevel0;
    config->rankSizeLevel1 = source->rankSizeLevel1;
    // sim Program 需要全局 rank/rankSize（RuntimeWorld 校验），与 kernel 形参的组内维度解耦：
    // 框内组列表为全局编号，全局 rank = 框内组[框内位置]
    config->globalRankSize = source->rankSizeLevel0 * source->rankSizeLevel1;
    config->globalRank = 0U;
    if (!source->subCommRanks.empty() && !source->subCommRanks[0].empty() &&
        source->rankIdxLevel0 < source->subCommRanks[0].size()) {
        config->globalRank = source->subCommRanks[0][source->rankIdxLevel0];
    }
    config->dataType = source->opParam.DataDes.dataType;
    config->outputType = source->opParam.DataDes.outputType == HcclDataType::HCCL_DATA_TYPE_RESERVED ?
                             source->opParam.DataDes.dataType :
                             source->opParam.DataDes.outputType;
    config->reduceType = source->opParam.reduceType;
    // 通道 handle 编码 remote rank：跨 server 后组内编号 ≠ 全局编号，须用全局编号对
    // （框内组列表 subCommRanks[0] 即全局编号；kernel 内按数组序寻址不受影响）
    for (uint32_t subRank = 0; subRank < config->rankSizeLevel0; ++subRank) {
        if (subRank != config->rankIdxLevel0 && subRank < source->subCommRanks[0].size()) {
            config->channels.push_back(MakeChannel(config->globalRank, source->subCommRanks[0][subRank]));
        }
    }
    return config;
}

void* ConvertReduceScatterSeqInterArg(const void* kernelArg, uint32_t)
{
    if (kernelArg == nullptr) {
        return nullptr;
    }
    const auto* source = static_cast<const mc2_ops_hccl::CcuKernelArgKfcRsSequenceInter*>(kernelArg);
    auto* config = new ReduceScatterSeqInterKernelConfig();
    config->rankSize = static_cast<uint32_t>(source->rankSize);
    config->rankId = source->rankId;
    // 全局 rank/rankSize（sim Program 校验）：框间同位组列表为全局编号，全局 rank = 组[框号]
    config->globalRankSize = source->globalRankSize;
    config->globalRank = source->rankId;
    if (!source->subCommRanks.empty() && !source->subCommRanks[0].empty() &&
        source->rankId < source->subCommRanks[0].size()) {
        config->globalRank = source->subCommRanks[0][source->rankId];
    }
    config->dataType = source->opParam.DataDes.dataType;
    config->outputType = source->opParam.DataDes.outputType == HcclDataType::HCCL_DATA_TYPE_RESERVED ?
                             source->opParam.DataDes.dataType :
                             source->opParam.DataDes.outputType;
    config->reduceType = source->opParam.reduceType;
    config->stepInfoVector = source->stepInfoVector;
    config->rank2ChannelIdx = source->rank2ChannelIdx;
    // 通道 handle 用全局编号对（同位组列表为全局编号；kernel 内按数组序寻址不受影响）
    if (!source->subCommRanks.empty() && !source->subCommRanks[0].empty()) {
        for (const auto& entry : source->rank2ChannelIdx) {
            if (entry.first != config->rankId && entry.first < source->subCommRanks[0].size()) {
                config->channels.push_back(MakeChannel(config->globalRank, source->subCommRanks[0][entry.first]));
            }
        }
    }
    return config;
}

bool g_registered = []() {
    RegisterCaptureFunction(
        "CcuKernelKfcReduceScatterSequenceMesh1DMem2Mem", CaptureCcuKfcReduceScatterSeqIntraKernel,
        ConvertReduceScatterSeqIntraArg,
        [](void* pointer) { delete static_cast<ReduceScatterSeqIntraKernelConfig*>(pointer); });
    RegisterCaptureFunction(
        "CcuKernelKfcReduceScatterSequenceNHR1DMem2Mem", CaptureCcuKfcReduceScatterSeqInterKernel,
        ConvertReduceScatterSeqInterArg,
        [](void* pointer) { delete static_cast<ReduceScatterSeqInterKernelConfig*>(pointer); });
    CcuStReduceScatter::RegisterVariant("CcuSchedReduceScatterSequenceMeshNHR", BuildReduceScatterSequenceScenario);
    return true;
}();

} // namespace

namespace {
// V1 parallelParam 位布局与 mesh1d adapter 同源（GetParallelParam：repeat<<55 | loopIdx<<48 | total<<41）
uint64_t PackParallelParameters(uint64_t repeatNum, uint64_t repeatLoopIndex, uint64_t totalLoopNum)
{
    constexpr uint64_t mask = 0x7f;
    return ((repeatNum & mask) << 55U) | ((repeatLoopIndex & mask) << 48U) | ((totalLoopNum & mask) << 41U);
}
} // namespace

namespace {
std::array<uint64_t, 4> CalculateReduceScatterSeqGoSizeImpl(uint64_t size, uint64_t loopSize, uint64_t memSlice)
{
    const uint64_t fullLoops = size / loopSize;
    const uint64_t remaining = size % loopSize;
    const uint64_t slices = remaining / memSlice;
    const uint64_t residual = remaining % memSlice;
    std::array<uint64_t, 4> result{{fullLoops * loopSize, fullLoops, 0, 0}};
    if (slices != 0 && residual == 0) {
        result[2] = PackParallelParameters(slices - 1, 0, 1);
        result[3] = memSlice;
    } else if (slices == 0 && residual != 0) {
        result[2] = PackParallelParameters(0, 0, 1);
        result[3] = residual;
    } else if (slices != 0) {
        result[2] = PackParallelParameters(slices - 1, 1, 2);
        result[3] = residual;
    }
    return result;
}
} // namespace

// 与宿主 CcuPrepareForReduceScatterSequenceM2M 的 CalcGoSize(x, 8, 32768) 参数对齐（框间 NHR 收尾拷贝，SoleNHR 同口径）
std::array<uint64_t, 4> CalculateReduceScatterSeqNhrGoSize(uint64_t size)
{
    return CalculateReduceScatterSeqGoSizeImpl(size, 8ULL * 32768ULL, 32768ULL);
}

// 与宿主 CcuPrepareForReduceScatterSequenceM2M 的 CalcGoSize(x, 16, 4096) 参数对齐
std::array<uint64_t, 4> CalculateReduceScatterSeqGoSize(uint64_t size)
{
    return CalculateReduceScatterSeqGoSizeImpl(size, 16ULL * 4096, 4096);
}

Result CaptureCcuKfcReduceScatterSeqIntraKernel(void* kernelArg)
{
    if (kernelArg == nullptr) {
        return Result::PARAM_ERROR;
    }
    const auto& config = *static_cast<ReduceScatterSeqIntraKernelConfig*>(kernelArg);
    if (config.rankSizeLevel0 < 2 || config.rankIdxLevel0 >= config.rankSizeLevel0 || config.rankSizeLevel1 < 2 ||
        config.channels.size() != config.rankSizeLevel0 - 1U) {
        return Result::PARAM_ERROR;
    }
    std::array<AscendC::ccu::variable, RS_SEQ_INTRA_TASK_ARG_COUNT> arguments;
    for (uint32_t index = 0; index < arguments.size(); ++index) {
        if (AscendC::ccu::load_arg(arguments[index], index) != Result::SUCCESS) {
            return Result::CONTRACT_ERROR;
        }
    }
    CompilerContext::Current().ConfigureProgram(config.globalRank, config.globalRankSize, config.channels);
    const CcuResult result = mc2_ops_hccl::CcuKfcReduceScatterSequenceMesh1DMem2MemKernel(
        arguments[0], arguments[1], arguments[2], arguments[3], arguments[4], arguments[5], arguments[6], arguments[7],
        arguments[8], arguments[9], arguments[10], arguments[11], arguments[12], arguments[13], arguments[14],
        arguments[15], arguments[16], arguments[17], arguments[18], arguments[19], arguments[20], arguments[21],
        config.channels.data(), static_cast<uint32_t>(config.channels.size()), config.rankSizeLevel0,
        config.rankIdxLevel0, config.dataType, config.outputType, config.reduceType);
    return result == CCU_SUCCESS ? Result::SUCCESS : Result::CONTRACT_ERROR;
}

Result CaptureCcuKfcReduceScatterSeqInterKernel(void* kernelArg)
{
    if (kernelArg == nullptr) {
        return Result::PARAM_ERROR;
    }
    const auto& config = *static_cast<ReduceScatterSeqInterKernelConfig*>(kernelArg);
    if (config.rankSize < 2 || config.rankId >= config.rankSize ||
        config.channels.size() != config.rank2ChannelIdx.size() || config.stepInfoVector.empty()) {
        return Result::PARAM_ERROR;
    }
    std::array<AscendC::ccu::variable, RS_SEQ_INTER_TASK_ARG_COUNT> arguments;
    for (uint32_t index = 0; index < arguments.size(); ++index) {
        if (AscendC::ccu::load_arg(arguments[index], index) != Result::SUCCESS) {
            return Result::CONTRACT_ERROR;
        }
    }
    CompilerContext::Current().ConfigureProgram(config.globalRank, config.globalRankSize, config.channels);
    constexpr uint32_t jettyNum = 1U; // 与框间模板 portNum 一致
    const CcuResult result = mc2_ops_hccl::CcuKfcReduceScatterSequenceNHR1DMem2MemKernel(
        arguments[0], arguments[1], arguments[2], arguments[3], arguments[4], arguments[5], arguments[6], arguments[7],
        arguments[8], arguments[9], arguments[10], arguments[11], arguments[12], arguments[13], arguments[14],
        arguments[15], arguments[16], config.channels.data(), static_cast<uint32_t>(config.channels.size()),
        config.rankSize, config.rankId, config.dataType, config.outputType, config.reduceType, config.stepInfoVector,
        config.rank2ChannelIdx);
    return result == CCU_SUCCESS ? Result::SUCCESS : Result::CONTRACT_ERROR;
}

// mission0 的 22 个 taskArgs 按 kernel 形参序，模拟 AIV prepare 写 HBM + dispatch SEQ_MESH
// 发射期派生（sliceInputOffset=idx0*sliceSize、sliceOutputOffset=0、repeatNumInv=MAX-L1、
// inputRepeatStride=L0*sliceSize、outputRepeatStride=sliceSize、scratchRepeatStride=L0*chunkSize）：
// [0]=input [1]=transit [2]=token [3]=landing [4]=sliceInputOffset [5]=sliceOutputOffset(0)
// [6]=repeatNumInv [7]=inputRepeatStride [8]=outputRepeatStride [9]=scratchRepeatStride
// [10]=chunkSize [11]=chunkLoopNum(含尾) [12]=tailSize [13..16]=fullGo [17..20]=tailGo [21]=doneFlag
std::vector<uint64_t> PrepareReduceScatterSeqIntraTaskArgs(const ReduceScatterSeqIntraLaunchConfig& config)
{
    return {
        config.inputAddress,
        config.transitAddress,
        config.token,
        config.landingAddress,
        config.sliceInputOffset,
        0,
        config.repeatNumInv,
        config.inputRepeatStride,
        config.outputRepeatStride,
        config.scratchRepeatStride,
        config.chunkSize,
        config.chunkLoopNum,
        config.tailSize,
        config.fullGoSize[0],
        config.fullGoSize[1],
        config.fullGoSize[2],
        config.fullGoSize[3],
        config.tailGoSize[0],
        config.tailGoSize[1],
        config.tailGoSize[2],
        config.tailGoSize[3],
        config.doneFlagAddress};
}

// mission1 的 10 个 taskArgs 按薄包装形参序（dispatch SEQ_NHR 逐槽转发）：
// [0]=transit [1]=output [2]=token [3]=sliceSize [4]=chunkSize
// [5]=fullChunkLoopNum(不含尾) [6]=tailOffset [7]=tailOutput [8]=tailSize [9]=doneFlag
std::vector<uint64_t> PrepareReduceScatterSeqInterTaskArgs(const ReduceScatterSeqInterLaunchConfig& config)
{
    return {config.transitAddress,   config.outputAddress, config.token,     config.sliceSize,       config.chunkSize,
            config.fullChunkLoopNum, config.tailOffset,    config.tailSize,  config.doneFlagAddress, config.fullGo[0],
            config.fullGo[1],        config.fullGo[2],     config.fullGo[3], config.tailGo[0],       config.tailGo[1],
            config.tailGo[2],        config.tailGo[3]};
}

ScenarioData BuildReduceScatterSequenceScenario(const CcuStScenario& scenario, const std::vector<KernelHandle>& handles)
{
    (void)handles; // 双 mission handle 经 CcuStFixture::LastHandleGroups() 获取
    const uint32_t rankSize = CcuStFixture::CountRanks(scenario.topoMeta);
    const uint64_t typeSize = DATATYPE_SIZE_TABLE[scenario.dataType];
    const uint64_t sliceSize = scenario.count * typeSize;
    const uint64_t totalSize = sliceSize * rankSize;
    constexpr uint64_t guard = 32;
    constexpr uint64_t hcclMinSliceAlign = 128;
    // 两级维度：L0 = 框内卡数（server 0 的 phyId 数），L1 = server 数（1 superpod）
    const auto& servers = scenario.topoMeta.front();
    const uint32_t level0Size = static_cast<uint32_t>(servers.front().size());
    const uint32_t level1Size = static_cast<uint32_t>(servers.size());
    // chunk 切分：scenario.chunkBytes 非 0 时强制小 chunk 走多 chunk 路径，0 时单趟（chunk=slice 对齐截断）
    uint64_t chunkSize = scenario.chunkBytes != 0 ? scenario.chunkBytes / hcclMinSliceAlign * hcclMinSliceAlign :
                                                    sliceSize / hcclMinSliceAlign * hcclMinSliceAlign;
    if (chunkSize == 0 || chunkSize > sliceSize) {
        chunkSize = sliceSize / hcclMinSliceAlign * hcclMinSliceAlign;
    }
    if (chunkSize == 0) {
        chunkSize = hcclMinSliceAlign;
    }
    const uint64_t fullChunkCount = sliceSize == 0 ? 0 : (sliceSize - 1) / chunkSize;
    const uint64_t chunkCount = sliceSize == 0 ? 0 : fullChunkCount + 1;
    const uint64_t tailSize = sliceSize - fullChunkCount * chunkSize;
    const std::array<uint64_t, 4> fullGo = CalculateReduceScatterSeqGoSize(chunkSize);
    const std::array<uint64_t, 4> tailGo = CalculateReduceScatterSeqGoSize(tailSize);
    const std::array<uint64_t, 4> interFullGo = CalculateReduceScatterSeqNhrGoSize(chunkSize);
    const std::array<uint64_t, 4> interTailGo = CalculateReduceScatterSeqNhrGoSize(tailSize);
    const auto uint64Max = std::numeric_limits<uint64_t>::max();

    // scratch（parameter 缓冲）：[transit L1*sliceSize][landing L1*L0*chunk]（与生产 prepare 同口径），
    // 尾部追加 1 个 u64 作 done flag（生产走消息参数区存储槽，直调模式用 parameter 尾模拟同一 store/load 链路）
    const uint64_t transitSize = static_cast<uint64_t>(level1Size) * sliceSize;
    const uint64_t landingSize = static_cast<uint64_t>(level1Size) * level0Size * chunkSize;
    const uint64_t scratchUint64Count = (transitSize + landingSize + sizeof(uint64_t) - 1) / sizeof(uint64_t) + 1U;

    const uint64_t strideBytes = scenario.strideCount == 0 ?
                                     sliceSize :
                                     scenario.strideCount * typeSize; // 输入 rank 分片步长（块 q 偏移 q×本值）
    const uint64_t inputTotal = strideBytes * (rankSize - 1U) + sliceSize; // 输入缓冲按 stride 摆放后的实际占用

    ScenarioData data;
    data.memories.resize(rankSize);
    data.launches.resize(rankSize);
    data.srcOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, 0));
    data.dstOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, 0));
    data.reduceOp = scenario.reduceType;

    for (uint32_t rank = 0; rank < rankSize; ++rank) {
        RankMemory& memory = data.memories[rank];
        memory.input.assign(guard + inputTotal, 0x5a);
        memory.output.assign(guard + totalSize, 0xa5);
        memory.parameter.assign(scratchUint64Count, 0);

        for (uint32_t slice = 0; slice < rankSize; ++slice) {
            data.srcOffsets[rank][slice] = guard + slice * strideBytes;
            data.dstOffsets[rank][slice] = guard;
            for (uint64_t elem = 0; elem < scenario.count; ++elem) {
                const uint64_t base = guard + slice * strideBytes + elem * typeSize;
                const uint64_t encoded =
                    EncodeReduceScatterSeqElement(scenario.dataType, 1U + ((rank * 3U + slice * 5U + elem) % 5U));
                for (uint64_t byte = 0; byte < typeSize; ++byte) {
                    memory.input[base + byte] = static_cast<uint8_t>((encoded >> (byte * 8U)) & 0xFFU);
                }
            }
        }

        const uint32_t rankIdxLevel0 = rank % level0Size;
        const uint32_t rankIdxLevel1 = rank / level0Size;
        const uint64_t scratchAddr = memory.ParameterAddress();
        const uint64_t transitAddr = scratchAddr;
        const uint64_t landingAddr = scratchAddr + transitSize;
        const uint64_t flagAddr = scratchAddr + scratchUint64Count * sizeof(uint64_t) - sizeof(uint64_t);

        ReduceScatterSeqIntraLaunchConfig intra;
        intra.inputAddress = memory.InputAddress() + guard;
        intra.transitAddress = transitAddr;
        intra.token = 0x1000U + rank;
        intra.landingAddress = landingAddr;
        intra.sliceInputOffset = static_cast<uint64_t>(rankIdxLevel0) * strideBytes;
        intra.repeatNumInv = uint64Max - level1Size;
        intra.inputRepeatStride = static_cast<uint64_t>(level0Size) * strideBytes;
        intra.outputRepeatStride = sliceSize;
        intra.scratchRepeatStride = static_cast<uint64_t>(level0Size) * chunkSize;
        intra.chunkSize = chunkSize;
        intra.chunkLoopNum = uint64Max - chunkCount;
        intra.tailSize = tailSize;
        intra.fullGoSize = fullGo;
        intra.tailGoSize = tailGo;
        intra.doneFlagAddress = flagAddr;

        ReduceScatterSeqInterLaunchConfig inter;
        inter.transitAddress = transitAddr;
        inter.outputAddress = memory.OutputAddress() + guard;
        inter.token = 0x1000U + rank;
        inter.sliceSize = sliceSize;
        inter.chunkSize = chunkSize;
        inter.fullChunkLoopNum = uint64Max - fullChunkCount;
        inter.tailOffset = fullChunkCount * chunkSize;
        inter.tailSize = tailSize;
        inter.doneFlagAddress = flagAddr;
        inter.fullGo = interFullGo;
        inter.tailGo = interTailGo;

        // 双 mission：launches = mission0（框内，先执行置 flag），launches2 = mission1（框间，轮询 flag）
        const auto& rankHandles = CcuStFixture::LastHandleGroups()[rank];
        data.launches[rank] = RankLaunch{rankHandles.front(), PrepareReduceScatterSeqIntraTaskArgs(intra), &memory};
        if (rankHandles.size() > 1U) {
            data.launches2.resize(rankSize);
            data.launches2[rank] = RankLaunch{rankHandles[1], PrepareReduceScatterSeqInterTaskArgs(inter), &memory};
        }
    }
    return data;
}

} // namespace CcuSt
} // namespace HcclSim
