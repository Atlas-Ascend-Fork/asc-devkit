/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "topo_match_all_reduce_nhr_multilink.h"
#include "all_reduce_nhr_multilink_utils.h"

namespace mc2_ops_hccl {
namespace {
bool IsNhrParallelPlane(const PhysicalLevelInfo& lhs, const PhysicalLevelInfo& rhs)
{
    // topoInstId identifies each plane; it must not participate in equality.
    return lhs.hasTopoInst && rhs.hasTopoInst && lhs.ref.netLayer == rhs.ref.netLayer && lhs.view == rhs.view &&
           lhs.topoType == rhs.topoType && lhs.locType == rhs.locType && lhs.localRanks == rhs.localRanks &&
           lhs.instSizeListByLayer == rhs.instSizeListByLayer && lhs.protocols == rhs.protocols;
}
} // namespace

HcclResult TopoMatchAllReduceNHRMultiLink::MatchTopo(
    HcclComm comm, TopoInfoWithNetLayerDetails* topoInfo, AlgHierarchyInfoForAllLevel& algHierarchyInfo)
{
    (void)comm;
    AlgAttrs attrs;
    attrs.engine = OpExecuteConfig::AICPU_TS;
    attrs.algoTypes = {AlgoType::NHR_MULTILINK};
    return MatchTopo(topoInfo, algHierarchyInfo, attrs);
}

HcclResult TopoMatchAllReduceNHRMultiLink::MatchTopo(
    TopoInfoWithNetLayerDetails* topoInfo, AlgHierarchyInfoForAllLevel& algHierarchyInfo, const AlgAttrs& algAttrs)
{
    CHK_PTR_NULL(topoInfo);
    const bool topologySupported = IsAllReduceNHRMultiLinkTopoSupported(*topoInfo);
    const bool engineSupported = algAttrs.engine == OpExecuteConfig::AICPU_TS;
    const bool algoTypesSupported = algAttrs.algoTypes == std::vector<AlgoType>{AlgoType::NHR_MULTILINK};
    CHK_PRT_RET(
        !topologySupported || !engineSupported || !algoTypesSupported,
        HCCL_ERROR(
            "[NHRMultiLink] unsupported input: topologySupported[%d], engine[%u] (expected AICPU_TS[%u]), "
            "algoTypesSupported[%d] (expected NHR_MULTILINK).",
            topologySupported, static_cast<u32>(algAttrs.engine), static_cast<u32>(OpExecuteConfig::AICPU_TS),
            algoTypesSupported),
        HCCL_E_NOT_SUPPORT);
    TopoMatchOneLevel oneLevel;
    CHK_RET(oneLevel.MatchTopo(topoInfo, algHierarchyInfo, algAttrs));
    CHK_PRT_RET(
        algHierarchyInfo.physicalIdxForAlgoLevels.size() != 1 || algHierarchyInfo.physicalIdxForAlgoLevels[0].empty(),
        HCCL_ERROR(
            "[NHRMultiLink] missing physical anchor, hierarchyLevels[%zu], level0Anchors[%zu].",
            algHierarchyInfo.physicalIdxForAlgoLevels.size(),
            algHierarchyInfo.physicalIdxForAlgoLevels.empty() ? 0U :
                                                                algHierarchyInfo.physicalIdxForAlgoLevels[0].size()),
        HCCL_E_INTERNAL);
    auto& sources = algHierarchyInfo.physicalIdxForAlgoLevels[0];
    const auto anchorIdx = static_cast<u32>(sources[0]);
    CHK_PRT_RET(
        anchorIdx >= topoInfo->physicalLevels.size(),
        HCCL_ERROR(
            "[NHRMultiLink] physical anchor index[%u] must be less than physicalLevels.size()[%zu].", anchorIdx,
            topoInfo->physicalLevels.size()),
        HCCL_E_INTERNAL);
    const auto& anchor = topoInfo->physicalLevels[anchorIdx];
    if (!anchor.hasTopoInst || anchor.topoType != CommTopo::COMM_TOPO_CLOS) {
        return HCCL_SUCCESS;
    }
    // Preserve the selected anchor first, then append equivalent effective CLOS planes.
    for (u32 idx : CollectEffectiveIndices(topoInfo->physicalLevels, algAttrs.engine)) {
        if (idx != anchorIdx && IsNhrParallelPlane(anchor, topoInfo->physicalLevels[idx])) {
            sources.push_back(static_cast<PhysicalLevelIndex>(idx));
        }
    }
    return HCCL_SUCCESS;
}
} // namespace mc2_ops_hccl
