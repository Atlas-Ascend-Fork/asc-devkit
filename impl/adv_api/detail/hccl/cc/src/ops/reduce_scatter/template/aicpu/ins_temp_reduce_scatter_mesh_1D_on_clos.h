/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef INS_TEMP_REDUCE_SCATTER_MESH_1D_ON_CLOS_H
#define INS_TEMP_REDUCE_SCATTER_MESH_1D_ON_CLOS_H

#include "ins_temp_reduce_scatter_mesh_1D.h"

namespace mc2_ops_hccl {

// 让 CLOS 链路走 Mesh 算法的 reduce scatter 模板。
// 数据面完全复用 InsTempReduceScatterMesh1D（全互写、本卡 LocalReduce），
// 仅把链路层替换为 netLayer1（CLOS）：并发执行器把它作为 Z 轴绕行的 CLOS 轴模板，
// 与走 netLayer0（1DMESH）的 Mesh 轴模板并发处理互不重叠的数据区间。
class InsTempReduceScatterMesh1DOnClos : public InsTempReduceScatterMesh1D {
public:
    InsTempReduceScatterMesh1DOnClos() = default;
    explicit InsTempReduceScatterMesh1DOnClos(
        const OpParam& param, const u32 rankId, // 传通信域的rankId，userRank
        const std::vector<std::vector<u32>>& subCommRanks);
    ~InsTempReduceScatterMesh1DOnClos() override;

    std::string Describe() const override
    {
        std::string info = "Template of reduce scatter Mesh1D on CLOS links with tempRankSize ";
        info += std::to_string(templateRankSize_);
        return info;
    }

    HcclResult CalcRes(
        HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
        AlgResourceRequest& resourceRequest) override;
};

} // namespace mc2_ops_hccl

#endif // INS_TEMP_REDUCE_SCATTER_MESH_1D_ON_CLOS_H
