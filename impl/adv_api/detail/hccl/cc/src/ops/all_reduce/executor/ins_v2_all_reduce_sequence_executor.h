/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCLV2_INS_V2_ALL_REDUCE_SEQUENCE_EXECUTOR_H
#define HCCLV2_INS_V2_ALL_REDUCE_SEQUENCE_EXECUTOR_H

#include "executor_common_ops.h"
#include "topo_match_base.h"

namespace mc2_ops_hccl {
// AR two-shot 四段 Sequence（RS intra→RS inter→AG inter→AG intra）资源半边 executor。
// CCU 主路径的段序编排/数据拆分在设备侧 prepare + KFC dispatch；本类只产出资源：
// 域表（CalcAlgHierarchyInfo）+ 四模板 CalcRes 聚合 + 层级拓扑下发。
template <
    typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1, typename InsAlgTemplate2,
    typename InsAlgTemplate3>
class InsV2AllReduceSequenceExecutor : public InsCollAlgBase {
public:
    InsV2AllReduceSequenceExecutor() {}
    ~InsV2AllReduceSequenceExecutor() override {}

    HcclResult CalcAlgHierarchyInfo(
        HcclComm comm, TopoInfoWithNetLayerDetails* topoInfo, AlgHierarchyInfoForAllLevel& algHierarchyInfo) override;

    HcclResult CalcRes(
        HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
        const AlgHierarchyInfoForAllLevel& algHierarchyInfo, AlgResourceRequest& resourceRequest) override;

    HcclResult Orchestrate(const OpParam& param, const AlgResourceCtxSerializable& resCtx) override;

private:
    HcclResult InitCommInfo(
        HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
        const AlgHierarchyInfoForAllLevel& algHierarchyInfo);

    uint32_t rankSizeLevel0_{0};
    uint32_t rankSizeLevel1_{0};
    uint32_t rankIdxLevel0_{0};
    uint32_t rankIdxLevel1_{0};
};
} // namespace mc2_ops_hccl

#endif
