/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "ins_v2_all_reduce_nhr_multilink_executor.h"
#include "ins_temp_all_reduce_nhr_multilink.h"
#include "all_reduce_nhr_multilink_utils.h"
#include "alg_meta_registry.h"
#include "all_reduce_alg_patterns.h"
#include "external_alg_rules.h"

namespace mc2_ops_hccl {
template <typename AlgTopoMatch, typename InsAlgTemplate>
InsV2AllReduceNHRMultiLinkExecutor<AlgTopoMatch, InsAlgTemplate>::InsV2AllReduceNHRMultiLinkExecutor() = default;

template <typename AlgTopoMatch, typename InsAlgTemplate>
HcclResult InsV2AllReduceNHRMultiLinkExecutor<AlgTopoMatch, InsAlgTemplate>::CalcAlgHierarchyInfo(
    HcclComm comm, TopoInfoWithNetLayerDetails* topoInfo, AlgHierarchyInfoForAllLevel& algHierarchyInfo)
{
    AlgTopoMatch topoMatch;
    return topoMatch.MatchTopo(comm, topoInfo, algHierarchyInfo);
}

template <typename AlgTopoMatch, typename InsAlgTemplate>
HcclResult InsV2AllReduceNHRMultiLinkExecutor<AlgTopoMatch, InsAlgTemplate>::CalcAlgHierarchyInfoV2(
    TopoInfoWithNetLayerDetails* topoInfo, AlgHierarchyInfoForAllLevel& algHierarchyInfo, const AlgAttrs& algAttrs)
{
    AlgTopoMatch topoMatch;
    return topoMatch.MatchTopo(topoInfo, algHierarchyInfo, algAttrs);
}

template <typename AlgTopoMatch, typename InsAlgTemplate>
HcclResult InsV2AllReduceNHRMultiLinkExecutor<AlgTopoMatch, InsAlgTemplate>::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const AlgHierarchyInfoForAllLevel& algHierarchyInfo, AlgResourceRequest& resourceRequest)
{
    CHK_PTR_NULL(topoInfo);
    const bool supported = IsAllReduceNHRMultiLinkSupported(param, *topoInfo);
    CHK_PRT_RET(
        !supported || param.engine != CommEngine::COMM_ENGINE_AICPU_TS || algHierarchyInfo.infos.size() != 1,
        HCCL_ERROR(
            "[NHRMultiLink] invalid CalcRes input: supported[%d], engine[%u] (expected AICPU_TS), "
            "hierarchyLevels[%zu] (expected 1).",
            supported, static_cast<u32>(param.engine), algHierarchyInfo.infos.size()),
        HCCL_E_NOT_SUPPORT);
    // 构建template
    std::shared_ptr<InsAlgTemplate> algTemplate =
        std::make_shared<InsAlgTemplate>(param, topoInfo->userRank, algHierarchyInfo.infos[0]);
    // 调用计算资源的函数
    CHK_RET(algTemplate->CalcRes(comm, param, topoInfo, resourceRequest));
    return HCCL_SUCCESS;
}

template <typename AlgTopoMatch, typename InsAlgTemplate>
HcclResult InsV2AllReduceNHRMultiLinkExecutor<AlgTopoMatch, InsAlgTemplate>::Orchestrate(
    const OpParam& param, const AlgResourceCtxSerializable& resCtx)
{
    HCCL_INFO("[InsV2AllReduceNHRMultiLinkExecutor][Orchestrate] Orchestrate Start.");
    // maxTmpMemSize_设定为cclIn的大小，op中将申请的HcclBuff全给了cclIn
    maxTmpMemSize_ = resCtx.cclMem.size;
    // 给channels_和threads_赋值
    const bool supported = IsAllReduceNHRMultiLinkSupported(param, resCtx.topoInfo);
    CHK_PRT_RET(
        !supported || param.engine != CommEngine::COMM_ENGINE_AICPU_TS || resCtx.algHierarchyInfo.infos.size() != 1,
        HCCL_ERROR(
            "[NHRMultiLink] invalid Orchestrate input: supported[%d], engine[%u] (expected AICPU_TS), "
            "hierarchyLevels[%zu] (expected 1).",
            supported, static_cast<u32>(param.engine), resCtx.algHierarchyInfo.infos.size()),
        HCCL_E_NOT_SUPPORT);
    remoteRankToChannelInfo_.clear();
    CHK_RET(RestoreChannelMap(resCtx, remoteRankToChannelInfo_));
    if (param.supportSymmetricMemory) {
        for (auto& level : remoteRankToChannelInfo_) {
            for (auto& peer : level) {
                for (auto& channel : peer.second) {
                    CHK_RET(RestoreAllReduceNHRMultiLinkPeerAddrs(param, channel));
                }
            }
        }
    }
    dataCount_ = param.DataDes.count;
    dataType_ = param.DataDes.dataType;
    CHK_PRT_RET(
        static_cast<u32>(dataType_) >= HCCL_DATA_TYPE_RESERVED,
        HCCL_ERROR(
            "[NHRMultiLink] dataType[%u] must be less than HCCL_DATA_TYPE_RESERVED[%u].", static_cast<u32>(dataType_),
            static_cast<u32>(HCCL_DATA_TYPE_RESERVED)),
        HCCL_E_PARA);
    dataTypeSize_ = DATATYPE_SIZE_TABLE[dataType_];
    CHK_PRT_RET(dataTypeSize_ == 0, HCCL_ERROR("[NHRMultiLink] zero data type size"), HCCL_E_PARA);
    if (dataCount_ > UINT64_MAX / dataTypeSize_) {
        HCCL_ERROR(
            "[InsV2AllReduceNHRMultiLinkExecutor][Orchestrate] dataCount[%llu] * dataTypeSize_[%llu] is greater than "
            "UINT64_MAX",
            dataCount_, dataTypeSize_);
        return HCCL_E_INTERNAL;
    }
    dataSize_ = dataCount_ * dataTypeSize_;
    if (dataSize_ != 0) {
        CHK_PTR_NULL(param.inputPtr);
        CHK_PTR_NULL(param.outputPtr);
        CHK_PRT_RET(
            (param.inputSize != 0 && dataSize_ > param.inputSize) ||
                (param.outputSize != 0 && dataSize_ > param.outputSize),
            HCCL_ERROR(
                "[NHRMultiLink] dataSize[%llu bytes] exceeds buffer capacity: "
                "inputSize[%llu bytes], outputSize[%llu bytes].",
                dataSize_, param.inputSize, param.outputSize),
            HCCL_E_PARA);
    }
    HcclResult ret = OrchestrateLoop(param, resCtx);
    CHK_PRT_RET(
        ret != HCCL_SUCCESS,
        HCCL_ERROR(
            "[InsV2AllReduceNHRMultiLinkExecutor][Orchestrate]errNo[0x%016llx] AllReduce executor kernel run failed",
            HCCL_ERROR_CODE(ret)),
        ret);
    return HCCL_SUCCESS;
}

template <typename AlgTopoMatch, typename InsAlgTemplate>
HcclResult InsV2AllReduceNHRMultiLinkExecutor<AlgTopoMatch, InsAlgTemplate>::OrchestrateLoop(
    const OpParam& param, const AlgResourceCtxSerializable& resCtx)
{
    HCCL_INFO("[InsV2AllReduceNHRMultiLinkExecutor][OrchestrateLoop] Start");
    // 准备资源
    TemplateResource templateAlgRes{};
    if (!remoteRankToChannelInfo_.empty()) {
        templateAlgRes.channels = remoteRankToChannelInfo_[0];
    }
    templateAlgRes.threads = resCtx.threads;
    // 准备数据
    TemplateDataParams tempAlgParams{};
    tempAlgParams.buffInfo.inputPtr = param.inputPtr;
    tempAlgParams.buffInfo.outputPtr = param.outputPtr;
    tempAlgParams.buffInfo.hcclBuff = resCtx.cclMem;
    tempAlgParams.buffInfo.inBuffType = BufferType::INPUT;
    tempAlgParams.buffInfo.outBuffType = BufferType::OUTPUT;
    tempAlgParams.buffInfo.hcclBuffType = BufferType::HCCL_BUFFER;
    tempAlgParams.buffInfo.inputSize = param.inputSize;
    tempAlgParams.buffInfo.outputSize = param.outputSize;
    tempAlgParams.enableRemoteMemAccess = param.opMode == OpMode::OFFLOAD;
    // 不需要重复；repeat用于处理rank存在多块不连续数据块的情况（all-reduce不涉及）
    tempAlgParams.repeatNum = 1;
    tempAlgParams.inputRepeatStride = 0;
    tempAlgParams.outputRepeatStride = 0;

    // 构建template
    std::shared_ptr<InsAlgTemplate> algTemplate =
        std::make_shared<InsAlgTemplate>(param, resCtx.topoInfo.userRank, resCtx.algHierarchyInfo.infos[0]);
    if (resCtx.topoInfo.userRankSize > 1) {
        CHK_RET(algTemplate->SetchannelsPerRank(templateAlgRes.channels));
    }
    u64 templateScratchMultiplier =
        algTemplate->CalcScratchMultiple(tempAlgParams.buffInfo.inBuffType, tempAlgParams.buffInfo.outBuffType);

    // 计算最小传输大小
    u64 maxDataSizePerLoop = 0;
    maxTmpMemSize_ = tempAlgParams.buffInfo.hcclBuff.size;
    u64 transportBoundDataSize = maxTmpMemSize_;
    HCCL_INFO("[InsV2AllReduceNHRMultiLinkExecutor]maxTmpMemSize_ [%llu bytes]", maxTmpMemSize_);
    if (templateScratchMultiplier != 0) {
        u64 scratchBoundDataSize =
            maxTmpMemSize_ / templateScratchMultiplier / HCCL_MIN_SLICE_ALIGN * HCCL_MIN_SLICE_ALIGN;
        maxDataSizePerLoop = std::min(transportBoundDataSize, scratchBoundDataSize);
    } else {
        maxDataSizePerLoop = transportBoundDataSize;
    }
    // 单次循环处理的数据量大小
    CHK_PRT_RET(
        dataTypeSize_ == 0, HCCL_ERROR("[InsV2AllReduceNHRMultiLinkExecutor][OrchestrateOpbase] dataTypeSize_ is 0"),
        HCCL_E_INTERNAL);
    u64 maxDataCountPerLoop = maxDataSizePerLoop / dataTypeSize_;
    HCCL_INFO(
        "[InsV2AllReduceNHRMultiLinkExecutor][OrchestrateOpbase] maxDataCountPerLoop[%llu], "
        "maxDataSizePerLoop[%llu bytes], transportBoundDataSize[%llu bytes], templateScratchMultiplier[%llu]",
        maxDataCountPerLoop, maxDataSizePerLoop, transportBoundDataSize, templateScratchMultiplier);
    CHK_PRT_RET(
        maxDataCountPerLoop == 0,
        HCCL_ERROR("[InsV2AllReduceNHRMultiLinkExecutor][OrchestrateOpbase] maxDataCountPerLoop is 0"),
        HCCL_E_INTERNAL);
    // 计算loopTimes
    u64 loopTimes = dataCount_ / maxDataCountPerLoop +
                    static_cast<u64>(dataCount_ % maxDataCountPerLoop != 0); // 计算迭代轮次（ceil取整）
    // count已经处理的数据
    u64 processedDataCount = 0;

    if (param.supportSymmetricMemory) {
        loopTimes = 1;
    }

    for (u64 loop = 0; loop < loopTimes; loop++) {
        // dataCount_实际总数据量 和 maxDataCountPerLoop 一次搬运数据量之间不一定是整除关系，需要对尾块进行处理
        u64 currDataCount = (loop == loopTimes - 1) ? dataCount_ - processedDataCount : maxDataCountPerLoop;
        tempAlgParams.count = currDataCount;
        tempAlgParams.buffInfo.inBuffBaseOff = processedDataCount * dataTypeSize_;
        tempAlgParams.buffInfo.outBuffBaseOff = processedDataCount * dataTypeSize_;
        tempAlgParams.buffInfo.hcclBuffBaseOff = 0;

        tempAlgParams.sliceSize = currDataCount * dataTypeSize_;
        tempAlgParams.tailSize = tempAlgParams.sliceSize;
        tempAlgParams.inputSliceStride = 0;
        tempAlgParams.outputSliceStride = 0;
        HCCL_DEBUG(
            "[InsV2AllReduceNHRMultiLinkExecutor] loop [%llu] tempAlgParams.inputSliceStride [%llu],"
            "tempAlgParams.outputSliceStride [%llu] tempAlgParams.sliceSize [%llu]",
            loop, tempAlgParams.inputSliceStride, tempAlgParams.outputSliceStride, tempAlgParams.sliceSize);
        HCCL_DEBUG(
            "[InsV2AllReduceNHRMultiLinkExecutor] loop [%llu] tempAlgParams.buffInfo.inBuffBaseOff [%llu],"
            "tempAlgParams.buffInfo.outBuffBaseOff [%llu]",
            loop, tempAlgParams.buffInfo.inBuffBaseOff, tempAlgParams.buffInfo.outBuffBaseOff);

        CHK_RET(algTemplate->KernelRun(param, tempAlgParams, templateAlgRes));
        processedDataCount += currDataCount;
    }
    HCCL_INFO("[InsV2AllReduceNHRMultiLinkExecutor][OrchestrateLoop] End.");
    return HCCL_SUCCESS;
}

REGISTER_EXEC_V2(
    HcclCMDType::HCCL_CMD_ALLREDUCE, AicpuAllReduceSoleNHRMultiLink, InsV2AllReduceNHRMultiLinkExecutor,
    TopoMatchAllReduceNHRMultiLink, InsTempAllReduceNHRMultiLink);
REGISTER_ALG_META(
    HcclCMDType::HCCL_CMD_ALLREDUCE, AicpuAllReduceSoleNHRMultiLink, AlgEngine::AICPU, "sole[nhr.multi_channel]",
    COND_NONE, kAicpuAllReduceSoleNHRMultiLinkPatterns, 0);
} // namespace mc2_ops_hccl
