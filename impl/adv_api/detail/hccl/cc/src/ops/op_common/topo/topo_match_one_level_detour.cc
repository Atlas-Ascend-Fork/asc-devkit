/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "topo_match_one_level_detour.h"
#include "log.h"

namespace mc2_ops_hccl {

TopoMatchOneLevelDetour::TopoMatchOneLevelDetour() {}

TopoMatchOneLevelDetour::~TopoMatchOneLevelDetour() {}

HcclResult TopoMatchOneLevelDetour::MatchTopo(
    const HcclComm comm, TopoInfoWithNetLayerDetails* topoInfo, AlgHierarchyInfoForAllLevel& algHierarchyInfo)
{
    CHK_RET(TopoMatchOneLevel::MatchTopo(comm, topoInfo, algHierarchyInfo));
    CHK_PRT_RET(
        algHierarchyInfo.infos.size() != 1U,
        HCCL_ERROR(
            "[TopoMatchOneLevelDetour] Rank [%u], infos size[%zu] != expected[1].", topoInfo->userRank,
            algHierarchyInfo.infos.size()),
        HcclResult::HCCL_E_INTERNAL);
    CHK_PRT_RET(
        algHierarchyInfo.infos[0].size() != 1U,
        HCCL_ERROR(
            "[TopoMatchOneLevelDetour] Rank [%u], level0 group num[%zu] != expected[1].", topoInfo->userRank,
            algHierarchyInfo.infos[0].size()),
        HcclResult::HCCL_E_INTERNAL);

    // Mesh 轴直接使用单层全量组，CLOS 轴覆盖同一组 rank，仅物理链路层不同。
    algHierarchyInfo.infos[0].push_back(algHierarchyInfo.infos[0][0]);
    HCCL_INFO(
        "[TopoMatchOneLevelDetour] Rank [%u], userRankSize [%u], duplicated the single level group as CLOS axis.",
        topoInfo->userRank, topoInfo->userRankSize);
    return HcclResult::HCCL_SUCCESS;
}

} // namespace mc2_ops_hccl
