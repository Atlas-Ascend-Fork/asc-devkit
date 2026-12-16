/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef TOPO_MATCH_ONE_LEVEL_DETOUR
#define TOPO_MATCH_ONE_LEVEL_DETOUR

#include "topo_match_one_level.h"

namespace mc2_ops_hccl {

// Z 轴 detour 需要两条并发轴（level0 Mesh + level1 CLOS）覆盖同一组 rank。
// 复用 TopoMatchOneLevel 的单层全量组，再复制一份作为 CLOS 轴的 rank 组。
// 准入条件与 detour 算法原有的单模板形态完全一致。
class TopoMatchOneLevelDetour : public TopoMatchOneLevel {
public:
    explicit TopoMatchOneLevelDetour();
    ~TopoMatchOneLevelDetour() override;

    std::string Describe() const override { return "Topo Match for One Level Detour Algorithm."; }

    using TopoMatchOneLevel::MatchTopo;

    HcclResult MatchTopo(
        const HcclComm comm, TopoInfoWithNetLayerDetails* topoInfo, AlgHierarchyInfoForAllLevel& algHierarchyInfo);
};

} // namespace mc2_ops_hccl

#endif // !TOPO_MATCH_ONE_LEVEL_DETOUR
