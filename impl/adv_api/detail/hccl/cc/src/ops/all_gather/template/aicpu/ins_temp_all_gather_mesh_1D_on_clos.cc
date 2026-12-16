/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ins_temp_all_gather_mesh_1D_on_clos.h"
#include <set>
#include "channel.h"
#include "template_utils.h"

namespace mc2_ops_hccl {
InsTempAllGatherMesh1DOnClos::InsTempAllGatherMesh1DOnClos(
    const OpParam& param, const u32 rankId, const std::vector<std::vector<u32>>& subCommRanks)
    : InsTempAllGatherMesh1D(param, rankId, subCommRanks)
{}
InsTempAllGatherMesh1DOnClos::~InsTempAllGatherMesh1DOnClos() {}

HcclResult InsTempAllGatherMesh1DOnClos::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    AlgResourceRequest& resourceRequest)
{
    HCCL_INFO("[InsTempAllGatherMesh1DOnClos][CalcRes] start");
    CHK_PRT_RET(
        topoInfo == nullptr, HCCL_ERROR("[InsTempAllGatherMesh1DOnClos][CalcRes] topoInfo is nullptr"), HCCL_E_PARA);

    // 仅申请 netLayer1 上的 CLOS 链路，level0 链路由 Mesh 轴模板负责。
    std::vector<HcclChannelDesc> closChannels;
    CHK_RET(CalcChannelRequestMesh1DLevel1(comm, param, topoInfo, subCommRanks_, closChannels));
    CHK_PRT_RET(
        closChannels.empty(),
        HCCL_ERROR("[InsTempAllGatherMesh1DOnClos][CalcRes] no usable CLOS channel on netLayer1."),
        HcclResult::HCCL_E_NOT_SUPPORT);

    std::set<u32> closPeers;
    for (const HcclChannelDesc& channel : closChannels) {
        closPeers.insert(channel.remoteRank);
    }
    const size_t expectedPeerNum = templateRankSize_ > 1 ? templateRankSize_ - 1 : 0;
    CHK_PRT_RET(
        closPeers.size() != expectedPeerNum,
        HCCL_ERROR(
            "[InsTempAllGatherMesh1DOnClos][CalcRes] CLOS channel per peer is incomplete, covered peers[%zu], "
            "expected peers[%zu].",
            closPeers.size(), expectedPeerNum),
        HcclResult::HCCL_E_NOT_SUPPORT);

    channelsPerRank_ = CalcChannelsPerRankMin(closChannels);
    maxChannelsPerRank_ = CalcChannelsPerRank(closChannels);
    HCCL_INFO(
        "[InsTempAllGatherMesh1DOnClos][CalcRes] closChannels[%zu], channelsPerRank_[%u], maxChannelsPerRank_[%u]",
        closChannels.size(), channelsPerRank_, maxChannelsPerRank_);
    CHK_RET(GetRes(resourceRequest));
    resourceRequest.channels.push_back(closChannels);
    return HCCL_SUCCESS;
}

} // namespace mc2_ops_hccl
