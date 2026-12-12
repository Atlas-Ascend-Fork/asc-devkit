/*
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "alg_param.h"
#include <gtest/gtest.h>
#include "dlhcomm_function.h"
#include "sim_communicator.h"
#include "sim_world.h"
#include "topo_match_ubx.h"

namespace {
using namespace HcclSim;
using namespace mc2_ops_hccl;

TopoMeta TwoSuperPodsTopo() { return TopoMeta{{{{0, 1, 2, 3}}}, {{{4, 5, 6, 7}}}}; }

class TopoMatchUbxTest : public testing::Test {
protected:
    void TearDown() override
    {
        if (comm_ != nullptr) {
            EXPECT_EQ(HcclCommDestroy(comm_), HCCL_SUCCESS);
            comm_ = nullptr;
        }
        SimWorld::Global()->Deinit();
    }

    HcclResult MatchTopo(const TopoMeta& topo, uint32_t rank, AlgHierarchyInfoForAllLevel& hierarchyInfo)
    {
        SimWorld::Global()->Init(topo, DevType::DEV_TYPE_950);
        EXPECT_EQ(Sim_HcclCommInitClusterInfo(topo, rank, &comm_), HCCL_SUCCESS);
        if (comm_ == nullptr) {
            return HCCL_E_PTR;
        }
        TopoInfoWithNetLayerDetails topoInfo{};
        topoInfo.deviceType = DevType::DEV_TYPE_950;
        topoInfo.topoLevelNums = 2U;
        return TopoMatchUBX().MatchTopo(comm_, &topoInfo, hierarchyInfo);
    }

private:
    HcclComm comm_ = nullptr;
};

// 两个超节点各 4 卡：第 1 层的链路只在超节点内，第 3 层（RoCE）跨超节点，
// 第二层只有取第 3 层才能得到跨超节点的同序号卡。
TEST_F(TopoMatchUbxTest, SecondLevelUsesSameIndexRanksAcrossSuperPods)
{
    const TopoMeta topo = TwoSuperPodsTopo();
    for (uint32_t rank = 0U; rank < 8U; ++rank) {
        AlgHierarchyInfoForAllLevel hierarchyInfo{};
        EXPECT_EQ(MatchTopo(topo, rank, hierarchyInfo), HCCL_SUCCESS) << "rank " << rank;
        ASSERT_EQ(hierarchyInfo.infos.size(), 2U) << "rank " << rank;
        ASSERT_EQ(hierarchyInfo.infos[1].size(), 1U) << "rank " << rank;
        const std::vector<u32> expected = {rank % 4U, rank % 4U + 4U};
        EXPECT_EQ(hierarchyInfo.infos[1][0], expected) << "rank " << rank;
    }
}

TEST_F(TopoMatchUbxTest, SingleLayerTopologyHasNoSecondLevel)
{
    const TopoMeta topo{{{{0, 1, 2, 3}}}};
    AlgHierarchyInfoForAllLevel hierarchyInfo{};
    EXPECT_EQ(MatchTopo(topo, 0U, hierarchyInfo), HCCL_SUCCESS);
    ASSERT_EQ(hierarchyInfo.infos.size(), 2U);
    EXPECT_TRUE(hierarchyInfo.infos[1].empty());
}
} // namespace
