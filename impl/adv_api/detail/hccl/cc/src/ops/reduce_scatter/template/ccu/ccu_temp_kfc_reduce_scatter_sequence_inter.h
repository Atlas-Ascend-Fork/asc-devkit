/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef HCCL_CCU_TEMP_KFC_REDUCE_SCATTER_SEQUENCE_INTER_H
#define HCCL_CCU_TEMP_KFC_REDUCE_SCATTER_SEQUENCE_INTER_H

#include "ccu_temp_kfc_reduce_scatter_nhr_1D_multi_jetty_mem2mem.h"

namespace mc2_ops_hccl {

// 框间 mission 专用模板：与基类 CcuTempKfcReduceScatterNHR1DMultiJettyMem2Mem 仅两处差异——kernelFuncName
// 用专用名（注册/继承/ST capture 的唯一标识）；kernelArg 用下述子类（额外携带全局 rankSize）
struct CcuKernelArgKfcRsSequenceInter : CcuKernelArgKfcReduceScatterNHR1DMultiJettyMem2Mem {
    uint32_t globalRankSize = 0; // 全通信域 rank 数（两级 executor 的 userRankSize）
};
class CcuTempKfcReduceScatterSequenceInter : public CcuTempKfcReduceScatterNHR1DMultiJettyMem2Mem {
public:
    CcuTempKfcReduceScatterSequenceInter() = default;
    explicit CcuTempKfcReduceScatterSequenceInter(
        const OpParam& param, const u32 rankId, const std::vector<std::vector<u32>>& subCommRanks)
        : CcuTempKfcReduceScatterNHR1DMultiJettyMem2Mem(param, rankId, subCommRanks)
    {}

    ~CcuTempKfcReduceScatterSequenceInter() override = default;

    std::string Describe() const override
    {
        return "Template of KFC RS Sequence inter NHR (dedicated kernelFuncName).";
    }

    HcclResult CalcRes(
        HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
        AlgResourceRequest& resourceRequest) override;
};

} // namespace mc2_ops_hccl

#endif // HCCL_CCU_TEMP_KFC_REDUCE_SCATTER_SEQUENCE_INTER_H
