/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ins_temp_all_reduce_nhr_multilink.h"
#include "all_reduce_nhr_multilink_utils.h"
#include <limits>
#include "template_utils.h"

namespace mc2_ops_hccl {

InsTempAllReduceNHRMultiLink::InsTempAllReduceNHRMultiLink(
    const OpParam& param, const u32 rankId, const std::vector<std::vector<u32>>& subCommRanks)
    : InsAlgTemplateBase(param, rankId, subCommRanks)
{}

InsTempAllReduceNHRMultiLink::~InsTempAllReduceNHRMultiLink() {}

u64 InsTempAllReduceNHRMultiLink::CalcScratchMultiple(BufferType inBuffType, BufferType outBuffType)
{
    (void)inBuffType;
    (void)outBuffType;
    u32 multiple = 1;
    return multiple;
}

HcclResult InsTempAllReduceNHRMultiLink::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    AlgResourceRequest& resourceRequest)
{
    CHK_PTR_NULL(topoInfo);
    CHK_PRT_RET(
        !IsAllReduceNHRMultiLinkSupported(param, *topoInfo),
        HCCL_ERROR(
            "[InsTempAllReduceNHRMultiLink] unsupported operation or topology, topoSupported[%d], opType[%u], "
            "dataType[%u], reduceType[%u].",
            static_cast<int>(IsAllReduceNHRMultiLinkTopoSupported(*topoInfo)), static_cast<u32>(param.opType),
            static_cast<u32>(param.DataDes.dataType), static_cast<u32>(param.reduceType)),
        HCCL_E_NOT_SUPPORT);
    std::vector<HcclChannelDesc> level1Channels;
    CHK_RET(CalcAllReduceNHRMultiLinkChannels(comm, param, topoInfo, subCommRanks_, level1Channels));
    resourceRequest.channels.push_back(level1Channels);
    channelsPerRank_ = CalcChannelsPerRank(level1Channels);
    CHK_RET(GetRes(resourceRequest));

    HCCL_INFO("[InsTempAllReduceNHRMultiLink] Calculate resource finished. ");
    return HcclResult::HCCL_SUCCESS;
}

HcclResult InsTempAllReduceNHRMultiLink::GetRes(AlgResourceRequest& resourceRequest) const
{
    CHK_PRT_RET(channelsPerRank_ == 0, HCCL_ERROR("[NHRMultiLink] no channels"), HCCL_E_PARA);
    u32 threadNum = channelsPerRank_;
    resourceRequest.slaveThreadNum = threadNum - 1;
    for (u32 index = 0; index < threadNum - 1; index++) {
        resourceRequest.notifyNumPerThread.push_back(1);
    }
    resourceRequest.notifyNumOnMainThread = threadNum - 1;
    return HCCL_SUCCESS;
}

u64 InsTempAllReduceNHRMultiLink::GetThreadNum() const { return channelsPerRank_; }

void InsTempAllReduceNHRMultiLink::GetNotifyIdxMainToSub(std::vector<u32>& notifyIdxMainToSub)
{
    notifyIdxMainToSub.clear();
    u32 slaveThreadNum = GetThreadNum() - 1;
    for (u32 i = 0; i < slaveThreadNum; i++) {
        notifyIdxMainToSub.push_back(0);
    }
}

void InsTempAllReduceNHRMultiLink::GetNotifyIdxSubToMain(std::vector<u32>& notifyIdxSubToMain)
{
    notifyIdxSubToMain.clear();
    u32 notifyNum = GetThreadNum() - 1;
    for (u32 i = 0; i < notifyNum; i++) {
        notifyIdxSubToMain.push_back(i);
    }
}

HcclResult InsTempAllReduceNHRMultiLink::PrepareDataSplitForMultiChannel(const TemplateResource& templateResource)
{
    if (templateRankSize_ == 1 && templateResource.channels.empty()) {
        dataSplit_.assign(1, sliceSize_);
        dataOffset_.assign(1, 0);
        dataSplitTail_.assign(1, tailSize_);
        dataOffsetTail_.assign(1, 0);
        return HCCL_SUCCESS;
    }
    for (const auto& peer : templateResource.channels) {
        CHK_PRT_RET(
            peer.second.size() != channelsPerRank_,
            HCCL_ERROR(
                "[NHRMultiLink] inconsistent channels for peer[%u], peerChannelNum[%zu], expected[%u].", peer.first,
                peer.second.size(), channelsPerRank_),
            HCCL_E_PARA);
        u32 totalPorts = 0;
        const u64 maxSliceCount = std::max(sliceSize_, tailSize_) / dataTypeSize_;
        for (const auto& channel : peer.second) {
            CHK_PRT_RET(
                channel.portGroupSize > std::numeric_limits<u32>::max() - totalPorts ||
                    (channel.portGroupSize != 0 &&
                     maxSliceCount > std::numeric_limits<u64>::max() / channel.portGroupSize),
                HCCL_ERROR(
                    "[NHRMultiLink] port-weighted split overflow, portGroupSize[%u], totalPorts[%u], "
                    "maxSliceCount[%llu].",
                    channel.portGroupSize, totalPorts, static_cast<unsigned long long>(maxSliceCount)),
                HCCL_E_PARA);
            totalPorts += channel.portGroupSize;
        }
    }
    CHK_PRT_RET(
        templateResource.channels.empty() || templateResource.channels.begin()->second.empty(),
        HCCL_ERROR("[InsTempAllReduceNHRMultiLink][PrepareDataSplitForMultiChannel] channels are empty."),
        HCCL_E_INTERNAL);
    std::vector<u64> elemCountOut;
    u64 totalDataCount = sliceSize_ / dataTypeSize_;
    CHK_RET(CalcDataSplitByPortGroupCommon(
        totalDataCount, dataTypeSize_, templateResource.channels.begin()->second, elemCountOut, dataSplit_, dataOffset_,
        channelsPerRank_));
    if (tailSize_ != sliceSize_ && tailSize_ > 0) {
        std::vector<u64> elemCountOutTail;
        u64 totalDataCountTail = tailSize_ / dataTypeSize_;
        CHK_RET(CalcDataSplitByPortGroupCommon(
            totalDataCountTail, dataTypeSize_, templateResource.channels.begin()->second, elemCountOutTail,
            dataSplitTail_, dataOffsetTail_, channelsPerRank_));
    } else {
        dataSplitTail_ = dataSplit_;
        dataOffsetTail_ = dataOffset_;
    }
    return HCCL_SUCCESS;
}

HcclResult InsTempAllReduceNHRMultiLink::KernelRun(
    const OpParam& param, const TemplateDataParams& tempAlgParams, const TemplateResource& templateResource)
{
    HCCL_INFO("[InsTempAllReduceNHRMultiLink] KernelRun Start.");

    if (tempAlgParams.sliceSize == 0 && tempAlgParams.tailSize == 0) {
        HCCL_INFO("[InsTempAllReduceNHRMultiLink] Rank [%u], sliceSize and tailSize are both zero.", myRank_);
        return HCCL_SUCCESS;
    }

    CHK_PRT_RET(
        subCommRanks_.size() == 0, HCCL_ERROR("[InsTempAllReduceNHRMultiLink][KernelRun] subCommRanks is empty."),
        HcclResult::HCCL_E_INTERNAL);
    rankList_ = subCommRanks_.at(0);
    CHK_PRT_RET(
        rankList_.size() != templateRankSize_ || templateRankSize_ == 0 || templateRankSize_ > nhrMultiLinkMaxRankSize,
        HCCL_ERROR(
            "[InsTempAllReduceNHRMultiLink][KernelRun] rank count is invalid in rank list, myRank[%u], "
            "rankListSize[%zu], rankSize[%u], maxRankSize[%u].",
            myRank_, rankList_.size(), templateRankSize_, nhrMultiLinkMaxRankSize),
        HcclResult::HCCL_E_INTERNAL);

    // 获取当前rank在rank列表中的序号
    CHK_RET(GetAlgRank(myRank_, rankList_, myRankIdx_));

    processSize_ = tempAlgParams.sliceSize;
    count_ = tempAlgParams.count;
    dataType_ = param.DataDes.dataType;
    CHK_PRT_RET(
        static_cast<u32>(dataType_) >= HCCL_DATA_TYPE_RESERVED,
        HCCL_ERROR(
            "[NHRMultiLink] invalid data type[%u], expected range is [0, %u).", static_cast<u32>(dataType_),
            static_cast<u32>(HCCL_DATA_TYPE_RESERVED)),
        HCCL_E_PARA);
    dataTypeSize_ = DATATYPE_SIZE_TABLE[dataType_];
    CHK_PRT_RET(
        dataTypeSize_ == 0 || count_ > std::numeric_limits<u64>::max() / dataTypeSize_,
        HCCL_ERROR(
            "[NHRMultiLink] invalid data size, count[%llu], dataTypeSize[%u], maxCount[%llu].",
            static_cast<unsigned long long>(count_), dataTypeSize_,
            static_cast<unsigned long long>(
                dataTypeSize_ == 0 ? 0ULL : std::numeric_limits<u64>::max() / dataTypeSize_)),
        HCCL_E_PARA);
    tempAlgParams_ = tempAlgParams;
    supportSymmetricMemAccess_ = param.supportSymmetricMemory;

    // 防御性校验：sliceSize 应为 count * dataTypeSize，不一致时返回错误防止上游语义漂移被静默吞掉
    CHK_PRT_RET(
        processSize_ != count_ * dataTypeSize_,
        HCCL_ERROR(
            "[InsTempAllReduceNHRMultiLink][KernelRun] processSize_[%llu] != count_[%llu] * dataTypeSize_[%llu], "
            "upstream sliceSize is inconsistent.",
            processSize_, count_, static_cast<u64>(dataTypeSize_)),
        HcclResult::HCCL_E_INTERNAL);

    bool isPcieProtocol = IsPcieProtocol(templateResource.channels); // 判断是否存在pcie链路
    isDmaRead_ = isPcieProtocol;                                     // 是否使用Read模式
    HCCL_DEBUG("[InsTempAllReduceNHRMultiLink] Use Dma Read[%d]", isDmaRead_);

    // 仅在非 DMA Read、非对称内存、rank 数大于 1 时启用首步 tx 跳过 PreCopy 优化
    skipStep0TxPreCopy_ = (!supportSymmetricMemAccess_) && (!isDmaRead_) && (templateRankSize_ > 1);
    step0TxSliceIdxs_.clear();
    if (skipStep0TxPreCopy_) {
        HCCL_INFO("[InsTempAllReduceNHRMultiLink] Skip step0 tx pre-copy enabled");
    }

    if (count_ == 0) {
        HCCL_WARNING("[InsTempAllReduceNHRMultiLink][KernelRun] data count is 0.");
        return HcclResult::HCCL_SUCCESS;
    }

    // 数据切片：向下取整，前N-1个rank各拿sliceSize_，最后rank拿tailSize_
    sliceSize_ = (count_ / templateRankSize_) * dataTypeSize_;
    tailSize_ = count_ * dataTypeSize_ - sliceSize_ * (templateRankSize_ - 1);

    CHK_RET(PrepareDataSplitForMultiChannel(templateResource));
    threadNum_ = GetThreadNum();
    CHK_PRT_RET(
        threadNum_ == 0 || threadNum_ > templateResource.threads.size(),
        HCCL_ERROR(
            "[InsTempAllReduceNHRMultiLink][KernelRun] thread num[%u] is invalid, threads size[%zu], "
            "expected range is [1, %zu].",
            threadNum_, templateResource.threads.size(), templateResource.threads.size()),
        HcclResult::HCCL_E_INTERNAL);

    // 预计算 ReduceScatter 和 AllGather 步骤信息，供后续复用
    CHK_RET(GetReduceScatterStepInfoList(reduceScatterSteps_));
    CHK_RET(GetAllGatherStepInfoList(allGatherSteps_));
    // 收集首步 tx slice 编号，供 PreCopy 跳过和 RunReduceScatter 直发 input 使用
    if (skipStep0TxPreCopy_ && !reduceScatterSteps_.empty()) {
        for (u32 txIdx : reduceScatterSteps_.front().txSliceIdxs) {
            step0TxSliceIdxs_.insert(txIdx);
        }
    }
    // AllGather 最后一步可优化为 Read 模式，远端数据直接读入 output buffer（对称内存路径不支持）
    readLastStepToOutput_ = (!supportSymmetricMemAccess_) && CanReadLastStepToOutput();
    HCCL_DEBUG("[InsTempAllReduceNHRMultiLink] Read last step to output[%d]", readLastStepToOutput_);

    // 前同步：通知子线程开始 PreCopy
    if (threadNum_ > 1) {
        std::vector<ThreadHandle> subThreads(
            templateResource.threads.begin() + 1, templateResource.threads.begin() + threadNum_);
        GetNotifyIdxMainToSub(notifyIdxMainToSub_);
        CHK_RET(PreSyncInterThreads(templateResource.threads[0], subThreads, notifyIdxMainToSub_));
    }
    // 将数据从input拷贝到hcclBuffer上，多 channel 并发（对称内存路径跳过）
    if (!supportSymmetricMemAccess_) {
        for (u32 channelIdx = 0; channelIdx < channelsPerRank_; channelIdx++) {
            CHK_RET(PreCopy(tempAlgParams, templateResource.threads, channelIdx));
        }
    }
    // 单 rank：all-reduce 退化为 input→output 的直接拷贝，跳过通信步骤
    if (templateRankSize_ <= 1) {
        for (u32 channelIdx = 0; channelIdx < channelsPerRank_; channelIdx++) {
            CHK_RET(PostCopy(tempAlgParams, templateResource.threads, channelIdx));
        }
        if (threadNum_ > 1) {
            std::vector<ThreadHandle> subThreads(
                templateResource.threads.begin() + 1, templateResource.threads.begin() + threadNum_);
            GetNotifyIdxSubToMain(notifyIdxSubToMain_);
            CHK_RET(PostSyncInterThreads(templateResource.threads[0], subThreads, notifyIdxSubToMain_));
        }
        return HcclResult::HCCL_SUCCESS;
    }
    for (u32 channelIdx = 0; channelIdx < channelsPerRank_; channelIdx++) {
        // TwoShot算法，第一步ReduceScatter
        CHK_RET(RunReduceScatter(tempAlgParams, templateResource.channels, templateResource.threads, channelIdx));
    }
    // 对称内存路径：RS 完成后需等待所有线程完成归约，再拷贝 input[mySlice] 到 output[mySlice]
    if (supportSymmetricMemAccess_ && threadNum_ > 1) {
        std::vector<ThreadHandle> subThreads(
            templateResource.threads.begin() + 1, templateResource.threads.begin() + threadNum_);
        GetNotifyIdxSubToMain(notifyIdxSubToMain_);
        CHK_RET(PostSyncInterThreads(templateResource.threads[0], subThreads, notifyIdxSubToMain_));
    }
    if (supportSymmetricMemAccess_) {
        u64 mySliceSize = (myRankIdx_ == templateRankSize_ - 1) ? tailSize_ : sliceSize_;
        u64 mySliceOffset = myRankIdx_ * sliceSize_;
        DataSlice copySrcSlice(
            tempAlgParams.buffInfo.inputPtr, tempAlgParams.buffInfo.inBuffBaseOff + mySliceOffset, mySliceSize,
            mySliceSize / dataTypeSize_);
        DataSlice copyDstSlice(
            tempAlgParams.buffInfo.outputPtr, tempAlgParams.buffInfo.outBuffBaseOff + mySliceOffset, mySliceSize,
            mySliceSize / dataTypeSize_);
        CHK_RET(LocalCopy(templateResource.threads[0], copySrcSlice, copyDstSlice));
    }
    if (supportSymmetricMemAccess_ && threadNum_ > 1) {
        std::vector<ThreadHandle> subThreads(
            templateResource.threads.begin() + 1, templateResource.threads.begin() + threadNum_);
        GetNotifyIdxMainToSub(notifyIdxMainToSub_);
        CHK_RET(PreSyncInterThreads(templateResource.threads[0], subThreads, notifyIdxMainToSub_));
    }
    for (u32 channelIdx = 0; channelIdx < channelsPerRank_; channelIdx++) {
        // TwoShot算法，第二步AllGather
        CHK_RET(RunAllGather(tempAlgParams, templateResource.channels, templateResource.threads, channelIdx));
    }
    // 将数据从hcclBuffer上拷贝到output上，多 channel 并发（对称内存路径跳过）
    if (!supportSymmetricMemAccess_) {
        for (u32 channelIdx = 0; channelIdx < channelsPerRank_; channelIdx++) {
            CHK_RET(PostCopy(tempAlgParams, templateResource.threads, channelIdx));
        }
    }
    // 后同步：等待所有 channel 的 PreCopy/通信/PostCopy 完成后通知主线程
    if (threadNum_ > 1) {
        std::vector<ThreadHandle> subThreads(
            templateResource.threads.begin() + 1, templateResource.threads.begin() + threadNum_);
        GetNotifyIdxSubToMain(notifyIdxSubToMain_);
        CHK_RET(PostSyncInterThreads(templateResource.threads[0], subThreads, notifyIdxSubToMain_));
    }

    HCCL_INFO("[InsTempAllReduceNHRMultiLink] KernelRun finished.");

    return HcclResult::HCCL_SUCCESS;
}

HcclResult InsTempAllReduceNHRMultiLink::PreCopy(
    const TemplateDataParams& tempAlgParams, const std::vector<ThreadHandle>& threads, u32 channelIdx) const
{
    HCCL_INFO("[InsTempAllReduceNHRMultiLink] PreCopy data from input to hccl buffer, channelIdx[%u]", channelIdx);

    void* localInBuffPtr = tempAlgParams.buffInfo.inputPtr;
    void* localHcclBuffPtr = tempAlgParams.buffInfo.hcclBuff.addr;
    u64 inBuffBaseOffset = tempAlgParams.buffInfo.inBuffBaseOff;
    u64 hcclBuffBaseOffset = tempAlgParams.buffInfo.hcclBuffBaseOff;

    // templateRankSize_ == 1 时无 ReduceScatter 步骤，跳过 PreCopy，
    // PostCopy 直接从 input 拷贝到 output，避免 input→cclBuff→output 的冗余搬运
    if (reduceScatterSteps_.empty()) {
        return HcclResult::HCCL_SUCCESS;
    }

    // 如果 input 与 cclBuff 基地址相同且 base 偏移相同（物理同一块内存），跳过整个 PreCopy
    if (localInBuffPtr == localHcclBuffPtr && inBuffBaseOffset == hcclBuffBaseOffset) {
        HCCL_INFO("[InsTempAllReduceNHRMultiLink] PreCopy skip because input is scratch");
        return HcclResult::HCCL_SUCCESS;
    }

    // ReduceScatter 第一步 txSliceIdxs 中的 slice 将通过 WriteReduce 直接从 input 写入远端 cclBuff，
    // 无需 pre-copy 到本地 cclBuff；其余 slice 需要拷贝到本地 cclBuff，供后续步骤使用
    // 仅在 skipStep0TxPreCopy_ 启用时跳过（DMA Read 路径下远端从 cclBuff 读取，必须 pre-copy）
    for (u32 rankIdx = 0; rankIdx < templateRankSize_; ++rankIdx) {
        if (skipStep0TxPreCopy_ && step0TxSliceIdxs_.count(rankIdx) > 0) {
            continue;
        }
        u64 txSz = (rankIdx == templateRankSize_ - 1) ? dataSplitTail_[channelIdx] : dataSplit_[channelIdx];
        u64 txOff = (rankIdx == templateRankSize_ - 1) ? dataOffsetTail_[channelIdx] : dataOffset_[channelIdx];
        u64 inOff = inBuffBaseOffset + rankIdx * sliceSize_ + txOff;
        u64 scOff = hcclBuffBaseOffset + rankIdx * sliceSize_ + txOff;
        DataSlice copySrcSlice(localInBuffPtr, inOff, txSz, txSz / dataTypeSize_);
        DataSlice copyDstSlice(localHcclBuffPtr, scOff, txSz, txSz / dataTypeSize_);
        CHK_RET(LocalCopy(threads.at(channelIdx), copySrcSlice, copyDstSlice));
    }

    return HcclResult::HCCL_SUCCESS;
}

HcclResult InsTempAllReduceNHRMultiLink::RunReduceScatter(
    const TemplateDataParams& tempAlgParams, const std::map<u32, std::vector<ChannelInfo>>& channels,
    const std::vector<ThreadHandle>& threads, u32 channelIdx)
{
    void* localHcclBuffPtr =
        supportSymmetricMemAccess_ ? tempAlgParams.buffInfo.inputPtr : tempAlgParams.buffInfo.hcclBuff.addr;
    void* localInBuffPtr = tempAlgParams.buffInfo.inputPtr;
    u64 hcclBuffBaseOffset =
        supportSymmetricMemAccess_ ? tempAlgParams.buffInfo.inBuffBaseOff : tempAlgParams.buffInfo.hcclBuffBaseOff;
    u64 inBuffBaseOffset = tempAlgParams.buffInfo.inBuffBaseOff;

    for (u32 stepIdx = 0; stepIdx < reduceScatterSteps_.size(); ++stepIdx) {
        auto& stepInfo = reduceScatterSteps_[stepIdx];
        const bool isFirstStep = (stepIdx == 0);

        CHK_PRT_RET(
            channels.count(rankList_.at(stepInfo.fromRank)) == 0,
            HCCL_ERROR(
                "[InsTempAllReduceNHRMultiLink][RunReduceScatter] remoteRank[%u] is not in channels.",
                rankList_.at(stepInfo.fromRank)),
            HcclResult::HCCL_E_INTERNAL);
        CHK_PRT_RET(
            channels.count(rankList_.at(stepInfo.toRank)) == 0,
            HCCL_ERROR(
                "[InsTempAllReduceNHRMultiLink][RunReduceScatter] remoteRank[%u] is not in channels.",
                rankList_.at(stepInfo.toRank)),
            HcclResult::HCCL_E_INTERNAL);

        const ChannelInfo& recvChannel = channels.at(rankList_.at(stepInfo.fromRank)).at(channelIdx);
        const ChannelInfo& sendChannel = channels.at(rankList_.at(stepInfo.toRank)).at(channelIdx);
        std::vector<DataSlice> recvSrcSlicesList;
        std::vector<DataSlice> sendSrcSlicesList;
        std::vector<DataSlice> recvDstSlicesList;
        std::vector<DataSlice> sendDstSlicesList;

        void* sendRemoteHcclBuffPtr =
            supportSymmetricMemAccess_ ? sendChannel.remoteInputGraphMode.addr : sendChannel.remoteCclMem.addr;
        void* recvRemoteHcclBuffPtr =
            supportSymmetricMemAccess_ ? recvChannel.remoteInputGraphMode.addr : recvChannel.remoteCclMem.addr;
        // 第一步 tx 从 input 直接 WriteReduce 到远端 cclBuff；后续步骤从本地 cclBuff 发送
        // 对称内存路径下 localHcclBuffPtr 已指向 input，无需区分首步
        // DMA Read 路径下 skipStep0TxPreCopy_ 为 false，首步从 cclBuff 发送
        void* sendSrcPtr = (skipStep0TxPreCopy_ && isFirstStep) ? localInBuffPtr : localHcclBuffPtr;
        u64 sendSrcBaseOffset = (skipStep0TxPreCopy_ && isFirstStep) ? inBuffBaseOffset : hcclBuffBaseOffset;

        // 在 nhrInBuffType_ 上进行 ReduceScatter 操作
        for (u32 idx = 0; idx < stepInfo.nSlices; ++idx) {
            u32 txIdx = stepInfo.txSliceIdxs.at(idx);
            u32 rxIdx = stepInfo.rxSliceIdxs.at(idx);
            u64 txOff = (txIdx == templateRankSize_ - 1) ? dataOffsetTail_[channelIdx] : dataOffset_[channelIdx];
            u64 txSz = (txIdx == templateRankSize_ - 1) ? dataSplitTail_[channelIdx] : dataSplit_[channelIdx];
            u64 rxOff = (rxIdx == templateRankSize_ - 1) ? dataOffsetTail_[channelIdx] : dataOffset_[channelIdx];
            u64 rxSz = (rxIdx == templateRankSize_ - 1) ? dataSplitTail_[channelIdx] : dataSplit_[channelIdx];
            sendSrcSlicesList.emplace_back(
                sendSrcPtr, sendSrcBaseOffset + txIdx * sliceSize_ + txOff, txSz, txSz / dataTypeSize_);
            sendDstSlicesList.emplace_back(
                sendRemoteHcclBuffPtr, hcclBuffBaseOffset + txIdx * sliceSize_ + txOff, txSz, txSz / dataTypeSize_);
            recvSrcSlicesList.emplace_back(
                recvRemoteHcclBuffPtr, hcclBuffBaseOffset + rxIdx * sliceSize_ + rxOff, rxSz, rxSz / dataTypeSize_);
            recvDstSlicesList.emplace_back(
                localHcclBuffPtr, hcclBuffBaseOffset + rxIdx * sliceSize_ + rxOff, rxSz, rxSz / dataTypeSize_);
        }
        SendRecvReduceInfo sendRecvReduceInfo{
            {sendChannel, recvChannel},
            {{sendSrcSlicesList, sendDstSlicesList}, {recvSrcSlicesList, recvDstSlicesList}},
            dataType_,
            reduceOp_};

        if (isDmaRead_) {
            const HcclResult readReduceRet = SendRecvReadReduce(sendRecvReduceInfo, threads.at(channelIdx));
            CHK_PRT_RET(
                readReduceRet != HcclResult::HCCL_SUCCESS,
                HCCL_ERROR(
                    "[InsTempAllReduceNHRMultiLink][RunReduceScatter] SendRecvReadReduce failed, ret[%d], "
                    "channelIdx[%u], fromRank[%u], toRank[%u].",
                    static_cast<int>(readReduceRet), channelIdx, stepInfo.fromRank, stepInfo.toRank),
                HcclResult::HCCL_E_INTERNAL);
        } else {
            // 对称内存路径统一推模式：tx 源为本端 input 中的部分和，目标为对端 input 对称窗口，
            // 切片构造在上方已按 supportSymmetricMemAccess_ 就绪
            const HcclResult writeReduceRet =
                SendRecvBatchWriteReduce(sendRecvReduceInfo, threads.at(channelIdx), true);
            CHK_PRT_RET(
                writeReduceRet != HcclResult::HCCL_SUCCESS,
                HCCL_ERROR(
                    "[InsTempAllReduceNHRMultiLink][RunReduceScatter] SendRecvBatchWriteReduce failed, ret[%d], "
                    "channelIdx[%u], fromRank[%u], toRank[%u].",
                    static_cast<int>(writeReduceRet), channelIdx, stepInfo.fromRank, stepInfo.toRank),
                HcclResult::HCCL_E_INTERNAL);
        }
    }

    return HcclResult::HCCL_SUCCESS;
}

HcclResult InsTempAllReduceNHRMultiLink::RunAllGather(
    const TemplateDataParams& tempAlgParams, const std::map<u32, std::vector<ChannelInfo>>& channels,
    const std::vector<ThreadHandle>& threads, u32 channelIdx)
{
    void* localHcclBuffPtr =
        supportSymmetricMemAccess_ ? tempAlgParams.buffInfo.outputPtr : tempAlgParams.buffInfo.hcclBuff.addr;
    u64 hcclBuffBaseOffset =
        supportSymmetricMemAccess_ ? tempAlgParams.buffInfo.outBuffBaseOff : tempAlgParams.buffInfo.hcclBuffBaseOff;

    lastStepReadSliceIdxs_.clear();

    for (u32 stepIdx = 0; stepIdx < allGatherSteps_.size(); ++stepIdx) {
        auto& stepInfo = allGatherSteps_[stepIdx];
        const bool isLastStep = (stepIdx == allGatherSteps_.size() - 1);
        // Read 优化：AllGather 最后一步远端数据直接读入 output buffer，跳过中间 cclBuff 中转
        if (readLastStepToOutput_ && isLastStep) {
            CHK_RET(RunLastStepReadToOutput(tempAlgParams, channels, threads, channelIdx));
            return HcclResult::HCCL_SUCCESS;
        }

        CHK_PRT_RET(
            channels.count(rankList_.at(stepInfo.fromRank)) == 0,
            HCCL_ERROR(
                "[InsTempAllReduceNHRMultiLink][RunAllGather] remoteRank[%u] is not in channels.",
                rankList_.at(stepInfo.fromRank)),
            HcclResult::HCCL_E_INTERNAL);
        CHK_PRT_RET(
            channels.count(rankList_.at(stepInfo.toRank)) == 0,
            HCCL_ERROR(
                "[InsTempAllReduceNHRMultiLink][RunAllGather] remoteRank[%u] is not in channels.",
                rankList_.at(stepInfo.toRank)),
            HcclResult::HCCL_E_INTERNAL);

        const ChannelInfo& recvChannel = channels.at(rankList_.at(stepInfo.fromRank)).at(channelIdx);
        const ChannelInfo& sendChannel = channels.at(rankList_.at(stepInfo.toRank)).at(channelIdx);
        std::vector<DataSlice> sendSrcSlicesList;
        std::vector<DataSlice> sendDstSlicesList;
        std::vector<DataSlice> recvSrcSlicesList;
        std::vector<DataSlice> recvDstSlicesList;

        void* sendRemoteHcclBuffPtr =
            supportSymmetricMemAccess_ ? sendChannel.remoteOutputGraphMode.addr : sendChannel.remoteCclMem.addr;
        void* recvRemoteHcclBuffPtr =
            supportSymmetricMemAccess_ ? recvChannel.remoteOutputGraphMode.addr : recvChannel.remoteCclMem.addr;

        for (u32 idx = 0; idx < stepInfo.nSlices; ++idx) {
            u32 txIdx = stepInfo.txSliceIdxs.at(idx);
            u32 rxIdx = stepInfo.rxSliceIdxs.at(idx);
            u64 txOff = (txIdx == templateRankSize_ - 1) ? dataOffsetTail_[channelIdx] : dataOffset_[channelIdx];
            u64 txSz = (txIdx == templateRankSize_ - 1) ? dataSplitTail_[channelIdx] : dataSplit_[channelIdx];
            u64 rxOff = (rxIdx == templateRankSize_ - 1) ? dataOffsetTail_[channelIdx] : dataOffset_[channelIdx];
            u64 rxSz = (rxIdx == templateRankSize_ - 1) ? dataSplitTail_[channelIdx] : dataSplit_[channelIdx];
            sendSrcSlicesList.emplace_back(
                localHcclBuffPtr, hcclBuffBaseOffset + txIdx * sliceSize_ + txOff, txSz, txSz / dataTypeSize_);
            sendDstSlicesList.emplace_back(
                sendRemoteHcclBuffPtr, hcclBuffBaseOffset + txIdx * sliceSize_ + txOff, txSz, txSz / dataTypeSize_);
            recvSrcSlicesList.emplace_back(
                recvRemoteHcclBuffPtr, hcclBuffBaseOffset + rxIdx * sliceSize_ + rxOff, rxSz, rxSz / dataTypeSize_);
            recvDstSlicesList.emplace_back(
                localHcclBuffPtr, hcclBuffBaseOffset + rxIdx * sliceSize_ + rxOff, rxSz, rxSz / dataTypeSize_);
        }
        SendRecvInfo sendRecvInfo{
            {sendChannel, recvChannel},
            {{sendSrcSlicesList, sendDstSlicesList}, {recvSrcSlicesList, recvDstSlicesList}}};

        if (supportSymmetricMemAccess_) {
            const HcclResult batchReadRet = SendRecvBatchRead(sendRecvInfo, threads.at(channelIdx));
            CHK_PRT_RET(
                batchReadRet != HcclResult::HCCL_SUCCESS,
                HCCL_ERROR(
                    "[InsTempAllReduceNHRMultiLink][RunAllGather] SendRecvBatchRead failed, ret[%d], "
                    "channelIdx[%u], fromRank[%u], toRank[%u].",
                    static_cast<int>(batchReadRet), channelIdx, stepInfo.fromRank, stepInfo.toRank),
                HcclResult::HCCL_E_INTERNAL);
        } else if (isDmaRead_) {
            const HcclResult readRet = SendRecvRead(sendRecvInfo, threads.at(channelIdx));
            CHK_PRT_RET(
                readRet != HcclResult::HCCL_SUCCESS,
                HCCL_ERROR(
                    "[InsTempAllReduceNHRMultiLink][RunAllGather] SendRecvRead failed, ret[%d], channelIdx[%u], "
                    "fromRank[%u], toRank[%u].",
                    static_cast<int>(readRet), channelIdx, stepInfo.fromRank, stepInfo.toRank),
                HcclResult::HCCL_E_INTERNAL);
        } else {
            const HcclResult batchWriteRet = SendRecvBatchWrite(sendRecvInfo, threads.at(channelIdx));
            CHK_PRT_RET(
                batchWriteRet != HcclResult::HCCL_SUCCESS,
                HCCL_ERROR(
                    "[InsTempAllReduceNHRMultiLink][RunAllGather] SendRecvBatchWrite failed, ret[%d], "
                    "channelIdx[%u], fromRank[%u], toRank[%u].",
                    static_cast<int>(batchWriteRet), channelIdx, stepInfo.fromRank, stepInfo.toRank),
                HcclResult::HCCL_E_INTERNAL);
        }
    }

    return HcclResult::HCCL_SUCCESS;
}

bool InsTempAllReduceNHRMultiLink::CanReadLastStepToOutput() const
{
    // 仅在非 DMA Read 路径、output 与 cclBuff 不物理重叠时才能启用 Read 优化
    bool outputIsScratch = tempAlgParams_.buffInfo.outputPtr == tempAlgParams_.buffInfo.hcclBuff.addr &&
                           tempAlgParams_.buffInfo.outBuffBaseOff == tempAlgParams_.buffInfo.hcclBuffBaseOff;
    return !isDmaRead_ && tempAlgParams_.buffInfo.outBuffType == BufferType::OUTPUT && !outputIsScratch;
}

bool InsTempAllReduceNHRMultiLink::IsLastStepReadSlice(u32 algRank) const
{
    return lastStepReadSliceIdxs_.count(algRank) > 0;
}

HcclResult InsTempAllReduceNHRMultiLink::RunLastStepReadToOutput(
    const TemplateDataParams& tempAlgParams, const std::map<u32, std::vector<ChannelInfo>>& channels,
    const std::vector<ThreadHandle>& threads, u32 channelIdx)
{
    void* localOutBuffPtr = tempAlgParams.buffInfo.outputPtr;
    u64 hcclBuffBaseOffset = tempAlgParams.buffInfo.hcclBuffBaseOff;
    u64 outBuffBaseOffset = tempAlgParams.buffInfo.outBuffBaseOff;

    auto& lastStepInfo = allGatherSteps_.back();
    CHK_PRT_RET(
        channels.count(rankList_.at(lastStepInfo.fromRank)) == 0,
        HCCL_ERROR(
            "[InsTempAllReduceNHRMultiLink][RunLastStepReadToOutput] remoteRank[%u] is not in channels.",
            rankList_.at(lastStepInfo.fromRank)),
        HcclResult::HCCL_E_INTERNAL);
    CHK_PRT_RET(
        channels.count(rankList_.at(lastStepInfo.toRank)) == 0,
        HCCL_ERROR(
            "[InsTempAllReduceNHRMultiLink][RunLastStepReadToOutput] remoteRank[%u] is not in channels.",
            rankList_.at(lastStepInfo.toRank)),
        HcclResult::HCCL_E_INTERNAL);

    const ChannelInfo& recvChannel = channels.at(rankList_.at(lastStepInfo.fromRank)).at(channelIdx);
    const ChannelInfo& sendChannel = channels.at(rankList_.at(lastStepInfo.toRank)).at(channelIdx);

    // 对端在其自身的最后一步通过 Read 直接从本 rank 的 cclBuff 拉取这些切片，本 rank 无需发送；
    // sendChannel 仅用于 ACK/DATA_SIGNAL 同步
    std::vector<DataSlice> rxSrcSlicesList;
    std::vector<DataSlice> rxDstSlicesList;
    void* recvRemoteHcclBuffPtr = recvChannel.remoteCclMem.addr;

    for (u32 idx = 0; idx < lastStepInfo.nSlices; ++idx) {
        u32 rxIdx = lastStepInfo.rxSliceIdxs.at(idx);
        u64 rxOff = (rxIdx == templateRankSize_ - 1) ? dataOffsetTail_[channelIdx] : dataOffset_[channelIdx];
        u64 rxSz = (rxIdx == templateRankSize_ - 1) ? dataSplitTail_[channelIdx] : dataSplit_[channelIdx];
        u64 rxScratchOff = hcclBuffBaseOffset + rxIdx * sliceSize_ + rxOff;
        u64 rxOutputOff = outBuffBaseOffset + rxIdx * sliceSize_ + rxOff;

        rxSrcSlicesList.emplace_back(recvRemoteHcclBuffPtr, rxScratchOff, rxSz, rxSz / dataTypeSize_);
        rxDstSlicesList.emplace_back(localOutBuffPtr, rxOutputOff, rxSz, rxSz / dataTypeSize_);
        lastStepReadSliceIdxs_.insert(rxIdx);
    }

    // 最后一步使用 Read 模式：远端数据直接读入 output buffer，本 rank 无需发送数据
    const std::vector<DataSlice> emptySlices;
    TxRxSlicesList readSlicesList({emptySlices, emptySlices}, {rxSrcSlicesList, rxDstSlicesList});
    TxRxChannels sendRecvChannels(sendChannel, recvChannel);
    SendRecvInfo readInfo(sendRecvChannels, readSlicesList);

    const HcclResult batchReadRet = SendRecvBatchRead(readInfo, threads.at(channelIdx));
    CHK_PRT_RET(
        batchReadRet != HcclResult::HCCL_SUCCESS,
        HCCL_ERROR(
            "[InsTempAllReduceNHRMultiLink][RunLastStepReadToOutput] SendRecvBatchRead failed, ret[%d], "
            "channelIdx[%u], fromRank[%u], toRank[%u].",
            static_cast<int>(batchReadRet), channelIdx, lastStepInfo.fromRank, lastStepInfo.toRank),
        HcclResult::HCCL_E_INTERNAL);

    return HcclResult::HCCL_SUCCESS;
}

HcclResult InsTempAllReduceNHRMultiLink::PostCopy(
    const TemplateDataParams& tempAlgParams, const std::vector<ThreadHandle>& threads, u32 channelIdx) const
{
    HCCL_INFO(
        "[InsTempAllReduceNHRMultiLink][PostCopy] Opbase copy from scratchBuffer to userOut, channelIdx[%u]",
        channelIdx);

    void* localHcclBuffPtr = tempAlgParams.buffInfo.hcclBuff.addr;
    void* localOutBuffPtr = tempAlgParams.buffInfo.outputPtr;
    void* localInBuffPtr = tempAlgParams.buffInfo.inputPtr;
    u64 hcclBuffBaseOffset = tempAlgParams.buffInfo.hcclBuffBaseOff;
    u64 outBuffBaseOffset = tempAlgParams.buffInfo.outBuffBaseOff;
    u64 inBuffBaseOffset = tempAlgParams.buffInfo.inBuffBaseOff;

    // templateRankSize_ == 1 时无通信步骤，PreCopy 已跳过，直接从 input 拷贝到 output
    // 数据未分片，只需 channelIdx==0 拷贝一次
    // 注意：此分支必须在 output==cclBuff 跳过判断之前，因为单 rank 场景下数据在 input 而非 cclBuff
    if (reduceScatterSteps_.empty()) {
        if (channelIdx != 0) {
            return HcclResult::HCCL_SUCCESS;
        }
        DataSlice copySrcSlice(localInBuffPtr, inBuffBaseOffset, processSize_, count_);
        DataSlice copyDstSlice(localOutBuffPtr, outBuffBaseOffset, processSize_, count_);
        CHK_RET(LocalCopy(threads.at(channelIdx), copySrcSlice, copyDstSlice));
        return HcclResult::HCCL_SUCCESS;
    }

    // output 与 cclBuff 基地址相同且 base 偏移相同（物理同一块内存的同一区域）时无需拷贝
    // 仅判地址不够：parallel executor 中 outputPtr==cclMem.addr 但 outBuffBaseOff != hcclBuffBaseOff
    // 仅多 rank 路径生效：单 rank 路径数据在 input，必须走 input→output 拷贝
    if (localOutBuffPtr == localHcclBuffPtr && outBuffBaseOffset == hcclBuffBaseOffset) {
        HCCL_INFO("[InsTempAllReduceNHRMultiLink] PostCopy skip because output is scratch");
        return HcclResult::HCCL_SUCCESS;
    }

    // 按 channel 分片将 cclBuff → output
    // readLastStepToOutput_ 启用时，最后一步已直接读入 output 的切片跳过拷贝
    // lastStepReadSliceIdxs_ 为 std::set，IsLastStepReadSlice 为 O(logN) 查找
    for (u32 algRank = 0; algRank < templateRankSize_; ++algRank) {
        if (readLastStepToOutput_ && IsLastStepReadSlice(algRank)) {
            continue;
        }
        u64 rxSz = (algRank == templateRankSize_ - 1) ? dataSplitTail_[channelIdx] : dataSplit_[channelIdx];
        u64 rxOff = (algRank == templateRankSize_ - 1) ? dataOffsetTail_[channelIdx] : dataOffset_[channelIdx];
        u64 scratchOff = hcclBuffBaseOffset + algRank * sliceSize_ + rxOff;
        u64 outOff = outBuffBaseOffset + algRank * sliceSize_ + rxOff;
        DataSlice srcSlice(localHcclBuffPtr, scratchOff, rxSz, rxSz / dataTypeSize_);
        DataSlice dstSlice(localOutBuffPtr, outOff, rxSz, rxSz / dataTypeSize_);
        CHK_RET(LocalCopy(threads.at(channelIdx), srcSlice, dstSlice));
    }
    return HcclResult::HCCL_SUCCESS;
}

// 计算ReduceScatter每轮收发的对端以及slice编号
HcclResult InsTempAllReduceNHRMultiLink::GetReduceScatterStepInfoList(
    std::vector<NHRMultiLinkStepInfo>& stepInfoList) const
{
    stepInfoList.clear();

    u32 nSteps = GetNHRStepNum();
    stepInfoList.resize(nSteps);

    for (u32 step = 0; step < nSteps; step++) {
        // 计算通信对象
        u32 deltaRank = 1U << step;
        u32 sendToIdx = (myRankIdx_ + templateRankSize_ - deltaRank) % templateRankSize_;
        u32 recvFromIdx = (myRankIdx_ + deltaRank) % templateRankSize_;

        // 数据份数和数据编号增量
        u32 nSlices = (templateRankSize_ - 1 + (1U << step)) / (1U << (step + 1));
        u32 deltaSliceIndex = 1U << (step + 1);
        u32 txSliceIdx = sendToIdx;
        u32 rxSliceIdx = myRankIdx_;

        NHRMultiLinkStepInfo& currStepInfo = stepInfoList[step];
        currStepInfo.step = step;
        currStepInfo.myRank = myRankIdx_;
        currStepInfo.nSlices = nSlices;
        currStepInfo.toRank = sendToIdx;
        currStepInfo.fromRank = recvFromIdx;

        // 计算本rank在每轮收/发中的slice编号
        currStepInfo.txSliceIdxs.reserve(nSlices);
        currStepInfo.rxSliceIdxs.reserve(nSlices);
        for (u32 i = 0; i < nSlices; i++) {
            currStepInfo.txSliceIdxs.push_back(txSliceIdx);
            currStepInfo.rxSliceIdxs.push_back(rxSliceIdx);
            HCCL_DEBUG(
                "[InsTempAllReduceNHRMultiLink][GetReduceScatterStepInfoList] i[%u] txSliceIdx[%u] rxSliceIdx[%u]", i,
                txSliceIdx, rxSliceIdx);
            txSliceIdx = (txSliceIdx + templateRankSize_ - deltaSliceIndex) % templateRankSize_;
            rxSliceIdx = (rxSliceIdx + templateRankSize_ - deltaSliceIndex) % templateRankSize_;
        }
    }
    return HcclResult::HCCL_SUCCESS;
}

// 计算AllGather每轮收发的对端以及slice编号
HcclResult InsTempAllReduceNHRMultiLink::GetAllGatherStepInfoList(std::vector<NHRMultiLinkStepInfo>& stepInfoList) const
{
    stepInfoList.clear();

    u32 nSteps = GetNHRStepNum();
    stepInfoList.resize(nSteps);
    for (u32 step = 0; step < nSteps; step++) {
        // 计算通信对象
        u32 deltaRank = 1U << (nSteps - 1 - step);
        u32 sendToIdx = (myRankIdx_ + deltaRank) % templateRankSize_;
        u32 recvFromIdx = (myRankIdx_ + templateRankSize_ - deltaRank) % templateRankSize_;

        // 数据份数和数据编号增量
        u32 nSlices = (templateRankSize_ - 1 + (1U << (nSteps - 1 - step))) / (1U << (nSteps - step));
        u32 deltaSliceIndex = 1U << (nSteps - step);
        u32 txSliceIdx = myRankIdx_;
        u32 rxSliceIdx = (myRankIdx_ + templateRankSize_ - deltaRank) % templateRankSize_;

        NHRMultiLinkStepInfo& currStepInfo = stepInfoList[step];
        currStepInfo.step = step;
        currStepInfo.toRank = sendToIdx;
        currStepInfo.fromRank = recvFromIdx;
        currStepInfo.myRank = myRankIdx_;
        currStepInfo.nSlices = nSlices;

        // 计算本rank在每轮收/发中的slice编号
        currStepInfo.txSliceIdxs.reserve(nSlices);
        currStepInfo.rxSliceIdxs.reserve(nSlices);
        for (u32 i = 0; i < nSlices; i++) {
            currStepInfo.txSliceIdxs.push_back(txSliceIdx);
            currStepInfo.rxSliceIdxs.push_back(rxSliceIdx);
            HCCL_DEBUG(
                "[InsTempAllReduceNHRMultiLink][GetAllGatherStepInfoList] i[%u] txSliceIdx[%u] rxSliceIdx[%u]", i,
                txSliceIdx, rxSliceIdx);
            txSliceIdx = (txSliceIdx + templateRankSize_ - deltaSliceIndex) % templateRankSize_;
            rxSliceIdx = (rxSliceIdx + templateRankSize_ - deltaSliceIndex) % templateRankSize_;
        }
    }
    return HcclResult::HCCL_SUCCESS;
}

u32 InsTempAllReduceNHRMultiLink::GetNHRStepNum() const
{
    u32 nSteps = 0;
    for (u32 tmp = templateRankSize_ - 1; tmp != 0; tmp >>= 1, nSteps++) {
    }
    HCCL_DEBUG("[InsTempAllReduceNHRMultiLink][GetNHRStepNum] rankSize[%u] nSteps[%u]", templateRankSize_, nSteps);

    return nSteps;
}

} // namespace mc2_ops_hccl
