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
#include "ccu_temp_kfc_all_reduce_nhr_1d_multi_jetty_mem2mem.h"

namespace mc2_ops_hccl {

namespace {

constexpr uint32_t KFC_AR_ML_PORT_NUM = 1U;
constexpr uint32_t NHR_NUM_2 = 2U;
// NHR 步进公式（rankSize-1 计步、% rankSize 取模）要求的最小通信域规模
constexpr uint32_t NHR_MIN_RANK_SIZE = 2U;
// RemoteRankIdToSubRank 未命中哨兵（不回退 0，防未知对端覆盖 sub-rank 0 的通道映射）
constexpr uint32_t INVALID_SUB_RANK = 0xFFFFFFFFU;
} // namespace

CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem(
    const OpParam& param, u32 rankId, const std::vector<std::vector<u32>>& subCommRanks)
    : CcuAlgTemplateBase(param, rankId, subCommRanks)
{
    const auto& ranks = subCommRanks_[0];
    const auto it = std::find(ranks.begin(), ranks.end(), rankId);
    if (it != ranks.end()) {
        mySubCommRank_ = static_cast<uint32_t>(std::distance(ranks.begin(), it));
    }
    tempRankSize_ = static_cast<uint32_t>(ranks.size());
}

HcclResult CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    AlgResourceRequest& resourceRequest)
{
    // NHR 步进公式要求 rankSize >= 2（rankSize-1 计步、% rankSize 取模），退化通信域直接拒绝
    CHK_PRT_RET(
        tempRankSize_ < NHR_MIN_RANK_SIZE,
        HCCL_ERROR(
            "[CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::CalcRes] invalid tempRankSize[%u], at least 2 required.",
            tempRankSize_),
        HCCL_E_PARA);

    CHK_RET(GetRes(resourceRequest));

    // 单个 kernel（单 mission）
    resourceRequest.ccuKernelNum.push_back(1U);

    // 通道走 NhrMultiJetty 计算，仅保留 UBC_CTP 协议链路；协议不匹配显式报错（不做静默过滤，
    // 避免对端通道丢失演化为静默精度问题），每 peer 只保留首条通道
    std::vector<HcclChannelDesc> channelDescsTemp;
    CHK_RET(CalcChannelRequestNhrMultiJetty(comm, param, topoInfo, subCommRanks_, channelDescsTemp));
    std::vector<HcclChannelDesc> channelDescs;    // 重排channel（去重后按插入序）
    std::map<uint32_t, uint32_t> rank2ChannelIdx; // 存放通信对端对应 channels 的索引，键为子通信域 rank
    for (const auto& channel : channelDescsTemp) {
        CHK_PRT_RET(
            channel.channelProtocol != COMM_PROTOCOL_UBC_CTP,
            HCCL_ERROR(
                "[CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem] invalid protocol[%u], expected COMM_PROTOCOL_UBC_CTP",
                channel.channelProtocol),
            HCCL_E_INTERNAL);
        const uint32_t remoteSubRank = RemoteRankIdToSubRank(channel.remoteRank);
        CHK_PRT_RET(
            remoteSubRank == INVALID_SUB_RANK,
            HCCL_ERROR(
                "[CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem] remoteRank[%u] not in subCommRanks.", channel.remoteRank),
            HCCL_E_INTERNAL);
        if (rank2ChannelIdx.count(remoteSubRank) == 0U) {
            rank2ChannelIdx[remoteSubRank] = static_cast<uint32_t>(channelDescs.size());
            channelDescs.push_back(channel);
        }
    }

    // 计算NHR算法编排所需信息（RS + AG 两段 step 序列）
    std::vector<KfcNhrStepInfo> stepInfoVector;
    CHK_RET(ProcessNHRStepInfo(stepInfoVector));

    CcuKernelInfo kernelInfo{};
    CHK_SAFETY_FUNC_RET(strcpy_s(
        kernelInfo.kernelFuncName, sizeof(kernelInfo.kernelFuncName), "CcuKernelKfcAllReduceNHR1DMultiJettyMem2Mem"));
    auto kernelArg = std::make_shared<CcuKernelArgKfcAllReduceNHR1DMultiJettyMem2Mem>();
    kernelArg->rankSize = tempRankSize_;
    kernelArg->rankId = mySubCommRank_;
    kernelArg->portNum = KFC_AR_ML_PORT_NUM;
    kernelArg->opParam = param;
    kernelArg->stepInfoVector = stepInfoVector;
    kernelArg->rank2ChannelIdx = rank2ChannelIdx;
    kernelArg->subCommRanks = subCommRanks_;
    kernelInfo.setKernelArg(kernelArg);

    kernelInfo.channels = channelDescs;
    resourceRequest.ccuKernelInfos.push_back(kernelInfo);

    HCCL_DEBUG(
        "[CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::CalcRes] finish. rankSize[%u], channelDescs.size[%zu], "
        "ccuKernelInfos.size[%zu].",
        tempRankSize_, channelDescs.size(), resourceRequest.ccuKernelInfos.size());
    return HCCL_SUCCESS;
}

HcclResult CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::ProcessNHRStepInfo(
    std::vector<KfcNhrStepInfo>& stepInfoVector) const
{
    const u32 nSteps = GetNHRStepNum(tempRankSize_) * NHR_NUM_2; // 分为RS和AG两次NHR
    stepInfoVector.reserve(nSteps);

    for (u32 step = 0; step < nSteps; step++) {
        KfcNhrStepInfo stepInfo;
        CHK_RET(GetStepInfo(step, nSteps, stepInfo));
        stepInfoVector.push_back(stepInfo);

        HCCL_DEBUG(
            "[%s] step[%u], myRank[%u], nSlices[%u], toRank[%u], fromRank[%u].", __func__, stepInfo.step,
            stepInfo.myRank, stepInfo.nSlices, stepInfo.toRank, stepInfo.fromRank);
    }
    return HCCL_SUCCESS;
}

HcclResult CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::GetStepInfo(u32 step, u32 nSteps, KfcNhrStepInfo& stepInfo) const
{
    const u32 nStepsNHR = nSteps / NHR_NUM_2;
    u32 realStep = step;
    if (realStep < nStepsNHR) {
        CHK_RET(GetReduceScatterStepInfo(realStep, stepInfo));
    } else {
        realStep = step % nStepsNHR;
        CHK_RET(GetAllGatherStepInfo(realStep, nStepsNHR, stepInfo));
    }
    return HCCL_SUCCESS;
}

HcclResult CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::GetReduceScatterStepInfo(u32 step, KfcNhrStepInfo& stepInfo) const
{
    const u32 virtRankIdx = mySubCommRank_;
    stepInfo.txSliceIdxs.clear();
    stepInfo.rxSliceIdxs.clear();
    stepInfo.step = step;
    stepInfo.myRank = virtRankIdx;

    // 计算通信对象
    const u32 deltaRank = 1U << step;
    const u32 sendTo = (virtRankIdx + tempRankSize_ - deltaRank) % tempRankSize_;
    const u32 recvFrom = (virtRankIdx + deltaRank) % tempRankSize_;

    // 数据份数和数据编号增量
    const u32 nSlices = (tempRankSize_ - 1U + (1U << step)) / (1U << (step + 1U));
    const u32 deltaSliceIndex = 1U << (step + 1U);
    u32 rxSliceIdx = virtRankIdx;
    u32 txSliceIdx = (virtRankIdx - (1U << step) + tempRankSize_) % tempRankSize_;

    stepInfo.nSlices = nSlices;
    stepInfo.toRank = sendTo;
    stepInfo.fromRank = recvFrom;

    for (u32 i = 0; i < nSlices; i++) {
        stepInfo.txSliceIdxs.push_back(txSliceIdx);
        stepInfo.rxSliceIdxs.push_back(rxSliceIdx);

        HCCL_DEBUG(
            "[AllReduceNHR][GetReduceScatterStepInfo] i[%u] txSliceIdx[%u] rxSliceIdx[%u]", i, txSliceIdx, rxSliceIdx);

        txSliceIdx = (txSliceIdx + tempRankSize_ - deltaSliceIndex) % tempRankSize_;
        rxSliceIdx = (rxSliceIdx + tempRankSize_ - deltaSliceIndex) % tempRankSize_;
    }
    return HCCL_SUCCESS;
}

HcclResult CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::GetAllGatherStepInfo(
    u32 step, u32 nSteps, KfcNhrStepInfo& stepInfo) const
{
    const u32 virtRankIdx = mySubCommRank_;
    stepInfo.txSliceIdxs.clear();
    stepInfo.rxSliceIdxs.clear();
    stepInfo.step = step;
    stepInfo.myRank = virtRankIdx;

    // 计算通信对象
    const u32 deltaRank = 1U << (nSteps - 1U - step);
    const u32 recvFrom = (virtRankIdx + tempRankSize_ - deltaRank) % tempRankSize_;
    const u32 sendTo = (virtRankIdx + deltaRank) % tempRankSize_;

    // 数据份数和数据编号增量
    const u32 nSlices = (tempRankSize_ - 1U + (1U << (nSteps - 1U - step))) / (1U << (nSteps - step));
    const u32 deltaSliceIndex = 1U << (nSteps - step);
    u32 txSliceIdx = virtRankIdx;
    u32 rxSliceIdx = (virtRankIdx - (1U << (nSteps - 1U - step)) + tempRankSize_) % tempRankSize_;

    stepInfo.nSlices = nSlices;
    stepInfo.toRank = sendTo;
    stepInfo.fromRank = recvFrom;

    for (u32 i = 0; i < nSlices; i++) {
        stepInfo.txSliceIdxs.push_back(txSliceIdx);
        stepInfo.rxSliceIdxs.push_back(rxSliceIdx);

        HCCL_DEBUG(
            "[AllReduceNHR][GetAllGatherStepInfo] i[%u] txSliceIdx[%u] rxSliceIdx[%u]", i, txSliceIdx, rxSliceIdx);

        txSliceIdx = (txSliceIdx + tempRankSize_ - deltaSliceIndex) % tempRankSize_;
        rxSliceIdx = (rxSliceIdx + tempRankSize_ - deltaSliceIndex) % tempRankSize_;
    }
    return HCCL_SUCCESS;
}

// rankSize-1 的二进制位数；rankSize <= 1 直接 0，防回绕。
uint32_t CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::GetNHRStepNum(uint32_t rankSize)
{
    uint32_t nSteps = 0;
    if (rankSize <= 1U) {
        HCCL_DEBUG("[%s] rankSize[%u] nSteps[%u]", __func__, rankSize, nSteps);
        return nSteps;
    }
    for (uint32_t tmp = rankSize - 1; tmp != 0; tmp >>= 1, nSteps++) {
    }
    HCCL_DEBUG("[%s] rankSize[%u] nSteps[%u]", __func__, rankSize, nSteps);
    return nSteps;
}

// 未命中返回 INVALID_SUB_RANK 哨兵（CalcRes 显式报错），不回退 0。
uint32_t CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::RemoteRankIdToSubRank(uint32_t remoteRankId) const
{
    const auto& ranks = subCommRanks_[0];
    const auto it = std::find(ranks.begin(), ranks.end(), remoteRankId);
    return it == ranks.end() ? INVALID_SUB_RANK : static_cast<uint32_t>(std::distance(ranks.begin(), it));
}

HcclResult CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::KernelRun(
    const OpParam& param, const TemplateDataParams& templateDataParams, TemplateResource& templateResource)
{
    // Per-round 分片参数由 CcuPrepareForAllReduceSoleNhrMultiLinkM2M 运行期写入 HBM xnData，
    // KFC server dispatch 逐槽转发。
    (void)param;
    (void)templateDataParams;
    (void)templateResource;
    return HCCL_SUCCESS;
}

HcclResult CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::GetRes(AlgResourceRequest& resourceRequest) const
{
    // 不需要从流
    resourceRequest.slaveThreadNum = 0;
    resourceRequest.notifyNumOnMainThread = 0;
    resourceRequest.notifyNumPerThread.assign(resourceRequest.slaveThreadNum, 1);
    return HCCL_SUCCESS;
}

u64 CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::GetThreadNum() const { return 1; }

u64 CcuTempKfcAllReduceNHR1DMultiJettyMem2Mem::CalcScratchMultiple(BufferType inBuffType, BufferType outBuffType)
{
    // NHR 流直接远端规约（WriteReduce），不占用 scratch。
    (void)inBuffType;
    (void)outBuffType;
    return 0;
}

} // namespace mc2_ops_hccl
