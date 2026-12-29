/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_all_to_all_multilink_adapter.h"
#include "ccu_all_to_all.h"
#include "ccu_all_to_all_mesh1d_adapter.h"
#include "ccu_kernel_kfc_server.h"
#include "ccu_kernel_utils.h"
#include "kfc_server_protocol.h"
#include "ccu_primitives_stub.h"

#include <atomic>
#include <algorithm>
#include <limits>
#include <memory>
#include <vector>

namespace HcclSim {
namespace CcuSt {

namespace {

struct AllToAllMultiLinkKfcConfig {
    mc2_ops_hccl::CcuKernelArgKfcServer kernelArg;
};

// 注册期（Convert）记录模板 CalcRes 的切分口径（单一事实源是模板 kernelArg），
// Builder（用例期）按同一口径模拟 AIV prepare 写帧
std::atomic<bool> g_a2aMultiLinkSplitByDie{false};
std::atomic<uint64_t> g_a2aMultiLinkSplitPermille{1000U};

// A2A MultiLink 在生产中经 KFC server 常驻 kernel 分发（CcuTempKfcServer 把源 kernel 就地改写为
// CcuKernelKfcServer）。sim 注册按 kernel 名查 capture；"CcuKernelKfcServer" 被多个算子的适配器
// 同名登记时按责任链处理（见 hcomm_ccu_stub.cc）：本适配器只认领 role==ALL_TO_ALL_MULTILINK 的
// kernelArg，其余返回 nullptr 交给下一家。
void* ConvertAllToAllMultiLinkArg(const void* productArg, uint32_t argNum)
{
    if (productArg == nullptr || argNum != 1U) {
        return nullptr;
    }
    const auto* source = static_cast<const mc2_ops_hccl::CcuKernelArgKfcServer*>(productArg);
    if (source->role != mc2_ops_hccl::KfcServerRole::ALL_TO_ALL_MULTILINK) {
        return nullptr;
    }
    auto* config = new AllToAllMultiLinkKfcConfig();
    config->kernelArg = *source;
    config->kernelArg.opId = ALL_TO_ALL_MULTILINK_KFC_OP_ID;
    config->kernelArg.tilingArgs.clear();
    config->kernelArg.tilingArgs.push_back(std::make_shared<mc2_ops_hccl::CcuKernelArgKfcServer>(config->kernelArg));
    g_a2aMultiLinkSplitByDie.store(source->splitByDie, std::memory_order_relaxed);
    g_a2aMultiLinkSplitPermille.store(source->dieSplitRatioPermille, std::memory_order_relaxed);
    return config;
}

bool g_registered = []() {
    RegisterCaptureFunction(
        "CcuKernelKfcServer", CaptureAllToAllMultiLinkKfcKernel, ConvertAllToAllMultiLinkArg,
        [](void* pointer) { delete static_cast<AllToAllMultiLinkKfcConfig*>(pointer); });
    CcuStAllToAll::RegisterVariant(
        "CcuSchedAllToAllSoleMeshMultiLink",
        [](const CcuStScenario& scenario, const std::vector<KernelHandle>& handles) -> ScenarioData {
            return BuildAllToAllMultiLinkScenario(scenario, handles);
        });
    return true;
}();

} // namespace

Result CaptureAllToAllMultiLinkKfcKernel(void* kernelArg)
{
    if (kernelArg == nullptr) {
        return Result::PARAM_ERROR;
    }
    auto& config = *static_cast<AllToAllMultiLinkKfcConfig*>(kernelArg);
    const auto& arg = config.kernelArg;
    if (arg.opParam.opType != HcclCMDType::HCCL_CMD_ALLTOALL ||
        arg.role != mc2_ops_hccl::KfcServerRole::ALL_TO_ALL_MULTILINK || arg.rankId >= arg.rankSize) {
        return Result::PARAM_ERROR;
    }

    std::vector<ChannelHandle> channels(arg.channels, arg.channels + arg.channelCount);
    CompilerContext::Current().ConfigureProgram(arg.rankId, static_cast<uint32_t>(arg.rankSize), channels);
    // 与生产 CcuTempKfcServer::CalcRes 一致：统一 server 入口 CcuKfcServerKernel，V1/V2 数据面由 kernel 内
    // GetCcuVersion() 分派（960 的 GroupCopy/CalGoSize 按 V2 口径）
    const CcuResult result = mc2_ops_hccl::CcuKfcServerKernel(static_cast<CcuKernelArg>(&config.kernelArg));
    return result == CCU_SUCCESS ? Result::SUCCESS : Result::CONTRACT_ERROR;
}

namespace {

// 与 AIV prepare 的 A2A 份额计算同式：按元素粒度就近取整。
uint64_t CalcMultiLinkDie0SliceSize(uint64_t fullSize, uint64_t permille, uint64_t alignUnit)
{
    if (fullSize == 0U || alignUnit == 0U || alignUnit >= fullSize) {
        return fullSize;
    }
    if (permille >= 1000U) {
        return fullSize;
    }
    const uint64_t units = fullSize / alignUnit;
    if (units == 0U) {
        return fullSize;
    }
    uint64_t rounded = (units * permille + 500U) / 1000U;
    rounded = std::max(rounded, uint64_t{1U});
    return std::min(rounded, units) * alignUnit;
}

// 参数帧与 AIV CcuPrepareForAllToAll 的 xnData 布局逐槽一致（两个 mission 读同一份帧）：
// [0]=opId [1]=input [2]=output [3]=sliceSize [4]=srcStride [5]=srcOffset（恒 0）[6]=dstOffset
// [7..10]=goSize（plain 全量自拷贝）。MultiLink 纯 CLOS 追加：[11]=die0Size [12]=die1Size
// [13]=die0SrcOffset(0) [14]=die1SrcOffset(=die0Size) [15]=die0DstOffset [16]=die1DstOffset
// [17..20]=die0GoSize [21..24]=die1GoSize。第 2 个队列项为终止哨兵（param[0]=全 1）。
void FillAllToAllMultiLinkQueue(
    RankMemory& memory, uint64_t sliceSize, uint64_t inputAddress, uint64_t outputAddress, uint64_t dstOffset,
    mc2_ops_hccl::CcuVersion ccuVersion, uint64_t alignUnit)
{
    memory.parameter.assign(ALL_TO_ALL_MULTILINK_PARAMETER_WORDS, 0U);
    memory.parameter[0] = ALL_TO_ALL_MULTILINK_KFC_OP_ID;
    memory.parameter[1] = inputAddress;
    memory.parameter[2] = outputAddress;
    memory.parameter[3] = sliceSize;
    memory.parameter[4] = sliceSize; // srcStride：strideCount=0 时 AIV 取 sliceSize
    memory.parameter[5] = 0;         // srcOffset：A2A 场景 AIV 恒写 0
    memory.parameter[6] = dstOffset; // 与 plain A2A 同式：guard 基址 + srcStride × rankId
    mc2_ops_hccl::LoopGroupConfig config{};
    config.msInterleave = mc2_ops_hccl::CCU_MS_INTERLEAVE;
    config.loopCount = mc2_ops_hccl::CCU_MS_LOCAL_COPY_LOOP_COUNT;
    config.memSlice = mc2_ops_hccl::CCU_MS_SIZE * mc2_ops_hccl::LOCAL_COPY_MS_PER_LOOP;
    // 960(CCU_V2) 的 goSize 位布局与 950(CCU_V1) 不同，须按机型口径预计算
    const auto goSize = mc2_ops_hccl::CalGoSize(sliceSize, config, ccuVersion);
    for (uint32_t i = 0; i < 4U; ++i) {
        memory.parameter[7U + i] = goSize[i];
    }
    const uint64_t permille = g_a2aMultiLinkSplitPermille.load(std::memory_order_relaxed);
    const bool splitByDie = g_a2aMultiLinkSplitByDie.load(std::memory_order_relaxed);
    const uint64_t die0Size = splitByDie ? CalcMultiLinkDie0SliceSize(sliceSize, permille, alignUnit) : sliceSize;
    const uint64_t die1Size = sliceSize - die0Size;
    memory.parameter[11] = die0Size;
    memory.parameter[12] = die1Size;
    memory.parameter[13] = 0U;
    memory.parameter[14] = die0Size;
    memory.parameter[15] = dstOffset;
    memory.parameter[16] = dstOffset + die0Size;
    const auto die0GoSize = mc2_ops_hccl::CalGoSize(die0Size, config, ccuVersion);
    const auto die1GoSize = mc2_ops_hccl::CalGoSize(die1Size, config, ccuVersion);
    for (uint32_t i = 0; i < 4U; ++i) {
        memory.parameter[17U + i] = die0GoSize[i];
        memory.parameter[21U + i] = die1GoSize[i];
    }
    // 第 2 个队列项：终止哨兵；两个 mission 的 commit 信号都已置位
    memory.parameter[ALL_TO_ALL_MULTILINK_QUEUE_PARAM_WORDS] = std::numeric_limits<uint64_t>::max();
    // 两个 mission 各自的 wait 槽（本轮 + 哨兵轮的相邻位）都预置提交信号
    for (uint32_t mission = 0; mission < ALL_TO_ALL_MULTILINK_MISSION_NUM; ++mission) {
        const uint32_t waitWord =
            ALL_TO_ALL_MULTILINK_CKE_WORD_OFFSET + mission * 2U * ALL_TO_ALL_MULTILINK_CKE_REGION_WORDS;
        memory.parameter[waitWord] = 1U;
        memory.parameter[waitWord + 1U] = 1U;
    }
}

// KFC server 的 6 个 launch 参数（与 LaunchCcuKernel 的 kfcServerArgs 同布局）：
// xnAddr / ckeAddr / dieNum / missionNum / missionIndex / token
std::vector<uint64_t> PrepareAllToAllMultiLinkServerArgs(const RankMemory& memory, uint32_t missionIndex, uint32_t rank)
{
    const uint64_t parameterAddress = memory.ParameterAddress();
    const uint64_t ckeAddress =
        parameterAddress + static_cast<uint64_t>(ALL_TO_ALL_MULTILINK_CKE_WORD_OFFSET) * sizeof(uint64_t);
    return {parameterAddress, ckeAddress, 2U, 2U, missionIndex, 0x1000U + rank};
}

} // namespace

// 双 mission：每 rank 两个注册 handle（mission0 = DIE0 组 kernel，mission1 = DIE1 组 kernel），两组 program
// 顺序 Launch（语义等价并行——两个 mission 的对端集合不相交或冗余写同一份数据，无核内交叉依赖）。
ScenarioData BuildAllToAllMultiLinkScenario(const CcuStScenario& scenario, const std::vector<KernelHandle>& handles)
{
    (void)handles; // 双 mission handle 经 CcuStFixture::LastHandleGroups() 获取
    const uint32_t rankSize = CcuStFixture::CountRanks(scenario.topoMeta);
    const uint64_t sliceSize = scenario.sizes[0][0];
    constexpr uint64_t sourceBaseOffset = 7;
    constexpr uint64_t destinationBaseOffset = 11;
    constexpr uint64_t guard = 32;

    ScenarioData data;
    data.memories.resize(rankSize);
    data.launches.resize(rankSize);
    data.srcOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, 0));
    data.dstOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, 0));

    const mc2_ops_hccl::CcuVersion ccuVersion =
        scenario.devType == DevType::DEV_TYPE_960 ? mc2_ops_hccl::CcuVersion::CCU_V2 : mc2_ops_hccl::CcuVersion::CCU_V1;
    const uint64_t inputSize = sourceBaseOffset + rankSize * sliceSize + guard;
    const uint64_t outputSize = destinationBaseOffset + rankSize * sliceSize + guard;

    for (uint32_t rank = 0; rank < rankSize; ++rank) {
        RankMemory& memory = data.memories[rank];
        memory.input.assign(inputSize, 0x5a);
        memory.output.assign(outputSize, 0xa5);
        for (uint32_t dest = 0; dest < rankSize; ++dest) {
            const uint64_t offset = sourceBaseOffset + static_cast<uint64_t>(dest) * sliceSize;
            for (uint64_t byte = 0; byte < sliceSize; ++byte) {
                memory.input[offset + byte] = static_cast<uint8_t>(17U + rank * 41U + dest * 13U + byte);
            }
            data.srcOffsets[rank][dest] = sourceBaseOffset + static_cast<uint64_t>(dest) * sliceSize;
            data.dstOffsets[rank][dest] = destinationBaseOffset + static_cast<uint64_t>(rank) * sliceSize;
        }
        const uint64_t alignUnit = DATATYPE_SIZE_TABLE[scenario.dataType];
        FillAllToAllMultiLinkQueue(
            memory, sliceSize, memory.InputAddress() + sourceBaseOffset, memory.OutputAddress(),
            destinationBaseOffset + sliceSize * rank, ccuVersion, alignUnit);
        const auto& rankHandles = CcuStFixture::LastHandleGroups()[rank];
        data.launches[rank] =
            RankLaunch{rankHandles.front(), PrepareAllToAllMultiLinkServerArgs(memory, 0U, rank), &memory};
        if (rankHandles.size() > 1U) {
            data.launches2.resize(rankSize);
            data.launches2[rank] =
                RankLaunch{rankHandles[1], PrepareAllToAllMultiLinkServerArgs(memory, 1U, rank), &memory};
        }
    }
    return data;
}

} // namespace CcuSt
} // namespace HcclSim
