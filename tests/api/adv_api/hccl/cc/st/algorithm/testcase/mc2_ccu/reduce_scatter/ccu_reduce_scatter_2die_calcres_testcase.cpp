/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

// SoleMesh2Die 模板 CalcRes 层用例：真实 SimWorld comm（2框16卡 + L1 双 die 链路）驱动
// executor CalcRes，钉 kernelInfo×2 / 中段槽职责互斥 / channels 分桶互斥 / 组成员并集覆盖。

#include "ccu_reduce_scatter.h"

#include "ccu_temp_kfc_reduce_scatter_mesh1d_2die_mem2mem.h"
#include "coll_alg_v2_exec_registry.h"
#include "hccl_alloc_ctx_res.h"
#include "sim_communicator.h"
#include "sim_world.h"

#include <algorithm>
#include <set>
#include <vector>

using namespace HcclSim::CcuSt;
using namespace mc2_ops_hccl;

namespace {

// 2框16卡：两级 2 server × 8 卡，server 复用 phyId 0-7（L1 双 die 链路的 devPhyId 翻转仅对
// 0-7 有效），ENABLE_2DIE_L1_LINK 给跨 server 对端各补一条 die1 链路 → mesh 单链/多链分桶
TopoMeta MakeTwoFrame16RankTopo() { return TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{0, 1, 2, 3, 4, 5, 6, 7}}}}; }

} // namespace

TEST_F(CcuStReduceScatter, SoleMesh2DieCalcResPartitionsChannelsByMidSlotGroup)
{
    const TopoMeta topoMeta = MakeTwoFrame16RankTopo();
    struct EnvGuard {
        ~EnvGuard()
        {
            HcclSim::SimWorld::Global()->Deinit();
            unsetenv("ENABLE_2DIE_L1_LINK_FOR_LLT");
        }
    } guard;
    setenv("ENABLE_2DIE_L1_LINK_FOR_LLT", "1", 1); // TopoModel 构造期读取，须先于 Init
    HcclSim::SimWorld::Global()->Init(topoMeta, DevType::DEV_TYPE_950);

    const uint32_t rankSize = CcuStFixture::CountRanks(topoMeta);
    const uint32_t midSlotRank = rankSize / 2U; // 中段槽成员（scratch 槽号 = 全局 rank）
    std::unique_ptr<InsCollAlgBase> executor =
        CollAlgExecRegistryV2::Instance().GetAlgExec(HCCL_CMD_REDUCE_SCATTER, "CcuSchedReduceScatterSoleMesh2Die");
    ASSERT_NE(executor, nullptr);

    // rank 0/7（midSlotRank 落对端 clos 组）与 rank 8/15（含自身/组员的 mesh 组）双侧职责翻转面
    for (uint32_t rank : {0U, 7U, 8U, 15U}) {
        SCOPED_TRACE(::testing::Message() << "rank=" << rank);
        ASSERT_EQ(aclrtSetDevice(rank), ACL_SUCCESS);
        HcclComm comm = nullptr;
        ASSERT_EQ(HcclSim::Sim_HcclCommInitClusterInfo(topoMeta, rank, &comm), HCCL_SUCCESS);

        OpParam param{};
        param.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        param.engine = CommEngine::COMM_ENGINE_CCU;
        param.opExecuteConfig = OpExecuteConfig::CCU_SCHED;
        param.commOpExpansionMode = HCCL_OP_EXPANSION_CCU_SCHED;
        param.DataDes.dataType = HCCL_DATA_TYPE_FP32;
        param.DataDes.count = 128U * 1024U;
        param.reduceType = HCCL_REDUCE_SUM;

        auto topoInfo = std::make_unique<TopoInfoWithNetLayerDetails>();
        ASSERT_EQ(PrepareTopoInfoForOp(comm, param, topoInfo), HCCL_SUCCESS);
        ASSERT_EQ(topoInfo->userRank, rank);
        ASSERT_EQ(topoInfo->userRankSize, rankSize);

        AlgHierarchyInfoForAllLevel hierarchy;
        ASSERT_EQ(executor->CalcAlgHierarchyInfo(comm, topoInfo.get(), hierarchy), HCCL_SUCCESS);

        AlgResourceRequest request;
        ASSERT_EQ(executor->CalcRes(comm, param, topoInfo.get(), hierarchy, request), HCCL_SUCCESS);
        ASSERT_EQ(request.ccuKernelNum, std::vector<uint32_t>({2U}));
        ASSERT_EQ(request.ccuKernelInfos.size(), 2U);

        std::vector<std::set<uint32_t>> channelPeers(2);
        std::vector<size_t> channelCounts(2, 0); // 通道条数（不去重），kernel 按一成员一通道配对
        std::vector<std::set<uint32_t>> groups(2);
        for (uint32_t i = 0; i < 2U; ++i) {
            const CcuKernelInfo& info = request.ccuKernelInfos[i];
            EXPECT_STREQ(info.kernelFuncName, "CcuKernelKfcReduceScatterMesh1D2DieMem2Mem");
            const auto* arg = static_cast<const CcuKernelArgKfcReduceScatterMesh1D2Die*>(info.kernelArg);
            ASSERT_NE(arg, nullptr);
            ASSERT_EQ(arg->rankId, rank);
            ASSERT_EQ(arg->rankSize, rankSize);
            for (const HcclChannelDesc& channel : info.channels) {
                channelPeers[i].insert(channel.remoteRank);
            }
            channelCounts[i] = info.channels.size();
            groups[i].insert(arg->subRankGroup.begin(), arg->subRankGroup.end());
            // kernel 按通道顺序与组内非自身成员顺序一一配对，顺序错会在真机上读错对端
            std::vector<uint32_t> nonSelfMembers;
            for (uint32_t member : arg->subRankGroup) {
                if (member != rank) {
                    nonSelfMembers.push_back(member);
                }
            }
            ASSERT_EQ(info.channels.size(), nonSelfMembers.size());
            for (size_t k = 0; k < nonSelfMembers.size(); ++k) {
                EXPECT_EQ(info.channels[k].remoteRank, nonSelfMembers[k]) << "kernelIdx=" << i << " k=" << k;
            }
        }

        // 职责互斥恰一 true：false 一侧（中段槽中转）组内含 midSlotRank，true 一侧（写 output）不含
        const auto* arg0 =
            static_cast<const CcuKernelArgKfcReduceScatterMesh1D2Die*>(request.ccuKernelInfos[0].kernelArg);
        const auto* arg1 =
            static_cast<const CcuKernelArgKfcReduceScatterMesh1D2Die*>(request.ccuKernelInfos[1].kernelArg);
        EXPECT_NE(arg0->isReduceToOutput, arg1->isReduceToOutput);
        const auto* midSlotArg = arg0->isReduceToOutput ? arg1 : arg0;
        const auto* outputArg = arg0->isReduceToOutput ? arg0 : arg1;
        EXPECT_EQ(groups[0].count(midSlotRank) + groups[1].count(midSlotRank), 1U);
        const auto& midSlotGroup = midSlotArg->subRankGroup;
        EXPECT_NE(std::find(midSlotGroup.begin(), midSlotGroup.end(), midSlotRank), midSlotGroup.end());
        EXPECT_EQ(
            std::find(outputArg->subRankGroup.begin(), outputArg->subRankGroup.end(), midSlotRank),
            outputArg->subRankGroup.end());

        // 合并方恒为 mesh die 的 mission（kernelIdx 0，组含自己），与它写 output 还是写中段槽无关；
        // 另一 mission 写完自己的产物后置旗标。frame-1 的 rank（8..15）上合并方同时是中段槽侧
        EXPECT_TRUE(arg0->isMerger);
        EXPECT_FALSE(arg1->isMerger);
        EXPECT_NE(groups[0].count(rank), 0U);
        if (rank >= midSlotRank) {
            EXPECT_FALSE(arg0->isReduceToOutput);
        } else {
            EXPECT_TRUE(arg0->isReduceToOutput);
        }

        // 组成员不重不漏：并集恰覆盖全通信域
        std::set<uint32_t> unionGroup = groups[0];
        unionGroup.insert(groups[1].begin(), groups[1].end());
        for (uint32_t r = 0; r < rankSize; ++r) {
            EXPECT_NE(unionGroup.count(r), 0U) << "rank " << r << " missing from union";
        }
        EXPECT_EQ(groups[0].size() + groups[1].size(), unionGroup.size());

        // channels 分桶互斥：对端集合不交叉、并集覆盖除本卡外全部 rank
        EXPECT_TRUE(std::all_of(channelPeers[0].begin(), channelPeers[0].end(), [&](uint32_t peer) {
            return channelPeers[1].count(peer) == 0U;
        }));
        std::set<uint32_t> unionPeers = channelPeers[0];
        unionPeers.insert(channelPeers[1].begin(), channelPeers[1].end());
        for (uint32_t r = 0; r < rankSize; ++r) {
            if (r != rank) {
                EXPECT_NE(unionPeers.count(r), 0U) << "peer " << r << " missing from channel buckets";
            }
        }
        // 每桶通道条数等于非自身成员数（kernel InitResource 的一成员一通道配对契约；对端集合去重后量纲不同）
        EXPECT_EQ(channelCounts[0], groups[0].size() - groups[0].count(rank));
        EXPECT_EQ(channelCounts[1], groups[1].size() - groups[1].count(rank));
        EXPECT_EQ(channelPeers[0].size(), channelCounts[0]);
        EXPECT_EQ(channelPeers[1].size(), channelCounts[1]);
        // 两框 16 卡形态钉住桶大小：mission 0 是 mesh die（7 个同框对端），mission 1 是 clos die（8 个跨框对端）
        constexpr size_t MESH_PEER_NUM = 7U;
        constexpr size_t CLOS_PEER_NUM = 8U;
        EXPECT_EQ(channelCounts[0], MESH_PEER_NUM);
        EXPECT_EQ(channelCounts[1], CLOS_PEER_NUM);
        EXPECT_EQ(channelPeers[0].size(), MESH_PEER_NUM);
        EXPECT_EQ(channelPeers[1].size(), CLOS_PEER_NUM);
        EXPECT_EQ(groups[0].size(), MESH_PEER_NUM + 1U); // mesh 组含自己
        EXPECT_EQ(groups[1].size(), CLOS_PEER_NUM);

        CcuStFixture::CleanupHostEnv(comm);
    }
}

// kernel 的入参校验在 KFC 构图期返回后不生效（dispatch 丢弃子 kernel 返回码），输出类型与输入不一致
// 须在模板 CalcRes 提前拒绝，否则注册出没有数据面的程序且每轮照常写 turn-end
TEST_F(CcuStReduceScatter, SoleMesh2DieCalcResRejectsOutputTypeMismatch)
{
    const TopoMeta topoMeta = MakeTwoFrame16RankTopo();
    struct EnvGuard {
        ~EnvGuard()
        {
            HcclSim::SimWorld::Global()->Deinit();
            unsetenv("ENABLE_2DIE_L1_LINK_FOR_LLT");
        }
    } guard;
    setenv("ENABLE_2DIE_L1_LINK_FOR_LLT", "1", 1);
    HcclSim::SimWorld::Global()->Init(topoMeta, DevType::DEV_TYPE_950);
    std::unique_ptr<InsCollAlgBase> executor =
        CollAlgExecRegistryV2::Instance().GetAlgExec(HCCL_CMD_REDUCE_SCATTER, "CcuSchedReduceScatterSoleMesh2Die");
    ASSERT_NE(executor, nullptr);
    ASSERT_EQ(aclrtSetDevice(0U), ACL_SUCCESS);
    HcclComm comm = nullptr;
    ASSERT_EQ(HcclSim::Sim_HcclCommInitClusterInfo(topoMeta, 0U, &comm), HCCL_SUCCESS);

    OpParam param{};
    param.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    param.engine = CommEngine::COMM_ENGINE_CCU;
    param.opExecuteConfig = OpExecuteConfig::CCU_SCHED;
    param.commOpExpansionMode = HCCL_OP_EXPANSION_CCU_SCHED;
    param.DataDes.dataType = HCCL_DATA_TYPE_FP16;
    param.DataDes.outputType = HCCL_DATA_TYPE_FP32;
    param.DataDes.count = 128U * 1024U;
    param.reduceType = HCCL_REDUCE_SUM;
    auto topoInfo = std::unique_ptr<TopoInfoWithNetLayerDetails>(new TopoInfoWithNetLayerDetails());
    ASSERT_EQ(PrepareTopoInfoForOp(comm, param, topoInfo), HCCL_SUCCESS);
    AlgHierarchyInfoForAllLevel hierarchy;
    ASSERT_EQ(executor->CalcAlgHierarchyInfo(comm, topoInfo.get(), hierarchy), HCCL_SUCCESS);
    AlgResourceRequest request;
    EXPECT_NE(executor->CalcRes(comm, param, topoInfo.get(), hierarchy, request), HCCL_SUCCESS);

    // 输出类型未指定（RESERVED）时按与输入相同处理，不拒绝
    param.DataDes.outputType = HcclDataType::HCCL_DATA_TYPE_RESERVED;
    AlgResourceRequest requestReserved;
    EXPECT_EQ(executor->CalcRes(comm, param, topoInfo.get(), hierarchy, requestReserved), HCCL_SUCCESS);

    // in-place：输出与输入同址时拒绝；强制外部名不经 selector，这里是唯一的门
    constexpr uint64_t bufferSize = 128U * 1024U;
    param.inputPtr = reinterpret_cast<void*>(0x100000U);
    param.outputPtr = param.inputPtr;
    param.inputSize = bufferSize;
    param.outputSize = bufferSize;
    AlgResourceRequest requestInPlace;
    EXPECT_NE(executor->CalcRes(comm, param, topoInfo.get(), hierarchy, requestInPlace), HCCL_SUCCESS);
    param.outputPtr = reinterpret_cast<void*>(0x200000U);
    AlgResourceRequest requestSeparate;
    EXPECT_EQ(executor->CalcRes(comm, param, topoInfo.get(), hierarchy, requestSeparate), HCCL_SUCCESS);
    CcuStFixture::CleanupHostEnv(comm);
}

// 单级 TWO_DIE_REGULAR（8 卡单 server，每对端单链，本卡两 die 链路数 3/4）：模板走 PartitionByTwoDieRegular，
// 链路少的 die 为 meshDie 且自己追加进该组；中段槽 rank4 恒在上半区组——下半区 rank 的 mesh 组为输出组，
// 上半区 rank 的 mesh 组为中段槽组，职责相对桶序翻转
TEST_F(CcuStReduceScatter, SoleMesh2DieCalcResPartitionsByTwoDieRegular)
{
    const TopoMeta topoMeta = TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}}};
    struct EnvGuard {
        ~EnvGuard()
        {
            HcclSim::SimWorld::Global()->Deinit();
            unsetenv("ENABLE_2DIE_REGULAR_L0_LINK_FOR_LLT");
        }
    } guard;
    setenv("ENABLE_2DIE_REGULAR_L0_LINK_FOR_LLT", "1", 1); // TopoModel 构造期读取，须先于 Init
    HcclSim::SimWorld::Global()->Init(topoMeta, DevType::DEV_TYPE_950);

    const uint32_t rankSize = CcuStFixture::CountRanks(topoMeta);
    ASSERT_EQ(rankSize, 8U);
    const uint32_t midSlotRank = rankSize / 2U;
    std::unique_ptr<InsCollAlgBase> executor =
        CollAlgExecRegistryV2::Instance().GetAlgExec(HCCL_CMD_REDUCE_SCATTER, "CcuSchedReduceScatterSoleMesh2Die");
    ASSERT_NE(executor, nullptr);

    const std::set<uint32_t> lowerGroup = {0U, 1U, 2U, 3U};
    const std::set<uint32_t> upperGroup = {4U, 5U, 6U, 7U};
    constexpr uint32_t DIE1_DEVPHYID_BASE = 4U; // stub：devPhyId >= 4 → die1

    for (uint32_t rank = 0; rank < rankSize; ++rank) {
        SCOPED_TRACE(::testing::Message() << "rank=" << rank);
        ASSERT_EQ(aclrtSetDevice(rank), ACL_SUCCESS);
        HcclComm comm = nullptr;
        ASSERT_EQ(HcclSim::Sim_HcclCommInitClusterInfo(topoMeta, rank, &comm), HCCL_SUCCESS);

        OpParam param{};
        param.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        param.engine = CommEngine::COMM_ENGINE_CCU;
        param.opExecuteConfig = OpExecuteConfig::CCU_SCHED;
        param.commOpExpansionMode = HCCL_OP_EXPANSION_CCU_SCHED;
        param.DataDes.dataType = HCCL_DATA_TYPE_FP32;
        param.DataDes.count = 16U * 1024U;
        param.reduceType = HCCL_REDUCE_SUM;

        auto topoInfo = std::make_unique<TopoInfoWithNetLayerDetails>();
        ASSERT_EQ(PrepareTopoInfoForOp(comm, param, topoInfo), HCCL_SUCCESS);
        ASSERT_EQ(topoInfo->userRank, rank);
        ASSERT_EQ(topoInfo->userRankSize, rankSize);
        // 仿真拓扑形态：单级 MESH_1D 两 die 规则布局（两 die 链路数相差 1）
        ASSERT_EQ(topoInfo->topoLevelNums, 1U);
        ASSERT_EQ(topoInfo->level0MeshType, Level0MeshType::TWO_DIE_REGULAR);
        ASSERT_TRUE(topoInfo->is2DieFullMesh);

        AlgHierarchyInfoForAllLevel hierarchy;
        ASSERT_EQ(executor->CalcAlgHierarchyInfo(comm, topoInfo.get(), hierarchy), HCCL_SUCCESS);

        AlgResourceRequest request;
        ASSERT_EQ(executor->CalcRes(comm, param, topoInfo.get(), hierarchy, request), HCCL_SUCCESS);
        ASSERT_EQ(request.ccuKernelNum, std::vector<uint32_t>({2U}));
        ASSERT_EQ(request.ccuKernelInfos.size(), 2U);

        std::set<uint32_t> groups[2];
        std::set<uint32_t> dies[2];
        std::set<uint32_t> peers[2];
        size_t channelCounts[2] = {0U, 0U};
        for (uint32_t i = 0; i < 2U; ++i) {
            const CcuKernelInfo& info = request.ccuKernelInfos[i];
            EXPECT_STREQ(info.kernelFuncName, "CcuKernelKfcReduceScatterMesh1D2DieMem2Mem");
            const auto* arg = static_cast<const CcuKernelArgKfcReduceScatterMesh1D2Die*>(info.kernelArg);
            ASSERT_NE(arg, nullptr);
            groups[i].insert(arg->subRankGroup.begin(), arg->subRankGroup.end());
            for (const HcclChannelDesc& channel : info.channels) {
                peers[i].insert(channel.remoteRank);
                dies[i].insert(channel.localEndpoint.loc.device.devPhyId >= DIE1_DEVPHYID_BASE ? 1U : 0U);
            }
            channelCounts[i] = info.channels.size();
        }

        // 桶 0 = meshDie（链路少的 die，组含自己）：下半区 rank 为 die0/下半区组，上半区 rank 为 die1/上半区组
        const bool rankInLower = rank < midSlotRank;
        EXPECT_EQ(groups[0], rankInLower ? lowerGroup : upperGroup);
        EXPECT_EQ(groups[1], rankInLower ? upperGroup : lowerGroup);
        ASSERT_EQ(dies[0].size(), 1U);
        ASSERT_EQ(dies[1].size(), 1U);
        EXPECT_NE(*dies[0].begin(), *dies[1].begin());
        EXPECT_EQ(*dies[0].begin(), rankInLower ? 0U : 1U);
        EXPECT_EQ(channelCounts[0], midSlotRank - 1U); // mesh die 少一条链路
        EXPECT_EQ(channelCounts[1], midSlotRank);
        EXPECT_EQ(channelCounts[0], groups[0].size() - 1U); // mesh 组含自己，不占 channel
        EXPECT_EQ(channelCounts[1], groups[1].size());
        EXPECT_EQ(peers[0].size(), channelCounts[0]);
        EXPECT_EQ(peers[1].size(), channelCounts[1]);

        // 中段槽 rank4 在上半区组：下半区 rank 该组为桶 1（桶 0 合并 output），上半区 rank 该组为桶 0（桶 0 中转）
        const auto* arg0 =
            static_cast<const CcuKernelArgKfcReduceScatterMesh1D2Die*>(request.ccuKernelInfos[0].kernelArg);
        const auto* arg1 =
            static_cast<const CcuKernelArgKfcReduceScatterMesh1D2Die*>(request.ccuKernelInfos[1].kernelArg);
        const bool meshGroupIsMidSlot = !rankInLower;
        EXPECT_EQ(arg0->isReduceToOutput, !meshGroupIsMidSlot);
        EXPECT_EQ(arg1->isReduceToOutput, meshGroupIsMidSlot);
        // 合并方恒为 mesh die 一侧（桶 0）：下半区 rank 上它同时写 output，上半区 rank 上它写中段槽，
        // 合并时要读桶 1 写的 output。该形态只有仿真覆盖，未做真机验证
        EXPECT_TRUE(arg0->isMerger);
        EXPECT_FALSE(arg1->isMerger);
        EXPECT_EQ(arg0->rankSize, rankSize);
        EXPECT_EQ(arg1->rankSize, rankSize);

        CcuStFixture::CleanupHostEnv(comm);
    }
}
