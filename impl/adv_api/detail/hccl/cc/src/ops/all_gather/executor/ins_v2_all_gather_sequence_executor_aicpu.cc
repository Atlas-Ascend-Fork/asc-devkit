/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ins_v2_all_gather_sequence_executor_aicpu.h"
#include "ins_temp_all_gather_mesh_1D_Z_axis_detour.h"
#include "ins_temp_all_gather_nhr.h"
#include "alg_data_trans_wrapper.h"
#include "coll_alg_v2_exec_registry.h"
#include "alg_meta_registry.h"
#include "all_gather_alg_patterns.h"
#include "external_alg_rules.h"
#include "kfc_server_protocol.h"
#include <cstring>
#include <memory>
#if !defined(AICPU_COMPILE) && MC2_CLIENT_ENABLE_CCU
#include "ccu_kernel_utils.h"
#include "ccu_temp_kfc_all_gather_mesh_1D_mem2mem.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_mem2mem.h"
#endif

namespace mc2_ops_hccl {

constexpr u32 SEQUENCE_EXECUTOR_LEVEL_NUM = 2;

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
HcclResult InsV2AllGatherSequenceExecutorAicpu<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::InitCommInfo(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const AlgHierarchyInfoForAllLevel& algHierarchyInfo)
{
    (void)comm;
    myRank_ = topoInfo->userRank;
    rankSize_ = topoInfo->userRankSize;
    dataType_ = param.DataDes.dataType;
    dataCount_ = param.DataDes.count;
    dataTypeSize_ = SIZE_TABLE[param.DataDes.dataType];
    algHierarchyInfo_ = algHierarchyInfo;

    HCCL_INFO(
        "[InsV2AllGatherSequenceExecutorAicpu][InitCommInfo] myRank[%u], rankSize[%u], dataType[%u], dataTypeSize[%u]",
        myRank_, rankSize_, dataType_, dataTypeSize_);
    return HCCL_SUCCESS;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
HcclResult InsV2AllGatherSequenceExecutorAicpu<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::CalcAlgHierarchyInfo(
    HcclComm comm, TopoInfoWithNetLayerDetails* topoInfo, AlgHierarchyInfoForAllLevel& algHierarchyInfo)
{
    myRank_ = topoInfo->userRank;
    rankSize_ = topoInfo->userRankSize;

    AlgTopoMatch topoMatch;
    CHK_RET(topoMatch.MatchTopo(comm, topoInfo, algHierarchyInfo));
    return HCCL_SUCCESS;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
HcclResult InsV2AllGatherSequenceExecutorAicpu<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const AlgHierarchyInfoForAllLevel& algHierarchyInfo, AlgResourceRequest& resourceRequest)
{
    CHK_RET(InitCommInfo(comm, param, topoInfo, algHierarchyInfo));
    if (algHierarchyInfo.infos.size() != SEQUENCE_EXECUTOR_LEVEL_NUM || algHierarchyInfo.infos[0].empty() ||
        algHierarchyInfo.infos[0][0].empty() || algHierarchyInfo.infos[1].empty() ||
        algHierarchyInfo.infos[1][0].empty()) {
        HCCL_ERROR(
            "[InsV2AllGatherSequenceExecutorAicpu] invalid algHierarchyInfo, requires 2-level topology but "
            "topoLevelNums[%u], infos size[%zu]",
            topoInfo->topoLevelNums, algHierarchyInfo.infos.size());
        return HCCL_E_INTERNAL;
    }
    InsAlgTemplate1 interTempAlg(param, myRank_, algHierarchyInfo.infos[1]);
    InsAlgTemplate0 intraTempAlg(param, myRank_, algHierarchyInfo.infos[0]);

    AlgResourceRequest resReqIntra;
    CHK_RET(intraTempAlg.CalcRes(comm, param, topoInfo, resReqIntra));
    AlgResourceRequest resReqInter;
    CHK_RET(interTempAlg.CalcRes(comm, param, topoInfo, resReqInter));

    resourceRequest.slaveThreadNum = std::max(resReqIntra.slaveThreadNum, resReqInter.slaveThreadNum);
    resourceRequest.notifyNumPerThread.clear();
    resourceRequest.notifyNumPerThread.assign(resourceRequest.slaveThreadNum, 1);
    for (u32 i = 0; i < resourceRequest.slaveThreadNum; ++i) {
        if (i < resReqIntra.notifyNumPerThread.size()) {
            resourceRequest.notifyNumPerThread[i] =
                std::max(resourceRequest.notifyNumPerThread[i], resReqIntra.notifyNumPerThread[i]);
        }
        if (i < resReqInter.notifyNumPerThread.size()) {
            resourceRequest.notifyNumPerThread[i] =
                std::max(resourceRequest.notifyNumPerThread[i], resReqInter.notifyNumPerThread[i]);
        }
    }
    resourceRequest.notifyNumOnMainThread =
        std::max(resReqIntra.notifyNumOnMainThread, resReqInter.notifyNumOnMainThread);

    if (param.engine == CommEngine::COMM_ENGINE_CCU) {
        // CCU-SCHED（CcuSchedAllGatherSequenceMeshNHR）：合并两模板 kernel 表——**inter 在前、
        // intra 在后**（kernel 顺序 = 段序 = mission 0/1 分派，与 hccl 段序一致；注意 devkit
        // parallel executor 先例是 intra 在前，切分下标两处必须配套，勿混抄）。KFC server
        // 模板随后把尾部 2 个 kernel 继承改写为双 mission server kernel。
#if !defined(AICPU_COMPILE) && MC2_CLIENT_ENABLE_CCU
        const bool isSequenceAg =
            param.algName != nullptr && std::strcmp(param.algName, KFC_SEQUENCE_ALL_GATHER_ALG_NAME) == 0;
        CHK_PRT_RET(
            !isSequenceAg,
            HCCL_ERROR(
                "[InsV2AllGatherSequenceExecutorAicpu][CalcRes] unsupported CCU algName[%s]",
                param.algName == nullptr ? "null" : param.algName),
            HCCL_E_NOT_SUPPORT);
        // A6（CCU_V2）未接入本算法：KFC server 的 A6 dispatch 无 sequence 分支与 wrapper kernel。
        // 强制指定时在资源阶段显式拒绝，避免落入默认 Mesh 分支按错误帧布局执行。
        const CcuVersion ccuVersion = GetCcuVersion();
        CHK_PRT_RET(
            ccuVersion != CcuVersion::CCU_V1,
            HCCL_ERROR(
                "[InsV2AllGatherSequenceExecutorAicpu][CalcRes] sequence CCU is only supported on CCU_V1, "
                "ccuVersion[%u]",
                static_cast<uint32_t>(ccuVersion)),
            HCCL_E_NOT_SUPPORT);
        // 段序 = mission 模型：inter（lane NHR，kernelNum=dieNum）+ intra（Mesh，1）须恰好
        // 1+1——双 die inter 形态（dieNum=2）超出双 mission 模型，暂不支持（登记后续扩展）。
        CHK_PRT_RET(
            resReqInter.ccuKernelInfos.size() != 1U || resReqIntra.ccuKernelInfos.size() != 1U,
            HCCL_ERROR(
                "[InsV2AllGatherSequenceExecutorAicpu][CalcRes] sequence expects 1 inter + 1 intra kernel, got "
                "inter[%zu] intra[%zu]（double-die inter not supported yet）",
                resReqInter.ccuKernelInfos.size(), resReqIntra.ccuKernelInfos.size()),
            HCCL_E_NOT_SUPPORT);
        // 两级 rank 布局注入（Parallel executor 先例）：inter 段 lane 信息已由 NHR 模板
        // kernelArg 携带，此处补齐 KFC dispatch 所需的层级量并打 sequence 子类型标。
        auto* nhr = static_cast<CcuKernelArgKfcAllGatherNHR1DMem2Mem*>(resReqInter.ccuKernelInfos[0].kernelArg);
        CHK_PTR_NULL(nhr);
        auto mesh = std::make_shared<CcuKernelArgBase>();
        resReqIntra.ccuKernelInfos[0].setKernelArg(mesh);
        auto arg = std::make_shared<KfcSequenceAllGatherArg>();
        arg->rankSizeLevel0 = algHierarchyInfo.infos[0][0].size();
        arg->rankIdxLevel0 = myRank_ % arg->rankSizeLevel0;
        arg->rankSizeLevel1 = nhr->rankSize;
        arg->rankIdxLevel1 = nhr->rankId;
        // 地址公式要求矩形、连续的 row-major rank 布局；强制指定算法也须检查。
        CHK_PRT_RET(
            arg->rankSizeLevel0 < 2U || arg->rankSizeLevel1 < 2U ||
                arg->rankSizeLevel0 * arg->rankSizeLevel1 != topoInfo->userRankSize,
            HCCL_ERROR("[InsV2AllGatherSequenceExecutorAicpu][CalcRes] unsupported rectangular rank layout"),
            HCCL_E_PARA);
        for (uint32_t i = 0; i < arg->rankSizeLevel0; ++i) {
            CHK_PRT_RET(
                algHierarchyInfo.infos[0][0][i] != arg->rankIdxLevel1 * arg->rankSizeLevel0 + i,
                HCCL_ERROR("[InsV2AllGatherSequenceExecutorAicpu][CalcRes] non-contiguous Mesh ranks"), HCCL_E_PARA);
        }
        for (uint32_t i = 0; i < arg->rankSizeLevel1; ++i) {
            CHK_PRT_RET(
                algHierarchyInfo.infos[1][0][i] != i * arg->rankSizeLevel0 + arg->rankIdxLevel0,
                HCCL_ERROR("[InsV2AllGatherSequenceExecutorAicpu][CalcRes] non-contiguous NHR ranks"), HCCL_E_PARA);
        }
        mesh->algSubType = nhr->algSubType = KFC_SEQUENCE_ALL_GATHER_SUB_TYPE;
        mesh->algArg = nhr->algArg = arg;
        HCCL_INFO(
            "[InsV2AllGatherSequenceExecutorAicpu][CalcRes] sequence ccu: d0[%u] r0[%u] d1[%u] r1[%u], "
            "kernel order = {inter, intra}",
            arg->rankSizeLevel0, arg->rankIdxLevel0, arg->rankSizeLevel1, arg->rankIdxLevel1);
        resourceRequest.ccuKernelNum.emplace_back(resReqInter.ccuKernelNum[0]);
        resourceRequest.ccuKernelNum.emplace_back(resReqIntra.ccuKernelNum[0]);
        resourceRequest.ccuKernelInfos.insert(
            resourceRequest.ccuKernelInfos.end(), resReqInter.ccuKernelInfos.begin(), resReqInter.ccuKernelInfos.end());
        resourceRequest.ccuKernelInfos.insert(
            resourceRequest.ccuKernelInfos.end(), resReqIntra.ccuKernelInfos.begin(), resReqIntra.ccuKernelInfos.end());
        return HCCL_SUCCESS;
#else
        HCCL_ERROR("[InsV2AllGatherSequenceExecutorAicpu][CalcRes] sequence CCU is not supported in non-CCU build");
        return HCCL_E_NOT_SUPPORT;
#endif
    }

    if (resReqIntra.channels.empty() || resReqInter.channels.empty()) {
        HCCL_ERROR(
            "[InsV2AllGatherSequenceExecutorAicpu][CalcRes] template channels is empty, intra channel level "
            "size[%zu], inter channel level size[%zu]",
            resReqIntra.channels.size(), resReqInter.channels.size());
        return HCCL_E_INTERNAL;
    }
    resourceRequest.channels = {resReqIntra.channels[0], resReqInter.channels[0]};
    return HCCL_SUCCESS;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
HcclResult InsV2AllGatherSequenceExecutorAicpu<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::Orchestrate(
    const OpParam& param, const AlgResourceCtxSerializable& resCtx)
{
    HCCL_INFO("[InsV2AllGatherSequenceExecutorAicpu][Orchestrate] Orchestrate Start");
    myRank_ = resCtx.topoInfo.userRank;
    rankSize_ = resCtx.topoInfo.userRankSize;
    dataCount_ = param.DataDes.count;
    dataTypeSize_ = SIZE_TABLE[param.DataDes.dataType];
    dataSize_ = dataCount_ * dataTypeSize_;
    strideCount_ = param.DataDes.strideCount;
    HCCL_DEBUG("[InsV2AllGatherSequenceExecutorAicpu][Orchestrate] strideCount[%lu]", strideCount_);
    dataType_ = param.DataDes.dataType;
    algHierarchyInfo_ = resCtx.algHierarchyInfo;
    threads_ = resCtx.threads;
    engine_ = param.engine;
    if (algHierarchyInfo_.infos.size() < SEQUENCE_EXECUTOR_LEVEL_NUM || algHierarchyInfo_.infos[0].empty() ||
        algHierarchyInfo_.infos[1].empty() || algHierarchyInfo_.infos[0][0].empty() ||
        algHierarchyInfo_.infos[1][0].empty()) {
        const auto& levels = algHierarchyInfo_.infos;
        const size_t groups0 = levels.empty() ? 0 : levels[0].size();
        const size_t groups1 = levels.size() < SEQUENCE_EXECUTOR_LEVEL_NUM ? 0 : levels[1].size();
        HCCL_ERROR(
            "[%s] Expected at least %u levels with a nonempty first rank group, got %zu levels. "
            "level0Groups[%zu], level0FirstGroupRanks[%zu], level1Groups[%zu], level1FirstGroupRanks[%zu].",
            __func__, SEQUENCE_EXECUTOR_LEVEL_NUM, levels.size(), groups0, groups0 == 0 ? 0 : levels[0][0].size(),
            groups1, groups1 == 0 ? 0 : levels[1][0].size());
        return HCCL_E_PARA;
    }
    rankSizeLevel0_ = algHierarchyInfo_.infos[0][0].size();
    rankSizeLevel1_ = algHierarchyInfo_.infos[1][0].size();
    rankIdxLevel0_ = myRank_ % rankSizeLevel0_;
    rankIdxLevel1_ = myRank_ / rankSizeLevel0_;
    // CCU-KFC 路径无 channel 数据（kernel 自持），跳过 RestoreChannelMap
    if (engine_ != CommEngine::COMM_ENGINE_CCU) {
        CHK_RET(RestoreChannelMap(resCtx, remoteRankToChannelInfo_));
    }

    InsAlgTemplate1 interTempAlg(param, myRank_, algHierarchyInfo_.infos[1]);
    InsAlgTemplate0 intraTempAlg(param, myRank_, algHierarchyInfo_.infos[0]);

    HcclResult ret = OrchestrateLoop(param, resCtx, intraTempAlg, interTempAlg);
    CHK_PRT_RET(
        ret != HCCL_SUCCESS,
        HCCL_ERROR(
            "[InsV2AllGatherSequenceExecutorAicpu][Orchestrate]errNo[0x%016llx] Orchestrate failed",
            HCCL_ERROR_CODE(ret)),
        ret);
    HCCL_INFO("[InsV2AllGatherSequenceExecutorAicpu][Orchestrate] Orchestrate End");
    return HCCL_SUCCESS;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
void InsV2AllGatherSequenceExecutorAicpu<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::GenInterTemplateParams(
    TemplateDataParams& interTempDataParams, const u64 processedDataCount, const u64 currDataCount,
    const u64 loop) const
{
    interTempDataParams.count = currDataCount;
    interTempDataParams.buffInfo.inBuffBaseOff = processedDataCount * dataTypeSize_;
    interTempDataParams.buffInfo.outBuffBaseOff = 0;
    interTempDataParams.buffInfo.hcclBuffBaseOff = 0;

    interTempDataParams.sliceSize = currDataCount * dataTypeSize_;
    interTempDataParams.tailSize = interTempDataParams.sliceSize;

    interTempDataParams.inputSliceStride = 0;
    interTempDataParams.outputSliceStride = 0;
    interTempDataParams.repeatNum = 1;
    interTempDataParams.inputRepeatStride = 0;
    interTempDataParams.outputRepeatStride = 0;

    if (engine_ == CommEngine::COMM_ENGINE_CCU) {
        // CCU：output 直通中转（不经 cclBuff）。lane 成员 k 的整块数据落到对端 output 的
        // (k*d0 + r0)*dataSize 处（=AllGather 全局槽位）——outBuffBaseOff 带本框内槽位偏移、
        // outputSliceStride 为帧槽位步进（KFC 侧由 AIV prepare + algArg 承载同语义，此处为
        // executor 簿记/日志口径）。
        interTempDataParams.buffInfo.outBuffBaseOff = rankIdxLevel0_ * dataSize_ + processedDataCount * dataTypeSize_;
        interTempDataParams.outputSliceStride = dataSize_ * rankSizeLevel0_;
    }

    HCCL_DEBUG(
        "[InsV2AllGatherSequenceExecutorAicpu] loop[%llu] interTempDataParams.inputSliceStride[%llu] "
        "interTempDataParams.outputSliceStride[%llu] interTempDataParams.sliceSize[%llu] "
        "interTempDataParams.buffInfo.inBuffBaseOff[%llu] interTempDataParams.buffInfo.outBuffBaseOff[%llu] "
        "interTempDataParams.repeatNum[%llu] interTempDataParams.inputRepeatStride[%llu] "
        "interTempDataParams.outputRepeatStride[%llu]",
        loop, interTempDataParams.inputSliceStride, interTempDataParams.outputSliceStride,
        interTempDataParams.sliceSize, interTempDataParams.buffInfo.inBuffBaseOff,
        interTempDataParams.buffInfo.outBuffBaseOff, interTempDataParams.repeatNum,
        interTempDataParams.inputRepeatStride, interTempDataParams.outputRepeatStride);
    return;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
void InsV2AllGatherSequenceExecutorAicpu<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::GenIntraTemplateParams(
    TemplateDataParams& intraTempDataParams, const u64 processedDataCount, const u64 currDataCount,
    const u64 loop) const
{
    const u64 rankStrideBytes = (strideCount_ == 0) ? dataSize_ : strideCount_ * dataTypeSize_;

    intraTempDataParams.count = currDataCount;
    intraTempDataParams.buffInfo.inBuffBaseOff = 0;
    intraTempDataParams.buffInfo.outBuffBaseOff = processedDataCount * dataTypeSize_;
    intraTempDataParams.buffInfo.hcclBuffBaseOff = 0;

    intraTempDataParams.sliceSize = currDataCount * dataTypeSize_;
    intraTempDataParams.tailSize = intraTempDataParams.sliceSize;
    intraTempDataParams.inputSliceStride = 0;
    intraTempDataParams.outputSliceStride = rankStrideBytes;

    intraTempDataParams.repeatNum = rankSizeLevel1_;
    intraTempDataParams.inputRepeatStride = currDataCount * dataTypeSize_;
    intraTempDataParams.outputRepeatStride = rankStrideBytes * rankSizeLevel0_;

    if (engine_ == CommEngine::COMM_ENGINE_CCU) {
        // CCU：input=output 中转（读 inter 段聚合结果），isInputOutputEqual=1 跳过本地拷贝。
        // 逐帧行散布：本 lane 各帧行 [r0*dataSize + processed + k*d0*dataSize]（repeat=帧数）。
        intraTempDataParams.buffInfo.inBuffBaseOff = processedDataCount * dataTypeSize_;
        intraTempDataParams.inputSliceStride = dataSize_;
        intraTempDataParams.inputRepeatStride = dataSize_ * rankSizeLevel0_;
    }

    HCCL_DEBUG(
        "[InsV2AllGatherSequenceExecutorAicpu] loop[%llu] intraTempDataParams.inputSliceStride[%llu] "
        "intraTempDataParams.outputSliceStride[%llu] intraTempDataParams.sliceSize[%llu] "
        "intraTempDataParams.buffInfo.inBuffBaseOff[%llu] intraTempDataParams.buffInfo.outBuffBaseOff[%llu] "
        "intraTempDataParams.repeatNum[%llu] intraTempDataParams.inputRepeatStride[%llu] "
        "intraTempDataParams.outputRepeatStride[%llu]",
        loop, intraTempDataParams.inputSliceStride, intraTempDataParams.outputSliceStride,
        intraTempDataParams.sliceSize, intraTempDataParams.buffInfo.inBuffBaseOff,
        intraTempDataParams.buffInfo.outBuffBaseOff, intraTempDataParams.repeatNum,
        intraTempDataParams.inputRepeatStride, intraTempDataParams.outputRepeatStride);
    return;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
template <typename InsAlgTemplate>
HcclResult InsV2AllGatherSequenceExecutorAicpu<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::GenTempResource(
    const AlgResourceCtxSerializable& resCtx, const u32 channelLevelIdx, const InsAlgTemplate& algTemplate,
    TemplateResource& tempReousrce) const
{
    AlgResourceRequest req;
    CHK_RET(algTemplate.GetRes(req));
    if (channelLevelIdx >= remoteRankToChannelInfo_.size()) {
        HCCL_ERROR(
            "[InsV2AllGatherSequenceExecutorAicpu][GenTempResource] channelLevelIdx[%u] should be lower "
            "than remoteRankToChannelInfo_.size()[%zu]",
            channelLevelIdx, remoteRankToChannelInfo_.size());
        return HCCL_E_INTERNAL;
    }
    tempReousrce.channels = remoteRankToChannelInfo_[channelLevelIdx];
    if (resCtx.threads.size() < static_cast<size_t>(req.slaveThreadNum) + 1) {
        HCCL_ERROR(
            "[InsV2AllGatherSequenceExecutorAicpu][GenTempResource] threads size[%zu] is less than required "
            "slave thread num[%u] plus main thread",
            resCtx.threads.size(), req.slaveThreadNum);
        return HCCL_E_INTERNAL;
    }
    tempReousrce.threads.assign(resCtx.threads.begin(), resCtx.threads.begin() + 1 + req.slaveThreadNum);
    return HCCL_SUCCESS;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
HcclResult InsV2AllGatherSequenceExecutorAicpu<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::OrchestrateLoop(
    const OpParam& param, const AlgResourceCtxSerializable& resCtx, InsAlgTemplate0& intraTempAlg,
    InsAlgTemplate1& interTempAlg)
{
    HCCL_INFO("[InsV2AllGatherSequenceExecutorAicpu][OrchestrateLoop] Start");
    const bool isCcu = (engine_ == CommEngine::COMM_ENGINE_CCU);
    if (!isCcu && remoteRankToChannelInfo_.size() < SEQUENCE_EXECUTOR_LEVEL_NUM) {
        HCCL_ERROR(
            "[InsV2AllGatherSequenceExecutorAicpu][OrchestrateLoop] remoteRankToChannelInfo_ size[%zu] is less "
            "than required level num[%u]",
            remoteRankToChannelInfo_.size(), SEQUENCE_EXECUTOR_LEVEL_NUM);
        return HCCL_E_INTERNAL;
    }

    TemplateDataParams interTempDataParams;
    interTempDataParams.buffInfo.inputPtr = param.inputPtr;
    if (isCcu) {
        // CCU：用 output 做中转（inter 段直接写用户 output，不经 cclBuff），减少一次拷贝
        interTempDataParams.buffInfo.outputPtr = param.outputPtr;
        interTempDataParams.buffInfo.outBuffType = BufferType::OUTPUT;
    } else {
        interTempDataParams.buffInfo.outputPtr = resCtx.cclMem.addr;
        interTempDataParams.buffInfo.outBuffType = BufferType::HCCL_BUFFER;
    }
    interTempDataParams.buffInfo.hcclBuff = resCtx.cclMem;
    interTempDataParams.buffInfo.inBuffType = BufferType::INPUT;
    interTempDataParams.buffInfo.hcclBuffType = BufferType::HCCL_BUFFER;

    if (!isCcu) {
        interTempAlg.SetchannelsPerRank(remoteRankToChannelInfo_[1]);
    }

    TemplateDataParams intraTempDataParams;
    if (isCcu) {
        // CCU：intra 段 input=output（读 inter 聚合结果）——isInputOutputEqual=1 跳过本地拷贝
        intraTempDataParams.buffInfo.inputPtr = param.outputPtr;
        intraTempDataParams.buffInfo.inBuffType = BufferType::OUTPUT;
    } else {
        intraTempDataParams.buffInfo.inputPtr = resCtx.cclMem.addr;
        intraTempDataParams.buffInfo.inBuffType = BufferType::HCCL_BUFFER;
    }
    intraTempDataParams.buffInfo.outputPtr = param.outputPtr;
    intraTempDataParams.buffInfo.hcclBuff = resCtx.cclMem;
    intraTempDataParams.buffInfo.outBuffType = BufferType::OUTPUT;
    intraTempDataParams.buffInfo.hcclBuffType = BufferType::HCCL_BUFFER;

    if (!isCcu) {
        intraTempAlg.SetchannelsPerRank(remoteRankToChannelInfo_[0]);
    }

    u32 templateScratchMultiplier = interTempAlg.CalcScratchMultiple(BufferType::INPUT, BufferType::HCCL_BUFFER);

    TemplateResource templateResourceInter;
    TemplateResource templateResourceIntra;

    if (isCcu) {
        // CCU-KFC：kernel 按段切分（段序 = CalcRes 合并顺序：inter 在前 [0, num[0])、
        // intra 在后 [num[0], num[0]+num[1])）；线程与 AICPU 共用。KFC 模板 KernelRun 为
        // 空壳/enqueue 簿记，实际执行由 AIV prepare + KFC server 双 mission 完成。
        if (resCtx.ccuKernelNum.size() < SEQUENCE_EXECUTOR_LEVEL_NUM) {
            HCCL_ERROR(
                "[InsV2AllGatherSequenceExecutorAicpu][OrchestrateLoop] ccuKernelNum size[%zu] < 2",
                resCtx.ccuKernelNum.size());
            return HCCL_E_INTERNAL;
        }
        templateResourceInter.threads = threads_;
        templateResourceInter.ccuKernels.assign(
            resCtx.ccuKernels.begin(), resCtx.ccuKernels.begin() + resCtx.ccuKernelNum[0]);
        templateResourceIntra.threads = threads_;
        templateResourceIntra.ccuKernels.assign(
            resCtx.ccuKernels.begin() + resCtx.ccuKernelNum[0],
            resCtx.ccuKernels.begin() + resCtx.ccuKernelNum[0] + resCtx.ccuKernelNum[1]);
    } else {
        CHK_RET(GenTempResource(resCtx, 1, interTempAlg, templateResourceInter));
        CHK_RET(GenTempResource(resCtx, 0, intraTempAlg, templateResourceIntra));
    }

    u64 maxCountPerLoop = 0;
    if (isCcu) {
        // KFC 执行模型：每轮参数帧承载整块数据（分轮由设备侧 repeat 机制承载），executor
        // 簿记按单轮展开——非空数据 loopTimes=1（hccl 侧 UB_MAX_DATA_SIZE 分块语义不适用于
        // KFC 帧）。count==0（空张量）为合法输入：置 1 使 loopTimes=0（循环体不执行，
        // 与 hccl 侧大常数除法得 0 的语义一致），避免下方 loopTimes 对 0 取模/除零。
        maxCountPerLoop = (dataCount_ == 0U) ? 1U : dataCount_;
    } else {
        if (templateScratchMultiplier == 0) {
            HCCL_ERROR("[%s] templateScratchMultiplier is 0, division by zero.", __func__);
            return HCCL_E_INTERNAL;
        }
        maxCountPerLoop = interTempDataParams.buffInfo.hcclBuff.size / templateScratchMultiplier /
                          HCCL_MIN_SLICE_ALIGN * HCCL_MIN_SLICE_ALIGN / dataTypeSize_;
        if (maxCountPerLoop == 0) {
            HCCL_ERROR(
                "[%s] maxCountPerLoop is 0, dataTypeSize[%llu], hcclBuffSize[%llu], templateScratchMultiplier[%u], "
                "division by zero.",
                __func__, dataTypeSize_, static_cast<unsigned long long>(interTempDataParams.buffInfo.hcclBuff.size),
                templateScratchMultiplier);
            return HCCL_E_INTERNAL;
        }
    }
    u64 loopTimes = dataCount_ / maxCountPerLoop + static_cast<u64>(dataCount_ % maxCountPerLoop != 0);
    u64 processedDataCount = 0;

    for (u64 loop = 0; loop < loopTimes; loop++) {
        u64 currDataCount = (loop == loopTimes - 1) ? dataCount_ - processedDataCount : maxCountPerLoop;

        GenInterTemplateParams(interTempDataParams, processedDataCount, currDataCount, loop);
        CHK_RET(SplitData(currDataCount, rankSizeLevel1_, interTempDataParams));
        CHK_RET(interTempAlg.KernelRun(param, interTempDataParams, templateResourceInter));

        GenIntraTemplateParams(intraTempDataParams, processedDataCount, currDataCount, loop);
        CHK_RET(intraTempAlg.KernelRun(param, intraTempDataParams, templateResourceIntra));

        processedDataCount += currDataCount;
    }

    HCCL_INFO("[InsV2AllGatherSequenceExecutorAicpu][OrchestrateLoop] End.");
    return HCCL_SUCCESS;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
HcclResult InsV2AllGatherSequenceExecutorAicpu<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::SplitData(
    const u64 dataCount, const u64 rankSize, TemplateDataParams& tempAlgParams) const
{
    u32 sliceNum = rankSize;
    tempAlgParams.allRankSliceSize.clear();
    tempAlgParams.allRankDispls.clear();
    tempAlgParams.allRankProcessedDataCount.clear();
    tempAlgParams.allRankSliceSize.reserve(sliceNum);
    tempAlgParams.allRankDispls.reserve(sliceNum);
    tempAlgParams.allRankProcessedDataCount.reserve(sliceNum);

    u64 sliceSize = dataCount * dataTypeSize_;
    for (u32 i = 0; i < sliceNum; i++) {
        tempAlgParams.allRankDispls.emplace_back(i * sliceSize);
        tempAlgParams.allRankSliceSize.emplace_back(sliceSize);
        tempAlgParams.allRankProcessedDataCount.emplace_back(dataCount);
    }
    return HCCL_SUCCESS;
}

REGISTER_EXECUTOR_BY_TWO_TEMPS(
    HcclCMDType::HCCL_CMD_ALLGATHER, AicpuAllGatherSequenceMeshConcurNHR, InsV2AllGatherSequenceExecutorAicpu,
    TopoMatchMultilevel, InsTempAllGatherMesh1D1DZAxisDetour, InsTempAllGatherNHR);
REGISTER_ALG_META(
    HcclCMDType::HCCL_CMD_ALLGATHER, AicpuAllGatherSequenceMeshConcurNHR, AlgEngine::AICPU, "sequence[mesh,nhr]",
    COND_NONE, kAicpuAllGatherSequenceMeshConcurNHRPatterns, 0);

#if !defined(AICPU_COMPILE) && MC2_CLIENT_ENABLE_CCU
// PC16 缺口①：hccl 原名 CcuSchedAllGatherSequenceMeshMesh（inter 槽位实挂 Mesh 模板）的承接件。
// devkit 按配方 sequence[mesh,nhr] 命名：inter 槽位挂 NHR 模板（PC16 N=2 时 GetNHRStepNum(2)=1，
// 单步数学等价逐对端直发，无正确性差异），名、配方、模板三者一致。两名为同一分档位，对拍经
// 映射表换算（hccl ...SequenceMeshMesh ↔ devkit ...SequenceMeshNHR ↔ sequence[mesh,nhr]）。
// 执行模型：KFC server 双 mission（mission 0 = inter lane NHR 聚合 → 置帧内段序旗标 →
// mission 1 = intra 框内 Mesh 散布），段序由旗标保证（非 mission 并发）。
REGISTER_EXECUTOR_BY_TWO_TEMPS(
    HcclCMDType::HCCL_CMD_ALLGATHER, CcuSchedAllGatherSequenceMeshNHR, InsV2AllGatherSequenceExecutorAicpu,
    TopoMatchTwoLevel, CcuTempKfcAllGatherMesh1DMem2Mem, CcuTempKfcAllGatherNHR1DMem2Mem);
REGISTER_ALG_META(
    HcclCMDType::HCCL_CMD_ALLGATHER, CcuSchedAllGatherSequenceMeshNHR, AlgEngine::CCU, "sequence[mesh,nhr]", COND_NONE,
    kCcuSchedAllGatherSequenceMeshNHRPatterns, 0);
#endif

} // namespace mc2_ops_hccl
