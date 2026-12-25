/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef HCCL_CCU_TEMP_KFC_REDUCE_SCATTER_SEQUENCE_INTRA_H
#define HCCL_CCU_TEMP_KFC_REDUCE_SCATTER_SEQUENCE_INTRA_H

#include "utils.h"
#include "ccu_temp_kfc_mesh_1D_mem2mem_base.h"

namespace mc2_ops_hccl {

// 框内 mission 注册期元数据：两级维度经 algArg 透传（dispatch 按 L0/idx0/L1 派生窗口 repeat 参数）
struct CcuKernelArgKfcRsSequenceMesh1DMem2Mem : CcuKernelArgBase {
    uint32_t rankSizeLevel0 = 0; // 框内成员数 L0
    uint32_t rankIdxLevel0 = 0;  // 本 rank 框内位置 idx0 = userRank % L0
    uint32_t rankSizeLevel1 = 0; // 框数 L1（窗口数）
    OpParam opParam;
    std::vector<std::vector<uint32_t>> subCommRanks;
};

// CcuSchedReduceScatterSequenceMeshNHR 的框内 mission template（executor 传 infos[0] 框内组，
// 通道为框内 fullmesh）；框间 mission 用专用模板 CcuTempKfcReduceScatterSequenceInter（infos[1]）
class CcuTempKfcReduceScatterSequenceIntra : public CcuTempKfcMesh1DMem2MemBase {
public:
    CcuTempKfcReduceScatterSequenceIntra() = default;
    explicit CcuTempKfcReduceScatterSequenceIntra(
        const OpParam& param, const u32 rankId, const std::vector<std::vector<u32>>& subCommRanks);

    ~CcuTempKfcReduceScatterSequenceIntra() override;

    std::string Describe() const override
    {
        return StringFormat("Template of KFC RS Sequence intra Mesh with level0 [%u] ranks.", subCommRanks_[0].size());
    }

    HcclResult CalcRes(
        HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
        AlgResourceRequest& resourceRequest) override;
    u64 CalcScratchMultiple(BufferType inBuffType, BufferType outBuffType) override;
    HcclResult KernelRun(
        const OpParam& param, const TemplateDataParams& templateDataParams,
        TemplateResource& templateResource) override;

    HcclResult SetchannelsPerRank(const std::map<u32, std::vector<ChannelInfo>>& channels) const
    {
        (void)channels;
        return HCCL_SUCCESS;
    }

private:
    // 跨 die 通道集归一到单 die（对齐 SoleMesh KFC 模板的 FlattenChannelsToSingleDie）
    HcclResult FlattenChannelsToSingleDie(
        const HcclComm comm, const std::vector<u32>& peerRanks, std::vector<HcclChannelDesc>& channels) const;

    u32 rankSizeLevel1_{0};
};

} // namespace mc2_ops_hccl

#endif // HCCL_CCU_TEMP_KFC_REDUCE_SCATTER_SEQUENCE_INTRA_H
