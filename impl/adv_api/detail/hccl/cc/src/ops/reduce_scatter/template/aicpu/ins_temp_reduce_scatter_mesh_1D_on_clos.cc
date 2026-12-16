/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <algorithm>
#include <set>
#include "ins_temp_reduce_scatter_mesh_1D_on_clos.h"
#include "channel.h"
#include "template_utils.h"

namespace mc2_ops_hccl {
InsTempReduceScatterMesh1DOnClos::InsTempReduceScatterMesh1DOnClos(
    const OpParam& param, const u32 rankId, const std::vector<std::vector<u32>>& subCommRanks)
    : InsTempReduceScatterMesh1D(param, rankId, subCommRanks)
{}
InsTempReduceScatterMesh1DOnClos::~InsTempReduceScatterMesh1DOnClos() {}

HcclResult InsTempReduceScatterMesh1DOnClos::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    AlgResourceRequest& resourceRequest)
{
    HCCL_INFO("[InsTempReduceScatterMesh1DOnClos][CalcRes] start");
    CHK_PRT_RET(
        topoInfo == nullptr, HCCL_ERROR("[InsTempReduceScatterMesh1DOnClos][CalcRes] topoInfo is nullptr"),
        HCCL_E_PARA);

    // 仅申请 netLayer1 上的 CLOS 链路，level0 链路由 Mesh 轴模板负责。
    std::vector<HcclChannelDesc> closChannels;
    CHK_RET(CalcChannelRequestMesh1DLevel1(comm, param, topoInfo, subCommRanks_, closChannels));
    // host 平面通道（localEndpoint.loc.locType != DEVICE）由 host 侧建链，设备侧原语无法消费其句柄，
    // 仅保留 DEVICE 端点的通道。
    closChannels.erase(
        std::remove_if(
            closChannels.begin(), closChannels.end(),
            [](const HcclChannelDesc& desc) {
                return desc.localEndpoint.loc.locType != EndpointLocType::ENDPOINT_LOC_TYPE_DEVICE;
            }),
        closChannels.end());
    // 数据面复用的 InsTempReduceScatterMesh1D 对每个 peer 只使用 1 条通道（对应 1 条从流），
    // 因此每个对端只保留首条 CLOS 通道。
    std::vector<HcclChannelDesc> closChannelsPerPeer;
    std::set<u32> peers;
    for (const auto& channel : closChannels) {
        if (peers.insert(channel.remoteRank).second) {
            closChannelsPerPeer.push_back(channel);
        }
    }
    const size_t expectedChannelNum = templateRankSize_ > 1 ? templateRankSize_ - 1 : 0;
    CHK_PRT_RET(
        closChannelsPerPeer.size() != expectedChannelNum,
        HCCL_ERROR(
            "[InsTempReduceScatterMesh1DOnClos][CalcRes] CLOS channel per peer is incomplete, got[%zu], expected[%zu].",
            closChannelsPerPeer.size(), expectedChannelNum),
        HcclResult::HCCL_E_NOT_SUPPORT);

    CHK_RET(GetRes(resourceRequest));
    resourceRequest.channels.push_back(closChannelsPerPeer);
    HCCL_INFO(
        "[InsTempReduceScatterMesh1DOnClos][CalcRes] myRank[%u], templateRankSize_[%u], closChannels[%zu], "
        "slaveThreadNum[%u]",
        myRank_, templateRankSize_, closChannelsPerPeer.size(), resourceRequest.slaveThreadNum);
    return HcclResult::HCCL_SUCCESS;
}

} // namespace mc2_ops_hccl
