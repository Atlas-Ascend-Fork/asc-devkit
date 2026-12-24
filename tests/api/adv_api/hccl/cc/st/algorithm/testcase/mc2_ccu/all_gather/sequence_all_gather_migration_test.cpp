/*
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_fixture.h"
#include "ccu_kernel_kfc_server.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_mem2mem.h"
#include "sim_world.h"
#include "acl/acl_rt.h"
#include <algorithm>
#include <functional>
#include <memory>
#include <numeric>

namespace HcclSim {
namespace CcuSt {
namespace {
using namespace HcclKfcProtocol;
using mc2_ops_hccl::CcuKernelArgKfcServer;
using mc2_ops_hccl::KfcNhrStepInfo;

constexpr uint64_t GUARD = 32;
constexpr uint32_t QUEUE_WORDS = mc2_ops_hccl::CCU_PARAM_NUM_MAX;
constexpr uint32_t CKE_WORD = 3 * QUEUE_WORDS;
constexpr uint32_t CKE_REGION = mc2_ops_hccl::CCU_TASK_NUM_MAX;
constexpr uint32_t QUEUE_ENTRIES = 2; // 1 轮任务 + 终止哨兵

uint8_t InputByte(uint32_t rank, uint64_t offset) { return static_cast<uint8_t>(rank * 41U + offset * 17U + 3U); }

// 使用 hccl NHR 的倒序 doubling 步骤；oracle 独立按全局 rank 拼接输入，不使用步骤表计算期望结果。
std::vector<KfcNhrStepInfo> NhrSteps(uint32_t rank, uint32_t size)
{
    std::vector<KfcNhrStepInfo> steps;
    uint32_t distance = 1;
    while (distance < size) {
        distance *= 2;
    }
    for (distance /= 2; distance > 0; distance /= 2) {
        KfcNhrStepInfo step;
        step.toRank = (rank + distance) % size;
        step.fromRank = (rank + size - distance) % size;
        step.step = static_cast<uint32_t>(steps.size());
        step.nSlices = (size - 1 + distance) / (2 * distance);
        uint32_t slice = rank;
        for (uint32_t i = 0; i < step.nSlices; ++i) {
            step.txSliceIdxs.push_back(slice);
            slice = (slice + size - 2 * distance) % size;
        }
        steps.push_back(step);
    }
    return steps;
}

// 与设备 prepare 的 CalcGoSize(totalSize, CCU_LOOP_COUNT_M2M_AG, CCU_MEMSLICE_SIZE * 8) 同值（8 × 32KB）。
std::vector<uint64_t> SequenceGoSize(uint64_t size)
{
    mc2_ops_hccl::LoopGroupConfig config{};
    config.msInterleave = mc2_ops_hccl::CCU_MS_INTERLEAVE;
    config.loopCount = mc2_ops_hccl::CCU_MS_LOCAL_COPY_LOOP_COUNT;
    config.memSlice = mc2_ops_hccl::CCU_MS_SIZE * mc2_ops_hccl::LOCAL_COPY_MS_PER_LOOP;
    return mc2_ops_hccl::CalGoSize(size, config);
}

class SequenceAllGatherMigrationTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        RegisterManager::Global().Reset();
        mc2_ops_hccl::ResetCcuDynResStub(); // 与 ccu_fixture 同源：清理 CCU 动态资源桩跨用例状态
    }
    void TearDown() override { RegisterManager::Global().Reset(); }

    // 直接编译产品 KFC server + dispatch + 两个 sequence kernel，不替换算法计算。
    // 当前 RuntimeWorld 每 rank 只有一个执行上下文，故两个 mission 的程序先后执行：先 inter
    // （lane NHR 聚合，完成后置段序旗标），后 intra（轮询旗标后框内 Mesh 散布）。intra 消费的
    // 旗标由 inter 的真实 kernel 写入（inter 未置位则 intra 轮询不退出，仿真报 deadlock）。
    // 此测试不声称覆盖双 mission 的真实并发、GM 可见性或硬件资源容量。
    void VerifySequence(uint32_t meshSize, uint32_t nhrSize, uint64_t count, uint64_t elementSize)
    {
        constexpr uint64_t opId = 1U;
        const uint32_t ranks = meshSize * nhrSize;
        const uint64_t bytes = count * elementSize;
        const uint64_t stride = bytes + 16; // rank 间留 guard，检测越槽写入

        // GetCcuVersion() 经 hrtGetDeviceType 查 SimWorld 的 SimNpu，须先 Init SimWorld 并在每 rank
        // Register 前 aclrtSetDevice。DevType 固定 950：GoSize 按 CCU_V1 位布局预计算。
        struct ScopeGuard {
            std::function<void()> onExit;
            ~ScopeGuard()
            {
                if (onExit) {
                    onExit();
                }
            }
        } simGuard{[]() { HcclSim::SimWorld::Global()->Deinit(); }};
        // 单 Pod / ranks 个 device，CommDomain::Init 按顺序分配 rankId 0..ranks-1；
        // rank = n * meshSize + m：n 为框序（lane 组内序号），m 为框内序号。
        SuperPodMeta pod{ServerMeta(ranks)};
        std::iota(pod[0].begin(), pod[0].end(), 0U);
        TopoMeta topoMeta{pod};
        HcclSim::SimWorld::Global()->Init(topoMeta, DevType::DEV_TYPE_950);

        std::vector<RankMemory> memories(ranks);
        std::vector<RankLaunch> interLaunches(ranks);
        std::vector<RankLaunch> intraLaunches(ranks);
        std::vector<std::vector<uint8_t>> expected(ranks);

        for (uint32_t rank = 0; rank < ranks; ++rank) {
            SCOPED_TRACE(::testing::Message() << "rank=" << rank);
            const uint32_t m = rank % meshSize;
            const uint32_t n = rank / meshSize;
            auto& memory = memories[rank];
            memory.input.assign(GUARD + bytes + GUARD, 0x5a);
            memory.output.assign(GUARD + ranks * stride + GUARD, 0xa5);
            memory.parameter.assign(CKE_WORD + 4 * CKE_REGION, 0);
            for (uint64_t i = 0; i < bytes; ++i) {
                memory.input[GUARD + i] = InputByte(rank, i);
            }
            // AllGather 语义：source 的输入落在每个 rank 输出的第 source 个槽位。
            expected[rank] = memory.output;
            for (uint32_t source = 0; source < ranks; ++source) {
                for (uint64_t i = 0; i < bytes; ++i) {
                    expected[rank][GUARD + source * stride + i] = InputByte(source, i);
                }
            }

            // 参数帧与 CcuPrepareForSequenceAllGatherM2M 的布局一致（KfcSequenceAllGatherParamIndex）。
            uint64_t* frame = memory.parameter.data();
            frame[KFC_SEQUENCE_AG_OP_ID] = opId;
            frame[KFC_SEQUENCE_AG_INPUT] = memory.InputAddress() + GUARD;
            frame[KFC_SEQUENCE_AG_OUTPUT] = memory.OutputAddress() + GUARD;
            frame[KFC_SEQUENCE_AG_TOTAL_SIZE] = bytes;
            frame[KFC_SEQUENCE_AG_OUTPUT_STRIDE] = stride;
            frame[KFC_SEQUENCE_AG_NHR_PHASE_DONE_ADDR] =
                memory.ParameterAddress() + KFC_SEQUENCE_AG_NHR_PHASE_DONE_STORAGE * sizeof(uint64_t);
            const auto goSize = SequenceGoSize(bytes);
            frame[KFC_SEQUENCE_AG_GO_SIZE_0] = goSize[0];
            frame[KFC_SEQUENCE_AG_GO_SIZE_1] = goSize[1];
            frame[KFC_SEQUENCE_AG_GO_SIZE_2] = goSize[2];
            frame[KFC_SEQUENCE_AG_GO_SIZE_3] = goSize[3];
            // 段序旗标每轮由 AIV prepare 复位为 0。
            frame[KFC_SEQUENCE_AG_NHR_PHASE_DONE_STORAGE] = 0;
            frame[QUEUE_WORDS] = UINT64_MAX; // 终止常驻 kernel
            // turn-start：mission 0 读 CKE 区 0，mission 1 读 CKE 区 2；哨兵轮次同样先等起始信号。
            for (uint32_t entry = 0; entry < QUEUE_ENTRIES; ++entry) {
                memory.parameter[CKE_WORD + entry] = 1;
                memory.parameter[CKE_WORD + 2 * CKE_REGION + entry] = 1;
            }

            auto sequence = std::make_shared<mc2_ops_hccl::KfcSequenceAllGatherArg>();
            sequence->rankSizeLevel0 = meshSize;
            sequence->rankIdxLevel0 = m;
            sequence->rankSizeLevel1 = nhrSize;
            sequence->rankIdxLevel1 = n;

            // mission 0（inter）：lane 组 = 各框内同位置的卡，通道按 sub-rank 序编号。
            CcuKernelArgKfcServer inter;
            inter.opId = opId;
            inter.algSubType = mc2_ops_hccl::KFC_SEQUENCE_ALL_GATHER_SUB_TYPE;
            inter.algArg = sequence;
            inter.opParam.opType = HCCL_CMD_ALLGATHER;
            inter.role = mc2_ops_hccl::KfcServerRole::ALL_GATHER_SEQUENCE_NHR;
            inter.rankSize = nhrSize;
            inter.rankId = n;
            inter.nhrStepInfoVector = NhrSteps(n, nhrSize);
            std::vector<ChannelHandle> interChannels;
            for (uint32_t peer = 0; peer < nhrSize; ++peer) {
                if (peer == n) {
                    continue;
                }
                inter.nhrRank2ChannelIdx[peer] = interChannels.size();
                interChannels.push_back(MakeChannel(rank, peer * meshSize + m));
            }
            ASSERT_LE(interChannels.size(), sizeof(inter.channels) / sizeof(inter.channels[0]));
            std::copy(interChannels.begin(), interChannels.end(), inter.channels);
            inter.channelCount = interChannels.size();
            inter.tilingArgs.push_back(std::make_shared<CcuKernelArgKfcServer>(inter));

            // mission 1（intra）：框内组，通道为框内对端。
            CcuKernelArgKfcServer intra;
            intra.opId = opId;
            intra.algSubType = mc2_ops_hccl::KFC_SEQUENCE_ALL_GATHER_SUB_TYPE;
            intra.algArg = sequence;
            intra.opParam.opType = HCCL_CMD_ALLGATHER;
            intra.role = mc2_ops_hccl::KfcServerRole::ALL_GATHER_SEQUENCE_MESH;
            intra.rankSize = meshSize;
            intra.rankId = m;
            std::vector<ChannelHandle> intraChannels;
            for (uint32_t peer = 0; peer < meshSize; ++peer) {
                if (peer == m) {
                    continue;
                }
                intraChannels.push_back(MakeChannel(rank, n * meshSize + peer));
            }
            ASSERT_LE(intraChannels.size(), sizeof(intra.channels) / sizeof(intra.channels[0]));
            std::copy(intraChannels.begin(), intraChannels.end(), intra.channels);
            intra.channelCount = intraChannels.size();
            intra.tilingArgs.push_back(std::make_shared<CcuKernelArgKfcServer>(intra));

            auto& registry = RegisterManager::Global();
            // Register 在调用线程同步执行 kernel lambda，GetCcuVersion() 经 thread_local 的
            // curr_dev_id 查 SimNpu，须先绑定当前 rank 的设备。
            ASSERT_EQ(aclrtSetDevice(static_cast<int32_t>(rank)), ACL_SUCCESS);
            ASSERT_EQ(registry.RegisterStart(rank + 1), Result::SUCCESS);
            KernelHandle interHandle = 0;
            ASSERT_EQ(
                registry.Register(
                    rank + 1, "sequence-inter-kfc",
                    [&](void*) {
                        CompilerContext::Current().ConfigureProgram(rank, ranks, interChannels);
                        return mc2_ops_hccl::CcuKfcServerKernel(&inter) == CCU_SUCCESS ? Result::SUCCESS :
                                                                                         Result::CONTRACT_ERROR;
                    },
                    nullptr, interHandle),
                Result::SUCCESS);
            KernelHandle intraHandle = 0;
            ASSERT_EQ(
                registry.Register(
                    rank + 1, "sequence-intra-kfc",
                    [&](void*) {
                        CompilerContext::Current().ConfigureProgram(rank, ranks, intraChannels);
                        return mc2_ops_hccl::CcuKfcServerKernel(&intra) == CCU_SUCCESS ? Result::SUCCESS :
                                                                                         Result::CONTRACT_ERROR;
                    },
                    nullptr, intraHandle),
                Result::SUCCESS);
            ASSERT_EQ(registry.RegisterEnd(rank + 1), Result::SUCCESS);

            const uint64_t ckeAddress = memory.ParameterAddress() + CKE_WORD * sizeof(uint64_t);
            interLaunches[rank] = {
                interHandle, {memory.ParameterAddress(), ckeAddress, 1, 2, 0, 0x1000U + rank}, &memory};
            intraLaunches[rank] = {
                intraHandle, {memory.ParameterAddress(), ckeAddress, 1, 2, 1, 0x1000U + rank}, &memory};
        }

        RuntimeWorld runtime;
        ASSERT_EQ(runtime.Launch(interLaunches), Result::SUCCESS) << runtime.LastError();
        for (uint32_t rank = 0; rank < ranks; ++rank) {
            // inter kernel 返回后置段序旗标；其 turn-end 在 kernel 内提前写（mission 0 的完成区）。
            EXPECT_EQ(memories[rank].parameter[KFC_SEQUENCE_AG_NHR_PHASE_DONE_STORAGE], 1U) << "rank=" << rank;
            EXPECT_EQ(memories[rank].parameter[CKE_WORD + CKE_REGION], 1U) << "rank=" << rank;
            EXPECT_EQ(memories[rank].parameter[CKE_WORD + 3 * CKE_REGION], 0U) << "rank=" << rank;
        }
        ASSERT_EQ(runtime.Launch(intraLaunches), Result::SUCCESS) << runtime.LastError();
        for (uint32_t rank = 0; rank < ranks; ++rank) {
            const auto mismatch =
                std::mismatch(memories[rank].output.begin(), memories[rank].output.end(), expected[rank].begin());
            ASSERT_TRUE(mismatch.first == memories[rank].output.end())
                << "rank=" << rank << " byte=" << std::distance(memories[rank].output.begin(), mismatch.first)
                << " actual=" << static_cast<uint32_t>(*mismatch.first)
                << " expected=" << static_cast<uint32_t>(*mismatch.second);
            // mission 1 不提前写 turn-end，由 server 在 dispatch 后写入 mission 1 的完成区。
            EXPECT_EQ(memories[rank].parameter[CKE_WORD + 3 * CKE_REGION], 1U) << "rank=" << rank;
        }
    }
};

TEST_F(SequenceAllGatherMigrationTest, Mesh8Lane2OddFp32)
{
    // 2 框 × 8 卡：lane 组 2 个成员，inter 段 NHR 单步等价逐对端直发。
    VerifySequence(8, 2, 33, 4);
}

TEST_F(SequenceAllGatherMigrationTest, Mesh4Lane4OddInt8)
{
    // 4 框 × 4 卡：lane 组 4 个成员，inter 段 NHR 多步转发（slice 步长 = 框内 rank 数 × 槽位步进）。
    VerifySequence(4, 4, 67, 1);
}

TEST_F(SequenceAllGatherMigrationTest, Mesh4Lane3NonPowerOfTwoFp16)
{
    // lane 组成员数非 2 的幂：覆盖 NHR 步进的取模回绕。
    VerifySequence(4, 3, 65, 2);
}

TEST_F(SequenceAllGatherMigrationTest, LargeCopyWithTail)
{
    // per-rank > 512 KiB，跨越 GroupCopy 整块边界，并带非对齐尾块。
    VerifySequence(4, 2, 262147, 2);
}
} // namespace
} // namespace CcuSt
} // namespace HcclSim
