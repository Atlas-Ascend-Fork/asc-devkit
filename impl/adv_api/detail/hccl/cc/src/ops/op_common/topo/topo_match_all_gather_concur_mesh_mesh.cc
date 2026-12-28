/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "topo_match_all_gather_concur_mesh_mesh.h"
#include "topo_match_one_level_detour.h"
#include "topo_match_ubx.h"
#include "log.h"

namespace mc2_ops_hccl {

TopoMatchAllGatherConcurMeshMesh::TopoMatchAllGatherConcurMeshMesh() : TopoMatchBase() {}

TopoMatchAllGatherConcurMeshMesh::~TopoMatchAllGatherConcurMeshMesh() {}

HcclResult TopoMatchAllGatherConcurMeshMesh::MatchTopo(
    const HcclComm comm, TopoInfoWithNetLayerDetails* topoInfo, AlgHierarchyInfoForAllLevel& algHierarchyInfo)
{
    CHK_PRT_RET(
        topoInfo == nullptr, HCCL_ERROR("[TopoMatchAllGatherConcurMeshMesh] topoInfo is nullptr."),
        HcclResult::HCCL_E_PARA);
    if (topoInfo->level0Topo == Level0Shape::MESH_1D) {
        // 单层 MESH_1D + 两层网：单层全量组复制成 Mesh/CLOS 两轴。
        HCCL_INFO(
            "[TopoMatchAllGatherConcurMeshMesh] rank[%u], rankSize[%u], select two-level-net detour topology matcher.",
            topoInfo->userRank, topoInfo->userRankSize);
        TopoMatchOneLevelDetour matcher;
        return matcher.MatchTopo(comm, topoInfo, algHierarchyInfo);
    }
    // 一层 UBX MESH_1D_CLOS：从 layer0 的 mesh/CLOS 实例得到两轴。
    TopoMatchUBX matcher;
    return matcher.MatchTopo(comm, topoInfo, algHierarchyInfo);
}

} // namespace mc2_ops_hccl
