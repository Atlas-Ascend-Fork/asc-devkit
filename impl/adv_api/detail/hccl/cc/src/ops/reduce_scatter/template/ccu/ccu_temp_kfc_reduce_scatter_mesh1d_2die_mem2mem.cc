/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "channel.h"
#include "ccu_temp_kfc_reduce_scatter_mesh1d_2die_mem2mem.h"

#include <algorithm>

namespace mc2_ops_hccl {

namespace {
constexpr u32 DIE_NUM = 2;

// 同 die 内同一对端的链路相邻，组成员按对端去重（一个对端多条链路只记一次成员）
void AppendChannelsToBucket(
    const std::vector<HcclChannelDesc>& channels, u32 dieId, std::vector<std::vector<HcclChannelDesc>>& channelsPerDie,
    std::vector<std::vector<u32>>& rankGroupPerDie)
{
    for (const auto& channel : channels) {
        channelsPerDie[dieId].emplace_back(channel);
        std::vector<u32>& group = rankGroupPerDie[dieId];
        if (group.empty() || group.back() != channel.remoteRank) {
            group.push_back(channel.remoteRank);
        }
    }
}
} // namespace

CcuTempKfcReduceScatterMesh1D2DieMem2Mem::CcuTempKfcReduceScatterMesh1D2DieMem2Mem(
    const OpParam& param, const u32 rankId, const std::vector<std::vector<u32>>& subCommRanks)
    : CcuAlgTemplateBase(param, rankId, subCommRanks)
{
    tempRankSize_ = static_cast<uint32_t>(subCommRanks_[0].size());
}

// 与 hccl ClassifyChannelsByDie 对照：对端链路总数大于 1 记多链（clos），dieId 取链路本端 endpoint
HcclResult CcuTempKfcReduceScatterMesh1D2DieMem2Mem::ClassifyChannelsByDie(
    HcclComm comm, const std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc,
    std::map<u32, std::vector<HcclChannelDesc>>& singleChByDie,
    std::map<u32, std::vector<HcclChannelDesc>>& multiChByDie, bool& hasMultiChannel) const
{
    for (const auto& rankToChannels : rankIdToChannelDesc) {
        const std::vector<HcclChannelDesc>& channelList = rankToChannels.second;
        const bool isMulti = channelList.size() > 1;
        if (isMulti) {
            hasMultiChannel = true;
        }
        for (const auto& channel : channelList) {
            u32 dieId = 0;
            CHK_RET(GetChannelDieId(comm, myRank_, channel, dieId));
            CHK_PRT_RET(
                dieId >= DIE_NUM,
                HCCL_ERROR(
                    "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem][ClassifyChannelsByDie] dieId[%u] is invalid, "
                    "valid range [0, %u)",
                    dieId, DIE_NUM),
                HCCL_E_INTERNAL);
            (isMulti ? multiChByDie : singleChByDie)[dieId].emplace_back(channel);
        }
    }
    return HCCL_SUCCESS;
}

// 与 hccl PartitionByMesh1dClos 对照：mesh 单链路给 meshDieId，clos 多链路对端的链路只给非 meshDieId 桶
HcclResult CcuTempKfcReduceScatterMesh1D2DieMem2Mem::PartitionByMesh1dClos(
    const std::map<u32, std::vector<HcclChannelDesc>>& singleChByDie,
    const std::map<u32, std::vector<HcclChannelDesc>>& multiChByDie, u32& meshDieId,
    std::vector<std::vector<HcclChannelDesc>>& channelsPerDie, std::vector<std::vector<u32>>& rankGroupPerDie) const
{
    CHK_PRT_RET(
        singleChByDie.empty(),
        HCCL_ERROR(
            "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem][PartitionByMesh1dClos] Rank[%u] has clos channels but no "
            "mesh single channel.",
            myRank_),
        HCCL_E_INTERNAL);
    meshDieId = singleChByDie.begin()->first;
    AppendChannelsToBucket(singleChByDie.begin()->second, meshDieId, channelsPerDie, rankGroupPerDie);
    for (const auto& pair : multiChByDie) {
        if (pair.first == meshDieId) {
            continue;
        }
        AppendChannelsToBucket(pair.second, pair.first, channelsPerDie, rankGroupPerDie);
    }
    return HCCL_SUCCESS;
}

// 与 hccl PartitionByTwoDieRegular 对照：按链路数量区分，少的是 mesh die（7 mesh < 8 clos）
HcclResult CcuTempKfcReduceScatterMesh1D2DieMem2Mem::PartitionByTwoDieRegular(
    const std::map<u32, std::vector<HcclChannelDesc>>& singleChByDie, u32& meshDieId,
    std::vector<std::vector<HcclChannelDesc>>& channelsPerDie, std::vector<std::vector<u32>>& rankGroupPerDie) const
{
    CHK_PRT_RET(
        singleChByDie.size() != DIE_NUM,
        HCCL_ERROR(
            "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem][PartitionByTwoDieRegular] Rank[%u] singleChByDie size[%zu] "
            "!= DIE_NUM[%u].",
            myRank_, singleChByDie.size(), DIE_NUM),
        HCCL_E_INTERNAL);
    auto it0 = singleChByDie.begin();
    auto it1 = std::next(it0);
    if (it0->second.size() > it1->second.size()) {
        std::swap(it0, it1);
    }
    meshDieId = it0->first;
    HCCL_INFO(
        "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem][PartitionByTwoDieRegular] Rank[%u] two_die_regular, "
        "die[%u] channels[%zu] -> meshDieId, die[%u] channels[%zu] -> closDieId.",
        myRank_, it0->first, it0->second.size(), it1->first, it1->second.size());
    AppendChannelsToBucket(it0->second, it0->first, channelsPerDie, rankGroupPerDie);
    AppendChannelsToBucket(it1->second, it1->first, channelsPerDie, rankGroupPerDie);
    return HCCL_SUCCESS;
}

// 分桶后的三项校验：成员不重不漏、每桶通道数等于非自身成员数、组人数不超过 kernel 单次归约路数
HcclResult CcuTempKfcReduceScatterMesh1D2DieMem2Mem::ValidateGroups(
    const std::vector<std::vector<HcclChannelDesc>>& channelsPerDie,
    const std::vector<std::vector<u32>>& rankGroupPerDie) const
{
    // 成员组不重不漏：两组并集应恰覆盖全部对端与自己一次
    CHK_PRT_RET(
        rankGroupPerDie[0].size() + rankGroupPerDie[1].size() != tempRankSize_,
        HCCL_ERROR(
            "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem][PartitionChannels] Rank[%u] group members[%zu+%zu] != "
            "commRankSize[%u].",
            myRank_, rankGroupPerDie[0].size(), rankGroupPerDie[1].size(), tempRankSize_),
        HCCL_E_INTERNAL);

    // 每桶通道数须等于非自身成员数：建链不按 die 去重，同一对端在同一 die 上的多条链路会使通道多于成员，
    // kernel 按一成员一通道配对，此处提前拒绝
    for (u32 dieId = 0; dieId < DIE_NUM; dieId++) {
        const size_t nonSelfMembers =
            rankGroupPerDie[dieId].size() -
            static_cast<size_t>(std::count(rankGroupPerDie[dieId].begin(), rankGroupPerDie[dieId].end(), myRank_));
        CHK_PRT_RET(
            channelsPerDie[dieId].size() != nonSelfMembers,
            HCCL_ERROR(
                "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem][PartitionChannels] Rank[%u] die[%u] channels[%zu] != "
                "non-self members[%zu], one peer with multiple links on the same die is not supported.",
                myRank_, dieId, channelsPerDie[dieId].size(), nonSelfMembers),
            HCCL_E_NOT_SUPPORT);
    }

    // 16 卡形态两组各 8 成员；更大规模分组超过 kernel 单次归约路数上限
    CHK_PRT_RET(
        rankGroupPerDie[0].size() > RS_MESH_2DIE_MAX_REDUCE_PIECE_NUM ||
            rankGroupPerDie[1].size() > RS_MESH_2DIE_MAX_REDUCE_PIECE_NUM,
        HCCL_ERROR(
            "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem][PartitionChannels] Rank[%u] group size[%zu+%zu] exceeds "
            "max reduce piece num[%u].",
            myRank_, rankGroupPerDie[0].size(), rankGroupPerDie[1].size(), RS_MESH_2DIE_MAX_REDUCE_PIECE_NUM),
        HCCL_E_NOT_SUPPORT);

    return HCCL_SUCCESS;
}

HcclResult CcuTempKfcReduceScatterMesh1D2DieMem2Mem::PartitionChannels(
    HcclComm comm, const std::map<u32, std::vector<HcclChannelDesc>>& rankIdToChannelDesc, u32& meshDieId,
    std::vector<std::vector<HcclChannelDesc>>& channelsPerDie, std::vector<std::vector<u32>>& rankGroupPerDie) const
{
    std::map<u32, std::vector<HcclChannelDesc>> singleChByDie;
    std::map<u32, std::vector<HcclChannelDesc>> multiChByDie;
    bool hasMultiChannel = false;
    CHK_RET(ClassifyChannelsByDie(comm, rankIdToChannelDesc, singleChByDie, multiChByDie, hasMultiChannel));

    if (hasMultiChannel) {
        CHK_RET(PartitionByMesh1dClos(singleChByDie, multiChByDie, meshDieId, channelsPerDie, rankGroupPerDie));
    } else {
        CHK_RET(PartitionByTwoDieRegular(singleChByDie, meshDieId, channelsPerDie, rankGroupPerDie));
    }

    // 任一 die 桶空说明本卡链路未跨双 die（SINGLE_DIE 不放行，对齐 hccl）
    CHK_PRT_RET(
        channelsPerDie[0].empty() || channelsPerDie[1].empty(),
        HCCL_ERROR(
            "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem][PartitionChannels] Rank[%u] links on single die, die0 "
            "channels[%zu], die1 channels[%zu].",
            myRank_, channelsPerDie[0].size(), channelsPerDie[1].size()),
        HCCL_E_INTERNAL);

    // myRank_ 加入 meshDieId 组成员表末尾，与 kernel 内 subRankGroup[i] == rankId 判断对齐
    rankGroupPerDie[meshDieId].push_back(myRank_);

    CHK_RET(ValidateGroups(channelsPerDie, rankGroupPerDie));

    HCCL_INFO(
        "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem][PartitionChannels] Rank[%u], hasMultiChannel[%d], "
        "meshDieId[%u], die0 channels[%zu] rankGroup[%zu], die1 channels[%zu] rankGroup[%zu].",
        myRank_, hasMultiChannel, meshDieId, channelsPerDie[0].size(), rankGroupPerDie[0].size(),
        channelsPerDie[1].size(), rankGroupPerDie[1].size());
    return HCCL_SUCCESS;
}

// 源 kernelInfo：注册期常量放进 kernelArg，通道取该 die 的桶；kernel 名须与 server 白名单一致
HcclResult CcuTempKfcReduceScatterMesh1D2DieMem2Mem::BuildKernelInfo(
    bool isReduceToOutput, bool isMerger, const std::vector<u32>& rankGroup,
    const std::vector<HcclChannelDesc>& channels, const OpParam& param, CcuKernelInfo& kernelInfo) const
{
    CHK_SAFETY_FUNC_RET(strcpy_s(
        kernelInfo.kernelFuncName, sizeof(kernelInfo.kernelFuncName), "CcuKernelKfcReduceScatterMesh1D2DieMem2Mem"));
    kernelInfo.kernelFunc = reinterpret_cast<void*>(CcuKfcReduceScatterMesh1D2DieMem2MemKernel);

    auto kernelArg = std::make_shared<CcuKernelArgKfcReduceScatterMesh1D2Die>();
    kernelArg->rankSize = tempRankSize_;
    kernelArg->rankId = myRank_;
    kernelArg->isReduceToOutput = isReduceToOutput;
    kernelArg->isMerger = isMerger;
    kernelArg->subRankGroup = rankGroup;
    kernelArg->opParam = param;
    kernelArg->subCommRanks = subCommRanks_;
    kernelInfo.setKernelArg(kernelArg);
    kernelInfo.channels = channels;
    return HCCL_SUCCESS;
}

HcclResult CcuTempKfcReduceScatterMesh1D2DieMem2Mem::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    AlgResourceRequest& resourceRequest)
{
    // 本算法仅提供 CCU_V1（Ascend950）kernel，无 A6 变体；非 CCU_V1 在资源分配期拒绝，避免 A6 server 按角色
    // 分发时落到其他 kernel
    CHK_PRT_RET(
        GetCcuVersion() != CcuVersion::CCU_V1,
        HCCL_ERROR(
            "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem][CalcRes] only CCU_V1 supported, ccuVersion[%u]",
            static_cast<uint32_t>(GetCcuVersion())),
        HCCL_E_NOT_SUPPORT);
    // kernel 的入参校验在构图期返回后不生效（dispatch 丢弃子 kernel 返回码），输出类型须在资源期拒绝
    CHK_PRT_RET(
        param.DataDes.outputType != HcclDataType::HCCL_DATA_TYPE_RESERVED &&
            param.DataDes.outputType != param.DataDes.dataType,
        HCCL_ERROR(
            "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem][CalcRes] outputDataType[%d] must equal dataType[%d]",
            static_cast<int32_t>(param.DataDes.outputType), static_cast<int32_t>(param.DataDes.dataType)),
        HCCL_E_NOT_SUPPORT);
    // 写 output 的一侧会在对端读完本卡输入前覆盖同址区域，kernel 不消费 isInputOutputEqual；
    // 强制外部名不经 selector 的 in-place 拒绝，须在此拒绝
    const uintptr_t inputStart = reinterpret_cast<uintptr_t>(param.inputPtr);
    const uintptr_t outputStart = reinterpret_cast<uintptr_t>(param.outputPtr);
    const bool inputOutputOverlap = param.inputPtr != nullptr && param.outputPtr != nullptr && param.inputSize != 0U &&
                                    param.outputSize != 0U && outputStart < inputStart + param.inputSize &&
                                    inputStart < outputStart + param.outputSize;
    CHK_PRT_RET(
        inputOutputOverlap,
        HCCL_ERROR(
            "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem][CalcRes] in-place is not supported, input[%p], output[%p]",
            param.inputPtr, param.outputPtr),
        HCCL_E_NOT_SUPPORT);
    CHK_RET(GetRes(resourceRequest));
    resourceRequest.ccuKernelNum.push_back(DIE_NUM);

    // 与 hccl 一致：Mesh1D 按协议逐链路建通道（单链/多链均在 channelDescs 内）
    std::vector<HcclChannelDesc> channelDescs;
    CHK_RET(CalcChannelRequestMesh1D(comm, param, topoInfo, subCommRanks_, channelDescs));
    std::map<u32, std::vector<HcclChannelDesc>> rankIdToChannelDesc;
    CHK_RET(RestoreChannelMap(channelDescs, rankIdToChannelDesc));

    uint32_t meshDieId = 0;
    std::vector<std::vector<HcclChannelDesc>> channelsPerDie(DIE_NUM);
    std::vector<std::vector<uint32_t>> rankGroupPerDie(DIE_NUM);
    CHK_RET(PartitionChannels(comm, rankIdToChannelDesc, meshDieId, channelsPerDie, rankGroupPerDie));

    // 统一按 meshDieId 先、closDieId 后的顺序创建 kernel，避免 die 连线方向相反时跨 rank 通道同步错位
    const uint32_t closDieId = 1U - meshDieId;
    const uint32_t dieIdOrder[DIE_NUM] = {meshDieId, closDieId};
    // 部分和落点：含 midSlotRank 的组写中段槽，另一组写 output。按组归属判定，规避组员 Read 与部分和
    // 写同槽竞争
    // 合并方恒为 meshDieId 一侧，跨 die 只保留 closDie 一侧写、meshDie 一侧读。跨 mission 同步用相位标签，
    // 两个 mission 分属不同 die，配对依赖 asc-comm 对非本 die 标签的环回路径，其文档只写了同 die。
    // 该方向在 kernel 运行中的可见性只在 PC16 两框机型上经真机确认（同框链路在 die0、跨框链路在 die1，
    // meshDie 恒为 die0）；单级 TWO_DIE_REGULAR 机型与 meshDie 为 die1 的机型未做真机验证
    const uint32_t midSlotRank = tempRankSize_ / DIE_NUM;
    for (uint32_t i = 0; i < DIE_NUM; i++) {
        const uint32_t dieId = dieIdOrder[i];
        const bool isMidSlotGroup =
            std::find(rankGroupPerDie[dieId].begin(), rankGroupPerDie[dieId].end(), midSlotRank) !=
            rankGroupPerDie[dieId].end();
        const bool isReduceToOutput = !isMidSlotGroup;
        const bool isMerger = (dieId == meshDieId);

        CcuKernelInfo kernelInfo;
        CHK_RET(BuildKernelInfo(
            isReduceToOutput, isMerger, rankGroupPerDie[dieId], channelsPerDie[dieId], param, kernelInfo));
        resourceRequest.ccuKernelInfos.push_back(kernelInfo);
        HCCL_INFO(
            "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem] kernelIdx[%u], dieId[%u], meshDieId[%u], gRankSize[%u], "
            "rankSize[%zu], myRank[%u], isReduceToOutput[%d], isMerger[%d], channels[%zu]",
            i, dieId, meshDieId, tempRankSize_, rankGroupPerDie[dieId].size(), myRank_, isReduceToOutput, isMerger,
            channelsPerDie[dieId].size());
    }

    HCCL_INFO(
        "[CcuTempKfcReduceScatterMesh1D2DieMem2Mem][CalcRes] channelDescs.size()=%zu, dimsize=%zu, "
        "ccuKernelInfos(contributed)=%u",
        channelDescs.size(), subCommRanks_[0].size(), DIE_NUM);
    return HCCL_SUCCESS;
}

HcclResult CcuTempKfcReduceScatterMesh1D2DieMem2Mem::KernelRun(
    const OpParam& param, const TemplateDataParams& templateDataParams, TemplateResource& templateResource)
{
    // Per-round 参数由 AIV prepare 写入 HBM xnData，KFC server dispatch 逐槽转发，host 侧零参与
    (void)param;
    (void)templateDataParams;
    (void)templateResource;
    return HCCL_SUCCESS;
}

HcclResult CcuTempKfcReduceScatterMesh1D2DieMem2Mem::GetRes(AlgResourceRequest& resourceRequest) const
{
    // KFC 下从线程与通知由 server 模板按 mission 数统一设置，与 NHR 2die 模板一致置 0
    resourceRequest.slaveThreadNum = 0;
    resourceRequest.notifyNumOnMainThread = 0;
    resourceRequest.notifyNumPerThread.assign(resourceRequest.slaveThreadNum, 1);
    return HCCL_SUCCESS;
}

u64 CcuTempKfcReduceScatterMesh1D2DieMem2Mem::GetThreadNum() const
{
    // hccl 恒返回 2（双 die 双 thread）；KFC 下 mission 由 kfc server 模板统一继承调度，保持 1
    return 1;
}

u64 CcuTempKfcReduceScatterMesh1D2DieMem2Mem::CalcScratchMultiple(BufferType inBuffType, BufferType outBuffType)
{
    // 与 hccl 及 mesh1d 模板一致：按 rankSize 倍约束每轮数据量，即 rankSize 个槽乘每槽大小
    (void)inBuffType;
    (void)outBuffType;
    return tempRankSize_;
}

} // namespace mc2_ops_hccl
