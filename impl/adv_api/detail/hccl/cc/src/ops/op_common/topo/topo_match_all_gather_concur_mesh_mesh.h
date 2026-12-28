/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef TOPO_MATCH_ALL_GATHER_CONCUR_MESH_MESH
#define TOPO_MATCH_ALL_GATHER_CONCUR_MESH_MESH

#include "topo_match_base.h"

namespace mc2_ops_hccl {

// AllGather concur[mesh,mesh] 同时覆盖两种拓扑：
// 1. 一层 UBX MESH_1D_CLOS（mesh == clos）：沿用 TopoMatchUBX，从 layer0 的 mesh/CLOS 实例得到两轴；
// 2. 单层 MESH_1D + 两层网：沿用 TopoMatchOneLevelDetour，把单层全量 rank 组复制成两轴。
class TopoMatchAllGatherConcurMeshMesh : public TopoMatchBase {
public:
    explicit TopoMatchAllGatherConcurMeshMesh();
    ~TopoMatchAllGatherConcurMeshMesh() override;

    std::string Describe() const override { return "Topo Match for AllGather Concurrent Mesh-Mesh Algorithm."; }

    HcclResult MatchTopo(
        const HcclComm comm, TopoInfoWithNetLayerDetails* topoInfo,
        AlgHierarchyInfoForAllLevel& algHierarchyInfo) override;
};

} // namespace mc2_ops_hccl

#endif // !TOPO_MATCH_ALL_GATHER_CONCUR_MESH_MESH
