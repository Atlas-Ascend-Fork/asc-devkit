/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "channel.h"
#include "ccu_temp_all_to_all_v_mesh1d_2die.h"
#include "kernel/ccu_kernel_all_to_all_v_mesh1d_2die.h"

#include <set>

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

    // ==== [die 分桶段] §8 微重构第 3 批的归一切缝：建链 + 形态分派 + die 分桶序列届时下沉公共序列；
    // 迁移期保持 hccl 原形态 ====
    std::vector<HcclChannelDesc> channelDescs;
    if (topoInfo != nullptr && topoInfo->level0Topo == Level0Shape::CLOS) {
        // 形态②（单层 CLOS 双 die）：对 DIE0 / DIE1 各建一次链（每对端每 die 至多一条；
        // 某对端在某 die 上无链路时该 die 组不含此对端）。两个 die 的口全部参与。
        // 建链产物须按 die 分组连续存放（DIE0 组在前、DIE1 组在后），供按通道 die 归桶。
        CHK_RET(CalcChannelRequestMesh1DOnDie(comm, param, topoInfo, subCommRanks_, channelDescs, 0, 0U, true));
        std::vector<HcclChannelDesc> die1Channels;
        CHK_RET(CalcChannelRequestMesh1DOnDie(comm, param, topoInfo, subCommRanks_, die1Channels, 1, 0U, true));
        const uint32_t die0ChannelCount = static_cast<uint32_t>(channelDescs.size());
        channelDescs.insert(channelDescs.end(), die1Channels.begin(), die1Channels.end());
        HCCL_INFO(
            "[CcuTempAlltoAllVMesh1D2Die][CalcRes] pure-CLOS dual-die: die0 channels[%u], die1 channels[%zu]",
            die0ChannelCount, die1Channels.size());
        CHK_RET(PartitionChannelsByChannelDie(channelDescs, die0ChannelCount));
    } else {
        // 形态①（多层 MESH_1D，hccl 原形态）：每对端取首个有链路网络层上的首条匹配链路
        CHK_RET(CalcChannelRequestMesh1D(comm, param, topoInfo, subCommRanks_, channelDescs));
        CHK_RET(RestoreChannelMap(channelDescs, rankIdToChannelDesc_));
        HCCL_INFO("[CcuTempAlltoAllVMesh1D2Die] channelDescs size[%zu]", channelDescs.size());

        CHK_RET(PartitionChannels(comm, channelDescs, rankIdToChannelDesc_));
    }

    double ratio = 1.0;
    CHK_RET(CalcDieSplitRatio(
        comm, myRank_, is2Plus6_, splitByDie_ ? kernelChannels_[0] : kernelChannels_[KERNEL_CLOS_MAJOR],
        splitByDie_ ? kernelChannels_[1] : kernelChannels_[KERNEL_CLOS_MINOR], ratio));
    resourceRequest.dieSplitRatio = ratio;
    dieSplitRatio_ = ratio;

    uint32_t slaveThreadNum = kernelCount_ - 1;
    resourceRequest.notifyNumOnMainThread = slaveThreadNum;
    resourceRequest.slaveThreadNum = slaveThreadNum;
    resourceRequest.notifyNumPerThread.assign(slaveThreadNum, 1);

    resourceRequest.channels.emplace_back(channelDescs);
    HCCL_INFO("[CcuTempAlltoAllVMesh1D2Die] resourceRequest.channels[%zu]", resourceRequest.channels.size());

    resourceRequest.ccuKernelNum.push_back(kernelCount_);

    for (uint32_t i = 0; i < kernelCount_; i++) {
        // 形态②下两个 kernel 的 rankGroup / withMyRank 可以都含 myRank（或都不含，见分桶注释）
        CcuKernelInfo kernelInfo;
        CHK_SAFETY_FUNC_RET(
            strcpy_s(kernelInfo.kernelFuncName, sizeof(kernelInfo.kernelFuncName), "CcuAlltoAllVMesh1D2DieKernel"));
        // 源 kernel 入口指针（资源摸底 asccomm_ccu_kernel_query_res_req 的入参；与现役模板写法一致，
        // KFC server 改写后由 server kernel 的指针接管，非 KFC/白名单未命中时不致传空指针）
        kernelInfo.kernelFunc = reinterpret_cast<void*>(CcuAlltoAllVMesh1D2DieKernel);

        auto kernelArg = std::make_shared<CcuKernelArgAllToAllVMesh1D2Die>();
        kernelArg->rankId = myRank_;
        kernelArg->opParam = param;
        kernelArg->subCommRanks = subCommRanks_;
        kernelArg->withMyRank = kernelWithMyRank_[i];
        kernelArg->splitByDie = splitByDie_;
        kernelArg->dieId = i;
        kernelArg->dieSplitRatioPermille = DieSplitRatioToPermille(ratio);
        kernelArg->rankSize = static_cast<uint32_t>(subCommRanks_[0].size());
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

// ==== [die 分桶段·形态②] 纯 CLOS 双 die：按通道所在 die 归桶（不进 SplitChannelsByDie / is2Plus6
// 判定）。channelDescs = [DIE0 组][DIE1 组]，同一对端可在两组中各有一条通道 ====
HcclResult CcuTempAlltoAllVMesh1D2Die::PartitionChannelsByChannelDie(
    const std::vector<HcclChannelDesc>& channelDescs, uint32_t die0ChannelCount)
{
    kernelChannels_[0].assign(channelDescs.begin(), channelDescs.begin() + die0ChannelCount);
    kernelChannels_[1].assign(channelDescs.begin() + die0ChannelCount, channelDescs.end());
    for (uint32_t die = 0; die < MAX_KERNEL_NUM_2DIE - 1; die++) {
        kernelRankGroup_[die].clear();
        for (const auto& channel : kernelChannels_[die]) {
            kernelRankGroup_[die].push_back(channel.remoteRank);
        }
    }
    // 纯 CLOS 允许某个 DIE 只覆盖部分对端。只有一个 DIE 有通道时退化为单 kernel，
    // 这样单 DIE 设备和 DIE1-only 设备仍沿用本算法注册入口。
    if (kernelChannels_[0].empty() || kernelChannels_[1].empty()) {
        const uint32_t activeDie = kernelChannels_[0].empty() ? 1U : 0U;
        if (activeDie == 1U) {
            kernelChannels_[0] = std::move(kernelChannels_[1]);
            kernelRankGroup_[0] = std::move(kernelRankGroup_[1]);
        }
        CHK_PRT_RET(
            kernelRankGroup_[0].size() + 1U != subCommRanks_[0].size(),
            HCCL_ERROR(
                "[CcuTempAlltoAllVMesh1D2Die][PartitionChannelsByChannelDie] single-die fallback misses peers, "
                "channels[%zu], expected[%zu].",
                kernelRankGroup_[0].size(), subCommRanks_[0].size() - 1U),
            HcclResult::HCCL_E_NOT_SUPPORT);
        kernelChannels_[1].clear();
        kernelRankGroup_[1].clear();
        kernelCount_ = 1;
        is2Plus6_ = false;
        splitByDie_ = false;
        fullmeshDieId_ = activeDie;
        CHK_RET(ReorderPureClosKernelGroups(
            myRank_, static_cast<uint32_t>(subCommRanks_[0].size()), kernelCount_, kernelChannels_, kernelRankGroup_,
            "CcuTempAlltoAllVMesh1D2DieSingleDie"));
        kernelWithMyRank_ = {true, false, false};
        kernelRankGroup_[0].push_back(myRank_);
        HCCL_INFO(
            "[CcuTempAlltoAllVMesh1D2Die][PartitionChannelsByChannelDie] single-die fallback, activeDie[%u], "
            "channels[%zu].",
            activeDie, kernelChannels_[0].size());
        return HCCL_SUCCESS;
    }
    std::set<u32> die0Peers(kernelRankGroup_[0].begin(), kernelRankGroup_[0].end());
    std::set<u32> die1Peers(kernelRankGroup_[1].begin(), kernelRankGroup_[1].end());
    for (u32 peer : subCommRanks_[0]) {
        if (peer == myRank_) {
            continue;
        }
        CHK_PRT_RET(
            die0Peers.count(peer) == 0U || die1Peers.count(peer) == 0U,
            HCCL_ERROR(
                "[CcuTempAlltoAllVMesh1D2Die][PartitionChannelsByChannelDie] peer[%u] is not reachable on both "
                "dies, die0[%d], die1[%d].",
                peer, die0Peers.count(peer) != 0U, die1Peers.count(peer) != 0U),
            HcclResult::HCCL_E_NOT_SUPPORT);
    }
    kernelCount_ = MAX_KERNEL_NUM_2DIE - 1;
    is2Plus6_ = false;
    splitByDie_ = true;
    fullmeshDieId_ = 0;
    // 对称 peer 重排须在两个 CLOS kernel 合并自拷贝（追加 myRank）之前完成，
    // 且 slot 0/1 均为 CLOS kernel，须用纯 CLOS 重排（ReorderAndLogKernelGroups 会跳过 slot 0）
    CHK_RET(ReorderPureClosKernelGroups(
        myRank_, static_cast<uint32_t>(subCommRanks_[0].size()), kernelCount_, kernelChannels_, kernelRankGroup_,
        "CcuTempAlltoAllVMesh1D2DiePureClos"));
    // 两个 kernel 都保留本 rank 槽位，自拷贝与远端 payload 使用相同的 die 切分比例。
    kernelWithMyRank_ = {true, true, false};
    kernelRankGroup_[0].push_back(myRank_);
    kernelRankGroup_[1].push_back(myRank_);
    HCCL_INFO(
        "[CcuTempAlltoAllVMesh1D2Die][PartitionChannelsByChannelDie] die0 rankGroup(%zu), die1 rankGroup(%zu), "
        "selfCopyOnBothDies[%u].",
        kernelRankGroup_[0].size(), kernelRankGroup_[1].size(), 1U);
    return HcclResult::HCCL_SUCCESS;
}

} // namespace mc2_ops_hccl
