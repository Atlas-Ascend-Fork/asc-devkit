/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

// ReduceScatter CCU selector 行为用例：SoleMesh2Die 两门（两级 2*8p [4M,16M] / 单级
// TWO_DIE_REGULAR）MATCH 与带外反向；未迁移算法 NOT_MATCH 直接失败，不降级。
// 不依赖 SimWorld 设备仿真。

#include "reduce_scatter_auto_selector.h"

#include <string>

#include "gtest/gtest.h"

using namespace mc2_ops_hccl;

namespace HcclSim {
namespace CcuSt {
namespace {

constexpr u64 KB = 1024U;
constexpr u64 FOUR_MB = 4U * 1024U * KB;
constexpr u64 ONE_MB = 1024U * KB;
// 2*8p 门常量（reduce_scatter_auto_selector.cc RS_CCU_2DIE_*）
constexpr u64 RS_CCU_2DIE_MIN_DATA_SIZE = FOUR_MB;
constexpr u64 RS_CCU_2DIE_MAX_DATA_SIZE = 16U * ONE_MB;

OpParam MakeCcuSchedParam(
    u64 count, HcclDataType dataType = HCCL_DATA_TYPE_FP32, HcclReduceOp reduceOp = HcclReduceOp::HCCL_REDUCE_SUM)
{
    OpParam param{};
    param.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    param.engine = CommEngine::COMM_ENGINE_CCU;
    param.opExecuteConfig = OpExecuteConfig::CCU_SCHED;
    param.userRank = 0U;
    param.reduceType = reduceOp;
    param.DataDes.count = count;
    param.DataDes.dataType = dataType;
    return param;
}

TopoInfoWithNetLayerDetails MakeSingleLevelMesh1DTopo(u32 rankSize)
{
    TopoInfoWithNetLayerDetails topo{};
    topo.userRank = 0U;
    topo.userRankSize = rankSize;
    topo.serverNum = 1U;
    topo.topoLevelNums = 1U;
    topo.level0Topo = Level0Shape::MESH_1D;
    topo.level0MeshType = Level0MeshType::SINGLE_DIE;
    return topo;
}

// 两级 MESH_1D（2框16卡底座）：instSizeListOfLayer[0] 单值 GCD 推 frameNum=rankSize/level0InstSize，
// localNetInsSizeOfLayer[0] > 1 避开机内单实例分支（字段形态与差分向量 RankScan 夹具一致）
TopoInfoWithNetLayerDetails MakeTwoLevel2FrameTopo(u32 rankSize = 16U, u32 level0InstSize = 8U)
{
    TopoInfoWithNetLayerDetails topo = MakeSingleLevelMesh1DTopo(rankSize);
    topo.serverNum = 2U;
    topo.topoLevelNums = 2U;
    topo.netLayerDetails.netLayerNum = 2U;
    topo.netLayerDetails.netLayers = {0U, 1U};
    topo.netLayerDetails.localNetInsSizeOfLayer = {level0InstSize, 1U};
    topo.netLayerDetails.instSizeListOfLayer = {{level0InstSize}};
    return topo;
}

// count 折算每 rank 字节，令 dataSize * userRankSize == totalBytes（selector 总量口径）
u64 CountForTotal(u64 totalBytes, u32 rankSize, HcclDataType dataType)
{
    return totalBytes / rankSize / DATATYPE_SIZE_TABLE[dataType];
}

} // namespace

class CcuReduceScatterSelectorTestcase : public ::testing::Test {
protected:
    void ExpectCcuMatch(OpParam& param, TopoInfoWithNetLayerDetails& topo, const std::string& expectedAlg)
    {
        std::string algName;
        EXPECT_EQ(selector_.Select(param, &topo, algName), SelectorStatus::MATCH);
        EXPECT_EQ(algName, expectedAlg);
        EXPECT_EQ(param.opExecuteConfig, OpExecuteConfig::CCU_SCHED);
    }

    void ExpectCcuDecline(OpParam& param, TopoInfoWithNetLayerDetails& topo)
    {
        std::string algName;
        EXPECT_EQ(selector_.Select(param, &topo, algName), SelectorStatus::NOT_MATCH);
        EXPECT_EQ(param.opExecuteConfig, OpExecuteConfig::CCU_SCHED);
    }

    ReduceScatterAutoSelector selector_;
};

// ===== 两级 2框16卡 门（[4M,16M] 闭区间）=====

TEST_F(CcuReduceScatterSelectorTestcase, Selector_TwoLevel2Frame16P_InBand_MatchSoleMesh2Die)
{
    TopoInfoWithNetLayerDetails topo = MakeTwoLevel2FrameTopo();
    OpParam param = MakeCcuSchedParam(CountForTotal(8U * ONE_MB, 16U, HCCL_DATA_TYPE_FP32));
    ExpectCcuMatch(param, topo, "CcuSchedReduceScatterSoleMesh2Die");
}

TEST_F(CcuReduceScatterSelectorTestcase, Selector_TwoLevel2Frame16P_BandLowerEdge_MatchSoleMesh2Die)
{
    TopoInfoWithNetLayerDetails topo = MakeTwoLevel2FrameTopo();
    OpParam param = MakeCcuSchedParam(CountForTotal(RS_CCU_2DIE_MIN_DATA_SIZE, 16U, HCCL_DATA_TYPE_FP32));
    ExpectCcuMatch(param, topo, "CcuSchedReduceScatterSoleMesh2Die");
}

TEST_F(CcuReduceScatterSelectorTestcase, Selector_TwoLevel2Frame16P_BandUpperEdge_MatchSoleMesh2Die)
{
    TopoInfoWithNetLayerDetails topo = MakeTwoLevel2FrameTopo();
    OpParam param = MakeCcuSchedParam(CountForTotal(RS_CCU_2DIE_MAX_DATA_SIZE, 16U, HCCL_DATA_TYPE_FP32));
    ExpectCcuMatch(param, topo, "CcuSchedReduceScatterSoleMesh2Die");
}

// ===== 单级 TWO_DIE_REGULAR 门 =====

TEST_F(CcuReduceScatterSelectorTestcase, Selector_SingleLevelTwoDieRegular_MatchSoleMesh2Die)
{
    TopoInfoWithNetLayerDetails topo = MakeSingleLevelMesh1DTopo(16U);
    topo.level0MeshType = Level0MeshType::TWO_DIE_REGULAR;
    OpParam param = MakeCcuSchedParam(25U);
    ExpectCcuMatch(param, topo, "CcuSchedReduceScatterSoleMesh2Die");
}

TEST_F(CcuReduceScatterSelectorTestcase, Selector_SingleLevelTwoDieRegular_RankSizeOutOfRange_Decline)
{
    // 模板每个 die 分桶不超过 8 个成员，单级 TWO_DIE_REGULAR 的 rankSize 门与 pattern 一致
    TopoInfoWithNetLayerDetails topo = MakeSingleLevelMesh1DTopo(32U);
    topo.level0MeshType = Level0MeshType::TWO_DIE_REGULAR;
    OpParam param = MakeCcuSchedParam(25U);
    ExpectCcuDecline(param, topo);
}

TEST_F(CcuReduceScatterSelectorTestcase, Selector_SingleLevelTwoDieNotRegular_Decline)
{
    TopoInfoWithNetLayerDetails topo = MakeSingleLevelMesh1DTopo(16U);
    topo.level0MeshType = Level0MeshType::TWO_DIE_NOT_REGULAR;
    OpParam param = MakeCcuSchedParam(25U);
    ExpectCcuDecline(param, topo);
}

// ===== 带外反向 =====

// 总量 <4M 落小数据支：SoleMesh（总量 <512K 且 <64P）
TEST_F(CcuReduceScatterSelectorTestcase, Selector_TwoLevel2Frame16P_BelowBand_MatchSoleMesh)
{
    TopoInfoWithNetLayerDetails topo = MakeTwoLevel2FrameTopo();
    OpParam param = MakeCcuSchedParam(CountForTotal(64U * KB, 16U, HCCL_DATA_TYPE_FP32));
    ExpectCcuMatch(param, topo, "CcuSchedReduceScatterSoleMesh");
}

// 总量 >16M：2die/SoleMesh/Sequence 支均拒，无已迁移 CCU 算法
TEST_F(CcuReduceScatterSelectorTestcase, Selector_TwoLevel2Frame16P_AboveBand_Decline)
{
    TopoInfoWithNetLayerDetails topo = MakeTwoLevel2FrameTopo();
    OpParam param = MakeCcuSchedParam(CountForTotal(RS_CCU_2DIE_MAX_DATA_SIZE + 8U * KB, 16U, HCCL_DATA_TYPE_FP32));
    ExpectCcuDecline(param, topo);
}

// 框数门：frameNum=4 不选 2Die，带内落 sequence[mesh,nhr] 槽位
TEST_F(CcuReduceScatterSelectorTestcase, Selector_TwoLevel4Frame16P_InBand_Not2DiePicksSequence)
{
    TopoInfoWithNetLayerDetails topo = MakeTwoLevel2FrameTopo(16U, 4U);
    OpParam param = MakeCcuSchedParam(CountForTotal(8U * ONE_MB, 16U, HCCL_DATA_TYPE_FP32));
    ExpectCcuMatch(param, topo, "CcuSchedReduceScatterSequenceMeshNHR");
}

// ===== CCU_SCHED 前置拒绝 =====

TEST_F(CcuReduceScatterSelectorTestcase, Selector_Level2UbRtp_Decline)
{
    TopoInfoWithNetLayerDetails topo = MakeTwoLevel2FrameTopo();
    topo.level2UbRtp = true;
    OpParam param = MakeCcuSchedParam(CountForTotal(8U * ONE_MB, 16U, HCCL_DATA_TYPE_FP32));
    ExpectCcuDecline(param, topo);
}

TEST_F(CcuReduceScatterSelectorTestcase, Selector_Prod_Decline)
{
    TopoInfoWithNetLayerDetails topo = MakeTwoLevel2FrameTopo();
    OpParam param = MakeCcuSchedParam(
        CountForTotal(8U * ONE_MB, 16U, HCCL_DATA_TYPE_FP32), HCCL_DATA_TYPE_FP32, HcclReduceOp::HCCL_REDUCE_PROD);
    ExpectCcuDecline(param, topo);
}

TEST_F(CcuReduceScatterSelectorTestcase, Selector_Int8_Decline)
{
    TopoInfoWithNetLayerDetails topo = MakeTwoLevel2FrameTopo();
    OpParam param = MakeCcuSchedParam(CountForTotal(8U * ONE_MB, 16U, HCCL_DATA_TYPE_INT8), HCCL_DATA_TYPE_INT8);
    ExpectCcuDecline(param, topo);
}

} // namespace CcuSt
} // namespace HcclSim
