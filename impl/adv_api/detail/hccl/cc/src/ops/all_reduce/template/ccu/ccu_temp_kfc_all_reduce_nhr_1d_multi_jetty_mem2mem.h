/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCL_CCU_TEMP_KFC_ALL_REDUCE_NHR_1D_MULTI_JETTY_MEM2MEM_H
#define HCCL_CCU_TEMP_KFC_ALL_REDUCE_NHR_1D_MULTI_JETTY_MEM2MEM_H

#include "utils.h"
#include "ccu_alg_template_base.h"
#include "kernel/ccu_kernel_kfc_all_reduce_nhr1d_multi_jetty_mem2mem.h"
#include "kfc_server_protocol.h"

namespace mc2_ops_hccl {

// SoleNHRMultiLink（CcuSchedAllReduceSoleNHRMultiLink）的注册期 kernelArg：
// stepInfoVector/rank2ChannelIdx 均为子通信域 sub-rank 口径（step 的 toRank/fromRank 为
// localRank 域编号）。
struct CcuKernelArgKfcAllReduceNHR1DMultiJettyMem2Mem : CcuKernelArgBase {
    uint64_t rankSize = 0; // 子通信域 rank 数
    uint32_t rankId = 0;   // 子通信域虚拟 rankid
    uint32_t portNum = 1;  // jetty 数，当前固定为 1
    OpParam opParam;
    std::vector<KfcNhrStepInfo> stepInfoVector;
    std::map<uint32_t, uint32_t> rank2ChannelIdx;
    std::vector<std::vector<uint32_t>> subCommRanks;
};

// KFC 版 AllReduce NHR 1D MultiJetty(MultiLink) Mem2Mem 模板（CcuSchedAllReduceSoleNHRMultiLink）：
// CalcRes 产出单 kernel 的通道与 RS/AG 两段 step 编排信息；KernelRun 为空壳，每轮分片参数由
// AIV 侧 CcuPrepareForAllReduceSoleNhrMultiLinkM2M 写入 xnData，KFC server 消费。
class CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem : public CcuAlgTemplateBase {
public:
    CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem() = default;
    CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem(
        const OpParam& param, u32 rankId, const std::vector<std::vector<u32>>& subCommRanks);
    ~CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem() override = default;

    std::string Describe() const override
    {
        return StringFormat(
            "Template of KFC AllReduce NHR1D MultiJetty Mem2Mem with tempRankSize [%u].", tempRankSize_);
    }

    HcclResult CalcRes(
        HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
        AlgResourceRequest& resourceRequest) override;
    HcclResult KernelRun(
        const OpParam& param, const TemplateDataParams& templateDataParams,
        TemplateResource& templateResource) override;
    HcclResult GetRes(AlgResourceRequest& resourceRequest) const override;
    u64 GetThreadNum() const override;
    u64 CalcScratchMultiple(BufferType inBuffType, BufferType outBuffType) override;

private:
    // step 序列 = 前一半 reduce-scatter、后一半 all-gather。
    HcclResult ProcessNHRStepInfo(std::vector<KfcNhrStepInfo>& stepInfoVector) const;
    HcclResult GetStepInfo(u32 step, u32 nSteps, KfcNhrStepInfo& stepInfo) const;
    HcclResult GetReduceScatterStepInfo(u32 step, KfcNhrStepInfo& stepInfo) const;
    HcclResult GetAllGatherStepInfo(u32 step, u32 nSteps, KfcNhrStepInfo& stepInfo) const;
    static uint32_t GetNHRStepNum(uint32_t rankSize);
    uint32_t RemoteRankIdToSubRank(uint32_t remoteRankId) const;

    uint32_t mySubCommRank_ = 0;
    uint32_t tempRankSize_ = 0;
};

} // namespace mc2_ops_hccl

#endif // HCCL_CCU_TEMP_KFC_ALL_REDUCE_NHR_1D_MULTI_JETTY_MEM2MEM_H
