/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef MC2_TOPO_MATCH_ALL_REDUCE_NHR_MULTILINK_H
#define MC2_TOPO_MATCH_ALL_REDUCE_NHR_MULTILINK_H
#include "topo_match_one_level.h"
namespace mc2_ops_hccl {
class TopoMatchAllReduceNHRMultiLink : public TopoMatchBaseV2 {
public:
    std::string Describe() const override { return "AllReduce NHR multi-link one-level topology"; }
    HcclResult MatchTopo(
        HcclComm comm, TopoInfoWithNetLayerDetails* topoInfo, AlgHierarchyInfoForAllLevel& algHierarchyInfo);
    HcclResult MatchTopo(
        TopoInfoWithNetLayerDetails* topoInfo, AlgHierarchyInfoForAllLevel& algHierarchyInfo,
        const AlgAttrs& algAttrs) override;
};
} // namespace mc2_ops_hccl
#endif // MC2_TOPO_MATCH_ALL_REDUCE_NHR_MULTILINK_H
