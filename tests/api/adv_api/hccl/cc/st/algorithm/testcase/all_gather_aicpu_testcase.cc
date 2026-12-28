/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "alg_env_config.h"
#include "all_gather_auto_selector.h"
#include "coll_alg_v2_exec_registry.h"
#include "executor_v2_base.h"
#include "gtest/gtest.h"

using namespace mc2_ops_hccl;

namespace checker {
namespace {
constexpr char MULTI_JETTY_ALGORITHM_NAME[] = "AicpuAllGatherParallelMeshNHRMultiJetty";
constexpr u32 MULTI_JETTY_RANK_SIZE = 16U;
constexpr u32 MULTI_JETTY_MESH_SIZE = 8U;
constexpr u32 MULTI_JETTY_CLOS_SIZE = 16U;
constexpr u32 MULTI_JETTY_CHANNEL_NUM = 4U;
constexpr u32 MULTI_JETTY_EXPECTED_SLAVE_THREAD_NUM = 15U;

OpParam MakeAicpuParam(CommEngine engine = COMM_ENGINE_AICPU_TS)
{
    OpParam param{};
    param.opType = HCCL_CMD_ALLGATHER;
    param.engine = engine;
    param.opExecuteConfig = OpExecuteConfig::AICPU_TS;
    param.userRank = 0U;
    param.DataDes.dataType = HCCL_DATA_TYPE_FP32;
    param.DataDes.count = 1U;
    return param;
}

OpParam MakeCcuParam()
{
    OpParam param = MakeAicpuParam(COMM_ENGINE_CCU);
    param.opExecuteConfig = OpExecuteConfig::CCU_SCHED;
    return param;
}

TopoInfoWithNetLayerDetails MakeConcurrentTopo(u32 rankSize = 4U)
{
    TopoInfoWithNetLayerDetails topo{};
    topo.userRank = 0U;
    topo.userRankSize = rankSize;
    topo.serverNum = 1U;
    topo.level0Topo = Level0Shape::MESH_1D_CLOS;
    topo.topoLevelNums = 1U;
    topo.level0PcieMix = false;
    topo.netLayerDetails.localNetInsSizeOfLayer = {rankSize};
    topo.topoInstDetailsOfLayer.resize(1U);
    topo.topoInstDetailsOfLayer[0].rankNumForTopoType[COMM_TOPO_1DMESH] = {rankSize};
    topo.topoInstDetailsOfLayer[0].rankNumForTopoType[COMM_TOPO_CLOS] = {rankSize};
    return topo;
}

TopoInfoWithNetLayerDetails MakeDetourTopo(u32 rankSize = 4U)
{
    TopoInfoWithNetLayerDetails topo{};
    topo.userRank = 0U;
    topo.userRankSize = rankSize;
    topo.serverNum = rankSize > 2U ? 2U : 1U;
    topo.level0Topo = Level0Shape::MESH_1D;
    topo.topoLevelNums = 1U;
    topo.level0PcieMix = false;
    topo.netLayerDetails.netLayerNum = 2U;
    topo.netLayerDetails.netLayers = {0U, 1U};
    topo.netLayerDetails.localNetInsSizeOfLayer = {rankSize, 1U};
    topo.netLayerDetails.instSizeListOfLayer = {{rankSize}};
    topo.topoInstDetailsOfLayer.resize(2U);
    topo.topoInstDetailsOfLayer[1].rankNumForTopoType[COMM_TOPO_CLOS] = {rankSize};
    return topo;
}

TopoInfoWithNetLayerDetails MakeMultiJettyTopo(u32 userRank = 0U)
{
    TopoInfoWithNetLayerDetails topo{};
    topo.userRank = userRank;
    topo.userRankSize = MULTI_JETTY_RANK_SIZE;
    topo.serverNum = 1U;
    topo.level0Topo = Level0Shape::MESH_1D_CLOS;
    topo.topoLevelNums = 1U;
    topo.level0PcieMix = false;
    topo.netLayerDetails.localNetInsSizeOfLayer = {MULTI_JETTY_MESH_SIZE};
    topo.topoInstDetailsOfLayer.resize(1U);
    topo.topoInstDetailsOfLayer[0].rankNumForTopoType[COMM_TOPO_1DMESH] = {MULTI_JETTY_MESH_SIZE};
    topo.topoInstDetailsOfLayer[0].rankNumForTopoType[COMM_TOPO_CLOS] = {MULTI_JETTY_CLOS_SIZE};
    return topo;
}

TopoInfoWithNetLayerDetails MakeMultiLevelClosTopo(u32 rankSize = 16U, u32 serverNum = 2U)
{
    TopoInfoWithNetLayerDetails topo{};
    topo.userRank = 0U;
    topo.userRankSize = rankSize;
    topo.serverNum = serverNum;
    topo.level0Topo = Level0Shape::CLOS;
    topo.topoLevelNums = 2U;
    topo.level0PcieMix = false;
    const u32 rankSizePerServer = rankSize / serverNum;
    topo.netLayerDetails.localNetInsSizeOfLayer = {rankSizePerServer, rankSize};
    topo.topoInstDetailsOfLayer.resize(1U);
    topo.topoInstDetailsOfLayer[0].rankNumForTopoType[COMM_TOPO_CLOS] = {rankSizePerServer};
    return topo;
}

AlgHierarchyInfoForAllLevel MakeMultiJettyHierarchy(u32 userRank)
{
    const u32 meshBase = userRank / MULTI_JETTY_MESH_SIZE * MULTI_JETTY_MESH_SIZE;
    std::vector<u32> meshRanks;
    std::vector<u32> closRanks;
    for (u32 idx = 0U; idx < MULTI_JETTY_MESH_SIZE; ++idx) {
        meshRanks.push_back(meshBase + idx);
    }
    for (u32 rank = 0U; rank < MULTI_JETTY_RANK_SIZE; ++rank) {
        closRanks.push_back(rank);
    }
    AlgHierarchyInfoForAllLevel hierarchy;
    hierarchy.infos = {{meshRanks, closRanks}, {}};
    return hierarchy;
}

TopoInfoWithNetLayerDetails MakeSequenceTopo(u32 level0Size = 4U, u32 level1Size = 2U)
{
    TopoInfoWithNetLayerDetails topo{};
    topo.userRank = 0U;
    topo.userRankSize = level0Size * level1Size;
    topo.serverNum = level1Size;
    topo.level0Topo = Level0Shape::MESH_1D;
    topo.topoLevelNums = 2U;
    topo.level0PcieMix = false;
    topo.netLayerDetails.localNetInsSizeOfLayer = {level0Size, level1Size};
    // instSizeListOfLayer 必填：两层 CCU AG 入口在分支前先算 frameNum（CalcFrameNum 读 [0]），
    // 空向量是越界读（前置契约：真实链路 HcclCalcTopoInfo 总是填充；同 test_pattern_differential
    // 的 MakeTwoLevelMeshTopo 夹具口径）
    topo.netLayerDetails.instSizeListOfLayer = {{level0Size}};
    return topo;
}

} // namespace

class ST_ALL_GATHER_AICPU_TEST : public ::testing::Test {
protected:
    void SetUp() override { ResetAlgEnvConfigInitState(); }
};

TEST_F(ST_ALL_GATHER_AICPU_TEST, local_registry_contains_all_gather_algorithms)
{
    CollAlgExecRegistryV2& registry = CollAlgExecRegistryV2::Instance();
    EXPECT_NE(registry.GetAlgExec(HCCL_CMD_ALLGATHER, "AicpuAllGatherSoleMesh"), nullptr);
    EXPECT_NE(registry.GetAlgExec(HCCL_CMD_ALLGATHER, "AicpuAllGatherSoleNHR"), nullptr);
    EXPECT_NE(registry.GetAlgExec(HCCL_CMD_ALLGATHER, "AicpuAllGatherSoleNHRMultiLink"), nullptr);
    EXPECT_NE(registry.GetAlgExec(HCCL_CMD_ALLGATHER, "AicpuAllGatherConcurMeshMesh"), nullptr);
    EXPECT_EQ(registry.GetAlgExec(HCCL_CMD_ALLGATHER, "AicpuAllGatherSoleMeshZAxisDetour"), nullptr);
    EXPECT_NE(registry.GetAlgExec(HCCL_CMD_ALLGATHER, "AicpuAllGatherConcurMeshNHR"), nullptr);
    EXPECT_NE(registry.GetAlgExec(HCCL_CMD_ALLGATHER, "AicpuAllGatherSequenceMeshConcurNHR"), nullptr);
    EXPECT_NE(registry.GetAlgExec(HCCL_CMD_ALLGATHER, "AicpuAllGatherParallelMeshNHRMultiJetty"), nullptr);
#if !defined(AICPU_COMPILE) && MC2_CLIENT_ENABLE_CCU
    EXPECT_NE(registry.GetAlgExec(HCCL_CMD_ALLGATHER, "CcuSchedAllGatherParallelMeshNHRMultiLink"), nullptr);
    EXPECT_NE(registry.GetAlgExec(HCCL_CMD_ALLGATHER, "CcuSchedAllGatherParallelMeshNHR"), nullptr);
#endif
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, ccu_selector_uses_parallel_mesh_nhr_multilink_in_upstream_range)
{
    AllGatherAutoSelector selector;
    TopoInfoWithNetLayerDetails topo = MakeMultiJettyTopo();
    OpParam param = MakeCcuParam();
    std::string algName;

    param.DataDes.count = SMALL_COUNT_512KB / sizeof(float) + 1U;
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "CcuSchedAllGatherParallelMeshNHRMultiLink");

    // The upstream selector switches to Pipeline at 16 MiB. Only the AICPU
    // PipeLineMeshNHR variant is migrated, so the CCU branch declines and fails
    // without falling back to AICPU (AICPU algorithms cannot run in the CCU
    // KFC context).
    param.DataDes.count = (16U * 1024U * 1024U) / sizeof(float);
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::NOT_MATCH);
    EXPECT_EQ(param.opExecuteConfig, OpExecuteConfig::CCU_SCHED);
}

// 缺口②（PC16 两层 Mesh plain 档）：两层 MESH_1D 的 CCU 分档——
// rank <= 8 支：单卡 > 1MiB（越过 AG_CCU_CLOS_SMALL_DATA_SIZE 的 SoleMesh 档）选 ParallelMeshNHR
TEST_F(ST_ALL_GATHER_AICPU_TEST, ccu_selector_uses_parallel_mesh_nhr_plain_on_two_level_mesh)
{
    AllGatherAutoSelector selector;
    TopoInfoWithNetLayerDetails topo = MakeSequenceTopo(4U, 2U);
    OpParam param = MakeCcuParam();
    std::string algName;

    // 单卡 <= 1MiB 落 SoleMesh 小档
    param.DataDes.count = (1U * 1024U * 1024U) / sizeof(float);
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "CcuSchedAllGatherSoleMesh");

    // 单卡 > 1MiB、框数 <= 16 选 plain ParallelMeshNHR
    param.DataDes.count = (1U * 1024U * 1024U) / sizeof(float) + 1U;
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "CcuSchedAllGatherParallelMeshNHR");
}

// 缺口② rank 9..64 支：单卡 >= 4MiB（AG_CCU_SEQUENCE_MAX_DATA_SIZE，selector 的 dataSize 为
// 单卡口径）越过 Sequence 档选 ParallelMeshNHR；[128KB, 4MiB) 区间归 Sequence 档
// （CcuSchedAllGatherSequenceMeshNHR）
TEST_F(ST_ALL_GATHER_AICPU_TEST, ccu_selector_uses_parallel_mesh_nhr_plain_for_large_data_two_level_mesh)
{
    AllGatherAutoSelector selector;
    TopoInfoWithNetLayerDetails topo = MakeSequenceTopo(8U, 4U);
    OpParam param = MakeCcuParam();
    std::string algName;

    // rank=32（>8 离开小域支）、单卡 2MiB：落在 Sequence 档 [128KB, 4MiB)，选 SequenceMeshNHR
    param.DataDes.count = (2U * 1024U * 1024U) / sizeof(float);
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "CcuSchedAllGatherSequenceMeshNHR");

    // 单卡 >= 4MiB 越过 Sequence 门槛，选 plain ParallelMeshNHR
    param.DataDes.count = (4U * 1024U * 1024U) / sizeof(float);
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "CcuSchedAllGatherParallelMeshNHR");

    // 框数 17（rank=34、[0]=2）超过上限：单卡 >= 4MiB 也回落 SoleNHR
    TopoInfoWithNetLayerDetails topoFrame17 = MakeSequenceTopo(2U, 17U);
    EXPECT_EQ(selector.Select(param, &topoFrame17, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "CcuSchedAllGatherSoleNHR");
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, aicpu_selector_obeys_count_and_rank_boundaries)
{
    constexpr u64 countAtLimit = SMALL_COUNT_512KB / sizeof(float);
    AllGatherAutoSelector selector;
    TopoInfoWithNetLayerDetails topo = MakeConcurrentTopo();
    OpParam param = MakeAicpuParam();
    std::string algName;

    param.DataDes.count = countAtLimit;
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "AicpuAllGatherSoleMesh");

    param = MakeAicpuParam();
    param.DataDes.count = countAtLimit + 1U;
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "AicpuAllGatherConcurMeshMesh");

    topo = MakeConcurrentTopo(5U);
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "AicpuAllGatherSoleNHR");
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, aicpu_selector_maps_two_level_mesh_detour_to_concur_mesh_mesh)
{
    AllGatherAutoSelector selector;
    TopoInfoWithNetLayerDetails topo = MakeDetourTopo(8U);
    OpParam param = MakeAicpuParam();
    std::string algName;

    // 单卡16MiB、8P总量128MiB未超过1GiB阈值，仍走裸Mesh1D。
    param.DataDes.count = (16ULL * 1024ULL * 1024ULL) / sizeof(float);
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "AicpuAllGatherSoleMesh");

    // 单卡132MiB、8P总量1056MiB超过1GiB阈值，detour形态统一返回ConcurMeshMesh。
    param.DataDes.count = (132ULL * 1024ULL * 1024ULL) / sizeof(float);
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "AicpuAllGatherConcurMeshMesh");
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, concurrent_executor_calculates_resources_with_host_all_gather_param)
{
    constexpr u32 rankSize = 4U;
    OpParam param = MakeAicpuParam();
    param.DataDes.count = 513U;
    param.algName[0] = '\0';
    ASSERT_GT(std::snprintf(param.algName, sizeof(param.algName), "%s", "AicpuAllGatherConcurMeshMesh"), 0);

    TopoInfoWithNetLayerDetails topo = MakeConcurrentTopo(rankSize);
    AlgHierarchyInfoForAllLevel hierarchy;
    hierarchy.infos = {{{0U, 1U, 2U, 3U}, {0U, 1U, 2U, 3U}}};
    std::unique_ptr<InsCollAlgBase> executor =
        CollAlgExecRegistryV2::Instance().GetAlgExec(HCCL_CMD_ALLGATHER, param.algName);
    ASSERT_NE(executor, nullptr);

    AlgResourceRequest request;
    ASSERT_EQ(executor->CalcRes(nullptr, param, &topo, hierarchy, request), HCCL_SUCCESS);
    // 两轴均为Mesh模板：0号主流只做本卡拷贝，每个peer/channel一条从流。
    // Mesh轴每peer 1条通道（3条从流），CLOS轴每peer 4条jetty（12条从流），另加两轴之间的1条同步流。
    EXPECT_EQ(request.slaveThreadNum, 16U);
    EXPECT_EQ(request.notifyNumOnMainThread, 4U);
    EXPECT_EQ(
        request.notifyNumPerThread,
        std::vector<u32>({1U, 1U, 1U, 13U, 1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U}));
    ASSERT_EQ(request.channels.size(), 1U);
    EXPECT_EQ(request.channels[0].size(), 15U);
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, concur_mesh_mesh_executor_calculates_detour_topology_resources)
{
    constexpr u32 rankSize = 4U;
    OpParam param = MakeAicpuParam();
    param.DataDes.count = 513U;
    param.algName[0] = '\0';
    ASSERT_GT(std::snprintf(param.algName, sizeof(param.algName), "%s", "AicpuAllGatherConcurMeshMesh"), 0);

    TopoInfoWithNetLayerDetails topo = MakeDetourTopo(rankSize);
    AlgHierarchyInfoForAllLevel hierarchy;
    hierarchy.infos = {{{0U, 1U, 2U, 3U}, {0U, 1U, 2U, 3U}}};
    std::unique_ptr<InsCollAlgBase> executor =
        CollAlgExecRegistryV2::Instance().GetAlgExec(HCCL_CMD_ALLGATHER, param.algName);
    ASSERT_NE(executor, nullptr);

    AlgResourceRequest request;
    ASSERT_EQ(executor->CalcRes(nullptr, param, &topo, hierarchy, request), HCCL_SUCCESS);
    // 两轴均为Concurrent Mesh模板：轴0每peer 1条通道（3条从流），轴1每peer 4条jetty（12条从流），
    // 加上两轴之间的1条同步流，共16条从流。
    EXPECT_EQ(request.slaveThreadNum, 16U);
    EXPECT_EQ(request.notifyNumOnMainThread, 4U);
    EXPECT_EQ(
        request.notifyNumPerThread,
        std::vector<u32>({1U, 1U, 1U, 13U, 1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U}));
    ASSERT_EQ(request.channels.size(), 1U);
    // 轴0每peer 1条Mesh通道，轴1每peer 4条CLOS MultiJetty通道，共15条。
    EXPECT_EQ(request.channels[0].size(), 15U);
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, concur_mesh_nhr_executor_calculates_resources_with_host_all_gather_param)
{
    constexpr u32 rankSize = 4U;
    OpParam param = MakeAicpuParam();
    param.DataDes.count = 513U;
    param.algName[0] = '\0';
    ASSERT_GT(std::snprintf(param.algName, sizeof(param.algName), "%s", "AicpuAllGatherConcurMeshNHR"), 0);

    TopoInfoWithNetLayerDetails topo = MakeConcurrentTopo(rankSize);
    AlgHierarchyInfoForAllLevel hierarchy;
    hierarchy.infos = {{{0U, 1U, 2U, 3U}, {0U, 1U, 2U, 3U}}};
    std::unique_ptr<InsCollAlgBase> executor =
        CollAlgExecRegistryV2::Instance().GetAlgExec(HCCL_CMD_ALLGATHER, param.algName);
    ASSERT_NE(executor, nullptr);

    AlgResourceRequest request;
    ASSERT_EQ(executor->CalcRes(nullptr, param, &topo, hierarchy, request), HCCL_SUCCESS);
    // Mesh 轴与 NHR 轴均为每个 peer 一条通道，且两轴通道数相等。
    EXPECT_EQ(request.slaveThreadNum, 4U);
    EXPECT_EQ(request.notifyNumOnMainThread, 3U);
    EXPECT_EQ(request.notifyNumPerThread, std::vector<u32>({1U, 1U, 2U, 2U}));
    ASSERT_EQ(request.channels.size(), 1U);
    EXPECT_EQ(request.channels[0].size(), 6U);
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, multijetty_selector_uses_algorithm_for_uneven_mesh_clos_topology)
{
    AllGatherAutoSelector selector;
    TopoInfoWithNetLayerDetails topo = MakeMultiJettyTopo();
    OpParam param = MakeAicpuParam();
    param.DataDes.count = SMALL_COUNT_512KB / sizeof(float) + 1U;
    std::string algName;

    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "AicpuAllGatherParallelMeshNHRMultiJetty");
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, aicpu_selector_uses_nhr_multilink_for_clos_topo)
{
    AllGatherAutoSelector selector;
    OpParam param = MakeAicpuParam();
    param.DataDes.count = 1U;
    std::string algName;

    TopoInfoWithNetLayerDetails topo = MakeMultiLevelClosTopo();
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "AicpuAllGatherSoleNHRMultiLink");

    TopoInfoWithNetLayerDetails singleLevelTopo = MakeMultiLevelClosTopo(8U, 1U);
    singleLevelTopo.topoLevelNums = 1U;
    singleLevelTopo.netLayerDetails.localNetInsSizeOfLayer = {8U};
    EXPECT_EQ(selector.Select(param, &singleLevelTopo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "AicpuAllGatherSoleNHRMultiLink");
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, multijetty_executor_calculates_multichannel_resources)
{
    OpParam param = MakeAicpuParam();
    ASSERT_GT(std::snprintf(param.algName, sizeof(param.algName), "%s", MULTI_JETTY_ALGORITHM_NAME), 0);

    const TopoInfoWithNetLayerDetails topo = MakeMultiJettyTopo();
    const AlgHierarchyInfoForAllLevel hierarchy = MakeMultiJettyHierarchy(0U);
    std::unique_ptr<InsCollAlgBase> executor =
        CollAlgExecRegistryV2::Instance().GetAlgExec(HCCL_CMD_ALLGATHER, param.algName);
    ASSERT_NE(executor, nullptr);

    AlgResourceRequest request;
    ASSERT_EQ(executor->CalcRes(nullptr, param, &topo, hierarchy, request), HCCL_SUCCESS);
    EXPECT_EQ(request.slaveThreadNum, MULTI_JETTY_EXPECTED_SLAVE_THREAD_NUM);
    EXPECT_EQ(request.notifyNumOnMainThread, 2U);
    EXPECT_EQ(
        request.notifyNumPerThread, std::vector<u32>({7U, 1U, 1U, 1U, 1U, 1U, 1U, 8U, 2U, 2U, 2U, 2U, 2U, 2U, 2U}));
    ASSERT_EQ(request.channels.size(), 2U);
    EXPECT_EQ(request.channels[0].size(), MULTI_JETTY_MESH_SIZE - 1U);
    EXPECT_EQ(request.channels[1].size(), MULTI_JETTY_CHANNEL_NUM);
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, aicpu_selector_selects_sequence_for_large_data_on_two_level_mesh)
{
    AllGatherAutoSelector selector;
    TopoInfoWithNetLayerDetails topo = MakeSequenceTopo(4U, 2U);
    OpParam param = MakeAicpuParam();
    std::string algName;

    param.DataDes.count = 200U * 1024U * 1024U;
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "AicpuAllGatherSequenceMeshConcurNHR");
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, aicpu_selector_keeps_parallel_for_medium_data_on_two_level_mesh)
{
    AllGatherAutoSelector selector;
    TopoInfoWithNetLayerDetails topo = MakeSequenceTopo(4U, 2U);
    OpParam param = MakeAicpuParam();
    std::string algName;

    param.DataDes.count = 300U * 1024U;
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "AicpuAllGatherParallelMeshNHR");
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, aicpu_selector_blind_select_uses_sole_nhr_on_two_level_mesh)
{
    AllGatherAutoSelector selector;
    TopoInfoWithNetLayerDetails topo = MakeSequenceTopo(4U, 2U);
    OpParam param = MakeAicpuParam();
    std::string algName;

    param.DataDes.count = 0U;
    EXPECT_EQ(selector.Select(param, &topo, algName), SelectorStatus::MATCH);
    EXPECT_EQ(algName, "AicpuAllGatherSoleNHR");
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, sequence_executor_calculates_two_level_resources)
{
    OpParam param = MakeAicpuParam();
    ASSERT_GT(std::snprintf(param.algName, sizeof(param.algName), "%s", "AicpuAllGatherSequenceMeshConcurNHR"), 0);

    TopoInfoWithNetLayerDetails topo = MakeSequenceTopo(4U, 2U);
    AlgHierarchyInfoForAllLevel hierarchy;
    hierarchy.infos = {{{0U, 1U, 2U, 3U}}, {{0U, 4U}}};
    std::unique_ptr<InsCollAlgBase> executor =
        CollAlgExecRegistryV2::Instance().GetAlgExec(HCCL_CMD_ALLGATHER, param.algName);
    ASSERT_NE(executor, nullptr);

    AlgResourceRequest request;
    ASSERT_EQ(executor->CalcRes(nullptr, param, &topo, hierarchy, request), HCCL_SUCCESS);
    ASSERT_EQ(request.channels.size(), 2U);
    EXPECT_EQ(request.channels[0].size(), 6U);
    EXPECT_EQ(request.channels[1].size(), 1U);
    EXPECT_EQ(request.slaveThreadNum, 5U);
    EXPECT_EQ(request.notifyNumOnMainThread, 5U);
    EXPECT_EQ(request.notifyNumPerThread, std::vector<u32>({2U, 1U, 1U, 1U, 1U}));
}

TEST_F(ST_ALL_GATHER_AICPU_TEST, sequence_executor_rejects_invalid_hierarchy)
{
    OpParam param = MakeAicpuParam();
    ASSERT_GT(std::snprintf(param.algName, sizeof(param.algName), "%s", "AicpuAllGatherSequenceMeshConcurNHR"), 0);

    TopoInfoWithNetLayerDetails topo = MakeSequenceTopo(4U, 2U);
    std::unique_ptr<InsCollAlgBase> executor =
        CollAlgExecRegistryV2::Instance().GetAlgExec(HCCL_CMD_ALLGATHER, param.algName);
    ASSERT_NE(executor, nullptr);

    AlgHierarchyInfoForAllLevel singleLevel;
    singleLevel.infos = {{{0U, 1U, 2U, 3U}}};
    AlgResourceRequest request;
    EXPECT_NE(executor->CalcRes(nullptr, param, &topo, singleLevel, request), HCCL_SUCCESS);

    AlgHierarchyInfoForAllLevel emptyLevel1;
    emptyLevel1.infos = {{{0U, 1U, 2U, 3U}}, {}};
    AlgResourceRequest requestEmptyLevel;
    EXPECT_NE(executor->CalcRes(nullptr, param, &topo, emptyLevel1, requestEmptyLevel), HCCL_SUCCESS);
}

} // namespace checker
