/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCL_CCU_TEMP_KFC_ALL_GATHER_NHR_1D_MULTI_JETTY_MEM2MEM_H
#define HCCL_CCU_TEMP_KFC_ALL_GATHER_NHR_1D_MULTI_JETTY_MEM2MEM_H

#include "utils.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_mem2mem_base.h"
#include "kfc_server_protocol.h"

namespace mc2_ops_hccl {

constexpr uint32_t KFC_PARALLEL_ALL_GATHER_SUB_TYPE = 4U;

// 只在 Host 上构建两阶段 CCU 程序时读取。运行时地址/长度仍从 XN 队列读取。
struct KfcParallelAllGatherArg {
    uint32_t rankSizeLevel0 = 0;
    uint32_t rankIdxLevel0 = 0;
    uint32_t rankSizeLevel1 = 0;
    uint32_t rankIdxLevel1 = 0;
    uint32_t jettyNum = 1;
    std::vector<KfcNhrStepInfo> stepInfoVector;
    std::map<uint32_t, uint32_t> rank2ChannelIdx;
};

struct CcuKernelArgKfcAllGatherNHR1DMultiJettyMem2Mem : CcuKernelArgBase {
    uint64_t rankSize = 0;
    uint32_t rankId = 0;
    uint32_t jettyNum = 4;
    OpParam opParam;
    std::vector<KfcNhrStepInfo> stepInfoVector;
    std::map<uint32_t, uint32_t> rank2ChannelIdx;
    std::vector<std::vector<uint32_t>> subCommRanks;
};

// MultiJetty 薄类（每端口对称物理链路各建 1 条 channel，单 kernel 轮转）：
// 建链注入 CalcChannelRequestNhrMultiJetty（isIsolation 缺省 false 显式封装）；
// kernelNum=1、无 die 分桶——均用基类默认（零 override，即单 die 声明）。
// 消费者：CcuSchedAllGatherParallelMeshNHRMultiLink / CcuSchedAllGatherConcurMeshNHRMultiLink。
class CcuTempKfcAllGatherNHR1DMultiJettyMem2Mem : public CcuTempKfcAllGatherNHR1DMem2MemBase {
public:
    CcuTempKfcAllGatherNHR1DMultiJettyMem2Mem() = default;
    CcuTempKfcAllGatherNHR1DMultiJettyMem2Mem(
        const OpParam& param, u32 rankId, const std::vector<std::vector<u32>>& subCommRanks);
    ~CcuTempKfcAllGatherNHR1DMultiJettyMem2Mem() override = default;

    std::string Describe() const override
    {
        return StringFormat(
            "Template of KFC AllGather NHR1D MultiJetty Mem2Mem with tempRankSize [%u].", tempRankSize_);
    }

    HcclResult CalcRes(
        HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
        AlgResourceRequest& resourceRequest) override;

private:
    // MultiJetty 建链结果的协议过滤（UBC_CTP 校验）：plain 链路不过滤，本形态每条 channel
    // 必须为 UBC_CTP，否则建链结果与模板语义不符
    HcclResult FilterChannels(const std::vector<HcclChannelDesc>& channelDescs) const;
};

} // namespace mc2_ops_hccl

#endif // HCCL_CCU_TEMP_KFC_ALL_GATHER_NHR_1D_MULTI_JETTY_MEM2MEM_H
