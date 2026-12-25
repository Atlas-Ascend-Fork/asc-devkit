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
#include "ccu_temp_kfc_reduce_scatter_sequence_intra.h"

namespace mc2_ops_hccl {

namespace {
// 框间同位组上限 = 母本 frameNum 守卫（MAX_FRAME_NUM_FOR_CCU_ALGO=16）；
// 框内窗口数（=L1）超过 16 时 kernel 事件数组与母本 repeat 机制均不支持，直接拒绝。
constexpr u32 SEQUENCE_MAX_LEVEL1_SIZE = 16;
} // namespace

CcuTempKfcReduceScatterSequenceIntra::CcuTempKfcReduceScatterSequenceIntra(
    const OpParam& param, const u32 rankId, const std::vector<std::vector<u32>>& subCommRanks)
    : CcuTempKfcMesh1DMem2MemBase(param, rankId, subCommRanks)
{}

CcuTempKfcReduceScatterSequenceIntra::~CcuTempKfcReduceScatterSequenceIntra() {}

HcclResult CcuTempKfcReduceScatterSequenceIntra::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    AlgResourceRequest& resourceRequest)
{
    CHK_PTR_NULL(topoInfo);
    // A6（CCU_V2/960）数据面未适配：dispatch 仅 A5 有 SEQ_MESH/SEQ_NHR 分支，显式拒绝防静默错路
    if (GetCcuVersion() != CcuVersion::CCU_V1) {
        HCCL_ERROR("[CcuTempKfcRsSeqIntra][CalcRes] CCU_V2 not supported yet.");
        return HCCL_E_NOT_SUPPORT;
    }
    CHK_RET(GetRes(resourceRequest));
    resourceRequest.ccuKernelNum.push_back(1);

    // 两级维度：L0 = 框内组成员数（executor 传入 infos[0]），L1 = userRankSize / L0
    const u32 level0Size = subCommRanks_[0].size();
    const u32 userRankSize = topoInfo->userRankSize;
    CHK_PRT_RET(
        level0Size == 0 || level0Size == 1 || userRankSize % level0Size != 0,
        HCCL_ERROR(
            "[CcuTempKfcRsSeqIntra][CalcRes] invalid level0 size[%u] with rankSize[%u].", level0Size, userRankSize),
        HCCL_E_PARA);
    const u32 level1Size = userRankSize / level0Size;
    const u32 rankIdxLevel0 = myRank_ % level0Size;
    CHK_PRT_RET(
        level1Size < 2 || level1Size > SEQUENCE_MAX_LEVEL1_SIZE,
        HCCL_ERROR(
            "[CcuTempKfcRsSeqIntra][CalcRes] level1 size[%u] out of range [2, %u].", level1Size,
            SEQUENCE_MAX_LEVEL1_SIZE),
        HCCL_E_NOT_SUPPORT);
    rankSizeLevel1_ = level1Size;

    // 框内通道：fullmesh 每对端一条（对端=框内组其余成员）
    std::vector<HcclChannelDesc> channelDescs;
    CHK_RET(CalcChannelRequestMesh1DFullMesh(comm, param, topoInfo, subCommRanks_, channelDescs));
    CHK_RET(FlattenChannelsToSingleDie(comm, subCommRanks_[0], channelDescs));
    HCCL_INFO(
        "[CcuTempKfcRsSeqIntra][CalcRes] rank[%u] L0[%u]/idx0[%u], L1[%u], intraChannels[%zu]", myRank_, level0Size,
        rankIdxLevel0, level1Size, channelDescs.size());

    CcuKernelInfo kernelInfo;
    CHK_SAFETY_FUNC_RET(strcpy_s(
        kernelInfo.kernelFuncName, sizeof(kernelInfo.kernelFuncName),
        "CcuKernelKfcReduceScatterSequenceMesh1DMem2Mem"));

    auto kernelArg = std::make_shared<CcuKernelArgKfcRsSequenceMesh1DMem2Mem>();
    kernelArg->rankSizeLevel0 = level0Size;
    kernelArg->rankIdxLevel0 = rankIdxLevel0;
    kernelArg->rankSizeLevel1 = level1Size;
    kernelArg->opParam = param;
    kernelArg->subCommRanks = subCommRanks_;
    kernelInfo.setKernelArg(kernelArg);
    kernelInfo.channels = channelDescs;
    resourceRequest.ccuKernelInfos.push_back(kernelInfo);
    return HcclResult::HCCL_SUCCESS;
}

HcclResult CcuTempKfcReduceScatterSequenceIntra::KernelRun(
    const OpParam& param, const TemplateDataParams& templateDataParams, TemplateResource& templateResource)
{
    // 每轮参数由 AIV prepare（CcuPrepareForReduceScatterSequenceM2M）写入 HBM，KFC server 消费。
    (void)param;
    (void)templateDataParams;
    (void)templateResource;
    return HcclResult::HCCL_SUCCESS;
}

u64 CcuTempKfcReduceScatterSequenceIntra::CalcScratchMultiple(BufferType inBuffType, BufferType outBuffType)
{
    // KFC 专用定容 scratch：[transit L1*L0 份][landing L0 槽]，chunk 公式按 2N 口径切分
    // （AIV prepare 双端契约）；此返回值仅描述容量口径，KFC 路径不消费。
    (void)inBuffType;
    (void)outBuffType;
    return 2ULL * subCommRanks_[0].size() * rankSizeLevel1_;
}

HcclResult CcuTempKfcReduceScatterSequenceIntra::FlattenChannelsToSingleDie(
    const HcclComm comm, const std::vector<u32>& peerRanks, std::vector<HcclChannelDesc>& channels) const
{
    std::map<u32, std::vector<HcclChannelDesc>> rankIdToChannelDesc;
    CHK_RET(RestoreChannelMap(channels, rankIdToChannelDesc));
    u32 enableDieNum = 0;
    u32 enableDieId = 0;
    CHK_RET(GetDieInfoFromChannelDescs(comm, rankIdToChannelDesc, myRank_, enableDieNum, enableDieId));
    CHK_PRT_RET(
        enableDieNum < 1 || enableDieNum > CCU_DIE_NUM_MAX_2,
        HCCL_ERROR("[CcuTempKfcRsSeqIntra] get channelDescs fail, dieNum[%u].", enableDieNum), HCCL_E_INTERNAL);

    std::vector<std::vector<HcclChannelDesc>> channelsPerDie(enableDieNum);
    std::map<u32, u32> rank2ChannelIdx;
    constexpr u32 DIE_0 = 0;
    constexpr u32 DIE_1 = 1;
    for (u32 rank : peerRanks) {
        if (rank == myRank_) {
            continue;
        }
        if (enableDieNum == 1) {
            CHK_RET(SelectChannelToVec(
                comm, myRank_, rank, rankIdToChannelDesc, enableDieId, rank2ChannelIdx, channelsPerDie[DIE_0]));
        } else {
            CHK_RET(SelectChannelToVec(
                comm, myRank_, rank, rankIdToChannelDesc, DIE_0, rank2ChannelIdx, channelsPerDie[DIE_0]));
            CHK_RET(SelectChannelToVec(
                comm, myRank_, rank, rankIdToChannelDesc, DIE_1, rank2ChannelIdx, channelsPerDie[DIE_1]));
        }
    }
    if (enableDieNum > 1) {
        // 跨框 die0 连 die1 场景下，将出框端口数多的 die 的通道组放在前面
        CHK_RET(ReverseChannelPerDieIfNeed(comm, myRank_, channelsPerDie));
    }
    channels = channelsPerDie[DIE_0];
    return HCCL_SUCCESS;
}

} // namespace mc2_ops_hccl
