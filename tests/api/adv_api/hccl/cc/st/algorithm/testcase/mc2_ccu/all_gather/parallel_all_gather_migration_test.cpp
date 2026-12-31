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
#include "ccu_temp_kfc_all_gather_nhr_1d_multi_jetty_mem2mem.h"
#include "sim_world.h"
#include "sim_communicator.h"
#include "acl/acl_rt.h"
#include "op_common.h"
#include "alg_env_config.h"
#include <cstring>

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <functional>
#include <memory>
#include <numeric>
#include <string>
#include <thread>
#include <utility>

// 链路属性桩：带宽系数对所有 rank 相同；failRank 指定的 rank 查询链路属性时返回失败
namespace mc2_ops_hccl {
extern uint32_t g_stubEndpointBwCoeff;
extern int32_t g_stubEndpointInfoFailRank;
} // namespace mc2_ops_hccl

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

uint8_t InputByte(uint32_t rank, uint64_t offset) { return static_cast<uint8_t>(rank * 41U + offset * 17U + 3U); }

// 使用 hccl NHR 的倒序 doubling 步骤；oracle 独立按全局 rank 拼接输入，
// 不使用步骤表计算期望结果。覆盖非 2 的幂 rankSize，可检测转发分片错误。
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

class ParallelAllGatherMigrationTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        RegisterManager::Global().Reset();
        mc2_ops_hccl::ResetCcuDynResStub(); // 与 ccu_fixture 同源：清理 CCU 动态资源桩跨用例状态
    }
    void TearDown() override { RegisterManager::Global().Reset(); }

    // 直接编译产品 KFC server + dispatch + 两阶段子核，不替换算法计算。
    // 当前 RuntimeWorld 每 rank 只有一个执行上下文，故分别验证 Mesh/NHR
    // mission，预填另一 mission 的 phase-0 结果和完成标志。此测试不声称
    // 覆盖双 mission 的真实并发、GM 可见性或硬件资源容量。
    // permilleByRank 为空时所有 rank 按 1/2 切分；否则各 rank 按给定千分比切分
    // （“先 Mesh 后 NHR”数据片的比例），与 AIV prepare 的切分公式一致。
    // mismatchedRanks 不为空时，把输出与期望不一致的 rank 数写入其中，不做断言；
    // 为空时要求所有 rank 的输出都与期望一致。
    void VerifyMission(
        uint32_t meshSize, uint32_t nhrSize, uint64_t count, uint64_t elementSize, bool mesh,
        const std::vector<uint32_t>& permilleByRank = {}, uint32_t* mismatchedRanks = nullptr)
    {
        constexpr uint64_t opId = 1U;
        constexpr uint32_t permilleHalf = 500U;
        const uint32_t ranks = meshSize * nhrSize;
        const uint64_t bytes = count * elementSize;
        const uint64_t stride = 2 * bytes + 16; // 两个请求 + rank 间 guard
        const uint32_t mission = mesh ? 0U : 1U;

        // patch 新增的 GetCcuVersion() 会经 hrtGetDeviceType 查 SimWorld 的 SimNpu，
        // 必须先 Init SimWorld 并在每 rank Register 前 aclrtSetDevice，否则
        // curr_dev_id=UINT32_MAX 会在 CommDomain 查询时抛 InvalidParamsException。
        // DevType 固定 950：本用例预计算 GoSize 使用默认 CcuVersion::CCU_V1，
        // 960 会使 GetCcuVersion() 返回 CCU_V2 走 V2 位布局，与 V1 编码不匹配。
        struct ScopeGuard {
            std::function<void()> onExit;
            ~ScopeGuard()
            {
                if (onExit) {
                    onExit();
                }
            }
        } simGuard{[]() { HcclSim::SimWorld::Global()->Deinit(); }};
        // 单 Pod / 单 Server / ranks 个 device，CommDomain::Init 按顺序分配 rankId 0..ranks-1
        SuperPodMeta pod{ServerMeta(ranks)};
        std::iota(pod[0].begin(), pod[0].end(), 0U);
        TopoMeta topoMeta{pod};
        HcclSim::SimWorld::Global()->Init(topoMeta, DevType::DEV_TYPE_950);

        std::vector<RankMemory> memories(ranks);
        std::vector<RankLaunch> launches(ranks);
        std::vector<std::vector<uint8_t>> expected(ranks);

        for (uint32_t rank = 0; rank < ranks; ++rank) {
            SCOPED_TRACE(::testing::Message() << "rank=" << rank << " mesh=" << mesh);
            const uint32_t permille = permilleByRank.empty() ? permilleHalf : permilleByRank.at(rank);
            const uint64_t part0 = count * permille / 1000U * elementSize;
            const uint32_t m = rank % meshSize;
            const uint32_t n = rank / meshSize;
            auto& memory = memories[rank];
            memory.input.assign(GUARD + 2 * bytes + GUARD, 0x5a);
            memory.output.assign(GUARD + ranks * stride + GUARD, 0xa5);
            memory.parameter.assign(CKE_WORD + 4 * CKE_REGION, 0);
            for (uint64_t i = 0; i < 2 * bytes; ++i) {
                memory.input[GUARD + i] = InputByte(rank, i);
            }
            expected[rank] = memory.output;
            for (uint32_t source = 0; source < ranks; ++source) {
                for (uint64_t entry = 0; entry < 2; ++entry) {
                    for (uint64_t i = 0; i < bytes; ++i) {
                        const auto value = InputByte(source, entry * bytes + i);
                        const uint64_t dest = GUARD + source * stride + entry * bytes + i;
                        // Mesh phase 1 消费 NHR 已收齐的 part1；NHR phase 1
                        // 消费 Mesh 已收齐的 part0。只预填对应维度内的结果。
                        const bool supplied =
                            mesh ? (source % meshSize == m && i >= part0) : (source / meshSize == n && i < part0);
                        if (supplied) {
                            memory.output[dest] = value;
                        }
                        // 本 mission phase 0 只完成自己的维度，phase 1 则
                        // 将另一半传播到所有 rank；其余空洞必须保持 guard。
                        const bool written =
                            mesh ? (source / meshSize == n || i >= part0) : (source % meshSize == m || i < part0);
                        if (written || supplied) {
                            expected[rank][dest] = value;
                        }
                    }
                }
            }
            for (uint32_t entry = 0; entry < 2; ++entry) {
                auto* p = memory.parameter.data() + entry * QUEUE_WORDS;
                p[KFC_PARALLEL_AG_OP_ID] = opId;
                p[KFC_PARALLEL_AG_INPUT] = memory.InputAddress() + GUARD + entry * bytes;
                p[KFC_PARALLEL_AG_OUTPUT] = memory.OutputAddress() + GUARD + entry * bytes;
                p[KFC_PARALLEL_AG_TOTAL_SIZE] = bytes;
                p[KFC_PARALLEL_AG_OUTPUT_STRIDE] = stride;
                p[KFC_PARALLEL_AG_PART0_SIZE] = part0;
                p[KFC_PARALLEL_AG_PART1_SIZE] = bytes - part0;
                p[KFC_PARALLEL_AG_PART1_OFFSET] = part0;
                // NHR 的本地搬运使用 GroupCopy，必须像 Device prepare 一样
                // 填写 GoSize；全零只会构建零长度 copy，遗漏本 rank 的 part1。
                mc2_ops_hccl::LoopGroupConfig config{};
                config.msInterleave = mc2_ops_hccl::CCU_MS_INTERLEAVE;
                config.loopCount = mc2_ops_hccl::CCU_MS_LOCAL_COPY_LOOP_COUNT;
                config.memSlice = mc2_ops_hccl::CCU_MS_SIZE * mc2_ops_hccl::LOCAL_COPY_MS_PER_LOOP;
                const auto part0GoSize = mc2_ops_hccl::CalGoSize(part0, config);
                const auto part1GoSize = mc2_ops_hccl::CalGoSize(bytes - part0, config);
                std::copy(part0GoSize.begin(), part0GoSize.end(), p + KFC_PARALLEL_AG_PART0_GO_SIZE_0);
                std::copy(part1GoSize.begin(), part1GoSize.end(), p + KFC_PARALLEL_AG_PART1_GO_SIZE_0);
                p[KFC_PARALLEL_AG_PART0_SLICE_PER_JETTY] = part0;
                p[KFC_PARALLEL_AG_PART0_LAST_SLICE_PER_JETTY] = part0;
                p[KFC_PARALLEL_AG_PART1_SLICE_PER_JETTY] = bytes - part0;
                p[KFC_PARALLEL_AG_PART1_LAST_SLICE_PER_JETTY] = bytes - part0;
                const uint64_t base = memory.ParameterAddress() + entry * QUEUE_WORDS * sizeof(uint64_t);
                p[KFC_PARALLEL_AG_MESH_PHASE_DONE_ADDR] = base + KFC_PARALLEL_AG_MESH_PHASE_DONE_STORAGE * 8;
                p[KFC_PARALLEL_AG_NHR_PHASE_DONE_ADDR] = base + KFC_PARALLEL_AG_NHR_PHASE_DONE_STORAGE * 8;
                p[mesh ? KFC_PARALLEL_AG_NHR_PHASE_DONE_STORAGE : KFC_PARALLEL_AG_MESH_PHASE_DONE_STORAGE] = 1;
            }
            memory.parameter[2 * QUEUE_WORDS] = UINT64_MAX; // 终止常驻 kernel
            for (uint32_t entry = 0; entry < 3; ++entry) {
                memory.parameter[CKE_WORD + mission * 2 * CKE_REGION + entry] = 1;
            }

            CcuKernelArgKfcServer arg;
            arg.opId = opId;
            arg.algSubType = mc2_ops_hccl::KFC_PARALLEL_ALL_GATHER_SUB_TYPE;
            auto parallel = std::make_shared<mc2_ops_hccl::KfcParallelAllGatherArg>();
            arg.algArg = parallel;
            arg.opParam.opType = HCCL_CMD_ALLGATHER;
            arg.role =
                mesh ? mc2_ops_hccl::KfcServerRole::ALL_GATHER_MESH : mc2_ops_hccl::KfcServerRole::ALL_GATHER_NHR;
            parallel->rankSizeLevel0 = meshSize;
            parallel->rankIdxLevel0 = m;
            parallel->rankSizeLevel1 = nhrSize;
            parallel->rankIdxLevel1 = n;
            arg.rankSize = mesh ? meshSize : nhrSize;
            arg.rankId = mesh ? m : n;
            parallel->jettyNum = 1;
            parallel->stepInfoVector = NhrSteps(n, nhrSize);
            std::vector<ChannelHandle> channels;
            for (uint32_t peer = 0; peer < arg.rankSize; ++peer) {
                if (peer == arg.rankId) {
                    continue;
                }
                parallel->rank2ChannelIdx[peer] = channels.size();
                channels.push_back(MakeChannel(rank, mesh ? n * meshSize + peer : peer * meshSize + m));
            }
            ASSERT_LE(channels.size(), sizeof(arg.channels) / sizeof(arg.channels[0]));
            std::copy(channels.begin(), channels.end(), arg.channels);
            arg.channelCount = channels.size();
            arg.tilingArgs.push_back(std::make_shared<CcuKernelArgKfcServer>(arg));
            auto& registry = RegisterManager::Global();
            // Register 在调用线程同步执行 kernel lambda，GetCcuVersion() 经
            // thread_local 的 curr_dev_id 查 SimNpu，须先绑定当前 rank 的设备
            ASSERT_EQ(aclrtSetDevice(static_cast<int32_t>(rank)), ACL_SUCCESS);
            ASSERT_EQ(registry.RegisterStart(rank + 1), Result::SUCCESS);
            KernelHandle handle = 0;
            ASSERT_EQ(
                registry.Register(
                    rank + 1, "parallel-kfc",
                    [&](void*) {
                        CompilerContext::Current().ConfigureProgram(rank, ranks, channels);
                        return mc2_ops_hccl::CcuKfcServerKernel(&arg) == CCU_SUCCESS ? Result::SUCCESS :
                                                                                       Result::CONTRACT_ERROR;
                    },
                    nullptr, handle),
                Result::SUCCESS);
            ASSERT_EQ(registry.RegisterEnd(rank + 1), Result::SUCCESS);
            launches[rank] = {
                handle,
                {memory.ParameterAddress(), memory.ParameterAddress() + CKE_WORD * 8, 1, 2, mission, 0x1000U + rank},
                &memory};
        }
        RuntimeWorld runtime;
        ASSERT_EQ(runtime.Launch(launches), Result::SUCCESS) << runtime.LastError();
        uint32_t mismatchCount = 0;
        for (uint32_t rank = 0; rank < ranks; ++rank) {
            const auto mismatch =
                std::mismatch(memories[rank].output.begin(), memories[rank].output.end(), expected[rank].begin());
            if (mismatch.first != memories[rank].output.end()) {
                ++mismatchCount;
            }
            if (mismatchedRanks == nullptr) {
                ASSERT_TRUE(mismatch.first == memories[rank].output.end())
                    << "rank=" << rank << " mesh=" << mesh
                    << " byte=" << std::distance(memories[rank].output.begin(), mismatch.first)
                    << " actual=" << static_cast<uint32_t>(*mismatch.first)
                    << " expected=" << static_cast<uint32_t>(*mismatch.second);
            }
            for (uint32_t entry = 0; entry < 2; ++entry) {
                EXPECT_EQ(memories[rank].parameter[CKE_WORD + (mission * 2 + 1) * CKE_REGION + entry], 1U);
            }
        }
        if (mismatchedRanks != nullptr) {
            *mismatchedRanks = mismatchCount;
        }
    }
};

TEST_F(ParallelAllGatherMigrationTest, Mesh4Nhr2OddFp16)
{
    VerifyMission(4, 2, 65, 2, true);
    VerifyMission(4, 2, 65, 2, false);
}

TEST_F(ParallelAllGatherMigrationTest, Mesh8Nhr2OddFp32)
{
    VerifyMission(8, 2, 33, 4, true);
    VerifyMission(8, 2, 33, 4, false);
}

TEST_F(ParallelAllGatherMigrationTest, NonPowerOfTwoNhr)
{
    VerifyMission(4, 3, 67, 1, true);
    VerifyMission(4, 3, 67, 1, false);
}

// 切分比例自适应：数据不再固定按 1/2 切分，各 rank 按“先 Mesh 后 NHR”数据片的千分比切分。
// 8192 个元素、每个 2 字节时，千分比 625 的两片分别是 10240 和 6144 字节，千分比 375 时相反。

TEST_F(ParallelAllGatherMigrationTest, ConsistentAdaptiveSplitMatchesOracle)
{
    for (const uint32_t permille : {625U, 375U}) {
        const std::vector<uint32_t> permilleByRank(8U, permille);
        VerifyMission(4, 2, 8192, 2, true, permilleByRank);
        VerifyMission(4, 2, 8192, 2, false, permilleByRank);
    }
}

// 极端比例下有一片数据的大小为 0：千分比为 1000 时第二片为 0；千分比为 1 且数据不足 1000 个元素时第一片为 0。
// 两个 mission 都要跳过大小为 0 的阶段，并照常同步完成旗标
TEST_F(ParallelAllGatherMigrationTest, EmptyPartMatchesOracle)
{
    for (const uint32_t permille : {1000U, 1U}) {
        const std::vector<uint32_t> permilleByRank(8U, permille);
        VerifyMission(4, 2, 64, 2, true, permilleByRank);
        VerifyMission(4, 2, 64, 2, false, permilleByRank);
    }
}

// 某个 rank 与其他 rank 的切分比例不同时，转发会出现漏传。rank 1 按 1/2 切分，其余 rank 按
// 千分比 625 切分：rank 1 的框内伙伴只收到 rank 1 的前一半数据，却按千分比 625 的边界把这份
// 数据转发给同 lane 的伙伴，超出部分是无效数据。资源阶段遇到这种情况必须报错，不能让单个 rank 回退。
TEST_F(ParallelAllGatherMigrationTest, InconsistentAdaptiveSplitCorruptsResult)
{
    std::vector<uint32_t> permilleByRank(8U, 625U);
    permilleByRank[1] = 500U;
    uint32_t mismatchedRanks = 0;
    VerifyMission(4, 2, 8192, 2, false, permilleByRank, &mismatchedRanks);
    EXPECT_GT(mismatchedRanks, 0U);
}

// 端口信息采集：使用本 rank 的建链结果，每层取所有对端中端口组大小的最小值
class ParallelAllGatherPortInfoTest : public ::testing::Test {
protected:
    void SetUp() override { mc2_ops_hccl::g_stubEndpointBwCoeff = 1U; }

    void TearDown() override { mc2_ops_hccl::g_stubEndpointInfoFailRank = -1; }

    // 一个 kernel，按 linkCounts 列出的对端和链路数建立链路
    static std::vector<mc2_ops_hccl::CcuKernelInfo> MakeKernelInfos(
        const std::vector<std::pair<uint32_t, uint32_t>>& linkCounts)
    {
        std::vector<mc2_ops_hccl::CcuKernelInfo> kernelInfos(1U);
        for (const auto& item : linkCounts) {
            for (uint32_t link = 0U; link < item.second; ++link) {
                HcclChannelDesc desc{};
                desc.remoteRank = item.first;
                kernelInfos[0].channels.push_back(desc);
            }
        }
        return kernelInfos;
    }

    // 从 firstPeer 开始的 peerNum 个对端，每个对端建立 linkNum 条链路
    static std::vector<std::pair<uint32_t, uint32_t>> MakeUniformPeers(
        uint32_t firstPeer, uint32_t peerNum, uint32_t linkNum)
    {
        std::vector<std::pair<uint32_t, uint32_t>> linkCounts;
        for (uint32_t peer = 0U; peer < peerNum; ++peer) {
            linkCounts.emplace_back(firstPeer + peer, linkNum);
        }
        return linkCounts;
    }

    // 把某个对端的两条链路分别标记为落在 die 0 和 die 1。桩按 devPhyId 是否不小于 4 判定 die
    static void MarkPeerAsPod(std::vector<mc2_ops_hccl::CcuKernelInfo>& kernelInfos, uint32_t remoteRank)
    {
        uint32_t linkIndex = 0U;
        for (auto& channel : kernelInfos[0].channels) {
            if (channel.remoteRank == remoteRank) {
                channel.localEndpoint.loc.device.devPhyId = (linkIndex % 2U) * 4U;
                ++linkIndex;
            }
        }
    }

    // 桩对每条链路返回的带宽系数都是 1，所以端口组大小等于链路数。桩不读取通信域句柄
    static HcclResult Collect(
        const std::vector<mc2_ops_hccl::CcuKernelInfo>& intraKernelInfos,
        const std::vector<mc2_ops_hccl::CcuKernelInfo>& interKernelInfos,
        mc2_ops_hccl::ParallelChannelPortInfo& portInfo)
    {
        return mc2_ops_hccl::CollectParallelPortInfoFromCcuKernels(
            nullptr, 0U, intraKernelInfos, interKernelInfos, portInfo);
    }
};

// 8 卡、2 框组网：机内有 7 个对端，每个对端的端口系数之和是 7；机间有 8 个对端，每个对端是 48。
// 桩对每条链路返回的带宽系数都是 1，所以每个对端的链路数就等于它的端口系数之和
TEST_F(ParallelAllGatherPortInfoTest, CollectsPortGroupOfEveryPeer)
{
    const auto intraKernelInfos = MakeKernelInfos(MakeUniformPeers(1U, 7U, 7U));
    const auto interKernelInfos = MakeKernelInfos(MakeUniformPeers(8U, 8U, 48U));
    mc2_ops_hccl::ParallelChannelPortInfo portInfo;
    ASSERT_EQ(Collect(intraKernelInfos, interKernelInfos, portInfo), HCCL_SUCCESS);
    ASSERT_TRUE(portInfo.isValid);
    EXPECT_EQ(portInfo.intraPortGroupSize, 7U);
    EXPECT_EQ(portInfo.interPortGroupSize, 48U);
    EXPECT_FALSE(portInfo.isInterPod);
}

// 各对端的链路数不同时取最小值。同一组内每个 rank 看到的对端集合相同，取最小值后各个 rank 的结果一致；
// 取首个对端的值则会因 rank 编号不同而不同
TEST_F(ParallelAllGatherPortInfoTest, TakesSmallestPeerPortGroup)
{
    const auto smallFirst = MakeKernelInfos({{1U, 5U}, {2U, 7U}});
    const auto smallLast = MakeKernelInfos({{1U, 7U}, {2U, 5U}});
    mc2_ops_hccl::ParallelChannelPortInfo first{};
    mc2_ops_hccl::ParallelChannelPortInfo last{};
    ASSERT_EQ(Collect(smallFirst, MakeKernelInfos({{8U, 48U}}), first), HCCL_SUCCESS);
    ASSERT_EQ(Collect(smallLast, MakeKernelInfos({{8U, 48U}}), last), HCCL_SUCCESS);
    EXPECT_EQ(first.intraPortGroupSize, 5U);
    EXPECT_EQ(last.intraPortGroupSize, 5U);
}

// 机间每个对端恰好有两条链路、且两条链路在本 rank 一侧属于不同 die 时，判定为 POD 机型
TEST_F(ParallelAllGatherPortInfoTest, DetectsPodInterLinks)
{
    auto interKernelInfos = MakeKernelInfos(MakeUniformPeers(8U, 2U, 2U));
    MarkPeerAsPod(interKernelInfos, 8U);
    MarkPeerAsPod(interKernelInfos, 9U);
    mc2_ops_hccl::ParallelChannelPortInfo portInfo;
    ASSERT_EQ(Collect(MakeKernelInfos(MakeUniformPeers(1U, 7U, 7U)), interKernelInfos, portInfo), HCCL_SUCCESS);
    EXPECT_TRUE(portInfo.isInterPod);
}

// 只有机间所有对端都是 POD 链路形态时才判定为 POD 机型。
// POD 形态的对端无论编号大小，判定结果都相同
TEST_F(ParallelAllGatherPortInfoTest, PodDetectionDoesNotDependOnPeerOrder)
{
    for (const uint32_t podPeer : {8U, 9U}) {
        const uint32_t otherPeer = (podPeer == 8U) ? 9U : 8U;
        auto interKernelInfos = MakeKernelInfos({{podPeer, 2U}, {otherPeer, 1U}});
        MarkPeerAsPod(interKernelInfos, podPeer);
        mc2_ops_hccl::ParallelChannelPortInfo portInfo;
        ASSERT_EQ(Collect(MakeKernelInfos(MakeUniformPeers(1U, 7U, 7U)), interKernelInfos, portInfo), HCCL_SUCCESS)
            << "podPeer=" << podPeer;
        EXPECT_FALSE(portInfo.isInterPod) << "podPeer=" << podPeer;
    }
}

// 本 rank 的链路属性查询失败时采集失败，不回退
TEST_F(ParallelAllGatherPortInfoTest, FailsWhenEndpointQueryFails)
{
    mc2_ops_hccl::g_stubEndpointInfoFailRank = 0;
    mc2_ops_hccl::ParallelChannelPortInfo portInfo;
    EXPECT_EQ(Collect(MakeKernelInfos({{1U, 7U}}), MakeKernelInfos({{8U, 48U}}), portInfo), HCCL_E_INTERNAL);
    EXPECT_FALSE(portInfo.isValid);
}

// 链路中只要有一条链路的带宽系数为 0，端口信息就不可信，按采集失败处理
TEST_F(ParallelAllGatherPortInfoTest, RejectsZeroBandwidthLink)
{
    struct ZeroBandwidthGuard {
        ~ZeroBandwidthGuard() { mc2_ops_hccl::g_stubEndpointBwCoeff = 1U; }
    } zeroBandwidthGuard;
    mc2_ops_hccl::g_stubEndpointBwCoeff = 0U;
    mc2_ops_hccl::ParallelChannelPortInfo portInfo;
    EXPECT_EQ(Collect(MakeKernelInfos({{1U, 7U}}), MakeKernelInfos({{8U, 48U}}), portInfo), HCCL_E_INTERNAL);
}

// 没有机间链路时采集失败
TEST_F(ParallelAllGatherPortInfoTest, FailsWithoutInterChannels)
{
    mc2_ops_hccl::ParallelChannelPortInfo portInfo;
    EXPECT_EQ(Collect(MakeKernelInfos({{1U, 7U}}), {}, portInfo), HCCL_E_INTERNAL);
}

// 环境变量 HCCL_ALG_MULTIPLE_DIMENSION_SPLIT_RATIO 指定并行算法的数据切分比例

class ParallelAllGatherSplitRatioEnvTest : public ::testing::Test {
protected:
    void SetUp() override { unsetenv("HCCL_ALG_MULTIPLE_DIMENSION_SPLIT_RATIO"); }

    // 配置按线程缓存：用例结束后按“未设置”重新解析，不影响同一线程上的后续用例
    void TearDown() override
    {
        unsetenv("HCCL_ALG_MULTIPLE_DIMENSION_SPLIT_RATIO");
        ASSERT_EQ(mc2_ops_hccl::ParseMultipleDimensionSplitRatio(), HCCL_SUCCESS);
    }
};

TEST_F(ParallelAllGatherSplitRatioEnvTest, AcceptsRatioWithMoreThanTwoDecimals)
{
    // 3/8 这样的比例需要三位小数
    const std::vector<std::pair<const char*, double>> validValues = {{"0.375", 0.375}, {"0", 0.0}, {"1", 1.0}};
    for (const auto& item : validValues) {
        setenv("HCCL_ALG_MULTIPLE_DIMENSION_SPLIT_RATIO", item.first, 1);
        double ratio = -1.0;
        ASSERT_EQ(mc2_ops_hccl::ParseMultipleDimensionSplitRatio(), HCCL_SUCCESS) << item.first;
        ASSERT_TRUE(mc2_ops_hccl::GetExternalInputMultipleDimensionSplitRatio(ratio)) << item.first;
        EXPECT_DOUBLE_EQ(ratio, item.second) << item.first;
    }
}

TEST_F(ParallelAllGatherSplitRatioEnvTest, InvalidValueIsTreatedAsNotConfigured)
{
    // 超出 [0, 1]、带非法字符或为空的取值都不作为配置下发
    for (const char* value : {"1.5", "-0.5", "0.5x", "abc", ""}) {
        setenv("HCCL_ALG_MULTIPLE_DIMENSION_SPLIT_RATIO", value, 1);
        double ratio = -1.0;
        EXPECT_EQ(mc2_ops_hccl::ParseMultipleDimensionSplitRatio(), HCCL_E_PARA) << value;
        EXPECT_FALSE(mc2_ops_hccl::GetExternalInputMultipleDimensionSplitRatio(ratio)) << value;
    }
}

TEST_F(ParallelAllGatherSplitRatioEnvTest, InvalidValueDoesNotAbortEnvInit)
{
    // 取值非法只影响切分比例，环境变量初始化仍然成功。配置按线程缓存，在新线程上初始化不影响其他用例。
    // 初始化过程会查询设备类型，所以先初始化模拟环境，并在执行初始化的线程上绑定设备
    const TopoMeta topo{{{0U}}};
    HcclSim::SimWorld::Global()->Init(topo, DevType::DEV_TYPE_950);
    struct SimWorldGuard {
        ~SimWorldGuard() { HcclSim::SimWorld::Global()->Deinit(); }
    } simWorldGuard;
    setenv("HCCL_ALG_MULTIPLE_DIMENSION_SPLIT_RATIO", "1.5", 1);
    HcclResult ret = HCCL_SUCCESS;
    // 线程里未捕获的异常会终止整个测试进程，所以在这里捕获并记录
    std::string error;
    std::thread initThread([&ret, &error]() {
        try {
            EXPECT_EQ(aclrtSetDevice(0), ACL_SUCCESS);
            ret = mc2_ops_hccl::InitEnvConfig();
        } catch (const std::exception& e) {
            error = e.what();
        }
    });
    initThread.join();
    EXPECT_TRUE(error.empty()) << error;
    EXPECT_EQ(ret, HCCL_SUCCESS);
}

TEST_F(ParallelAllGatherMigrationTest, SharedQueueSelectsOpIdsAndDifferentSubgraphs)
{
    constexpr uint32_t ranks = 2;
    constexpr uint32_t count = 16;
    constexpr uint64_t bytes = count * sizeof(int32_t);
    constexpr uint32_t signalBase = mc2_ops_hccl::CCU_TASK_NUM_MAX * QUEUE_WORDS;
    constexpr uint32_t scratchBase = signalBase + 4 * CKE_REGION;
    struct SimGuard {
        ~SimGuard() { HcclSim::SimWorld::Global()->Deinit(); }
    } guard;
    SuperPodMeta pod{ServerMeta(ranks)};
    std::iota(pod[0].begin(), pod[0].end(), 0U);
    HcclSim::SimWorld::Global()->Init(TopoMeta{pod}, DevType::DEV_TYPE_950);
    std::vector<RankMemory> memories(ranks);
    std::vector<RankLaunch> launches(ranks);
    for (uint32_t rank = 0; rank < ranks; ++rank) {
        auto& memory = memories[rank];
        memory.input.assign(GUARD + bytes + GUARD, 0x5a);
        memory.output.assign(GUARD + 3 * bytes + GUARD, 0xa5);
        memory.parameter.assign(scratchBase + bytes / sizeof(uint64_t), 0);
        for (uint32_t i = 0; i < count; ++i) {
            const int32_t value = (rank + 1) * 10 + i;
            std::memcpy(memory.input.data() + GUARD + i * sizeof(value), &value, sizeof(value));
        }
        std::vector<ChannelHandle> channels{MakeChannel(rank, 1U - rank)};
        CcuKernelArgKfcServer server;
        for (uint32_t i = 0; i < 2; ++i) {
            auto arg = std::make_shared<CcuKernelArgKfcServer>();
            arg->rankSize = ranks;
            arg->rankId = rank;
            arg->channels[0] = channels[0];
            arg->channelCount = channels.size();
            arg->opParam.opType = i == 1 ? HCCL_CMD_ALLGATHER : HCCL_CMD_ALLREDUCE;
            arg->opParam.DataDes.dataType = HCCL_DATA_TYPE_INT32;
            arg->opParam.DataDes.outputType = HCCL_DATA_TYPE_INT32;
            arg->opParam.reduceType = i == 0 ? HCCL_REDUCE_SUM : HCCL_REDUCE_MAX;
            constexpr uint32_t dataTypeShift = 8U;
            constexpr uint32_t outputTypeShift = 24U;
            arg->opId = static_cast<uint64_t>(arg->opParam.opType) |
                        (static_cast<uint64_t>(HCCL_DATA_TYPE_INT32) << dataTypeShift) |
                        (static_cast<uint64_t>(HCCL_DATA_TYPE_INT32) << outputTypeShift);
            server.tilingArgs.push_back(arg);
        }
        // AllGather -> AllReduce differs from host registration order.
        for (uint32_t entry = 0; entry < 2; ++entry) {
            auto* frame = memory.parameter.data() + entry * QUEUE_WORDS;
            constexpr uint32_t dataTypeShift = 8U;
            constexpr uint32_t outputTypeShift = 24U;
            frame[0] = static_cast<uint64_t>(entry == 0 ? HCCL_CMD_ALLGATHER : HCCL_CMD_ALLREDUCE) |
                       (static_cast<uint64_t>(HCCL_DATA_TYPE_INT32) << dataTypeShift) |
                       (static_cast<uint64_t>(HCCL_DATA_TYPE_INT32) << outputTypeShift);
            frame[1] = memory.InputAddress() + GUARD;
            frame[2] = memory.OutputAddress() + GUARD + entry * 2 * bytes;
            mc2_ops_hccl::LoopGroupConfig config{};
            config.msInterleave = mc2_ops_hccl::CCU_MS_INTERLEAVE;
            config.loopCount =
                entry == 0 ? mc2_ops_hccl::CCU_MS_LOCAL_COPY_LOOP_COUNT : mc2_ops_hccl::CCU_M2M_LOCAL_COPY_LOOP_COUNT;
            config.memSlice = mc2_ops_hccl::CCU_MS_SIZE * (entry == 0 ? mc2_ops_hccl::LOCAL_COPY_MS_PER_LOOP : 1U);
            const auto go = mc2_ops_hccl::CalGoSize(entry == 0 ? bytes : bytes / ranks, config);
            if (entry == 0) {
                frame[3] = rank * bytes;
                frame[4] = bytes;
                std::copy(go.begin(), go.end(), frame + 5);
                frame[10] = UINT64_MAX - 1;
                frame[13] = bytes;
            } else {
                frame[3] = memory.ParameterAddress() + scratchBase * sizeof(uint64_t);
                frame[6] = frame[7] = frame[8] = bytes / ranks;
                frame[9] = rank * bytes / ranks;
                std::copy(go.begin(), go.end(), frame + 11);
                frame[15] = frame[16] = bytes / ranks;
                frame[17] = UINT64_MAX - 1;
                std::copy(go.begin(), go.end(), frame + 18);
                std::copy(go.begin(), go.end(), frame + 22);
            }
            memory.parameter[signalBase + entry] = 1;
        }
        memory.parameter[2 * QUEUE_WORDS] = UINT64_MAX;
        memory.parameter[signalBase + 2] = 1;
        ASSERT_EQ(aclrtSetDevice(rank), ACL_SUCCESS);
        auto& registry = RegisterManager::Global();
        ASSERT_EQ(registry.RegisterStart(rank + 1), Result::SUCCESS);
        KernelHandle handle = 0;
        ASSERT_EQ(
            registry.Register(
                rank + 1, "shared-kfc",
                [&](void*) {
                    CompilerContext::Current().ConfigureProgram(rank, ranks, channels);
                    return mc2_ops_hccl::CcuKfcServerKernel(&server) == CCU_SUCCESS ? Result::SUCCESS :
                                                                                      Result::CONTRACT_ERROR;
                },
                nullptr, handle),
            Result::SUCCESS);
        ASSERT_EQ(registry.RegisterEnd(rank + 1), Result::SUCCESS);
        launches[rank] = {
            handle,
            {memory.ParameterAddress(), memory.ParameterAddress() + signalBase * sizeof(uint64_t), 1, 1, 0,
             0x1000U + rank},
            &memory};
    }
    RuntimeWorld runtime;
    ASSERT_EQ(runtime.Launch(launches), Result::SUCCESS) << runtime.LastError();
    for (const auto& memory : memories) {
        for (uint32_t i = 0; i < 3 * count; ++i) {
            int32_t actual;
            std::memcpy(&actual, memory.output.data() + GUARD + i * sizeof(actual), sizeof(actual));
            const int32_t expected = i < count ? 10 + i : i < 2 * count ? 20 + i - count : 30 + 2 * (i - 2 * count);
            EXPECT_EQ(actual, expected) << "element " << i;
        }
        EXPECT_TRUE(std::all_of(
            memory.output.begin(), memory.output.begin() + GUARD, [](uint8_t value) { return value == 0xa5; }));
        EXPECT_TRUE(
            std::all_of(memory.output.end() - GUARD, memory.output.end(), [](uint8_t value) { return value == 0xa5; }));
        for (uint32_t entry = 0; entry < 2; ++entry) {
            EXPECT_EQ(memory.parameter[signalBase + CKE_REGION + entry], 1U);
        }
        EXPECT_EQ(memory.parameter[signalBase + CKE_REGION + 2], 0U);
    }
}

TEST_F(ParallelAllGatherMigrationTest, BuildPreservesPerTilingResourcesOnSameDie)
{
    // BuildKfcServer queries the current device to select the CCU server entry point.
    struct SimGuard {
        ~SimGuard() { HcclSim::SimWorld::Global()->Deinit(); }
    } guard;
    constexpr uint32_t deviceId = 0;
    const TopoMeta topoMeta{SuperPodMeta{ServerMeta{deviceId}}};
    HcclSim::SimWorld::Global()->Init(topoMeta, DevType::DEV_TYPE_950);
    ASSERT_EQ(aclrtSetDevice(deviceId), ACL_SUCCESS);

    mc2_ops_hccl::OpParam param;
    param.isMultiTiling = true;
    mc2_ops_hccl::AlgResourceRequest request;
    auto resources = std::make_unique<mc2_ops_hccl::AlgResourceCtxSerializable>();
    resources->kfcServerArgSize = 6;
    resources->kfcServerArgs = {0x1000, 0x2000, 1, 1, 0, 0x3000};
    constexpr uint64_t opIdBase = 0x1000U;
    // Three single-mission tilings share die 1 and one persistent server.
    for (uint32_t i = 0; i < 3; ++i) {
        mc2_ops_hccl::CcuKernelInfo info{};
        std::strcpy(info.kernelFuncName, "CcuKernelKfcServer");
        auto arg = std::make_shared<CcuKernelArgKfcServer>();
        arg->channels[0] = 100 + i;
        arg->channelCount = 1;
        arg->opParam.opType = i == 0 ? HCCL_CMD_ALLREDUCE : (i == 1 ? HCCL_CMD_ALLGATHER : HCCL_CMD_REDUCE_SCATTER);
        arg->opParam.reduceType = HCCL_REDUCE_MAX;
        arg->opId = opIdBase + i;
        info.dieId = 1;
        info.setKernelArg(arg);
        request.ccuKernelInfos.push_back(info);
    }
    auto crossDieRequest = request;
    crossDieRequest.ccuKernelInfos.back().dieId = 0;
    ASSERT_EQ(mc2_ops_hccl::BuildKfcServer(request, resources, param), HCCL_SUCCESS);
    ASSERT_EQ(request.ccuKernelInfos.size(), 1U);
    EXPECT_EQ(request.ccuKernelInfos[0].dieId, 1U);
    EXPECT_EQ(request.ccuKernelNum, std::vector<uint32_t>({1U}));
    EXPECT_EQ(request.slaveThreadNum, 0U);
    EXPECT_TRUE(request.notifyNumPerThread.empty());
    EXPECT_TRUE(resources->notifyNumPerThread.empty());
    EXPECT_EQ(resources->kfcServerArgs, std::vector<uint64_t>({0x1000, 0x2000, 1, 1, 0, 0x3000}));
    const auto* first = static_cast<const CcuKernelArgKfcServer*>(request.ccuKernelInfos[0].kernelArg);
    EXPECT_STREQ(request.ccuKernelInfos[0].kernelFuncName, "CcuKernelKfcServer");
    EXPECT_EQ(first->hostMissionIndex, 0U);
    ASSERT_EQ(first->tilingArgs.size(), 3U);
    ASSERT_NE(first->tilingArgs[0], nullptr);
    EXPECT_EQ(first->tilingArgs[0]->channels[0], 100U);
    EXPECT_EQ(first->tilingArgs[0]->opParam.reduceType, HCCL_REDUCE_MAX);
    EXPECT_EQ(first->tilingArgs[0]->opId, opIdBase);
    ASSERT_NE(first->tilingArgs[1], nullptr);
    EXPECT_EQ(first->tilingArgs[1]->channels[0], 101U);
    EXPECT_EQ(first->tilingArgs[1]->opId, opIdBase + 1U);
    ASSERT_NE(first->tilingArgs[2], nullptr);
    EXPECT_EQ(first->tilingArgs[2]->channels[0], 102U);
    EXPECT_EQ(first->tilingArgs[2]->opId, opIdBase + 2U);
    EXPECT_EQ(first->tilingArgs[2]->hostMissionIndex, 0U);
    ASSERT_EQ(mc2_ops_hccl::BuildKfcServer(crossDieRequest, resources, param), HCCL_SUCCESS);
    ASSERT_EQ(crossDieRequest.ccuKernelInfos.size(), 2U);
    EXPECT_EQ(crossDieRequest.ccuKernelInfos[0].dieId, 0U);
    EXPECT_EQ(crossDieRequest.ccuKernelInfos[1].dieId, 1U);
    EXPECT_EQ(crossDieRequest.ccuKernelNum, std::vector<uint32_t>({2U}));
    EXPECT_EQ(crossDieRequest.slaveThreadNum, 1U);
    const auto* dieZeroArg = static_cast<const CcuKernelArgKfcServer*>(crossDieRequest.ccuKernelInfos[0].kernelArg);
    const auto* dieOneArg = static_cast<const CcuKernelArgKfcServer*>(crossDieRequest.ccuKernelInfos[1].kernelArg);
    EXPECT_EQ(dieZeroArg->hostMissionIndex, 0U);
    EXPECT_EQ(dieOneArg->hostMissionIndex, 0U);
    ASSERT_EQ(dieZeroArg->tilingArgs.size(), 1U);
    EXPECT_EQ(dieZeroArg->tilingArgs[0]->opId, opIdBase + 2U);
    ASSERT_EQ(dieOneArg->tilingArgs.size(), 2U);
    EXPECT_EQ(dieOneArg->tilingArgs[0]->opId, opIdBase);
    EXPECT_EQ(dieOneArg->tilingArgs[1]->opId, opIdBase + 1U);
}

TEST_F(ParallelAllGatherMigrationTest, BuildMergesTilingsByLogicalMission)
{
    using namespace mc2_ops_hccl;
    constexpr uint32_t singleMissionNum = 1U;
    constexpr uint32_t dualMissionNum = 2U;
    constexpr uint64_t xnAddr = 0x1000U;
    constexpr uint64_t ckeAddr = 0x2000U;
    constexpr uint64_t token = 0x3000U;
    const std::vector<std::vector<uint32_t>> layouts = {
        {singleMissionNum, dualMissionNum}, {dualMissionNum, singleMissionNum}, {dualMissionNum, dualMissionNum}};
    for (const auto& layout : layouts) {
        OpParam param;
        param.isMultiTiling = true;
        AlgResourceRequest request;
        auto resources = std::make_unique<AlgResourceCtxSerializable>();
        resources->kfcServerArgSize = KFC_SERVER_ARG_NUM;
        resources->kfcServerArgs = {xnAddr, ckeAddr, singleMissionNum, layout.front(), 0U, token};
        for (uint32_t tiling = 0U; tiling < layout.size(); ++tiling) {
            for (uint32_t mission = 0U; mission < layout[tiling]; ++mission) {
                CcuKernelInfo info{};
                std::strcpy(info.kernelFuncName, "CcuKernelKfcServer");
                auto arg = std::make_shared<CcuKernelArgKfcServer>();
                arg->hostMissionIndex = mission;
                arg->opId = tiling;
                arg->channels[0] = tiling * dualMissionNum + mission;
                arg->channelCount = singleMissionNum;
                info.dieId = mission;
                info.resGroup = tiling;
                info.setKernelArg(arg);
                request.ccuKernelInfos.push_back(info);
            }
        }
        ASSERT_EQ(BuildKfcServer(request, resources, param), HCCL_SUCCESS);
        ASSERT_EQ(request.ccuKernelInfos.size(), dualMissionNum);
        EXPECT_EQ(request.ccuKernelNum, std::vector<uint32_t>({dualMissionNum}));
        EXPECT_EQ(request.slaveThreadNum, dualMissionNum - singleMissionNum);
        ASSERT_EQ(resources->kfcServerArgs.size(), dualMissionNum * KFC_SERVER_ARG_NUM);
        for (uint32_t mission = 0U; mission < dualMissionNum; ++mission) {
            const auto& info = request.ccuKernelInfos[mission];
            EXPECT_EQ(info.dieId, mission);
            EXPECT_EQ(info.resGroup, 0U);
            const auto* arg = static_cast<const CcuKernelArgKfcServer*>(info.kernelArg);
            EXPECT_EQ(arg->hostMissionIndex, mission);
            size_t index = 0U;
            for (uint32_t tiling = 0U; tiling < layout.size(); ++tiling) {
                if (mission >= layout[tiling]) {
                    continue;
                }
                ASSERT_LT(index, arg->tilingArgs.size());
                EXPECT_EQ(arg->tilingArgs[index]->hostMissionIndex, mission);
                EXPECT_EQ(arg->tilingArgs[index]->opId, tiling);
                EXPECT_EQ(arg->tilingArgs[index]->channels[0], tiling * dualMissionNum + mission);
                ++index;
            }
            EXPECT_EQ(arg->tilingArgs.size(), index);
            const size_t offset = mission * KFC_SERVER_ARG_NUM;
            EXPECT_EQ(resources->kfcServerArgs[offset], xnAddr);
            EXPECT_EQ(resources->kfcServerArgs[offset + KFC_SERVER_CKE_ADDR_ARG_INDEX], ckeAddr);
            EXPECT_EQ(resources->kfcServerArgs[offset + KFC_SERVER_MISSION_NUM_ARG_INDEX], dualMissionNum);
            EXPECT_EQ(resources->kfcServerArgs[offset + KFC_SERVER_MISSION_INDEX_ARG_INDEX], mission);
            EXPECT_EQ(resources->kfcServerArgs[offset + KFC_SERVER_TOKEN_ARG_INDEX], token);
        }
    }
}

TEST_F(ParallelAllGatherMigrationTest, NhrRankBeyondEventMaskWidth) { VerifyMission(2, 17, 9, 1, false); }

TEST_F(ParallelAllGatherMigrationTest, EmptyFirstHalf)
{
    VerifyMission(4, 2, 1, 2, true);
    VerifyMission(4, 2, 1, 2, false);
}

TEST_F(ParallelAllGatherMigrationTest, LargeCopyWithTail)
{
    // per-rank >512 KiB，跨越 GroupCopy 整块边界，并带非对齐尾块。
    VerifyMission(4, 2, 262147, 2, true);
    VerifyMission(4, 2, 262147, 2, false);
}
} // namespace
} // namespace CcuSt
} // namespace HcclSim
