/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "channel.h"
#include "ccu_temp_all_to_all_v_mesh1d_2die.h"
#include "kernel/ccu_kernel_all_to_all_v_mesh1d_2die.h"

namespace mc2_ops_hccl {

// 单批同时通信的对端数阈值（kernel 头 PEER_BATCH_SIZE_A2AV_* 同值；模板按 isPod 选档）

CcuTempAlltoAllVMesh1D2Die::CcuTempAlltoAllVMesh1D2Die(
    const OpParam& param, RankId rankId, const std::vector<std::vector<u32>>& subCommRanks)
    : CcuAlgTemplateBase(param, rankId, subCommRanks)
{
    templateRankSize_ = subCommRanks[0].size();
    myRank_ = CalcRankIdxInSubComm(rankId, subCommRanks, myRank_);
}

CcuTempAlltoAllVMesh1D2Die::~CcuTempAlltoAllVMesh1D2Die() {}

HcclResult CcuTempAlltoAllVMesh1D2Die::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    AlgResourceRequest& resourceRequest)
{
    CHK_PRT_RET(
        subCommRanks_.size() != 1 || subCommRanks_[0].empty(),
        HCCL_ERROR(
            "[CcuTempAlltoAllVMesh1D2Die][CalcRes] Invalid subCommRanks[%zu] or subCommRanks empty.",
            subCommRanks_.size()),
        HcclResult::HCCL_E_INTERNAL);

    HCCL_DEBUG(
        "[CcuTempAlltoAllVMesh1D2Die][CalcRes] rankSize[%u] subCommRanks0[%zu].", templateRankSize_,
        subCommRanks_[0].size());

    // ==== [die 分桶段] §8 微重构第 3 批的归一切缝：SplitChannelsByDie →
    // PartitionChannelsFor2Die → ReorderAndLogKernelGroups 序列届时下沉公共序列，
    // CalcChannelRequestMesh1D 建链入口届时换 S1 薄壳；迁移期保持 hccl 原形态 ====
    std::vector<HcclChannelDesc> channelDescs;
    CHK_RET(CalcChannelRequestMesh1D(comm, param, topoInfo, subCommRanks_, channelDescs));
    CHK_RET(RestoreChannelMap(channelDescs, rankIdToChannelDesc_));
    HCCL_INFO("[CcuTempAlltoAllVMesh1D2Die] channelDescs size[%zu]", channelDescs.size());

    CHK_RET(PartitionChannels(comm, channelDescs, rankIdToChannelDesc_));

    double ratio = 1.0;
    CHK_RET(CalcDieSplitRatio(
        comm, myRank_, is2Plus6_, kernelChannels_[KERNEL_CLOS_MAJOR], kernelChannels_[KERNEL_CLOS_MINOR], ratio));
    resourceRequest.dieSplitRatio = ratio;

    uint32_t slaveThreadNum = kernelCount_ - 1;
    resourceRequest.notifyNumOnMainThread = slaveThreadNum;
    resourceRequest.slaveThreadNum = slaveThreadNum;
    resourceRequest.notifyNumPerThread.assign(slaveThreadNum, 1);

    resourceRequest.channels.emplace_back(channelDescs);
    HCCL_INFO("[CcuTempAlltoAllVMesh1D2Die] resourceRequest.channels[%zu]", resourceRequest.channels.size());

    resourceRequest.ccuKernelNum.push_back(kernelCount_);

    for (uint32_t i = 0; i < kernelCount_; i++) {
        CcuKernelInfo kernelInfo;
        CHK_SAFETY_FUNC_RET(
            strcpy_s(kernelInfo.kernelFuncName, sizeof(kernelInfo.kernelFuncName), "CcuAlltoAllVMesh1D2DieKernel"));
        // 源 kernel 入口指针（资源摸底 HcommCcuKernelQueryResReq 的入参；与现役模板写法一致，
        // KFC server 改写后由 server kernel 的指针接管，非 KFC/白名单未命中时不致传空指针）
        kernelInfo.kernelFunc = reinterpret_cast<void*>(CcuAlltoAllVMesh1D2DieKernel);

        auto kernelArg = std::make_shared<CcuKernelArgAllToAllVMesh1D2Die>();
        kernelArg->rankId = myRank_;
        kernelArg->opParam = param;
        kernelArg->subCommRanks = subCommRanks_;
        kernelArg->withMyRank = kernelWithMyRank_[i];
        kernelArg->rankGroup = kernelRankGroup_[i];
        kernelArg->peerBatchSize =
            (topoInfo != nullptr && topoInfo->isPod) ? PEER_BATCH_SIZE_A2AV_POD : PEER_BATCH_SIZE_A2AV_SERVER;
        kernelInfo.setKernelArg(kernelArg);
        kernelInfo.channels = kernelChannels_[i];
        resourceRequest.ccuKernelInfos.emplace_back(kernelInfo);
        HCCL_INFO("[CcuTempAlltoAllVMesh1D2Die][CalcRes] kernel[%u], peerBatchSize=%u", i, kernelArg->peerBatchSize);
        HCCL_DEBUG(
            "[CcuTempAlltoAllVMesh1D2Die][CalcRes] kernel[%u], channels=%zu, withMyRank=%u, ccuKernelInfos=%zu", i,
            kernelChannels_[i].size(), kernelWithMyRank_[i], resourceRequest.ccuKernelInfos.size());
    }

    return HcclResult::HCCL_SUCCESS;
}

// ==== [die 分桶段] SplitChannelsByDie（带 closPeers 收集，2Plus6 per-peer 劈分留作
// ranktable 推翻预案激活期在 prepare 侧实现）→ PartitionChannelsFor2Die → 对称重排，
// 独立成段为 §8 微重构留切缝（届时下沉公共序列），迁移期保持 hccl 原形态 ====
HcclResult CcuTempAlltoAllVMesh1D2Die::PartitionChannels(
    HcclComm comm, const std::vector<HcclChannelDesc>& channelDescs,
    std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc)
{
    (void)channelDescs;
    std::map<uint32_t, std::vector<HcclChannelDesc>> singleChByDie;
    std::map<uint32_t, std::vector<HcclChannelDesc>> multiChByDie;
    CHK_RET(
        SplitChannelsByDie(comm, myRank_, rankIdToChannelDesc, singleChByDie, multiChByDie, is2Plus6_, &closPeers_));
    CHK_PRT_RET(
        is2Plus6_, HCCL_WARNING("[CcuTempAlltoAllVMesh1D2Die] 2Plus6 topology is not supported yet."),
        HcclResult::HCCL_E_NOT_SUPPORT);

    CHK_RET(PartitionChannelsFor2Die(
        comm, singleChByDie, multiChByDie, is2Plus6_, myRank_, kernelCount_, fullmeshDieId_, kernelChannels_,
        kernelRankGroup_, "CcuTempAlltoAllVMesh1D2Die"));

    CHK_RET(ReorderAndLogKernelGroups(
        myRank_, static_cast<uint32_t>(subCommRanks_[0].size()), is2Plus6_, kernelCount_, kernelChannels_,
        kernelRankGroup_, "CcuTempAlltoAllVMesh1D2Die"));

    return HcclResult::HCCL_SUCCESS;
}

} // namespace mc2_ops_hccl
