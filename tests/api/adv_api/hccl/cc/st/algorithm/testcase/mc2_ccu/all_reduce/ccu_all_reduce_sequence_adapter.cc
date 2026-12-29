/*
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_all_reduce_sequence_adapter.h"

#include "ccu_all_reduce.h"
#include "ccu_kernel_alg_base.h"
#include "ccu_kernel_kfc_server.h"
#include "ccu_kernel_proxy.h"
#include "kfc_server_protocol.h"
#include "sim_world.h"

#include <algorithm>
#include <cstring>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace HcclSim {
namespace CcuSt {
namespace {

using namespace HcclKfcProtocol;
using mc2_ops_hccl::CcuKernelArgKfcServer;
using mc2_ops_hccl::KfcServerRole;

// KFC server 参数队列布局：队槽 0 = mission 1（NHR）帧，队槽 1 = mission 0（Mesh）帧，队槽 2 = INVALID_U64
// 终止哨兵，其后为 CKE 区（每个 mission 占 wait/record 两区）。仿真器每个 rank 只有一个执行上下文，两个
// mission 的程序先后执行：mission 1 消费预填的 front、产出 rear 并置 f2；mission 0 段①写自己的 front、等预置
// 的 f2、段④消费 mission 1 产出的 rear。两个等待读到的都是预置值，本用例不覆盖真实并发、跨 die 可见性
// 与 mark-after-segment 时序。
constexpr uint32_t KFC_QUEUE_PARAM_WORDS = mc2_ops_hccl::CCU_PARAM_NUM_MAX;
constexpr uint32_t KFC_QUEUE_ENTRY_COUNT = 3U;
constexpr uint32_t KFC_CKE_WORD_OFFSET = KFC_QUEUE_PARAM_WORDS * KFC_QUEUE_ENTRY_COUNT;
constexpr uint32_t KFC_CKE_REGION_WORDS = mc2_ops_hccl::CCU_TASK_NUM_MAX;
constexpr uint32_t KFC_MISSION_COUNT = 2U;
constexpr uint32_t KFC_MESH_MISSION = 0U;
constexpr uint32_t KFC_NHR_MISSION = 1U;
constexpr uint32_t KFC_PARAMETER_WORDS = KFC_CKE_WORD_OFFSET + 2U * KFC_MISSION_COUNT * KFC_CKE_REGION_WORDS;
constexpr uint64_t GUARD_SIZE = 32;
// 两个 mission 的帧头 opId 互不相同：每个 mission 的程序只执行自己的帧，对另一帧只写 turn-end
constexpr uint64_t KFC_NHR_FRAME_OP_ID = 1U;
constexpr uint64_t KFC_MESH_FRAME_OP_ID = 2U;
// goSize 口径（AIV prepare 常量在 AICore 侧不可见，按 2Die adapter 先例展开为值）：
// 段① = (CCU_LOOP_COUNT_M2M_RE=16, CCU_MEMSLICE_SIZE)；其余 = (8, CCU_MEMSLICE_SIZE*8)；均按本 rank 的块/片计算
constexpr uint64_t GO_LOOP_COUNT_M2M_RE = 16;
constexpr uint64_t GO_LOOP_COUNT_M2M_AG = 8;
constexpr uint64_t GO_LOCAL_COPY_MS_PER_LOOP = 8;
// 段① chunk 分解的 scratch 契约（与 hccl_ccu_v0_prepare.h CcuPrepareForAllReduceSequenceM2M 对齐）
constexpr uint64_t SCRATCH_CONTRACT_SIZE = 128ULL * 1024ULL * 1024ULL;
constexpr uint64_t CHUNK_ALIGN = 128;

struct AllReduceSequenceConfig {
    CcuKernelArgKfcServer kernelArg;
    uint32_t globalRank{0};
    std::vector<ChannelHandle> channels;
};

void* ConvertAllReduceSequenceArg(const void* productArg, uint32_t argNum)
{
    if (productArg == nullptr || argNum != 1U) {
        return nullptr;
    }
    const auto* source = static_cast<const CcuKernelArgKfcServer*>(productArg);
    // 其他 KFC server 条目（如 AllGather SoleMesh）交由其余同名 capture 处理
    if (source->opParam.opType != HcclCMDType::HCCL_CMD_ALLREDUCE ||
        (source->role != KfcServerRole::AR_SEQUENCE_MESH && source->role != KfcServerRole::AR_SEQUENCE_NHR) ||
        source->tilingArgs.size() != 3U) {
        return nullptr;
    }
    auto* config = new AllReduceSequenceConfig();
    config->kernelArg = *source;
    // ST 侧寄存器 opId 为 0，帧头常量在此指定；mission 0 与 mission 1 取不同值。
    // 条目结构保持与 BuildKfcServer 产物一致（[段 a, 段 b, 自拷贝]），各条目在构图期的派发路径与产品一致
    const uint64_t frameOpId =
        source->role == KfcServerRole::AR_SEQUENCE_MESH ? KFC_MESH_FRAME_OP_ID : KFC_NHR_FRAME_OP_ID;
    config->kernelArg.opId = frameOpId;
    for (uint32_t index = 0; index < 2U; ++index) {
        const auto& segment = config->kernelArg.tilingArgs[index];
        for (uint32_t channelIdx = 0; channelIdx < segment->channelCount; ++channelIdx) {
            config->channels.push_back(segment->channels[channelIdx]);
        }
    }
    auto self = std::make_shared<CcuKernelArgKfcServer>(*config->kernelArg.tilingArgs[2]);
    self->opId = frameOpId;
    config->kernelArg.tilingArgs[2] = self;

    // 全局 rank：首段 subCommRanks[0] 为所属域的全局 rank 列表，rankId 为域内序
    const auto* lead = config->kernelArg.tilingArgs[0].get();
    if (lead->subCommRanks.empty() || lead->rankId >= lead->subCommRanks[0].size()) {
        delete config;
        return nullptr;
    }
    config->globalRank = lead->subCommRanks[0][lead->rankId];
    return config;
}

Result CaptureAllReduceSequenceKernel(void* kernelArg)
{
    if (kernelArg == nullptr) {
        return Result::PARAM_ERROR;
    }
    auto& config = *static_cast<AllReduceSequenceConfig*>(kernelArg);
    const auto& arg = config.kernelArg;
    if (arg.tilingArgs.size() != 3U || arg.tilingArgs[2]->tilingArgs.size() != 2U ||
        arg.opParam.opType != HcclCMDType::HCCL_CMD_ALLREDUCE) {
        return Result::PARAM_ERROR;
    }
    const uint32_t rankSize = CcuStFixture::CountRanks(HcclSim::SimWorld::Global()->GetTopoMetaInfo());
    if (config.globalRank >= rankSize) {
        return Result::PARAM_ERROR;
    }
    CompilerContext::Current().ConfigureProgram(config.globalRank, rankSize, config.channels);
    const CcuResult result = mc2_ops_hccl::CcuKfcServerKernel(static_cast<CcuKernelArg>(&config.kernelArg));
    return result == CCU_SUCCESS ? Result::SUCCESS : Result::CONTRACT_ERROR;
}

bool g_registered = []() {
    RegisterCaptureFunction(
        "CcuKernelKfcServer", CaptureAllReduceSequenceKernel, ConvertAllReduceSequenceArg,
        [](void* pointer) { delete static_cast<AllReduceSequenceConfig*>(pointer); });
    CcuStAllReduce::RegisterVariant("CcuSchedAllReduceSequenceMeshNHR", BuildAllReduceSequenceScenario);
    return true;
}();

uint64_t RoundUpToWord(uint64_t bytes) { return (bytes + sizeof(uint64_t) - 1) / sizeof(uint64_t) * sizeof(uint64_t); }

uint16_t FloatToHalfBits(float value)
{
    uint32_t floatBits = 0;
    std::memcpy(&floatBits, &value, sizeof(floatBits));
    uint16_t sign = (floatBits >> 16) & 0x8000;
    int32_t exponent = ((floatBits >> 23) & 0xFF) - 127 + 15;
    uint32_t mantissa = floatBits & 0x7FFFFF;
    if (exponent <= 0) {
        if (exponent < -10) {
            return sign;
        }
        mantissa |= 0x800000;
        uint16_t rounded = static_cast<uint16_t>(mantissa >> (14 - exponent));
        return sign | rounded;
    }
    if (exponent >= 0x1F) {
        return sign | 0x7C00 | (mantissa ? 0x200 : 0);
    }
    return sign | (exponent << 10) | static_cast<uint16_t>(mantissa >> 13);
}

uint16_t FloatToBfloatBits(float value)
{
    uint32_t floatBits = 0;
    std::memcpy(&floatBits, &value, sizeof(floatBits));
    const uint32_t rounded = floatBits + 0x7FFF + ((floatBits >> 16) & 1U);
    return static_cast<uint16_t>(rounded >> 16);
}

// 输入取 1..5 的小整数，各 dtype 下求和（至多 rankSize × 5）可精确表示：golden 按整数域求和后再编码，
// 与仿真的逐元素浮点归约结果一致
uint64_t EncodeSequenceElement(HcclDataType dataType, uint32_t value)
{
    switch (dataType) {
        case HCCL_DATA_TYPE_FP16:
            return FloatToHalfBits(static_cast<float>(value));
        case HCCL_DATA_TYPE_BFP16:
            return FloatToBfloatBits(static_cast<float>(value));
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

uint32_t ElementValue(uint32_t rank, uint64_t elem) { return 1U + ((rank + elem) % 5U); }

void AppendEncoded(std::vector<uint8_t>& buffer, uint64_t typeSize, uint64_t encoded)
{
    for (uint64_t byte = 0; byte < typeSize; ++byte) {
        buffer.push_back(static_cast<uint8_t>((encoded >> (byte * 8U)) & 0xFFU));
    }
}

struct RelayRankExpectation {
    uint64_t frontByte{0}; // cclBuff front 在 parameter 内的字节偏移
    uint64_t rearByte{0};
    std::vector<uint8_t> front; // 段①完成后 front 的预期内容：本框内对本 rank 块的归约
    std::vector<uint8_t> rear;  // 段③完成后 rear 的预期内容：本 rank 块的全局归约
};

// BuildScenarioData 填充（所有注册线程结束后、launch 之前），两组 launch 后由 CheckRelayArtifacts 消费
std::vector<RelayRankExpectation> g_relayExpectation;

CheckResult CheckBytes(
    const std::vector<uint64_t>& parameter, uint64_t byteOffset, const std::vector<uint8_t>& expected,
    const std::string& what, uint32_t rank)
{
    const auto* base = reinterpret_cast<const uint8_t*>(parameter.data());
    for (size_t index = 0; index < expected.size(); ++index) {
        if (base[byteOffset + index] != expected[index]) {
            std::ostringstream message;
            message << what << " mismatch at rank " << rank << ", byte " << index << " actual[0x" << std::hex
                    << static_cast<int>(base[byteOffset + index]) << "] expected[0x" << std::hex
                    << static_cast<int>(expected[index]) << std::dec << "]";
            return {Result::CONTRACT_ERROR, message.str()};
        }
    }
    return {};
}

CheckResult CheckRelayArtifacts(const ScenarioData& data)
{
    if (g_relayExpectation.size() != data.memories.size()) {
        return {Result::CONTRACT_ERROR, "relay expectation rank count does not match memories"};
    }
    for (size_t rank = 0; rank < data.memories.size(); ++rank) {
        const auto& memory = data.memories[rank];
        const auto& expected = g_relayExpectation[rank];
        const CheckResult front =
            CheckBytes(memory.parameter, expected.frontByte, expected.front, "cclBuff front", rank);
        if (!front.Ok()) {
            return front;
        }
        const CheckResult rear = CheckBytes(memory.parameter, expected.rearByte, expected.rear, "cclBuff rear", rank);
        if (!rear.Ok()) {
            return rear;
        }
        // mission 1 的帧（队槽 0）：f1 为预置，f2 由段③完成后置位
        if (memory.parameter[KFC_AR_SEQ_FLAG_NHR_DONE] != 1U) {
            return {Result::CONTRACT_ERROR, "mission 1 did not mark segment 3 done at rank " + std::to_string(rank)};
        }
        // mission 0 的帧（队槽 1）：f1 由段①完成后置位，f2 为预置
        if (memory.parameter[KFC_QUEUE_PARAM_WORDS + KFC_AR_SEQ_FLAG_MESH_DONE] != 1U) {
            return {Result::CONTRACT_ERROR, "mission 0 did not mark segment 1 done at rank " + std::to_string(rank)};
        }
        // 哨兵轮不写 turn-end，只检查两帧轮
        for (uint32_t mission = 0; mission < KFC_MISSION_COUNT; ++mission) {
            for (uint32_t entry = 0; entry < KFC_QUEUE_ENTRY_COUNT - 1U; ++entry) {
                if (memory.parameter[KFC_CKE_WORD_OFFSET + (mission * 2U + 1U) * KFC_CKE_REGION_WORDS + entry] != 1U) {
                    return {
                        Result::CONTRACT_ERROR, "mission " + std::to_string(mission) +
                                                    " did not record turn-end for entry " + std::to_string(entry) +
                                                    " at rank " + std::to_string(rank)};
                }
            }
        }
    }
    return {};
}

std::vector<uint64_t> PrepareSequenceTaskArgs(const RankMemory& memory, uint32_t rank, uint32_t mission)
{
    const uint64_t parameterAddress = memory.ParameterAddress();
    const uint64_t ckeAddress = parameterAddress + static_cast<uint64_t>(KFC_CKE_WORD_OFFSET) * sizeof(uint64_t);
    return {parameterAddress, ckeAddress, 1U, KFC_MISSION_COUNT, mission, 0x1000U + rank};
}

} // namespace

ScenarioData BuildAllReduceSequenceScenario(const CcuStScenario& scenario, const std::vector<KernelHandle>& handles)
{
    (void)handles; // 两个 mission 的 handle 经 CcuStFixture::LastHandleGroups() 获取
    const uint32_t rankSize = CcuStFixture::CountRanks(scenario.topoMeta);
    const uint64_t typeSize = DATATYPE_SIZE_TABLE[scenario.dataType];
    const uint64_t totalSize = scenario.count * typeSize;
    // 两级切分镜像 CcuPrepareForAllReduceSequenceM2M：L0 = server 内 mesh 维，L1 = 跨 server NHR 维；
    // 向下取整，余数归最后一个 rank
    const uint32_t level0 = static_cast<uint32_t>(scenario.topoMeta[0][0].size());
    const uint32_t level1 = rankSize / level0;
    const uint64_t slice1 = scenario.count / level0;
    const uint64_t tail1 = slice1 + scenario.count % level0;
    const uint64_t maxBlockBytes = tail1 * typeSize;
    const uint64_t chunkSize = SCRATCH_CONTRACT_SIZE / level0 / CHUNK_ALIGN * CHUNK_ALIGN;

    mc2_ops_hccl::LoopGroupConfig reGoConfig{};
    reGoConfig.msInterleave = mc2_ops_hccl::CCU_MS_INTERLEAVE;
    reGoConfig.loopCount = GO_LOOP_COUNT_M2M_RE;
    reGoConfig.memSlice = mc2_ops_hccl::CCU_MS_SIZE;
    mc2_ops_hccl::LoopGroupConfig agGoConfig{};
    agGoConfig.msInterleave = mc2_ops_hccl::CCU_MS_INTERLEAVE;
    agGoConfig.loopCount = GO_LOOP_COUNT_M2M_AG;
    agGoConfig.memSlice = GO_LOCAL_COPY_MS_PER_LOOP * mc2_ops_hccl::CCU_MS_SIZE;
    const auto goFull = mc2_ops_hccl::CalGoSize(chunkSize, reGoConfig);

    // cclBuff 半区 = 最大块：两个 front 区（mission 1 读预填值、mission 0 的段①写入）与共用的 rear
    // 区（段②③产出、段④读）
    const uint64_t cclHalfBytes = RoundUpToWord(maxBlockBytes);
    // 段① PULL 暂存 = L0 槽 × 最大块；8 字节留给段③ turnEnd 死写
    const uint64_t scratchBytes = RoundUpToWord(level0 * maxBlockBytes) + sizeof(uint64_t);

    ScenarioData data;
    data.memories.resize(rankSize);
    data.launches.resize(rankSize);
    data.launches2.resize(rankSize);
    data.srcOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, 0));
    data.dstOffsets.assign(rankSize, std::vector<uint64_t>(rankSize, 0));
    data.reduceOp = scenario.reduceType;
    g_relayExpectation.assign(rankSize, {});
    CcuStFixture::SetExtraCheck(CheckRelayArtifacts);

    for (uint32_t rank = 0; rank < rankSize; ++rank) {
        const uint32_t rankIdxLevel0 = rank % level0;
        const uint32_t rankIdxLevel1 = rank / level0;
        const uint64_t myBlock1 = rankIdxLevel0 == level0 - 1U ? tail1 : slice1;
        const uint64_t myBlockBytes = myBlock1 * typeSize;
        const uint64_t slice2 = myBlock1 / level1;
        const uint64_t tail2 = slice2 + myBlock1 % level1;
        const uint64_t myInter2Bytes = (rankIdxLevel1 == level1 - 1U ? tail2 : slice2) * typeSize;
        const uint64_t fullChunkCount = myBlockBytes == 0U ? 0U : (myBlockBytes - 1U) / chunkSize;
        const uint64_t chunkCount = myBlockBytes == 0U ? 0U : fullChunkCount + 1U;
        const uint64_t chunkTail = myBlockBytes - fullChunkCount * chunkSize;

        const auto goTail = mc2_ops_hccl::CalGoSize(chunkTail, reGoConfig);
        const auto interGo = mc2_ops_hccl::CalGoSize(myInter2Bytes, agGoConfig);
        const auto agIntraGo = mc2_ops_hccl::CalGoSize(myBlockBytes, agGoConfig);

        RankMemory& memory = data.memories[rank];
        memory.input.assign(GUARD_SIZE + totalSize + GUARD_SIZE, 0x5a);
        memory.output.assign(GUARD_SIZE + totalSize + GUARD_SIZE, 0xa5);
        for (uint64_t elem = 0; elem < scenario.count; ++elem) {
            const uint64_t encoded = EncodeSequenceElement(scenario.dataType, ElementValue(rank, elem));
            for (uint64_t byte = 0; byte < typeSize; ++byte) {
                memory.input[GUARD_SIZE + elem * typeSize + byte] =
                    static_cast<uint8_t>((encoded >> (byte * 8U)) & 0xFFU);
            }
        }

        const uint64_t inputBase = memory.InputAddress() + GUARD_SIZE;
        const uint64_t outputBase = memory.OutputAddress() + GUARD_SIZE;
        // 先落 parameter 再取基址（vector 为空时 data() 为空指针，地址会退化为纯偏移）。
        // 两个 mission 的帧各用一个 front 区：mission 1 读预填的 golden，mission 0 的段①必须自己写满
        memory.parameter.assign(KFC_PARAMETER_WORDS + (3 * cclHalfBytes + scratchBytes) / sizeof(uint64_t), 0);
        const uint64_t parameterBase = memory.ParameterAddress();
        const uint64_t nhrFront = parameterBase + static_cast<uint64_t>(KFC_PARAMETER_WORDS) * sizeof(uint64_t);
        const uint64_t meshFront = nhrFront + cclHalfBytes;
        const uint64_t cclRear = meshFront + cclHalfBytes;
        const uint64_t scratch = cclRear + cclHalfBytes;

        auto fillFrame = [&](uint64_t* frame, uint64_t opId, uint64_t frontAddr) {
            frame[KFC_AR_SEQ_OP_ID] = opId;
            frame[KFC_AR_SEQ_INPUT] = inputBase;
            frame[KFC_AR_SEQ_OUTPUT] = outputBase;
            frame[KFC_AR_SEQ_RS_INTRA_RANK_SLICE_OFFSET] = rankIdxLevel0 * slice1 * typeSize;
            frame[KFC_AR_SEQ_RS_INTRA_CHUNK_SIZE] = chunkSize;
            frame[KFC_AR_SEQ_RS_INTRA_CHUNK_LOOP_NUM] = UINT64_MAX - chunkCount;
            frame[KFC_AR_SEQ_RS_INTRA_CHUNK_TAIL_SIZE] = chunkTail;
            frame[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_FULL_0] = goFull[0];
            frame[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_FULL_1] = goFull[1];
            frame[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_FULL_2] = goFull[2];
            frame[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_FULL_3] = goFull[3];
            frame[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_0] = goTail[0];
            frame[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_1] = goTail[1];
            frame[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_2] = goTail[2];
            frame[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_3] = goTail[3];
            frame[KFC_AR_SEQ_CCL_FRONT] = frontAddr;
            frame[KFC_AR_SEQ_CCL_REAR] = cclRear;
            frame[KFC_AR_SEQ_SCRATCH] = scratch;
            frame[KFC_AR_SEQ_AG_INTRA_SLICE_SIZE] = myBlockBytes;
            frame[KFC_AR_SEQ_AG_INTRA_LAST_SLICE_SIZE] = tail1 * typeSize;
            frame[KFC_AR_SEQ_AG_INTRA_GO_0] = agIntraGo[0];
            frame[KFC_AR_SEQ_AG_INTRA_GO_1] = agIntraGo[1];
            frame[KFC_AR_SEQ_AG_INTRA_GO_2] = agIntraGo[2];
            frame[KFC_AR_SEQ_AG_INTRA_GO_3] = agIntraGo[3];
            frame[KFC_AR_SEQ_RS_AG_INTER_SLICE_SIZE] = slice2 * typeSize;
            frame[KFC_AR_SEQ_RS_AG_INTER_LAST_SLICE_SIZE] = tail2 * typeSize;
            frame[KFC_AR_SEQ_RS_AG_INTER_GO_0] = interGo[0];
            frame[KFC_AR_SEQ_RS_AG_INTER_GO_1] = interGo[1];
            frame[KFC_AR_SEQ_RS_AG_INTER_GO_2] = interGo[2];
            frame[KFC_AR_SEQ_RS_AG_INTER_GO_3] = interGo[3];
        };
        fillFrame(memory.parameter.data(), KFC_NHR_FRAME_OP_ID, nhrFront);
        fillFrame(memory.parameter.data() + KFC_QUEUE_PARAM_WORDS, KFC_MESH_FRAME_OP_ID, meshFront);

        // golden：段①完成后的 front 是本框内对本 rank 块的归约；段③完成后的 rear 是本 rank 块的全局归约
        auto& expected = g_relayExpectation[rank];
        expected.frontByte = meshFront - parameterBase;
        expected.rearByte = cclRear - parameterBase;
        for (uint64_t elem = 0; elem < myBlock1; ++elem) {
            const uint64_t blockElem = rankIdxLevel0 * slice1 + elem;
            uint32_t frameSum = 0U;
            for (uint32_t peer = 0; peer < level0; ++peer) {
                frameSum += ElementValue(rankIdxLevel1 * level0 + peer, blockElem);
            }
            uint32_t globalSum = 0U;
            for (uint32_t source = 0; source < rankSize; ++source) {
                globalSum += ElementValue(source, blockElem);
            }
            AppendEncoded(expected.front, typeSize, EncodeSequenceElement(scenario.dataType, frameSum));
            AppendEncoded(expected.rear, typeSize, EncodeSequenceElement(scenario.dataType, globalSum));
        }
        // mission 1 先执行，它消费的 front 本应由段①产出，此处预填 golden；mission 0 的 front 区填哨兵值，
        // 段①必须把它全部改写为同一 golden
        std::copy(
            expected.front.begin(), expected.front.end(),
            reinterpret_cast<uint8_t*>(memory.parameter.data()) + (nhrFront - parameterBase));
        std::fill_n(reinterpret_cast<uint8_t*>(memory.parameter.data()) + expected.frontByte, myBlockBytes, 0xa5);

        // 旗标初值：mission 1 的帧预置 f1（代表段①已完成），f2 由 mission 1 置位；
        // mission 0 的帧预置 f2（代表段③已完成），f1 由 mission 0 置位
        memory.parameter[KFC_AR_SEQ_FLAG_MESH_DONE] = 1U;
        memory.parameter[KFC_AR_SEQ_FLAG_NHR_DONE] = 0U;
        memory.parameter[KFC_QUEUE_PARAM_WORDS + KFC_AR_SEQ_FLAG_MESH_DONE] = 0U;
        memory.parameter[KFC_QUEUE_PARAM_WORDS + KFC_AR_SEQ_FLAG_NHR_DONE] = 1U;

        // 队槽 2 终止哨兵 + 两个 mission 的 CKE 起始信号（两帧轮与哨兵轮都要过 WaitTurnStartSig）
        memory.parameter[2U * KFC_QUEUE_PARAM_WORDS] = UINT64_MAX;
        for (uint32_t mission = 0; mission < KFC_MISSION_COUNT; ++mission) {
            for (uint32_t entry = 0; entry < KFC_QUEUE_ENTRY_COUNT; ++entry) {
                memory.parameter[KFC_CKE_WORD_OFFSET + mission * 2U * KFC_CKE_REGION_WORDS + entry] = 1U;
            }
        }

        // 注册顺序 = BuildKfcServer 产物顺序：mission 0（Mesh）在前，mission 1（NHR）在后。
        // 先执行 mission 1（产出 rear 与 f2），再执行 mission 0（段①写 meshFront，段④消费 rear）
        const auto& rankHandles = CcuStFixture::LastHandleGroups()[rank];
        if (rankHandles.size() != KFC_MISSION_COUNT) {
            ADD_FAILURE() << "rank " << rank << " registered " << rankHandles.size() << " KFC server kernels, expected "
                          << KFC_MISSION_COUNT;
        }
        const KernelHandle meshHandle = rankHandles.size() > KFC_MESH_MISSION ? rankHandles[KFC_MESH_MISSION] : 0U;
        const KernelHandle nhrHandle = rankHandles.size() > KFC_NHR_MISSION ? rankHandles[KFC_NHR_MISSION] : 0U;
        data.launches[rank] = RankLaunch{nhrHandle, PrepareSequenceTaskArgs(memory, rank, KFC_NHR_MISSION), &memory};
        data.launches2[rank] = RankLaunch{meshHandle, PrepareSequenceTaskArgs(memory, rank, KFC_MESH_MISSION), &memory};

        for (uint32_t srcRank = 0; srcRank < rankSize; ++srcRank) {
            data.srcOffsets[srcRank][rank] = GUARD_SIZE;
            data.dstOffsets[srcRank][rank] = GUARD_SIZE;
        }
    }
    return data;
}

} // namespace CcuSt
} // namespace HcclSim
