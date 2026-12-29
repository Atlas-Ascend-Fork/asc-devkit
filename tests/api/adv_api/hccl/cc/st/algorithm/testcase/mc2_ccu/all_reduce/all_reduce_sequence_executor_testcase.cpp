/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

// AR Sequence executor CalcRes 的布局校验：AIV prepare 与 dispatch 按 myRank % L0、/ L0 推框内位置与框号，
// 只对 rank 编号连续成块的矩形布局成立。校验先于四模板 CalcRes，用例以空 comm 调用；受支持布局的放行由
// 端到端用例覆盖。
#include "ins_v2_all_reduce_sequence_executor.h"
#include "ccu_temp_kfc_reduce_scatter_mesh_1D_mem2mem.h"
#include "ccu_temp_kfc_reduce_scatter_nhr_1D_2die_mem2mem.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_mem2mem.h"
#include "ccu_temp_kfc_all_gather_mesh_1D_mem2mem.h"
#include "topo_match_two_level.h"
#include <vector>
#include "gtest/gtest.h"

using namespace mc2_ops_hccl;

namespace {
using ArSeqExecutor = InsV2AllReduceSequenceExecutor<
    TopoMatchTwoLevel, CcuTempKfcReduceScatterMesh1DMem2Mem, CcuTempKfcReduceScatterNHR1D2DieMem2Mem,
    CcuTempKfcAllGatherNHR1DMem2Mem, CcuTempKfcAllGatherMesh1DMem2Mem>;

HcclResult CalcResWithLayout(
    u32 myRank, u32 rankSize, const std::vector<u32>& frameRanks, const std::vector<u32>& interRanks)
{
    TopoInfoWithNetLayerDetails topoInfo{};
    topoInfo.userRank = myRank;
    topoInfo.userRankSize = rankSize;
    topoInfo.topoLevelNums = 2U;
    AlgHierarchyInfoForAllLevel hierarchy{};
    hierarchy.infos.resize(2U);
    hierarchy.infos[0].resize(1U);
    hierarchy.infos[0][0] = frameRanks;
    hierarchy.infos[1].resize(1U);
    hierarchy.infos[1][0] = interRanks;
    OpParam param{};
    param.engine = CommEngine::COMM_ENGINE_CCU;
    param.opType = HcclCMDType::HCCL_CMD_ALLREDUCE;
    param.DataDes.dataType = HcclDataType::HCCL_DATA_TYPE_FP16;
    AlgResourceRequest request{};
    ArSeqExecutor executor;
    return executor.CalcRes(nullptr, param, &topoInfo, hierarchy, request);
}
} // namespace

TEST(CcuStAllReduceSequenceExecutor, RejectsNonRectangularRankLayout)
{
    // L0 x L1 = 8 != rankSize 12：各框卡数不等，L0 只取到第一个框的成员数
    EXPECT_EQ(CalcResWithLayout(0U, 12U, {0U, 1U, 2U, 3U}, {0U, 4U}), HCCL_E_PARA);
}

TEST(CcuStAllReduceSequenceExecutor, RejectsNonContiguousFrameRanks)
{
    // 框内 rank 交错：rank 0 所在框为 {0,2,4,6}，myRank % L0 不再是框内位置
    EXPECT_EQ(CalcResWithLayout(0U, 16U, {0U, 2U, 4U, 6U}, {0U, 8U}), HCCL_E_PARA);
}

TEST(CcuStAllReduceSequenceExecutor, RejectsNonContiguousInterRanks)
{
    // 框间组第二项应为 1 x 8 + 0 = 8：框间槽位归属与 AIV 推导不一致
    EXPECT_EQ(CalcResWithLayout(0U, 16U, {0U, 1U, 2U, 3U, 4U, 5U, 6U, 7U}, {0U, 9U}), HCCL_E_PARA);
}
