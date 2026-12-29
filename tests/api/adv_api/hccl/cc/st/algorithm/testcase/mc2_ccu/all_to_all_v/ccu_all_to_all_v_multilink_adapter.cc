/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_all_to_all_v_multilink_adapter.h"
#include "ccu_all_to_all.h"
#include "ccu_all_to_all_v.h"
#include "ccu_all_to_all_multilink_adapter.h"
#include "ccu_all_to_all_v_mesh1d_adapter.h"
#include "ccu_kernel_kfc_server.h"
#include "ccu_kernel_utils.h"
#include "kfc_server_protocol.h"

#include <atomic>
#include <algorithm>
#include <limits>
#include <memory>
#include <vector>

namespace HcclSim {
namespace CcuSt {

namespace {

struct AllToAllVMultiLinkKfcConfig {
    mc2_ops_hccl::CcuKernelArgKfcServer kernelArg;
};

// 注册期（Convert）记录模板 CalcRes 的切分口径（单一事实源是模板 kernelArg）
std::atomic<bool> g_a2avMultiLinkSplitByDie{false};
std::atomic<uint64_t> g_a2avMultiLinkSplitPermille{1000U};

// A2AV MultiLink 在生产中经 KFC server 常驻 kernel 分发（同 A2A MultiLink）。本适配器只认领
// role==ALL_TO_ALL_V_MULTILINK 的 kernelArg；"CcuKernelKfcServer" 的同名登记按责任链处理。
void* ConvertAllToAllVMultiLinkArg(const void* productArg, uint32_t argNum)
{
    if (productArg == nullptr || argNum != 1U) {
        return nullptr;
    }
    const auto* source = static_cast<const mc2_ops_hccl::CcuKernelArgKfcServer*>(productArg);
    if (source->role != mc2_ops_hccl::KfcServerRole::ALL_TO_ALL_V_MULTILINK) {
        return nullptr;
    }
    auto* config = new AllToAllVMultiLinkKfcConfig();
    config->kernelArg = *source;
    config->kernelArg.opId = ALL_TO_ALL_V_MULTILINK_KFC_OP_ID;
    config->kernelArg.tilingArgs.clear();
    config->kernelArg.tilingArgs.push_back(std::make_shared<mc2_ops_hccl::CcuKernelArgKfcServer>(config->kernelArg));
    g_a2avMultiLinkSplitByDie.store(source->splitByDie, std::memory_order_relaxed);
    g_a2avMultiLinkSplitPermille.store(source->dieSplitRatioPermille, std::memory_order_relaxed);
    return config;
}

bool g_registered = []() {
    RegisterCaptureFunction(
        "CcuKernelKfcServer", CaptureAllToAllVMultiLinkKfcKernel, ConvertAllToAllVMultiLinkArg,
        [](void* pointer) { delete static_cast<AllToAllVMultiLinkKfcConfig*>(pointer); });
    CcuStAllToAllV::RegisterVariant(
        "CcuSchedAllToAllVSoleMeshMultiLink",
        [](const CcuStScenario& scenario, const std::vector<KernelHandle>& handles) -> ScenarioData {
            return BuildAllToAllVMultiLinkScenario(scenario, handles);
        });
    return true;
}();

} // namespace

Result CaptureAllToAllVMultiLinkKfcKernel(void* kernelArg)
{
    if (kernelArg == nullptr) {
        return Result::PARAM_ERROR;
    }
    auto& config = *static_cast<AllToAllVMultiLinkKfcConfig*>(kernelArg);
    const auto& arg = config.kernelArg;
    if (arg.opParam.opType != HcclCMDType::HCCL_CMD_ALLTOALLV ||
        arg.role != mc2_ops_hccl::KfcServerRole::ALL_TO_ALL_V_MULTILINK || arg.rankId >= arg.rankSize) {
        return Result::PARAM_ERROR;
    }

    std::vector<ChannelHandle> channels(arg.channels, arg.channels + arg.channelCount);
    CompilerContext::Current().ConfigureProgram(arg.rankId, static_cast<uint32_t>(arg.rankSize), channels);
    // 与生产 CcuTempKfcServer::CalcRes 一致：统一 server 入口 CcuKfcServerKernel，V1/V2 数据面由 kernel 内
    // GetCcuVersion() 分派（960 的 GroupCopy/CalGoSize 按 V2 口径）
    const CcuResult result = mc2_ops_hccl::CcuKfcServerKernel(static_cast<CcuKernelArg>(&config.kernelArg));
    return result == CCU_SUCCESS ? Result::SUCCESS : Result::CONTRACT_ERROR;
}

// 帧布局与 AIV CcuPrepareForAllToAllV 的 xnData 一致（两个 mission 读同一份帧）：
// [0]=opId [1]=input [2]=output [3][4]=0 [5..8]=goSize（plain 全量尾块）[9]=msgExt 首地址；
// MultiLink 纯 CLOS 追加 [10..13]=die0 自拷贝 goSize、[14..17]=die1 自拷贝 goSize。
// msgExt 表：die0 表在 msgExt 基址、die1 表紧随其后（各 rankSize 条、每条 4 个 u64：
// tailSize / loopNum / sendOffset / recvOffset），与 AssembleHcclMsgExtForCCU 同式；
// 第 2 个队列项为终止哨兵（param[0]=全 1）。
constexpr uint32_t ALL_TO_ALL_V_MULTILINK_EXT_FIELD_COUNT = 4U;
constexpr uint32_t ALL_TO_ALL_V_MULTILINK_DIE_TABLES = 2U;
constexpr uint64_t ALL_TO_ALL_V_MULTILINK_EXT_BASE_WORD = ALL_TO_ALL_MULTILINK_PARAMETER_WORDS;
constexpr uint64_t ALL_TO_ALL_V_MULTILINK_BLOCK_SIZE = 256ULL * 1024ULL * 1024ULL;

uint64_t CalcA2avMultiLinkDie0SliceSize(uint64_t fullSize, uint64_t permille, uint64_t alignUnit)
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

namespace {

// 与 AIV prepare 的 CalcGoSize 同参数（loopCount=8, memSlice=4096*8=32KiB），
// 960(CCU_V2) 的 parallel 位布局与 950(CCU_V1) 不同，须按机型口径预计算
std::array<uint64_t, 4> CalcA2avMultiLinkGoSize(uint64_t size, mc2_ops_hccl::CcuVersion ccuVersion)
{
    mc2_ops_hccl::LoopGroupConfig config{};
    config.msInterleave = mc2_ops_hccl::CCU_MS_INTERLEAVE;
    config.loopCount = mc2_ops_hccl::CCU_MS_LOCAL_COPY_LOOP_COUNT;
    config.memSlice = mc2_ops_hccl::CCU_MS_SIZE * mc2_ops_hccl::LOCAL_COPY_MS_PER_LOOP;
    const auto goSize = mc2_ops_hccl::CalGoSize(size, config, ccuVersion);
    return {goSize[0], goSize[1], goSize[2], goSize[3]};
}

void FillAllToAllVMultiLinkQueue(
    RankMemory& memory, uint32_t rank, uint32_t rankSize, const std::vector<uint64_t>& sendOffsets,
    const std::vector<uint64_t>& recvOffsets, const CcuStScenario& scenario, uint64_t inputAddress,
    uint64_t outputAddress, mc2_ops_hccl::CcuVersion ccuVersion)
{
    // recv size 需按对端视角的 sizes[peer][rank]（每对端 recvCounts[peer]），
    // 由各调用方通过 scenario.sizes[peer][rank] 提供
    const uint64_t permille = g_a2avMultiLinkSplitPermille.load(std::memory_order_relaxed);
    const bool splitByDie = g_a2avMultiLinkSplitByDie.load(std::memory_order_relaxed);
    const uint64_t alignUnit = DATATYPE_SIZE_TABLE[scenario.dataType];
    memory.parameter.assign(
        ALL_TO_ALL_V_MULTILINK_EXT_BASE_WORD + static_cast<uint64_t>(rankSize) *
                                                   ALL_TO_ALL_V_MULTILINK_EXT_FIELD_COUNT *
                                                   ALL_TO_ALL_V_MULTILINK_DIE_TABLES,
        0U);
    memory.parameter[0] = ALL_TO_ALL_V_MULTILINK_KFC_OP_ID;
    memory.parameter[1] = inputAddress;
    memory.parameter[2] = outputAddress;
    memory.parameter[9] = memory.ParameterAddress() + ALL_TO_ALL_V_MULTILINK_EXT_BASE_WORD * sizeof(uint64_t);
    for (uint32_t peer = 0; peer < rankSize; ++peer) {
        const uint64_t sendSize = scenario.sizes[rank][peer];
        const uint64_t recvSize = scenario.sizes[peer][rank];
        const uint64_t send0 = CalcA2avMultiLinkDie0SliceSize(sendSize, permille, alignUnit);
        const uint64_t send1 = sendSize - send0;
        const uint64_t recv0 = CalcA2avMultiLinkDie0SliceSize(recvSize, permille, alignUnit);
        const uint64_t sendOffset = sendOffsets[peer];
        const uint64_t recvOffset = recvOffsets[peer];
        const uint64_t die0Word =
            ALL_TO_ALL_V_MULTILINK_EXT_BASE_WORD + static_cast<uint64_t>(peer) * ALL_TO_ALL_V_MULTILINK_EXT_FIELD_COUNT;
        const uint64_t die1Word = die0Word + static_cast<uint64_t>(rankSize) * ALL_TO_ALL_V_MULTILINK_EXT_FIELD_COUNT;
        memory.parameter[die0Word] = send0 % ALL_TO_ALL_V_MULTILINK_BLOCK_SIZE;
        memory.parameter[die0Word + 1U] =
            std::numeric_limits<uint64_t>::max() - 1U - send0 / ALL_TO_ALL_V_MULTILINK_BLOCK_SIZE;
        memory.parameter[die0Word + 2U] = sendOffset;
        memory.parameter[die0Word + 3U] = recvOffset;
        memory.parameter[die1Word] = send1 % ALL_TO_ALL_V_MULTILINK_BLOCK_SIZE;
        memory.parameter[die1Word + 1U] =
            std::numeric_limits<uint64_t>::max() - 1U - send1 / ALL_TO_ALL_V_MULTILINK_BLOCK_SIZE;
        memory.parameter[die1Word + 2U] = sendOffset + send0;
        memory.parameter[die1Word + 3U] = recvOffset + recv0;
    }
    // MultiLink 纯 CLOS 自拷贝 goSize 槽：die0 = [10..13]，die1 = [14..17]（与 prepare 一致）
    if (splitByDie) {
        const uint64_t selfSendSize = scenario.sizes[rank][rank];
        const uint64_t die0Copy = CalcA2avMultiLinkDie0SliceSize(selfSendSize, permille, alignUnit);
        const uint64_t die1Copy = selfSendSize - die0Copy;
        const auto die0GoSize = CalcA2avMultiLinkGoSize(die0Copy % ALL_TO_ALL_V_MULTILINK_BLOCK_SIZE, ccuVersion);
        const auto die1GoSize = CalcA2avMultiLinkGoSize(die1Copy % ALL_TO_ALL_V_MULTILINK_BLOCK_SIZE, ccuVersion);
        for (uint32_t i = 0; i < 4U; ++i) {
            memory.parameter[10U + i] = die0GoSize[i];
            memory.parameter[14U + i] = die1GoSize[i];
        }
    }
    memory.parameter[ALL_TO_ALL_MULTILINK_QUEUE_PARAM_WORDS] = std::numeric_limits<uint64_t>::max();
    // 两个 mission 各自的 wait 槽（本轮 + 哨兵轮的相邻位）都预置提交信号
    for (uint32_t mission = 0; mission < ALL_TO_ALL_MULTILINK_MISSION_NUM; ++mission) {
        const uint32_t waitWord =
            ALL_TO_ALL_MULTILINK_CKE_WORD_OFFSET + mission * 2U * ALL_TO_ALL_MULTILINK_CKE_REGION_WORDS;
        memory.parameter[waitWord] = 1U;
        memory.parameter[waitWord + 1U] = 1U;
    }
}

std::vector<uint64_t> PrepareAllToAllVMultiLinkServerArgs(
    const RankMemory& memory, uint32_t missionIndex, uint32_t rank)
{
    const uint64_t parameterAddress = memory.ParameterAddress();
    const uint64_t ckeAddress =
        parameterAddress + static_cast<uint64_t>(ALL_TO_ALL_MULTILINK_CKE_WORD_OFFSET) * sizeof(uint64_t);
    return {parameterAddress, ckeAddress, 2U, 2U, missionIndex, 0x1000U + rank};
}

} // namespace

ScenarioData BuildAllToAllVMultiLinkScenario(const CcuStScenario& scenario, const std::vector<KernelHandle>& handles)
{
    (void)handles; // 双 mission handle 经 CcuStFixture::LastHandleGroups() 获取
    const uint32_t rankSize = CcuStFixture::CountRanks(scenario.topoMeta);
    constexpr uint64_t guard = 32;

    ScenarioData data;
    data.memories.resize(rankSize);
    data.launches.resize(rankSize);
    data.srcOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, 0));
    data.dstOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, 0));

    // 发送/接收偏移：与 plain A2AV 适配器同式（按 sizes 矩阵累加）
    std::vector<std::vector<uint64_t>> sendOffsets(rankSize, std::vector<uint64_t>(rankSize, 0));
    std::vector<std::vector<uint64_t>> recvOffsets(rankSize, std::vector<uint64_t>(rankSize, 0));
    for (uint32_t rank = 0; rank < rankSize; ++rank) {
        for (uint32_t peer = 1; peer < rankSize; ++peer) {
            sendOffsets[rank][peer] = sendOffsets[rank][peer - 1] + scenario.sizes[rank][peer - 1];
            recvOffsets[rank][peer] = recvOffsets[rank][peer - 1] + scenario.sizes[peer - 1][rank];
        }
    }

    for (uint32_t rank = 0; rank < rankSize; ++rank) {
        RankMemory& memory = data.memories[rank];
        uint64_t inputBytes = guard;
        uint64_t outputBytes = guard;
        for (uint32_t peer = 0; peer < rankSize; ++peer) {
            inputBytes += scenario.sizes[rank][peer];
            outputBytes += scenario.sizes[peer][rank];
        }
        memory.input.assign(inputBytes, 0x5a);
        memory.output.assign(outputBytes, 0xa5);

        for (uint32_t peer = 0; peer < rankSize; ++peer) {
            const uint64_t size = scenario.sizes[rank][peer];
            data.srcOffsets[rank][peer] = guard + sendOffsets[rank][peer];
            data.dstOffsets[rank][peer] = guard + recvOffsets[peer][rank];
            for (uint64_t byte = 0; byte < size; ++byte) {
                memory.input[data.srcOffsets[rank][peer] + byte] =
                    static_cast<uint8_t>(17U + rank * 41U + peer * 13U + byte);
            }
        }

        const mc2_ops_hccl::CcuVersion ccuVersion = scenario.devType == DevType::DEV_TYPE_960 ?
                                                        mc2_ops_hccl::CcuVersion::CCU_V2 :
                                                        mc2_ops_hccl::CcuVersion::CCU_V1;
        FillAllToAllVMultiLinkQueue(
            memory, rank, rankSize, sendOffsets[rank], recvOffsets[rank], scenario, memory.InputAddress() + guard,
            memory.OutputAddress() + guard, ccuVersion);
        const auto& rankHandles = CcuStFixture::LastHandleGroups()[rank];
        data.launches[rank] =
            RankLaunch{rankHandles.front(), PrepareAllToAllVMultiLinkServerArgs(memory, 0U, rank), &memory};
        if (rankHandles.size() > 1U) {
            data.launches2.resize(rankSize);
            data.launches2[rank] =
                RankLaunch{rankHandles[1], PrepareAllToAllVMultiLinkServerArgs(memory, 1U, rank), &memory};
        }
    }
    return data;
}

} // namespace CcuSt
} // namespace HcclSim
