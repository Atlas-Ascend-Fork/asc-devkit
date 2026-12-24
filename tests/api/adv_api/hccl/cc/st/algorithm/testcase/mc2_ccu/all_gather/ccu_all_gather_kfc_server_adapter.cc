/*
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_all_gather_kfc_server_adapter.h"

#include "alg_param.h"
#include "ccu_all_gather.h"
#include "ccu_kernel_kfc_server.h"
#include "ccu_kernel_proxy.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_mem2mem.h"
#include "kfc_server_protocol.h"

#include <limits>
#include <memory>
#include <vector>

namespace HcclSim {
namespace CcuSt {
namespace {

// The server reads 32 words at a time but advances its parameter cursor by
// CCU_PARAM_NUM_MAX words, reserving the second-die payload as well.
constexpr uint32_t KFC_QUEUE_PARAM_WORDS = mc2_ops_hccl::CCU_PARAM_NUM_MAX;
constexpr uint32_t KFC_QUEUE_ENTRY_COUNT = 2;
constexpr uint32_t KFC_CKE_WORD_OFFSET = KFC_QUEUE_PARAM_WORDS * KFC_QUEUE_ENTRY_COUNT;
constexpr uint32_t KFC_CKE_REGION_WORDS = mc2_ops_hccl::CCU_TASK_NUM_MAX;
constexpr uint32_t KFC_PARAMETER_WORDS = KFC_CKE_WORD_OFFSET + 2 * KFC_CKE_REGION_WORDS;
constexpr uint64_t SOURCE_BASE_OFFSET = 7;
constexpr uint64_t DESTINATION_BASE_OFFSET = 11;
constexpr uint64_t GUARD_SIZE = 32;
constexpr uint64_t KFC_OP_ID = 1U;

// 双 mission（Sequence AG）参数区：1 轮任务 + 终止哨兵，其后是 mission 0/1 各自的
// turn-start / turn-end 两个 CKE 区（CompArgs：mission 1 的区从 mission 0 的 turn-end 之后起算）。
constexpr uint32_t KFC_TWO_MISSION_CKE_REGIONS = 4U;
constexpr uint32_t KFC_TWO_MISSION_PARAMETER_WORDS =
    KFC_CKE_WORD_OFFSET + KFC_TWO_MISSION_CKE_REGIONS * KFC_CKE_REGION_WORDS;

// kernel 程序的全局 rank / rankSize。SoleMesh 等扁平形态直接取 kernelArg；Sequence AG 的两个
// mission 工作在子域（inter=lane 组、intra=框内组），kernelArg 的 rankId/rankSize 是子域口径，
// 须经 subCommRanks 换算成全局 rank——RuntimeWorld 按 launches 下标校验 program 的 rankId/rankSize。
bool ResolveAllGatherProgramGeometry(const mc2_ops_hccl::CcuKernelArgKfcServer& arg, uint32_t& rank, uint32_t& rankSize)
{
    if (arg.algSubType != mc2_ops_hccl::KFC_SEQUENCE_ALL_GATHER_SUB_TYPE) {
        rank = arg.rankId;
        rankSize = static_cast<uint32_t>(arg.rankSize);
        return arg.channelCount == arg.rankSize - 1U;
    }
    const auto* sequenceArg = static_cast<const mc2_ops_hccl::KfcSequenceAllGatherArg*>(arg.algArg.get());
    if (sequenceArg == nullptr || arg.subCommRanks.empty() || arg.rankId >= arg.subCommRanks[0].size()) {
        return false;
    }
    const uint32_t peerSize = arg.role == mc2_ops_hccl::KfcServerRole::ALL_GATHER_SEQUENCE_NHR ?
                                  sequenceArg->rankSizeLevel1 :
                                  sequenceArg->rankSizeLevel0;
    rank = arg.subCommRanks[0][arg.rankId];
    rankSize = sequenceArg->rankSizeLevel0 * sequenceArg->rankSizeLevel1;
    return arg.channelCount == peerSize - 1U;
}

struct AllGatherKfcServerConfig {
    mc2_ops_hccl::CcuKernelArgKfcServer kernelArg;
};

void* ConvertAllGatherKfcServerArg(const void* productArg, uint32_t argNum)
{
    if (productArg == nullptr || argNum != 1U) {
        return nullptr;
    }
    const auto* source = static_cast<const mc2_ops_hccl::CcuKernelArgKfcServer*>(productArg);
    if (source->opParam.opType != HcclCMDType::HCCL_CMD_ALLGATHER) {
        return nullptr;
    }
    auto* config = new AllGatherKfcServerConfig();
    config->kernelArg = *source;
    config->kernelArg.opId = KFC_OP_ID;
    config->kernelArg.tilingArgs.clear();
    config->kernelArg.tilingArgs.push_back(std::make_shared<mc2_ops_hccl::CcuKernelArgKfcServer>(config->kernelArg));
    return config;
}

Result CaptureAllGatherKfcServerKernel(void* kernelArg)
{
    if (kernelArg == nullptr) {
        return Result::PARAM_ERROR;
    }
    auto& config = *static_cast<AllGatherKfcServerConfig*>(kernelArg);
    const auto& arg = config.kernelArg;
    uint32_t rank = 0U;
    uint32_t rankSize = 0U;
    if (arg.opParam.opType != HcclCMDType::HCCL_CMD_ALLGATHER ||
        !ResolveAllGatherProgramGeometry(arg, rank, rankSize) || rankSize < 2U || rank >= rankSize) {
        return Result::PARAM_ERROR;
    }

    std::vector<ChannelHandle> channels(arg.channels, arg.channels + arg.channelCount);
    CompilerContext::Current().ConfigureProgram(rank, rankSize, channels);
    const CcuResult result = mc2_ops_hccl::CcuKfcServerKernel(static_cast<CcuKernelArg>(&config.kernelArg));
    return result == CCU_SUCCESS ? Result::SUCCESS : Result::CONTRACT_ERROR;
}

bool g_registered = []() {
    RegisterCaptureFunction(
        "CcuKernelKfcServer", CaptureAllGatherKfcServerKernel, ConvertAllGatherKfcServerArg,
        [](void* pointer) { delete static_cast<AllGatherKfcServerConfig*>(pointer); });
    CcuStAllGather::RegisterVariant("CcuSchedAllGatherSoleMesh", BuildAllGatherKfcServerScenario);
    CcuStAllGather::RegisterVariant("CcuSchedAllGatherSequenceMeshNHR", BuildSequenceAllGatherKfcServerScenario);
    return true;
}();

void FillKfcQueue(RankMemory& memory, uint32_t rank, uint64_t sliceSize, uint64_t inputAddress, uint64_t outputAddress)
{
    memory.parameter.assign(KFC_PARAMETER_WORDS, 0U);
    if (sliceSize == 0U) {
        // An empty AllGather does not enqueue a task in the product template.
        // Consume the termination marker immediately instead.
        memory.parameter[0] = std::numeric_limits<uint64_t>::max();
        memory.parameter[KFC_CKE_WORD_OFFSET] = 1U;
        return;
    }

    // Keep this payload in lockstep with CcuTempKfcAllGatherMesh1DMem2Mem::KernelRun.
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_OP_ID] = KFC_OP_ID;
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_INPUT] = inputAddress;
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_OUTPUT] = outputAddress;
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_OUTPUT_OFFSET] =
        DESTINATION_BASE_OFFSET + static_cast<uint64_t>(rank) * sliceSize;
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_SLICE_SIZE] = sliceSize;
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_CURRENT_RANK_SLICE_INPUT_OFFSET] = 0U;
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_REPEAT_NUM_INV] =
        std::numeric_limits<uint64_t>::max() - 1U;
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_INPUT_REPEAT_STRIDE] = 0U;
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_OUTPUT_REPEAT_STRIDE] = 0U;
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_LAST_SLICE_SIZE] = sliceSize;
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_INPUT_OUTPUT_EQUAL] = 0U;

    // The local copy uses GroupCopy; a zero GoSize only builds zero-length
    // copies, so fill it exactly like CcuTempKfcAllGatherMesh1DMem2Mem does.
    mc2_ops_hccl::LoopGroupConfig config{};
    config.msInterleave = mc2_ops_hccl::CCU_MS_INTERLEAVE;
    config.loopCount = mc2_ops_hccl::CCU_MS_LOCAL_COPY_LOOP_COUNT;
    config.memSlice = mc2_ops_hccl::CCU_MS_SIZE * mc2_ops_hccl::LOCAL_COPY_MS_PER_LOOP;
    const auto goSize = mc2_ops_hccl::CalGoSize(sliceSize, config);
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_GO_SIZE_0] = goSize[0];
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_GO_SIZE_1] = goSize[1];
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_GO_SIZE_2] = goSize[2];
    memory.parameter[HcclKfcProtocol::KFC_CONCURRENT_AG_MESH_GO_SIZE_3] = goSize[3];

    // Queue entry 1 terminates the persistent server after the AllGather task.
    memory.parameter[KFC_QUEUE_PARAM_WORDS] = std::numeric_limits<uint64_t>::max();
    memory.parameter[KFC_CKE_WORD_OFFSET] = 1U;
    memory.parameter[KFC_CKE_WORD_OFFSET + 1U] = 1U;
}

std::vector<uint64_t> PrepareKfcServerTaskArgs(const RankMemory& memory, uint32_t rank)
{
    const uint64_t parameterAddress = memory.ParameterAddress();
    const uint64_t ckeAddress = parameterAddress + static_cast<uint64_t>(KFC_CKE_WORD_OFFSET) * sizeof(uint64_t);
    return {parameterAddress, ckeAddress, 1U, 1U, 0U, 0x1000U + rank};
}

// Sequence AG（CcuSchedAllGatherSequenceMeshNHR）参数帧：与 CcuPrepareForSequenceAllGatherM2M 的
// 布局一致（KfcSequenceAllGatherParamIndex）；段序旗标占本帧第 30 槽，每轮由 AIV prepare 复位为 0。
void FillSequenceKfcQueue(RankMemory& memory, uint64_t sliceSize, uint64_t inputAddress, uint64_t outputAddress)
{
    memory.parameter.assign(KFC_TWO_MISSION_PARAMETER_WORDS, 0U);
    uint64_t* frame = memory.parameter.data();
    frame[HcclKfcProtocol::KFC_SEQUENCE_AG_OP_ID] = KFC_OP_ID;
    frame[HcclKfcProtocol::KFC_SEQUENCE_AG_INPUT] = inputAddress;
    frame[HcclKfcProtocol::KFC_SEQUENCE_AG_OUTPUT] = outputAddress;
    frame[HcclKfcProtocol::KFC_SEQUENCE_AG_TOTAL_SIZE] = sliceSize;
    // strideCount==0 时设备侧取每 rank 数据量作为输出槽位步进。
    frame[HcclKfcProtocol::KFC_SEQUENCE_AG_OUTPUT_STRIDE] = sliceSize;
    frame[HcclKfcProtocol::KFC_SEQUENCE_AG_NHR_PHASE_DONE_ADDR] =
        memory.ParameterAddress() + HcclKfcProtocol::KFC_SEQUENCE_AG_NHR_PHASE_DONE_STORAGE * sizeof(uint64_t);

    // inter 段本 rank 自身槽位的 GroupCopy 使用 GoSize，数值须与设备 prepare 的
    // CalcGoSize(totalSize, CCU_LOOP_COUNT_M2M_AG, CCU_MEMSLICE_SIZE * 8) 一致（8 × 32KB）；
    // 全零只会构建零长度拷贝，遗漏本 rank 的数据。
    mc2_ops_hccl::LoopGroupConfig config{};
    config.msInterleave = mc2_ops_hccl::CCU_MS_INTERLEAVE;
    config.loopCount = mc2_ops_hccl::CCU_MS_LOCAL_COPY_LOOP_COUNT;
    config.memSlice = mc2_ops_hccl::CCU_MS_SIZE * mc2_ops_hccl::LOCAL_COPY_MS_PER_LOOP;
    const auto goSize = mc2_ops_hccl::CalGoSize(sliceSize, config);
    frame[HcclKfcProtocol::KFC_SEQUENCE_AG_GO_SIZE_0] = goSize[0];
    frame[HcclKfcProtocol::KFC_SEQUENCE_AG_GO_SIZE_1] = goSize[1];
    frame[HcclKfcProtocol::KFC_SEQUENCE_AG_GO_SIZE_2] = goSize[2];
    frame[HcclKfcProtocol::KFC_SEQUENCE_AG_GO_SIZE_3] = goSize[3];

    // 队列第 2 项终止常驻 server。
    frame[KFC_QUEUE_PARAM_WORDS] = std::numeric_limits<uint64_t>::max();
    // turn-start 信号：mission 0 读 CKE 区 0，mission 1 读 CKE 区 2；哨兵轮次同样先等起始信号。
    for (uint32_t entry = 0; entry < KFC_QUEUE_ENTRY_COUNT; ++entry) {
        memory.parameter[KFC_CKE_WORD_OFFSET + entry] = 1U;
        memory.parameter[KFC_CKE_WORD_OFFSET + 2U * KFC_CKE_REGION_WORDS + entry] = 1U;
    }
}

std::vector<uint64_t> PrepareSequenceKfcServerTaskArgs(const RankMemory& memory, uint32_t rank, uint32_t missionIndex)
{
    const uint64_t parameterAddress = memory.ParameterAddress();
    const uint64_t ckeAddress = parameterAddress + static_cast<uint64_t>(KFC_CKE_WORD_OFFSET) * sizeof(uint64_t);
    return {parameterAddress, ckeAddress, 1U, 2U, missionIndex, 0x1000U + rank};
}

} // namespace

ScenarioData BuildAllGatherKfcServerScenario(const CcuStScenario& scenario, const std::vector<KernelHandle>& handles)
{
    const uint32_t rankSize = CcuStFixture::CountRanks(scenario.topoMeta);
    const uint64_t sliceSize = scenario.count * DATATYPE_SIZE_TABLE[scenario.dataType];

    ScenarioData data;
    data.memories.resize(rankSize);
    data.launches.resize(rankSize);
    data.srcOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, SOURCE_BASE_OFFSET));
    data.dstOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, 0U));

    for (uint32_t source = 0; source < rankSize; ++source) {
        for (uint32_t destination = 0; destination < rankSize; ++destination) {
            data.dstOffsets[source][destination] = DESTINATION_BASE_OFFSET + static_cast<uint64_t>(source) * sliceSize;
        }
    }

    for (uint32_t rank = 0; rank < rankSize; ++rank) {
        RankMemory& memory = data.memories[rank];
        memory.input.assign(SOURCE_BASE_OFFSET + sliceSize + GUARD_SIZE, 0x5a);
        memory.output.assign(DESTINATION_BASE_OFFSET + rankSize * sliceSize + GUARD_SIZE, 0xa5);
        for (uint64_t byte = 0; byte < sliceSize; ++byte) {
            memory.input[SOURCE_BASE_OFFSET + byte] = static_cast<uint8_t>(17U + rank * 41U + byte);
        }

        FillKfcQueue(memory, rank, sliceSize, memory.InputAddress() + SOURCE_BASE_OFFSET, memory.OutputAddress());
        data.launches[rank] = RankLaunch{handles[rank], PrepareKfcServerTaskArgs(memory, rank), &memory};
    }
    return data;
}

// Sequence AG（CcuSchedAllGatherSequenceMeshNHR）双 mission 顺序接力：launches = mission 0（inter，
// lane 组 NHR 聚合，完成后置段序旗标），launches2 = mission 1（intra，轮询段序旗标后做框内 Mesh
// 散布）。RuntimeWorld 先后执行两组程序；mission 1 消费的旗标由 mission 0 的真实 kernel 写入
// （inter 未置位则 intra 的轮询不退出，仿真报 deadlock），覆盖段序旗标接力；不覆盖两 mission
// 的真实并发与 GM 可见性。期望输出由 srcOffsets/dstOffsets 按 AllGather 语义独立给出。
ScenarioData BuildSequenceAllGatherKfcServerScenario(
    const CcuStScenario& scenario, const std::vector<KernelHandle>& handles)
{
    (void)handles; // 双 mission 的 handle 经 CcuStFixture::LastHandleGroups() 获取
    const uint32_t rankSize = CcuStFixture::CountRanks(scenario.topoMeta);
    const uint64_t sliceSize = scenario.count * DATATYPE_SIZE_TABLE[scenario.dataType];

    ScenarioData data;
    data.memories.resize(rankSize);
    data.launches.resize(rankSize);
    data.launches2.resize(rankSize);
    data.srcOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, SOURCE_BASE_OFFSET));
    data.dstOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, 0U));

    for (uint32_t source = 0; source < rankSize; ++source) {
        for (uint32_t destination = 0; destination < rankSize; ++destination) {
            data.dstOffsets[source][destination] = DESTINATION_BASE_OFFSET + static_cast<uint64_t>(source) * sliceSize;
        }
    }

    for (uint32_t rank = 0; rank < rankSize; ++rank) {
        RankMemory& memory = data.memories[rank];
        memory.input.assign(SOURCE_BASE_OFFSET + sliceSize + GUARD_SIZE, 0x5a);
        memory.output.assign(DESTINATION_BASE_OFFSET + rankSize * sliceSize + GUARD_SIZE, 0xa5);
        for (uint64_t byte = 0; byte < sliceSize; ++byte) {
            memory.input[SOURCE_BASE_OFFSET + byte] = static_cast<uint8_t>(17U + rank * 41U + byte);
        }

        FillSequenceKfcQueue(
            memory, sliceSize, memory.InputAddress() + SOURCE_BASE_OFFSET,
            memory.OutputAddress() + DESTINATION_BASE_OFFSET);
        const auto& rankHandles = CcuStFixture::LastHandleGroups()[rank];
        if (rankHandles.size() < 2U) {
            continue; // 注册期未产出双 mission 程序：保留空 launch，由 RuntimeWorld 报合同错误
        }
        data.launches[rank] = RankLaunch{rankHandles[0], PrepareSequenceKfcServerTaskArgs(memory, rank, 0U), &memory};
        data.launches2[rank] = RankLaunch{rankHandles[1], PrepareSequenceKfcServerTaskArgs(memory, rank, 1U), &memory};
    }
    return data;
}

} // namespace CcuSt
} // namespace HcclSim
