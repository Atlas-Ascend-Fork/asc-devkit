/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "alg_data_trans_wrapper.h"
#include "channel.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_multi_jetty_mem2mem.h"

namespace mc2_ops_hccl {
namespace {
constexpr uint32_t KFC_NHR_JETTY_NUM = 4U;

// 注入点1的 jetty 策略封装：CalcChannelRequestNhrMultiJetty 的 isIsolation 缺省（false）
// 在薄类侧显式化（127 专用口为后续预留形态）
HcclResult CalcChannelRequestNhrMultiJettyDefault(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const std::vector<std::vector<u32>>& subCommRanks, std::vector<HcclChannelDesc>& channelDescs)
{
    return CalcChannelRequestNhrMultiJetty(comm, param, topoInfo, subCommRanks, channelDescs, false);
}
} // namespace

CcuTempKfcAllGatherNHR1DMultiJettyMem2Mem::CcuTempKfcAllGatherNHR1DMultiJettyMem2Mem(
    const OpParam& param, u32 rankId, const std::vector<std::vector<u32>>& subCommRanks)
    // 注入点1：MultiJetty 建链策略（每端口对称物理链路各建 1 条 channel）
    : CcuTempKfcAllGatherNHR1DMem2MemBase(param, rankId, subCommRanks, CalcChannelRequestNhrMultiJettyDefault)
{}

HcclResult CcuTempKfcAllGatherNHR1DMultiJettyMem2Mem::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    AlgResourceRequest& resourceRequest)
{
    CHK_RET(GetRes(resourceRequest));

    // die 声明位：无 KernelNumFromDie override = 单 die 声明（KernelNumFromDie 基类默认 1），
    // kernelNum=1 写死——通道与 die 的绑定关系在 MultiJetty 建链时已均匀，单 kernel 轮转即可
    resourceRequest.ccuKernelNum.push_back(1U);

    // 建链（注入的 MultiJetty 策略）+ 协议过滤
    std::vector<HcclChannelDesc> channelDescs;
    CHK_RET(RequestChannels(comm, param, topoInfo, channelDescs));
    CHK_RET(FilterChannels(channelDescs));

    auto kernelArg = std::make_shared<CcuKernelArgKfcAllGatherNHR1DMultiJettyMem2Mem>();
    kernelArg->rankSize = tempRankSize_;
    kernelArg->rankId = mySubCommRank_;
    kernelArg->jettyNum =
        (param.algName != nullptr && std::strcmp(param.algName, KFC_PARALLEL_ALL_GATHER_ALG_NAME) == 0) ?
            1U :
            KFC_NHR_JETTY_NUM;
    kernelArg->opParam = param;
    kernelArg->subCommRanks = subCommRanks_;
    for (u32 i = 0; i < channelDescs.size(); ++i) {
        kernelArg->rank2ChannelIdx[RemoteRankIdToSubRank(channelDescs[i].remoteRank)] = i;
    }
    CHK_RET(CalcNhrInfo(kernelArg->stepInfoVector));

    CcuKernelInfo kernelInfo{};
    CHK_SAFETY_FUNC_RET(strcpy_s(
        kernelInfo.kernelFuncName, sizeof(kernelInfo.kernelFuncName), "CcuKernelAllGatherNHR1DMultiJettyMem2Mem"));
    kernelInfo.channels = channelDescs;
    kernelInfo.setKernelArg(kernelArg);
    resourceRequest.ccuKernelInfos.push_back(kernelInfo);
    return HCCL_SUCCESS;
}

HcclResult CcuTempKfcAllGatherNHR1DMultiJettyMem2Mem::FilterChannels(
    const std::vector<HcclChannelDesc>& channelDescs) const
{
    for (const auto& channel : channelDescs) {
        CHK_PRT_RET(
            channel.channelProtocol != COMM_PROTOCOL_UBC_CTP,
            HCCL_ERROR(
                "[CcuTempKfcAllGatherNHR1DMultiJettyMem2Mem] channelProtocol[%d], expected COMM_PROTOCOL_UBC_CTP[%d].",
                static_cast<int>(channel.channelProtocol), static_cast<int>(COMM_PROTOCOL_UBC_CTP)),
            HCCL_E_INTERNAL);
    }
    return HCCL_SUCCESS;
}

} // namespace mc2_ops_hccl
