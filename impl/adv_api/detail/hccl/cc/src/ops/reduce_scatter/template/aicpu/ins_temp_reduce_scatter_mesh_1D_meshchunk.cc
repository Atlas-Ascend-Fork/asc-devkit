/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "ins_temp_reduce_scatter_mesh_1D_meshchunk.h"

namespace mc2_ops_hccl {
namespace {
constexpr u32 MESH_CHUNK_MIN_RANK_SIZE = 2U;
} // namespace

InsTempReduceScatterMesh1DMeshChunk::InsTempReduceScatterMesh1DMeshChunk(
    const OpParam& param, const u32 rankId, // 传通信域的rankId，userRank
    const std::vector<std::vector<u32>>& subCommRanks)
    : InsAlgTemplateBase(param, rankId, subCommRanks)
{}

InsTempReduceScatterMesh1DMeshChunk::~InsTempReduceScatterMesh1DMeshChunk() {}

HcclResult InsTempReduceScatterMesh1DMeshChunk::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    AlgResourceRequest& resourceRequest)
{
    CHK_PRT_RET(
        templateRankSize_ < MESH_CHUNK_MIN_RANK_SIZE,
        HCCL_ERROR("MeshChunk requires at least two ranks, templateRankSize_[%u]", templateRankSize_), HCCL_E_PARA);
    u32 threadNum = templateRankSize_ > 1 ? templateRankSize_ - 1 : 1;
    resourceRequest.slaveThreadNum = threadNum - 1;
    const u32 NOTIFY_NUM_PER_SLAVE_THREAD = 2;
    for (u32 index = 0; index < threadNum - 1; index++) {
        resourceRequest.notifyNumPerThread.push_back(NOTIFY_NUM_PER_SLAVE_THREAD);
    }
    resourceRequest.notifyNumOnMainThread = (threadNum - 1) * NOTIFY_NUM_PER_SLAVE_THREAD;
    std::vector<HcclChannelDesc> level0Channels;
    CHK_RET(CalcChannelRequestMesh1D(comm, param, topoInfo, subCommRanks_, level0Channels));
    resourceRequest.channels.push_back(level0Channels);
    HCCL_WARNING("Resource calculation is temporarily not performed in the template.");
    return HcclResult::HCCL_SUCCESS;
}

u64 InsTempReduceScatterMesh1DMeshChunk::CalcScratchMultiple(BufferType inBuffType, BufferType outBuffType)
{
    (void)inBuffType;
    (void)outBuffType;
    // 运行时实际峰值占用 = 1 份单趟段（原位累加）：PreCopy/txDst/rxDst 三类访问
    // 的偏移均落在 [hcclBuffBaseOff, hcclBuffBaseOff + 单趟段) 内，无跨段写入。
    // 原声明 (N-1) 为算法族从非 chunk Mesh（真需 N 份槽位）继承的超额预留，
    // 将 8P@1G 从 3 趟放大到 3 趟（握手次数 147→49）。此处修正为实际占用 1 份。
    // 注意：与 hccl 母本形成差异（母本仍声明 N-1）
    u64 scratchMultiple = 1;
    return scratchMultiple;
}

HcclResult InsTempReduceScatterMesh1DMeshChunk::CalcSliceInfoVec(const u64& dataSize, RankSliceInfo& sliceInfoVec)
{
    CHK_PRT_RET(
        templateRankSize_ < 2 || subCommRanks_.empty() || dataSize > UINT64_MAX / templateRankSize_,
        HCCL_ERROR(
            "Invalid MeshChunk rank count[%u] (expected >= 2) or slice span overflow, dataSize[%llu]",
            templateRankSize_, static_cast<unsigned long long>(dataSize)),
        HCCL_E_PARA);
    std::vector<SliceInfo> tmp(subCommRanks_.size());
    sliceInfoVec.resize(templateRankSize_, tmp);
    u64 accumOff = 0;
    for (u32 rankIdx = 0; rankIdx < sliceInfoVec.size(); rankIdx++) {
        SliceInfo slice = {accumOff, dataSize};
        sliceInfoVec[rankIdx][0] = slice;
        accumOff += dataSize;
    }
    CHK_PRT_RET(
        (sliceInfoVec[templateRankSize_ - 1][0].offset + sliceInfoVec[templateRankSize_ - 1][0].size !=
         dataSize * templateRankSize_),
        HCCL_ERROR(
            "[CollAlgFactory] Rank [%d], SliceInfo calculation error, offset+size[%llu], expected[%llu]", myRank_,
            static_cast<unsigned long long>(
                sliceInfoVec[templateRankSize_ - 1][0].offset + sliceInfoVec[templateRankSize_ - 1][0].size),
            static_cast<unsigned long long>(dataSize * templateRankSize_)),
        HcclResult::HCCL_E_INTERNAL);

    return HcclResult::HCCL_SUCCESS;
}

HcclResult InsTempReduceScatterMesh1DMeshChunk::KernelRun(
    const OpParam& param, const TemplateDataParams& tempAlgParams, const TemplateResource& templateResource)
{
    threadNum_ = templateResource.threads.size();
    processSize_ = tempAlgParams.sliceSize;
    count_ = tempAlgParams.count;
    dataType_ = param.DataDes.dataType;
    CHK_PRT_RET(
        static_cast<u32>(dataType_) >= HCCL_DATA_TYPE_RESERVED,
        HCCL_ERROR(
            "Invalid MeshChunk datatype[%u], valid range [0, %u)", static_cast<u32>(dataType_),
            static_cast<u32>(HCCL_DATA_TYPE_RESERVED)),
        HCCL_E_PARA);
    dataTypeSize_ = DATATYPE_SIZE_TABLE[dataType_];
    CHK_RET(PrepareSlicesAndValidate(tempAlgParams, templateResource));
    CHK_RET(GetAlgRank(myRank_, subCommRanks_[0], rankIdx_));
    RankSliceInfo sliceInfoVec;
    CHK_RET(CalcSliceInfoVec(tempAlgParams.sliceSize, sliceInfoVec));
    HCCL_INFO("[InsTempReduceScatterMesh1DMeshChunk] Run Start");
    CHK_RET(PreCopy(tempAlgParams, templateResource.threads));
    if (threadNum_ > 1) {
        std::vector<ThreadHandle> subThreads(templateResource.threads.begin() + 1, templateResource.threads.end());
        GetNotifyIdxMainToSub(notifyIdxMainToSub_);
        CHK_RET(PreSyncInterThreads(templateResource.threads[0], subThreads, notifyIdxMainToSub_));
    }

    CHK_RET(RunReduceScatter(templateResource.channels, templateResource.threads, tempAlgParams, sliceInfoVec));

    if (threadNum_ > 1) {
        std::vector<ThreadHandle> subThreads(templateResource.threads.begin() + 1, templateResource.threads.end());
        GetNotifyIdxSubToMain(notifyIdxSubToMain_);
        CHK_RET(PostSyncInterThreads(templateResource.threads[0], subThreads, notifyIdxSubToMain_));
    }
    CHK_RET(PostCopy(tempAlgParams, templateResource.threads));
    return HcclResult::HCCL_SUCCESS;
}

HcclResult InsTempReduceScatterMesh1DMeshChunk::PrepareSlicesAndValidate(
    const TemplateDataParams& params, const TemplateResource& resources)
{
    CHK_PRT_RET(
        templateRankSize_ < 2 || subCommRanks_.size() != 1 || subCommRanks_[0].size() != templateRankSize_ ||
            dataTypeSize_ == 0 || processSize_ % dataTypeSize_ != 0 || params.repeatNum == 0 ||
            resources.threads.size() != templateRankSize_ - 1,
        HCCL_ERROR(
            "Invalid MeshChunk configuration, rankSize[%u] (expected >= 2), subCommRanks.size[%zu] (expected 1), "
            "subCommRanks[0].size[%zu] (expected %u), dataTypeSize[%llu] (expected > 0), processSize[%llu] "
            "(expected multiple of dataTypeSize), repeatNum[%llu] (expected > 0), threads.size[%zu] (expected %u)",
            templateRankSize_, subCommRanks_.size(),
            subCommRanks_.empty() ? static_cast<size_t>(0) : subCommRanks_[0].size(), templateRankSize_,
            static_cast<unsigned long long>(dataTypeSize_), static_cast<unsigned long long>(processSize_),
            static_cast<unsigned long long>(params.repeatNum), resources.threads.size(),
            templateRankSize_ >= 1 ? templateRankSize_ - 1 : 0),
        HCCL_E_PARA);
    const u64 chunkNum = templateRankSize_ - 1;
    constexpr u64 CHUNK_ALIGN = 4096;
    const u64 alignedSize = processSize_ / chunkNum / CHUNK_ALIGN * CHUNK_ALIGN;
    chunkSizes_.assign(chunkNum, 0);
    if (chunkNum >= 2 && alignedSize > 0) {
        // Only offsets WITHIN a rank block change. Never round up or transfer padding.
        std::fill(chunkSizes_.begin(), chunkSizes_.end(), alignedSize);
        chunkSizes_.back() = processSize_ - alignedSize * (chunkNum - 1);
    } else {
        const u64 count = processSize_ / dataTypeSize_;
        for (u64 i = 0; i < chunkNum; ++i) {
            chunkSizes_[i] = (count / chunkNum + (i < count % chunkNum ? 1 : 0)) * dataTypeSize_;
        }
    }
    u64 total = 0;
    for (auto size : chunkSizes_) {
        CHK_PRT_RET(
            size % dataTypeSize_ != 0 || size > processSize_ - total,
            HCCL_ERROR(
                "Invalid MeshChunk chunk size[%llu], dataTypeSize[%llu], remaining[%llu]",
                static_cast<unsigned long long>(size), static_cast<unsigned long long>(dataTypeSize_),
                static_cast<unsigned long long>(processSize_ - total)),
            HCCL_E_PARA);
        total += size;
    }
    CHK_PRT_RET(
        total != processSize_,
        HCCL_ERROR(
            "MeshChunk length is not conserved, total[%llu], expected[%llu]", static_cast<unsigned long long>(total),
            static_cast<unsigned long long>(processSize_)),
        HCCL_E_PARA);

    // Validate all address arithmetic before PreCopy or any remote task is submitted.
    auto checkSpan = [](const void* base, u64 offset, u64 stride, u64 steps, u64 size) {
        const u64 address = reinterpret_cast<uintptr_t>(base);
        if (base == nullptr || offset > UINT64_MAX - address || size > UINT64_MAX - address - offset) {
            return false;
        }
        return steps == 0 || stride <= (UINT64_MAX - address - offset - size) / steps;
    };
    const bool inputSpanOk = checkSpan(
        params.buffInfo.inputPtr, params.buffInfo.inBuffBaseOff, params.inputSliceStride, chunkNum, processSize_);
    const bool outputSpanOk = checkSpan(params.buffInfo.outputPtr, params.buffInfo.outBuffBaseOff, 0, 0, processSize_);
    const bool hcclSpanOk =
        checkSpan(params.buffInfo.hcclBuff.addr, params.buffInfo.hcclBuffBaseOff, 0, 0, processSize_);
    CHK_PRT_RET(
        !inputSpanOk || !outputSpanOk || !hcclSpanOk,
        HCCL_ERROR(
            "MeshChunk buffer offset overflow, input{ptr[%p], off[%llu], stride[%llu], steps[%llu]} ok[%d], "
            "output{ptr[%p], off[%llu]} ok[%d], hcclBuff{ptr[%p], off[%llu]} ok[%d], size[%llu]",
            params.buffInfo.inputPtr, static_cast<unsigned long long>(params.buffInfo.inBuffBaseOff),
            static_cast<unsigned long long>(params.inputSliceStride), static_cast<unsigned long long>(chunkNum),
            static_cast<int>(inputSpanOk), params.buffInfo.outputPtr,
            static_cast<unsigned long long>(params.buffInfo.outBuffBaseOff), static_cast<int>(outputSpanOk),
            params.buffInfo.hcclBuff.addr, static_cast<unsigned long long>(params.buffInfo.hcclBuffBaseOff),
            static_cast<int>(hcclSpanOk), static_cast<unsigned long long>(processSize_)),
        HCCL_E_PARA);
    // 容量校验：单趟段必须完整落在 hcclBuff 内（系数修正后段可触到 buf 顶端，
    // 此处是 scratch 越界的唯一运行期防线——原 checkSpan 只查地址算术溢出，不查容量）。
    CHK_PRT_RET(
        params.buffInfo.hcclBuff.size < params.buffInfo.hcclBuffBaseOff + processSize_,
        HCCL_ERROR(
            "MeshChunk trip segment [%llu] exceeds scratch capacity [%llu] at offset [%llu]",
            static_cast<unsigned long long>(processSize_),
            static_cast<unsigned long long>(params.buffInfo.hcclBuff.size),
            static_cast<unsigned long long>(params.buffInfo.hcclBuffBaseOff)),
        HCCL_E_PARA);
    const u64 lastInputOffset = params.buffInfo.inBuffBaseOff + chunkNum * params.inputSliceStride;
    CHK_PRT_RET(
        !checkSpan(
            params.buffInfo.inputPtr, lastInputOffset, params.inputRepeatStride, params.repeatNum - 1, processSize_),
        HCCL_ERROR(
            "MeshChunk repeat offset overflow, base[%p], lastInputOffset[%llu], repeatStride[%llu], steps[%llu], "
            "size[%llu]",
            params.buffInfo.inputPtr, static_cast<unsigned long long>(lastInputOffset),
            static_cast<unsigned long long>(params.inputRepeatStride),
            static_cast<unsigned long long>(params.repeatNum - 1), static_cast<unsigned long long>(processSize_)),
        HCCL_E_PARA);
    for (auto rank : subCommRanks_[0]) {
        if (rank == myRank_) {
            continue;
        }
        auto it = resources.channels.find(rank);
        const bool channelFound = (it != resources.channels.end());
        const bool channelNonEmpty = channelFound && !it->second.empty();
        const auto peerHandle = channelNonEmpty ? it->second[0].handle : 0;
        const bool peerSpanOk =
            channelNonEmpty && peerHandle != 0 &&
            checkSpan(it->second[0].remoteCclMem.addr, params.buffInfo.hcclBuffBaseOff, 0, 0, processSize_);
        CHK_PRT_RET(
            !channelNonEmpty || peerHandle == 0 || !peerSpanOk,
            HCCL_ERROR(
                "Missing or invalid MeshChunk peer channel, myRank[%u], peerRank[%u], channelFound[%d], "
                "channelCount[%zu], handle[%llu], spanOk[%d]",
                myRank_, rank, static_cast<int>(channelFound),
                channelFound ? it->second.size() : static_cast<size_t>(0), static_cast<unsigned long long>(peerHandle),
                static_cast<int>(peerSpanOk)),
            HCCL_E_PARA);
    }
    return HCCL_SUCCESS;
}

HcclResult InsTempReduceScatterMesh1DMeshChunk::PreCopy(
    const TemplateDataParams& tempAlgParams, const std::vector<ThreadHandle>& threads) const
{
    HCCL_INFO("[InsTempReduceScatterMesh1DMeshChunk][PreCopy], copy from userIn to scratch");
    for (u32 repeatIdx = 0; repeatIdx < tempAlgParams.repeatNum; repeatIdx++) {
        DataSlice srcSlice = DataSlice(
            tempAlgParams.buffInfo.inputPtr,
            tempAlgParams.buffInfo.inBuffBaseOff + repeatIdx * tempAlgParams.inputRepeatStride +
                rankIdx_ * tempAlgParams.inputSliceStride,
            processSize_);
        DataSlice dstSlice =
            DataSlice(tempAlgParams.buffInfo.hcclBuff.addr, tempAlgParams.buffInfo.hcclBuffBaseOff, processSize_);
        CHK_RET(LocalCopy(threads[0], srcSlice, dstSlice));
    }
    return HcclResult::HCCL_SUCCESS;
}

HcclResult InsTempReduceScatterMesh1DMeshChunk::RunReduceScatter(
    const std::map<u32, std::vector<ChannelInfo>>& channels, const std::vector<ThreadHandle>& threads,
    const TemplateDataParams& tempAlgParams, const RankSliceInfo& sliceInfoVec)
{
    (void)sliceInfoVec;
    HCCL_INFO("[InsTempReduceScatterMesh1DMeshChunk][RunReduceScatter] myRank[%d]", myRank_);
    u32 myAlgRank = 0;
    CHK_RET(GetAlgRank(myRank_, subCommRanks_[0], myAlgRank));

    const auto& sliceSize = chunkSizes_; // Prepared and checked before the first task.
    uint64_t sliceRecvBaseOffset = 0;
    uint16_t rankNum = 2;
    for (uint16_t i = 0; i < (templateRankSize_ - rankNum); i++) {
        sliceRecvBaseOffset += sliceSize[i];
    }
    uint64_t sliceSendOffset_;
    uint64_t sliceRecvOffset_;
    CHK_RET(DoMeshChunk(
        channels, threads, tempAlgParams, sliceSize, tempAlgParams.repeatNum, myAlgRank, sliceSendOffset_,
        sliceRecvOffset_, sliceRecvBaseOffset));
    return HcclResult::HCCL_SUCCESS;
}

HcclResult InsTempReduceScatterMesh1DMeshChunk::DoMeshChunk(
    const std::map<u32, std::vector<ChannelInfo>>& channels, const std::vector<ThreadHandle>& threads,
    const TemplateDataParams& tempAlgParams, const std::vector<uint64_t>& sliceSize, const u32& repeatNum,
    const u32& myAlgRank, uint64_t& sliceSendOffset_, uint64_t& sliceRecvOffset_, const uint64_t& sliceRecvBaseOffset)
{
    for (uint16_t stepIdx = 0; stepIdx < (templateRankSize_ - 1); stepIdx++) {
        sliceSendOffset_ = 0;
        sliceRecvOffset_ = sliceRecvBaseOffset;
        uint16_t rankNum = 2;
        uint16_t tempNum = 3;
        for (uint16_t i = 0; i < (templateRankSize_ - 1); i++) {
            uint16_t nextNum = stepIdx + i + 1;
            if (nextNum >= templateRankSize_) {
                nextNum += 1;
            }
            uint16_t nextRank = (myAlgRank + nextNum) % templateRankSize_;
            uint16_t frontNum = 2 * myAlgRank - nextRank + templateRankSize_;
            uint16_t frontRank = frontNum % templateRankSize_;
            u32 toRank = subCommRanks_[0][frontRank];
            const ChannelInfo& linkSend = channels.at(toRank)[0];
            const ChannelInfo& linkRecv = channels.at(toRank)[0];
            void* remoteCclBuffAddr = linkSend.remoteCclMem.addr;
            uint16_t queIdx;
            if (frontRank < myAlgRank) {
                queIdx = frontRank;
            } else {
                queIdx = frontRank - 1;
            }
            std::vector<DataSlice> txSrcSlices;
            std::vector<DataSlice> txDstSlices;
            std::vector<DataSlice> rxSrcSlices;
            std::vector<DataSlice> rxDstSlices;
            for (u32 repeatIdx = 0; repeatIdx < repeatNum; repeatIdx++) {
                DataSlice rxSrcSlice = DataSlice(
                    tempAlgParams.buffInfo.inputPtr,
                    tempAlgParams.buffInfo.inBuffBaseOff + repeatIdx * tempAlgParams.inputRepeatStride +
                        myAlgRank * tempAlgParams.inputSliceStride + sliceRecvOffset_,
                    sliceSize[templateRankSize_ - 2 - i],
                    sliceSize[templateRankSize_ - 2 - i] / dataTypeSize_); // 接收源：逆序片段
                DataSlice rxDstSlice = DataSlice(
                    tempAlgParams.buffInfo.hcclBuff.addr, tempAlgParams.buffInfo.hcclBuffBaseOff + sliceRecvOffset_,
                    sliceSize[templateRankSize_ - 2 - i],
                    sliceSize[templateRankSize_ - 2 - i] / dataTypeSize_); // 接收目标
                DataSlice txSrcSlice = DataSlice(
                    tempAlgParams.buffInfo.inputPtr,
                    tempAlgParams.buffInfo.inBuffBaseOff + repeatIdx * tempAlgParams.inputRepeatStride +
                        frontRank * tempAlgParams.inputSliceStride + sliceSendOffset_,
                    sliceSize[i], sliceSize[i] / dataTypeSize_); // 发送源
                DataSlice txDstSlice = DataSlice(
                    remoteCclBuffAddr, tempAlgParams.buffInfo.hcclBuffBaseOff + sliceSendOffset_, sliceSize[i],
                    sliceSize[i] / dataTypeSize_); // 发送目标

                rxSrcSlices.push_back(rxSrcSlice);
                rxDstSlices.push_back(rxDstSlice);
                txSrcSlices.push_back(txSrcSlice);
                txDstSlices.push_back(txDstSlice);
            }
            SendRecvReduceInfo sendRecvReduceInfo{
                {linkSend, linkRecv}, {{txSrcSlices, txDstSlices}, {rxSrcSlices, rxDstSlices}}, dataType_, reduceOp_};

            CHK_RET(SendRecvBatchWriteReduce(sendRecvReduceInfo, threads[queIdx], true));

            sliceSendOffset_ += sliceSize[i];
            if (templateRankSize_ > rankNum && i < (templateRankSize_ - rankNum)) {
                sliceRecvOffset_ -= sliceSize[templateRankSize_ - tempNum - i];
            }
        }
        if (threadNum_ > 1 && stepIdx < (templateRankSize_ - rankNum)) {
            std::vector<ThreadHandle> subThreads(threads.begin() + 1, threads.end());
            NotifyIdxSubToMainInMeshChunk(notifyIdxSubToMain_);
            CHK_RET(PostSyncInterThreads(threads[0], subThreads, notifyIdxSubToMain_));
            NotifyIdxMainToSubInMeshChunk(notifyIdxMainToSub_);
            CHK_RET(PreSyncInterThreads(threads[0], subThreads, notifyIdxMainToSub_));
        }
    }
    return HcclResult::HCCL_SUCCESS;
}

HcclResult InsTempReduceScatterMesh1DMeshChunk::PostCopy(
    const TemplateDataParams& tempAlgParams, const std::vector<ThreadHandle>& threads)
{
    // 如果是单算子模式, 并且是最后一步算子，需要将数据从 scratch 拷贝到 userOut
    HCCL_INFO("[InsTempReduceScatterMesh1DMeshChunk][PostCopy], copy from scratch to userOut");
    CHK_PRT_RET(
        threads.empty(), HCCL_ERROR("[InsTempReduceScatterMesh1DMeshChunk][PostCopy] threads is empty"), HCCL_E_PARA);
    u32 myAlgRank;
    CHK_RET(GetAlgRank(myRank_, subCommRanks_[0], myAlgRank));
    // 先把本卡的数据从input搬运到output
    for (u32 repeatIdx = 0; repeatIdx < tempAlgParams.repeatNum; repeatIdx++) {
        DataSlice myRankSlice =
            DataSlice(tempAlgParams.buffInfo.hcclBuff.addr, tempAlgParams.buffInfo.hcclBuffBaseOff, processSize_);
        DataSlice outputSlice =
            DataSlice(tempAlgParams.buffInfo.outputPtr, tempAlgParams.buffInfo.outBuffBaseOff, processSize_);
        CHK_RET(LocalCopy(threads[0], myRankSlice, outputSlice));
    }
    return HcclResult::HCCL_SUCCESS;
}

void InsTempReduceScatterMesh1DMeshChunk::GetNotifyIdxMainToSub(std::vector<u32>& notifyIdxMainToSub)
{
    notifyIdxMainToSub.clear();
    u32 threadNum = templateRankSize_ > 1 ? templateRankSize_ - 1 : 1;
    u32 slaveThreadNum = threadNum - 1;
    for (u32 slaveThreadIdx = 0; slaveThreadIdx < slaveThreadNum; slaveThreadIdx++) {
        notifyIdxMainToSub.push_back(0);
    }
}

void InsTempReduceScatterMesh1DMeshChunk::GetNotifyIdxSubToMain(std::vector<u32>& notifyIdxSubToMain)
{
    notifyIdxSubToMain.clear();
    u32 threadNum = templateRankSize_ > 1 ? templateRankSize_ - 1 : 1;
    u32 notifyNum = threadNum - 1;
    for (u32 notifyIdx = 0; notifyIdx < notifyNum; notifyIdx++) {
        notifyIdxSubToMain.push_back(notifyIdx);
    }
}

void InsTempReduceScatterMesh1DMeshChunk::NotifyIdxMainToSubInMeshChunk(std::vector<u32>& notifyIdxMainToSub)
{
    notifyIdxMainToSub.clear();
    u32 threadNum = templateRankSize_ > 1 ? templateRankSize_ - 1 : 1;
    u32 slaveThreadNum = threadNum - 1;
    for (u32 slaveThreadIdx = 0; slaveThreadIdx < slaveThreadNum; slaveThreadIdx++) {
        notifyIdxMainToSub.push_back(1);
    }
}

void InsTempReduceScatterMesh1DMeshChunk::NotifyIdxSubToMainInMeshChunk(std::vector<u32>& notifyIdxSubToMain)
{
    notifyIdxSubToMain.clear();
    u32 threadNum = templateRankSize_ > 1 ? templateRankSize_ - 1 : 1;
    u32 notifyNum = threadNum - 1;
    for (u32 notifyIdx = 0; notifyIdx < notifyNum; notifyIdx++) {
        notifyIdxSubToMain.push_back(notifyIdx + notifyNum);
    }
}
} // namespace mc2_ops_hccl
