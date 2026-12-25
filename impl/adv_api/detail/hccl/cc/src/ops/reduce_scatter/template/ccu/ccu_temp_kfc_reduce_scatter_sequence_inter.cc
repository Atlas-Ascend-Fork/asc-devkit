/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "channel.h"
#include "hccl_ccu_res.h"
#include "ccu_kernel_utils.h"
#include "ccu_temp_kfc_reduce_scatter_sequence_inter.h"
#include "kfc_server_protocol.h"

namespace mc2_ops_hccl {

namespace {
// 与基类一致（hccl 母本 CcuTempReduceScatterNhrMultiJettyMem2Mem1D portNum=1）
constexpr uint32_t KFC_RS_NHR_PORT_NUM = 1U;
} // namespace

// 与基类 CcuTempKfcReduceScatterNHR1DMultiJettyMem2Mem::CalcRes 对照，仅两处差异：
// kernelFuncName 用 sequence 专用名；组内维度校验（框间组大小 = L1）
HcclResult CcuTempKfcReduceScatterSequenceInter::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    AlgResourceRequest& resourceRequest)
{
    CHK_PTR_NULL(topoInfo);
    // A6（CCU_V2/960）数据面未适配（与框内模板同口径拒绝）
    if (GetCcuVersion() != CcuVersion::CCU_V1) {
        HCCL_ERROR("[CcuTempKfcRsSeqInter][CalcRes] CCU_V2 not supported yet.");
        return HCCL_E_NOT_SUPPORT;
    }
    CHK_RET(GetRes(resourceRequest));
    resourceRequest.ccuKernelNum.push_back(1U);

    std::vector<HcclChannelDesc> channelDescs;
    CHK_RET(CalcChannelRequestNhrMultiJetty(comm, param, topoInfo, subCommRanks_, channelDescs));
    // 与基类同口径：每 peer 只保留首条通道（rank2ChannelIdx.size() == channels.size() 不变式）
    std::vector<HcclChannelDesc> channelResort;
    auto kernelArg = std::make_shared<CcuKernelArgKfcRsSequenceInter>();
    kernelArg->globalRankSize = topoInfo->userRankSize;
    for (const auto& channel : channelDescs) {
        CHK_PRT_RET(
            channel.channelProtocol != COMM_PROTOCOL_UBC_CTP,
            HCCL_ERROR("[CcuTempKfcRsSeqInter] invalid protocol[%u]", static_cast<uint32_t>(channel.channelProtocol)),
            HCCL_E_INTERNAL);
        const uint32_t remoteSubRank = RemoteRankIdToSubRank(channel.remoteRank);
        if (kernelArg->rank2ChannelIdx.count(remoteSubRank) == 0U) {
            kernelArg->rank2ChannelIdx[remoteSubRank] = static_cast<uint32_t>(channelResort.size());
            channelResort.push_back(channel);
        }
    }

    kernelArg->rankSize = tempRankSize_;
    kernelArg->rankId = mySubCommRank_;
    kernelArg->portNum = KFC_RS_NHR_PORT_NUM;
    kernelArg->opParam = param;
    kernelArg->subCommRanks = subCommRanks_;
    CHK_RET(CalcNhrInfo(kernelArg->stepInfoVector));

    CcuKernelInfo kernelInfo{};
    CHK_SAFETY_FUNC_RET(
        strcpy_s(kernelInfo.kernelFuncName, sizeof(kernelInfo.kernelFuncName), KFC_RS_SEQUENCE_INTER_KERNEL_NAME));
    kernelInfo.channels = channelResort;
    kernelInfo.setKernelArg(kernelArg);
    resourceRequest.ccuKernelInfos.push_back(kernelInfo);
    return HCCL_SUCCESS;
}

} // namespace mc2_ops_hccl
