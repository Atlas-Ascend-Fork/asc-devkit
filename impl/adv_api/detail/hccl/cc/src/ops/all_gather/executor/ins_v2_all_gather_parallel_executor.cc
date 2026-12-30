/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "ins_v2_all_gather_parallel_executor.h"
#include <cstring>
#include <cmath>
#include "alg_data_trans_wrapper.h"
#include "ins_temp_all_gather_mesh_1D.h"
#include "ins_temp_all_gather_nhr.h"
#if !defined(AICPU_COMPILE) && MC2_CLIENT_ENABLE_CCU
#include "ccu_temp_kfc_all_gather_mesh_1D_mem2mem.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_mem2mem.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_multi_jetty_mem2mem.h"
#endif
#include "topo_match_pcie_mix.h"
#include "alg_data_trans_wrapper.h"

#include "topo_match_multilevel.h"
#include "topo_match_two_level.h"
#include "topo_match_ubx.h"
#include "alg_meta_registry.h"
#include "all_gather_alg_patterns.h"
#include "external_alg_rules.h"

namespace mc2_ops_hccl {
namespace {
constexpr u32 REQUIRED_HIERARCHY_INFO_NUM = 2;
} // namespace

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
InsV2AllGatherParallelExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::InsV2AllGatherParallelExecutor()
{}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
HcclResult InsV2AllGatherParallelExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::CalcAlgHierarchyInfo(
    HcclComm comm, TopoInfoWithNetLayerDetails* topoInfo, AlgHierarchyInfoForAllLevel& algHierarchyInfo)
{
    AlgTopoMatch topoMatch;
    CHK_RET(topoMatch.MatchTopo(comm, topoInfo, algHierarchyInfo));
    return HCCL_SUCCESS;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
HcclResult InsV2AllGatherParallelExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const AlgHierarchyInfoForAllLevel& algHierarchyInfo, AlgResourceRequest& resourceRequest)
{
    myRank_ = topoInfo->userRank;
    if (param.algName != nullptr && std::strcmp(param.algName, "CcuSchedAllGatherParallelMeshNHRMultiLink") == 0 &&
        (topoInfo->level0Topo != Level0Shape::MESH_1D_CLOS || topoInfo->level0PcieMix ||
         topoInfo->topoLevelNums != 1U)) {
        HCCL_ERROR(
            "[ParallelAllGather] expected one MESH_1D_CLOS layer without PCIe mixing, got level0Topo[%u], "
            "level0PcieMix[%d], topoLevelNums[%u].",
            static_cast<u32>(topoInfo->level0Topo), topoInfo->level0PcieMix, topoInfo->topoLevelNums);
        return HCCL_E_NOT_SUPPORT;
    }
    // 构建template
    std::vector<std::vector<u32>> intraHierarchyInfo;
    std::vector<std::vector<u32>> interHierarchyInfo;
    if (topoInfo->level0Topo == Level0Shape::MESH_1D_CLOS && !topoInfo->level0PcieMix) {
        CHK_PRT_RET(
            algHierarchyInfo.infos.empty() || algHierarchyInfo.infos[0].size() < REQUIRED_HIERARCHY_INFO_NUM,
            HCCL_ERROR(
                "[%s] expected at least %u groups at level 0, got levels[%zu], level0Groups[%zu].", __func__,
                REQUIRED_HIERARCHY_INFO_NUM, algHierarchyInfo.infos.size(),
                algHierarchyInfo.infos.empty() ? 0U : algHierarchyInfo.infos[0].size()),
            HCCL_E_PARA);
        intraHierarchyInfo = {algHierarchyInfo.infos[0][0]};
        std::vector<u32> closRanks;
        u32 meshSize = algHierarchyInfo.infos[0][0].size();
        CHK_PRT_RET(meshSize == 0U, HCCL_ERROR("[ParallelAllGather] empty Mesh group"), HCCL_E_PARA);
        for (auto rank : algHierarchyInfo.infos[0][1]) {
            if (rank % meshSize == topoInfo->userRank % meshSize) {
                closRanks.push_back(rank);
            }
        }
        interHierarchyInfo = {closRanks};
    } else {
        CHK_PRT_RET(
            algHierarchyInfo.infos.size() < REQUIRED_HIERARCHY_INFO_NUM || algHierarchyInfo.infos[0].empty() ||
                algHierarchyInfo.infos[1].empty(),
            HCCL_ERROR(
                "[InsAllGatherParallelExecutor][CalcRes] expected at least %u levels with groups at levels 0 and 1, "
                "got levels[%zu], level0Groups[%zu], level1Groups[%zu].",
                REQUIRED_HIERARCHY_INFO_NUM, algHierarchyInfo.infos.size(),
                algHierarchyInfo.infos.empty() ? 0U : algHierarchyInfo.infos[0].size(),
                algHierarchyInfo.infos.size() < REQUIRED_HIERARCHY_INFO_NUM ? 0U : algHierarchyInfo.infos[1].size()),
            HcclResult::HCCL_E_INTERNAL);
        intraHierarchyInfo = algHierarchyInfo.infos[0];
        interHierarchyInfo = algHierarchyInfo.infos[1];
    }
    InsAlgTemplate0 intraTempAlg(param, topoInfo->userRank, intraHierarchyInfo);
    InsAlgTemplate1 interTempAlg(param, topoInfo->userRank, interHierarchyInfo);

    // 调用计算资源的函数
    AlgResourceRequest intraTempRequest;
    AlgResourceRequest interTempRequest;
    CHK_RET(intraTempAlg.CalcRes(comm, param, topoInfo, intraTempRequest));
    CHK_RET(interTempAlg.CalcRes(comm, param, topoInfo, interTempRequest));
#if !defined(AICPU_COMPILE) && MC2_CLIENT_ENABLE_CCU
    // 自适应切分的比例只被 KFC 两阶段程序使用，其他路径仍按 1/2 切分，不需要采集端口信息
    const bool isKfcParallelAllGather =
        param.algName != nullptr && (std::strcmp(param.algName, KFC_PARALLEL_ALL_GATHER_ALG_NAME) == 0 ||
                                     std::strcmp(param.algName, KFC_PARALLEL_ALL_GATHER_PLAIN_ALG_NAME) == 0);
    if (param.engine == CommEngine::COMM_ENGINE_CCU && isKfcParallelAllGather) {
        // 自适应切分：KFC 路径的数据在 AIV prepare 中切分，host 在资源阶段算出“先 Mesh 后 NHR”数据片的比例，
        // 以千分比经资源上下文下发。
        // 配置值（通信域配置或环境变量）表示“先 NHR 后 Mesh”数据片的比例，取反后就是 meshFirstRatio。
        // 显式配置时直接使用配置值；没有配置时才使用内置公式。
        double meshFirstRatio = 1.0 - param.opConfig.multipleDimensionSplitRatio;
        if (param.opConfig.multipleDimensionSplitRatioSource == MultipleDimensionSplitRatioSource::BUILTIN_FORMULA) {
            // 端口信息只在公式生效时需要，所有 rank 查询的都是同一个 rank 的链路，算出的比例在通信域内一致。
            // 采集失败的 rank 如果自行回退就会与其他 rank 不一致，所以采集失败时直接报错，不回退。
            ParallelChannelPortInfo parallelPortInfo;
            if (SupportsParallelAdaptiveSplit(topoInfo, algHierarchyInfo) &&
                topoInfo->level0Topo != Level0Shape::MESH_1D_CLOS) {
                CHK_RET(CollectParallelPortInfoFromRankGraph(
                    comm, myRank_, topoInfo->userRankSize, topoInfo->physicalLevels[0].ref.netLayer,
                    topoInfo->physicalLevels[1].ref.netLayer, parallelPortInfo));
            }
            meshFirstRatio = CalcParallelDataSplitRatio(
                intraHierarchyInfo[0].size(), interHierarchyInfo[0].size(), parallelPortInfo, topoInfo,
                algHierarchyInfo, ParallelDataSplitType::ALL_GATHER, 1.0 - param.opConfig.multipleDimensionSplitRatio);
        }
        resourceRequest.parallelDataSplitRatioPermille = ParallelSplitRatioToPermille(meshFirstRatio);
        HCCL_INFO(
            "[InsV2AllGatherParallelExecutor][CalcRes] parallel data split, source[%u], meshFirstRatio[%f], "
            "permille[%u].",
            static_cast<u32>(param.opConfig.multipleDimensionSplitRatioSource), meshFirstRatio,
            resourceRequest.parallelDataSplitRatioPermille);
    }
    if (param.algName != nullptr && std::strcmp(param.algName, KFC_PARALLEL_ALL_GATHER_ALG_NAME) == 0) {
        // 原 hccl 的四组 TemplateDataParams 依赖这两个维度。不能仅将
        // Server 的 Mesh rankId 当作全局 rank，也不能由 Server 猜 NHR 步骤。
        CHK_PRT_RET(
            intraTempRequest.ccuKernelInfos.size() != 1U || interTempRequest.ccuKernelInfos.size() != 1U,
            HCCL_ERROR(
                "[ParallelAllGather] expected one Mesh and one NHR kernel, got meshKernels[%zu], nhrKernels[%zu].",
                intraTempRequest.ccuKernelInfos.size(), interTempRequest.ccuKernelInfos.size()),
            HCCL_E_PARA);
        auto mesh = std::make_shared<CcuKernelArgBase>();
        intraTempRequest.ccuKernelInfos[0].setKernelArg(mesh);
        auto* nhr =
            static_cast<CcuKernelArgKfcAllGatherNHR1DMultiJettyMem2Mem*>(interTempRequest.ccuKernelInfos[0].kernelArg);
        CHK_PTR_NULL(nhr);
        auto arg = std::make_shared<KfcParallelAllGatherArg>();
        arg->rankSizeLevel0 = intraHierarchyInfo[0].size();
        arg->rankIdxLevel0 = topoInfo->userRank % arg->rankSizeLevel0;
        arg->rankSizeLevel1 = nhr->rankSize;
        arg->rankIdxLevel1 = nhr->rankId;
        // 地址公式要求矩形、连续的 row-major rank 布局；强制指定算法也须检查。
        CHK_PRT_RET(
            arg->rankSizeLevel0 < 2U || arg->rankSizeLevel1 < 2U ||
                arg->rankSizeLevel0 * arg->rankSizeLevel1 != topoInfo->userRankSize,
            HCCL_ERROR(
                "[ParallelAllGather] unsupported rectangular rank layout, rankSizeLevel0[%u], rankSizeLevel1[%u], "
                "expected both sizes >= 2 and their product to equal userRankSize[%u].",
                arg->rankSizeLevel0, arg->rankSizeLevel1, topoInfo->userRankSize),
            HCCL_E_PARA);
        for (uint32_t i = 0; i < arg->rankSizeLevel0; ++i) {
            CHK_PRT_RET(
                intraHierarchyInfo[0][i] != arg->rankIdxLevel1 * arg->rankSizeLevel0 + i,
                HCCL_ERROR(
                    "[ParallelAllGather] non-contiguous Mesh ranks, index[%u], rank[%u], expected[%u].", i,
                    intraHierarchyInfo[0][i], arg->rankIdxLevel1 * arg->rankSizeLevel0 + i),
                HCCL_E_PARA);
        }
        for (uint32_t i = 0; i < arg->rankSizeLevel1; ++i) {
            CHK_PRT_RET(
                interHierarchyInfo[0][i] != i * arg->rankSizeLevel0 + arg->rankIdxLevel0,
                HCCL_ERROR(
                    "[ParallelAllGather] non-contiguous NHR ranks, index[%u], rank[%u], expected[%u].", i,
                    interHierarchyInfo[0][i], i * arg->rankSizeLevel0 + arg->rankIdxLevel0),
                HCCL_E_PARA);
        }
        arg->jettyNum = nhr->jettyNum;
        arg->stepInfoVector = nhr->stepInfoVector;
        arg->rank2ChannelIdx = nhr->rank2ChannelIdx;
        mesh->algSubType = nhr->algSubType = KFC_PARALLEL_ALL_GATHER_SUB_TYPE;
        mesh->algArg = nhr->algArg = arg;
    } else if (param.algName != nullptr && std::strcmp(param.algName, KFC_PARALLEL_ALL_GATHER_PLAIN_ALG_NAME) == 0) {
        // plain 档（缺口②，PC16 两层 Mesh 形态）：inter 槽位为 plain NHR 模板（每对端 1 条链路），
        // 复用 parallel 两阶段程序。KFC 双 mission 拓扑容纳 mesh+单 die NHR；inter 域链路跨双 die
        // （dieNum=2，需三 mission）超出 KFC_MAX_MISSION_NUM，此处显式拒绝（fail-fast）。
        // 已登记限制（非静默缺陷）：die 数在资源期建链后由 GetDieInfoFromChannelDescs 探测，
        // selector 阶段 topoInfo 无该维度、无法前置门控；三 mission 拓扑为 KFC 基础设施后续工作项。
        // 期间遇此形态可经 algConfig/HCCL_ALGO 钉 sole[nhr] 回落 CcuSchedAllGatherSoleNHR
        // （其 KFC 形态双 mission 全 NHR，可承接双 die）。
        CHK_PRT_RET(
            intraTempRequest.ccuKernelInfos.size() != 1U || interTempRequest.ccuKernelInfos.size() != 1U,
            HCCL_ERROR("[ParallelAllGather] plain form expects one Mesh and one single-die NHR kernel "
                       "(dual-die inter channels exceed the KFC dual-mission topology); "
                       "pin sole[nhr] via algConfig/HCCL_ALGO to fall back to CcuSchedAllGatherSoleNHR"),
            HCCL_E_NOT_SUPPORT);
        auto mesh = std::make_shared<CcuKernelArgBase>();
        intraTempRequest.ccuKernelInfos[0].setKernelArg(mesh);
        auto* nhr = static_cast<CcuKernelArgKfcAllGatherNHR1DMem2Mem*>(interTempRequest.ccuKernelInfos[0].kernelArg);
        CHK_PTR_NULL(nhr);
        auto arg = std::make_shared<KfcParallelAllGatherArg>();
        arg->rankSizeLevel0 = intraHierarchyInfo[0].size();
        arg->rankIdxLevel0 = topoInfo->userRank % arg->rankSizeLevel0;
        arg->rankSizeLevel1 = nhr->rankSize;
        arg->rankIdxLevel1 = nhr->rankId;
        // 地址公式要求矩形、连续的 row-major rank 布局；强制指定算法也须检查。
        CHK_PRT_RET(
            arg->rankSizeLevel0 < 2U || arg->rankSizeLevel1 < 2U ||
                arg->rankSizeLevel0 * arg->rankSizeLevel1 != topoInfo->userRankSize,
            HCCL_ERROR("[ParallelAllGather] unsupported rectangular rank layout"), HCCL_E_PARA);
        for (uint32_t i = 0; i < arg->rankSizeLevel0; ++i) {
            CHK_PRT_RET(
                intraHierarchyInfo[0][i] != arg->rankIdxLevel1 * arg->rankSizeLevel0 + i,
                HCCL_ERROR("[ParallelAllGather] non-contiguous Mesh ranks"), HCCL_E_PARA);
        }
        for (uint32_t i = 0; i < arg->rankSizeLevel1; ++i) {
            CHK_PRT_RET(
                interHierarchyInfo[0][i] != i * arg->rankSizeLevel0 + arg->rankIdxLevel0,
                HCCL_ERROR("[ParallelAllGather] non-contiguous NHR ranks"), HCCL_E_PARA);
        }
        arg->jettyNum = 1U; // plain 档每对端 1 条链路（与 MultiLink 档 NHR 侧 jettyNum 收敛口径一致）
        arg->stepInfoVector = nhr->stepInfoVector;
        arg->rank2ChannelIdx = nhr->rank2ChannelIdx;
        mesh->algSubType = nhr->algSubType = KFC_PARALLEL_ALL_GATHER_SUB_TYPE;
        mesh->algArg = nhr->algArg = arg;
    }
#endif
    constexpr u32 SUB_MAIN_THREAD_NUM = 2;
    resourceRequest.notifyNumOnMainThread = SUB_MAIN_THREAD_NUM; // 用于两个template间同步
    resourceRequest.slaveThreadNum =
        intraTempRequest.slaveThreadNum + interTempRequest.slaveThreadNum + SUB_MAIN_THREAD_NUM;
    resourceRequest.notifyNumPerThread.emplace_back(intraTempRequest.notifyNumOnMainThread + 1);
    resourceRequest.notifyNumPerThread.insert(
        resourceRequest.notifyNumPerThread.end(), intraTempRequest.notifyNumPerThread.begin(),
        intraTempRequest.notifyNumPerThread.end());
    resourceRequest.notifyNumPerThread.emplace_back(interTempRequest.notifyNumOnMainThread + 1);
    resourceRequest.notifyNumPerThread.insert(
        resourceRequest.notifyNumPerThread.end(), interTempRequest.notifyNumPerThread.begin(),
        interTempRequest.notifyNumPerThread.end());
    if (param.engine != COMM_ENGINE_CCU) {
        CHK_PRT_RET(
            intraTempRequest.channels.empty() || interTempRequest.channels.empty(),
            HCCL_ERROR("[InsAllGatherParallelExecutor][CalcRes] intraTemplate or interTemplate has empty channels."),
            HcclResult::HCCL_E_INTERNAL);
        resourceRequest.channels.emplace_back(intraTempRequest.channels[0]);
        resourceRequest.channels.emplace_back(interTempRequest.channels[0]);
    } else {
        // ccu
        HCCL_INFO(
            "[InsAllGatherParallelExecutor][CalcRes] intraTemplate has [%d] kernels.",
            intraTempRequest.ccuKernelNum[0]);
        resourceRequest.ccuKernelInfos.insert(
            resourceRequest.ccuKernelInfos.end(), intraTempRequest.ccuKernelInfos.begin(),
            intraTempRequest.ccuKernelInfos.end());
        resourceRequest.ccuKernelNum.emplace_back(intraTempRequest.ccuKernelNum[0]);
        HCCL_INFO(
            "[InsAllGatherParallelExecutor][CalcRes] interTemplate has [%d] kernels.",
            interTempRequest.ccuKernelNum[0]);
        resourceRequest.ccuKernelInfos.insert(
            resourceRequest.ccuKernelInfos.end(), interTempRequest.ccuKernelInfos.begin(),
            interTempRequest.ccuKernelInfos.end());
        resourceRequest.ccuKernelNum.emplace_back(interTempRequest.ccuKernelNum[0]);
    }
    HCCL_DEBUG(
        "[InsV2AllGatherParallelExecutor][CalcRes] myRank[%u], notifyNumOnMainThread[%u], slaveThreadNum[%u], "
        "channels[%zu]",
        myRank_, resourceRequest.notifyNumOnMainThread, resourceRequest.slaveThreadNum,
        resourceRequest.channels.size());
    for (auto i = 0; i < resourceRequest.notifyNumPerThread.size(); i++) {
        HCCL_DEBUG(
            "[InsV2AllGatherParallelExecutor][CalcRes] myRank[%u], notifyNumPerThread[%u]=[%u]", myRank_, i,
            resourceRequest.notifyNumPerThread[i]);
    }

    return HCCL_SUCCESS;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
void InsV2AllGatherParallelExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::GenTemplateAlgParamsIntra0(
    const OpParam& param, const AlgResourceCtxSerializable& resCtx, const u64 dataOffset,
    const u64 dataCountPerLoopAixs0, const u64 scratchOffset, TemplateDataParams& tempAlgParamsIntra0) const
{
    tempAlgParamsIntra0.buffInfo.inputPtr = param.inputPtr;
    tempAlgParamsIntra0.buffInfo.outputPtr = param.outputPtr;
    tempAlgParamsIntra0.buffInfo.hcclBuff = resCtx.cclMem;
    tempAlgParamsIntra0.buffInfo.inBuffType = BufferType::INPUT;
    tempAlgParamsIntra0.buffInfo.outBuffType = BufferType::OUTPUT;
    tempAlgParamsIntra0.buffInfo.hcclBuffType = BufferType::HCCL_BUFFER;
    tempAlgParamsIntra0.buffInfo.inputSize = param.inputSize;
    tempAlgParamsIntra0.buffInfo.outputSize = param.outputSize;

    const u64 rankStrideBytes = (strideCount_ == 0) ? dataSize_ : strideCount_ * dataTypeSize_;
    tempAlgParamsIntra0.buffInfo.inBuffBaseOff = dataOffset;
    tempAlgParamsIntra0.buffInfo.outBuffBaseOff = rankIdxLevel1_ * rankSizeLevel0_ * rankStrideBytes + dataOffset;
    tempAlgParamsIntra0.buffInfo.hcclBuffBaseOff = scratchOffset;
    tempAlgParamsIntra0.sliceSize = dataCountPerLoopAixs0 * dataTypeSize_;
    tempAlgParamsIntra0.count = dataCountPerLoopAixs0;
    tempAlgParamsIntra0.tailSize = tempAlgParamsIntra0.sliceSize;

    tempAlgParamsIntra0.inputSliceStride = 0;
    tempAlgParamsIntra0.outputSliceStride = rankStrideBytes;
    tempAlgParamsIntra0.repeatNum = 1;
    tempAlgParamsIntra0.inputRepeatStride = 0;
    tempAlgParamsIntra0.outputRepeatStride = 0;
    tempAlgParamsIntra0.enableRemoteMemAccess = param.opMode == OpMode::OFFLOAD;

    HCCL_DEBUG(
        "[InsV2AllGatherParallelExecutor][GenTemplateAlgParamsIntra0] rank[%u] inBuffBaseOff[%llu] "
        "outBuffBaseOff[%llu] scratchBuffBaseOff[%llu] sliceSize[%llu] outputSliceStride[%llu] rankSizeLevel0[%u] "
        "rankSizeLevel1[%u] rankIdxLevel0[%u] rankIdxLevel1[%u]",
        myRank_, tempAlgParamsIntra0.buffInfo.inBuffBaseOff, tempAlgParamsIntra0.buffInfo.outBuffBaseOff,
        tempAlgParamsIntra0.buffInfo.hcclBuffBaseOff, tempAlgParamsIntra0.sliceSize,
        tempAlgParamsIntra0.outputSliceStride, rankSizeLevel0_, rankSizeLevel1_, rankIdxLevel0_, rankIdxLevel1_);
    return;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
void InsV2AllGatherParallelExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::GenTemplateAlgParamsInter0(
    const OpParam& param, const AlgResourceCtxSerializable& resCtx, const u64 dataOffset,
    const u64 dataCountPerLoopAixs0, const u64 scratchOffset, TemplateDataParams& tempAlgParamsInter0) const
{
    tempAlgParamsInter0.buffInfo.inputPtr = param.outputPtr;
    tempAlgParamsInter0.buffInfo.outputPtr = param.outputPtr;
    tempAlgParamsInter0.buffInfo.hcclBuff = resCtx.cclMem;
    tempAlgParamsInter0.buffInfo.inBuffBaseOff = dataOffset;
    tempAlgParamsInter0.buffInfo.outBuffBaseOff = dataOffset;
    tempAlgParamsInter0.buffInfo.hcclBuffBaseOff = scratchOffset;
    tempAlgParamsInter0.buffInfo.inBuffType = BufferType::OUTPUT;
    tempAlgParamsInter0.buffInfo.outBuffType = BufferType::OUTPUT;
    tempAlgParamsInter0.buffInfo.hcclBuffType = BufferType::HCCL_BUFFER;
    tempAlgParamsInter0.buffInfo.inputSize = param.inputSize;
    tempAlgParamsInter0.buffInfo.outputSize = param.outputSize;
    tempAlgParamsInter0.sliceSize = dataCountPerLoopAixs0 * dataTypeSize_;
    tempAlgParamsInter0.count = dataCountPerLoopAixs0;
    tempAlgParamsInter0.tailSize = tempAlgParamsInter0.sliceSize;

    const u64 rankStrideBytes = (strideCount_ == 0) ? dataSize_ : strideCount_ * dataTypeSize_;
    tempAlgParamsInter0.inputSliceStride = rankStrideBytes * rankSizeLevel0_;
    tempAlgParamsInter0.outputSliceStride = rankStrideBytes * rankSizeLevel0_;
    tempAlgParamsInter0.repeatNum = rankSizeLevel0_;
    tempAlgParamsInter0.inputRepeatStride = rankStrideBytes;
    tempAlgParamsInter0.outputRepeatStride = rankStrideBytes;
    tempAlgParamsInter0.enableRemoteMemAccess = param.opMode == OpMode::OFFLOAD;
    HCCL_DEBUG(
        "[InsV2AllGatherParallelExecutor][GenTemplateAlgParamsInter0] rank[%u] inBuffBaseOff[%llu] "
        "outBuffBaseOff[%llu] scratchBuffBaseOff[%llu] sliceSize[%llu] outputSliceStride[%llu] "
        "outputRepeatStride[%llu]",
        myRank_, tempAlgParamsInter0.buffInfo.inBuffBaseOff, tempAlgParamsInter0.buffInfo.outBuffBaseOff,
        tempAlgParamsInter0.buffInfo.hcclBuffBaseOff, tempAlgParamsInter0.sliceSize,
        tempAlgParamsInter0.outputSliceStride, tempAlgParamsInter0.outputRepeatStride);
    return;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
void InsV2AllGatherParallelExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::GenTemplateAlgParamsInter1(
    const OpParam& param, const AlgResourceCtxSerializable& resCtx, const u64 dataOffset,
    const u64 dataCountPerLoopAixs1, const u64 scratchOffset, TemplateDataParams& tempAlgParamsInter1) const
{
    tempAlgParamsInter1.buffInfo.inputPtr = param.inputPtr;
    tempAlgParamsInter1.buffInfo.outputPtr = param.outputPtr;
    tempAlgParamsInter1.buffInfo.hcclBuff = resCtx.cclMem;
    const u64 rankStrideBytes = (strideCount_ == 0) ? dataSize_ : strideCount_ * dataTypeSize_;
    tempAlgParamsInter1.buffInfo.inBuffBaseOff = dataOffset;
    tempAlgParamsInter1.buffInfo.outBuffBaseOff = rankIdxLevel0_ * rankStrideBytes + dataOffset;
    tempAlgParamsInter1.buffInfo.hcclBuffBaseOff = scratchOffset;
    tempAlgParamsInter1.buffInfo.inBuffType = BufferType::INPUT;
    tempAlgParamsInter1.buffInfo.outBuffType = BufferType::OUTPUT;
    tempAlgParamsInter1.buffInfo.hcclBuffType = BufferType::HCCL_BUFFER;
    tempAlgParamsInter1.buffInfo.inputSize = param.inputSize;
    tempAlgParamsInter1.buffInfo.outputSize = param.outputSize;

    tempAlgParamsInter1.sliceSize = dataCountPerLoopAixs1 * dataTypeSize_;
    tempAlgParamsInter1.count = dataCountPerLoopAixs1;
    tempAlgParamsInter1.tailSize = tempAlgParamsInter1.sliceSize;

    tempAlgParamsInter1.inputSliceStride = 0;
    tempAlgParamsInter1.outputSliceStride = rankStrideBytes * rankSizeLevel0_;
    tempAlgParamsInter1.repeatNum = 1;
    tempAlgParamsInter1.inputRepeatStride = 0;
    tempAlgParamsInter1.outputRepeatStride = 0;
    tempAlgParamsInter1.enableRemoteMemAccess = param.opMode == OpMode::OFFLOAD;
    HCCL_DEBUG(
        "[InsV2AllGatherParallelExecutor][GenTemplateAlgParamsInter1] rank[%u] inBuffBaseOff[%llu] "
        "outBuffBaseOff[%llu] scratchBuffBaseOff[%llu] sliceSize[%llu] outputSliceStride[%llu]",
        myRank_, tempAlgParamsInter1.buffInfo.inBuffBaseOff, tempAlgParamsInter1.buffInfo.outBuffBaseOff,
        tempAlgParamsInter1.buffInfo.hcclBuffBaseOff, tempAlgParamsInter1.sliceSize,
        tempAlgParamsInter1.outputSliceStride);
    return;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
void InsV2AllGatherParallelExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::GenTemplateAlgParamsIntra1(
    const OpParam& param, const AlgResourceCtxSerializable& resCtx, const u64 dataOffset,
    const u64 dataCountPerLoopAixs1, const u64 scratchOffset, TemplateDataParams& tempAlgParamsIntra1) const
{
    tempAlgParamsIntra1.buffInfo.inputPtr = param.outputPtr;
    tempAlgParamsIntra1.buffInfo.outputPtr = param.outputPtr;
    tempAlgParamsIntra1.buffInfo.hcclBuff = resCtx.cclMem;
    tempAlgParamsIntra1.buffInfo.inBuffBaseOff = dataOffset;
    tempAlgParamsIntra1.buffInfo.outBuffBaseOff = dataOffset;
    tempAlgParamsIntra1.buffInfo.hcclBuffBaseOff = scratchOffset;
    tempAlgParamsIntra1.buffInfo.inBuffType = BufferType::OUTPUT;
    tempAlgParamsIntra1.buffInfo.outBuffType = BufferType::OUTPUT;
    tempAlgParamsIntra1.buffInfo.hcclBuffType = BufferType::HCCL_BUFFER;
    tempAlgParamsIntra1.buffInfo.inputSize = param.inputSize;
    tempAlgParamsIntra1.buffInfo.outputSize = param.outputSize;
    tempAlgParamsIntra1.sliceSize = dataCountPerLoopAixs1 * dataTypeSize_;
    tempAlgParamsIntra1.count = dataCountPerLoopAixs1;
    tempAlgParamsIntra1.tailSize = tempAlgParamsIntra1.sliceSize;

    const u64 rankStrideBytes = (strideCount_ == 0) ? dataSize_ : strideCount_ * dataTypeSize_;
    tempAlgParamsIntra1.inputSliceStride = rankStrideBytes;
    tempAlgParamsIntra1.outputSliceStride = rankStrideBytes;
    tempAlgParamsIntra1.repeatNum = rankSizeLevel1_;
    tempAlgParamsIntra1.inputRepeatStride = rankStrideBytes * rankSizeLevel0_;
    tempAlgParamsIntra1.outputRepeatStride = rankStrideBytes * rankSizeLevel0_;
    tempAlgParamsIntra1.enableRemoteMemAccess = param.opMode == OpMode::OFFLOAD;
    HCCL_DEBUG(
        "[InsV2AllGatherParallelExecutor][GenTemplateAlgParamsIntra1] rank[%u] inBuffBaseOff[%llu] "
        "outBuffBaseOff[%llu] scratchBuffBaseOff[%llu] sliceSize[%llu] outputSliceStride[%llu] "
        "outputRepeatStride[%llu]",
        myRank_, tempAlgParamsIntra1.buffInfo.inBuffBaseOff, tempAlgParamsIntra1.buffInfo.outBuffBaseOff,
        tempAlgParamsIntra1.buffInfo.hcclBuffBaseOff, tempAlgParamsIntra1.sliceSize,
        tempAlgParamsIntra1.outputSliceStride, tempAlgParamsIntra1.outputRepeatStride);
    return;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
uint64_t InsV2AllGatherParallelExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::GetRankSize(
    const std::vector<std::vector<u32>>& vTopo) const
{
    uint64_t count = 1;
    for (const auto& i : vTopo) {
        count *= i.size();
    }
    return count;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
HcclResult InsV2AllGatherParallelExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::Orchestrate(
    const OpParam& param, const AlgResourceCtxSerializable& resCtx)
{
    if (resCtx.algHierarchyInfo.infos.empty() || resCtx.algHierarchyInfo.infos.size() < REQUIRED_HIERARCHY_INFO_NUM) {
        HCCL_ERROR(
            "[%s] expected at least %u hierarchy levels, got %zu.", __func__, REQUIRED_HIERARCHY_INFO_NUM,
            resCtx.algHierarchyInfo.infos.size());
        return HCCL_E_PARA;
    }
    HCCL_INFO("[InsV2AllGatherParallelExecutor][Orchestrate] Orchestrate Start");
    maxTmpMemSize_ = resCtx.cclMem.size; // maxTmpMemSize_设定为cclIn的大小，op中将申请的HcclBuff全给了cclIn
    myRank_ = resCtx.topoInfo.userRank;
    // 给channels_和threads_赋值
    threads_ = resCtx.threads;
    if (param.engine != CommEngine::COMM_ENGINE_AIV && param.engine != CommEngine::COMM_ENGINE_CCU) {
        CHK_RET(RestoreChannelMap(resCtx, remoteRankToChannelInfo_));
        intraLinkMap_ = remoteRankToChannelInfo_[0];
        interLinkMap_ = remoteRankToChannelInfo_[1];
    }

    dataCount_ = param.DataDes.count;
    dataType_ = param.DataDes.dataType;
    dataTypeSize_ = DATATYPE_SIZE_TABLE[param.DataDes.dataType];
    dataSize_ = dataCount_ * dataTypeSize_;
    strideCount_ = param.DataDes.strideCount;
    HCCL_DEBUG("[InsV2AllGatherParallelExecutor][Orchestrate] strideCount[%lu]", strideCount_);

    if (resCtx.topoInfo.level0Topo == Level0Shape::MESH_1D_CLOS && !resCtx.topoInfo.level0PcieMix) {
        CHK_PRT_RET(
            resCtx.algHierarchyInfo.infos[0].size() < REQUIRED_HIERARCHY_INFO_NUM,
            HCCL_ERROR(
                "[%s] algHierarchyInfo.infos[0] size[%zu] is less than 2.", __func__,
                resCtx.algHierarchyInfo.infos[0].size()),
            HCCL_E_PARA);
        intraHierarchyInfo_ = {resCtx.algHierarchyInfo.infos[0][0]};
        std::vector<u32> closRanks;
        u32 meshSize = resCtx.algHierarchyInfo.infos[0][0].size();
        for (auto rank : resCtx.algHierarchyInfo.infos[0][1]) {
            if (rank % meshSize == resCtx.topoInfo.userRank % meshSize) {
                closRanks.push_back(rank);
            }
        }
        interHierarchyInfo_ = {closRanks};
    } else {
        CHK_PRT_RET(
            resCtx.algHierarchyInfo.infos[0].empty() || resCtx.algHierarchyInfo.infos[1].empty(),
            HCCL_ERROR("[%s] algHierarchyInfo contains an empty hierarchy level.", __func__), HCCL_E_PARA);
        intraHierarchyInfo_ = resCtx.algHierarchyInfo.infos[0];
        interHierarchyInfo_ = resCtx.algHierarchyInfo.infos[1];
    }
    rankSizeLevel0_ = GetRankSize(intraHierarchyInfo_);
    rankSizeLevel1_ = GetRankSize(interHierarchyInfo_);
    if (rankSizeLevel0_ == 0) {
        HCCL_ERROR("[%s] rankSizeLevel0_ is 0.", __func__);
        return HCCL_E_PARA;
    }
    rankIdxLevel0_ = myRank_ % rankSizeLevel0_;
    rankIdxLevel1_ = myRank_ / rankSizeLevel0_;
    // 实例化算法模板类
    // 构建template
    InsAlgTemplate0 intraTempAlg(param, resCtx.topoInfo.userRank, intraHierarchyInfo_);
    InsAlgTemplate1 interTempAlg(param, resCtx.topoInfo.userRank, interHierarchyInfo_);
    if (param.engine == CommEngine::COMM_ENGINE_AICPU_TS) {
        CHK_RET(interTempAlg.SetchannelsPerRank(interLinkMap_));
    }
    // 将计算资源分配个每个算法
    CHK_RET(PrepareResForTemplate(intraTempAlg, interTempAlg));
    // 算法展开

    HcclResult ret = OrchestrateLoop(param, resCtx, intraTempAlg, interTempAlg);
    CHK_PRT_RET(
        ret != HCCL_SUCCESS,
        HCCL_ERROR(
            "[InsV2AllGatherParallelExecutor][Orchestrate]errNo[0x%016llx] All Gather executor kernel run failed",
            HCCL_ERROR_CODE(ret)),
        ret);
    return HCCL_SUCCESS;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
HcclResult InsV2AllGatherParallelExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::PrepareResForTemplate(
    InsAlgTemplate0& tempAlgIntra, InsAlgTemplate1& tempAlgInter)
{
    AlgResourceRequest intraTempRequest;
    AlgResourceRequest interTempRequest;
    tempAlgIntra.GetRes(intraTempRequest);
    tempAlgInter.GetRes(interTempRequest);
    auto intraThreadsNum = intraTempRequest.slaveThreadNum + 1;
    auto interThreadsNum = interTempRequest.slaveThreadNum + 1;
    auto intraNotifyOnMainThread = intraTempRequest.notifyNumOnMainThread;
    auto interNotifyOnMainThread = interTempRequest.notifyNumOnMainThread;

    CHK_PRT_RET(
        threads_.size() < 1 + intraThreadsNum + interThreadsNum,
        HCCL_ERROR(
            "[%s] insufficient threads: available[%zu], required[%u].", __func__, threads_.size(),
            1 + intraThreadsNum + interThreadsNum),
        HCCL_E_INTERNAL);
    intraThreads_.assign(threads_.begin() + 1, threads_.begin() + 1 + intraThreadsNum);
    interThreads_.assign(
        threads_.begin() + 1 + intraThreadsNum, threads_.begin() + 1 + intraThreadsNum + interThreadsNum);
    // 用于两个算法同步
    mainThread_ = threads_.at(0);
    templateMainThreads_.emplace_back(intraThreads_.at(0));
    templateMainThreads_.emplace_back(interThreads_.at(0));
    syncNotifyOnTemplates_ = {intraNotifyOnMainThread, interNotifyOnMainThread};
    syncNotifyOnMain_ = {0, 1};
    return HCCL_SUCCESS;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
void InsV2AllGatherParallelExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::GetParallelDataSplit(
    std::vector<float>& splitDataSize) const
{
    double splitData = 0.5;
    splitDataSize.push_back(splitData);
    splitDataSize.push_back(splitData);
    return;
}

template <typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1>
HcclResult InsV2AllGatherParallelExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1>::OrchestrateLoop(
    const OpParam& param, const AlgResourceCtxSerializable& resCtx, InsAlgTemplate0& tempAlgIntra,
    InsAlgTemplate1& tempAlgInter)
{
    HCCL_INFO("[InsV2AllGatherParallelExecutor] AlgTemplate intra server is [%s]", tempAlgIntra.Describe().c_str());
    HCCL_INFO("[InsV2AllGatherParallelExecutor] AlgTemplate inter server is [%s]", tempAlgInter.Describe().c_str());
    std::vector<float> dataSplitSize;
    GetParallelDataSplit(dataSplitSize);
    u32 intraScatchteMultipleStage0 = tempAlgIntra.CalcScratchMultiple(BufferType::INPUT, BufferType::OUTPUT);
    u32 interScatchteMultipleStage0 = tempAlgInter.CalcScratchMultiple(BufferType::INPUT, BufferType::OUTPUT);
    u32 intraScatchteMultipleStage1 = tempAlgIntra.CalcScratchMultiple(BufferType::INPUT, BufferType::OUTPUT);
    u32 interScatchteMultipleStage1 = tempAlgInter.CalcScratchMultiple(BufferType::INPUT, BufferType::OUTPUT);
    u32 scratchMultipleIntra = static_cast<u32>(std::max(
        std::ceil(dataSplitSize[0] * intraScatchteMultipleStage0),
        std::ceil(dataSplitSize[1] * intraScatchteMultipleStage1 * rankSizeLevel1_)));
    u32 scratchMultipleInter = static_cast<u32>(std::max(
        std::ceil(dataSplitSize[1] * interScatchteMultipleStage0),
        std::ceil(dataSplitSize[0] * interScatchteMultipleStage1 * rankSizeLevel0_)));
    u32 totalScratchMultiple = scratchMultipleIntra + scratchMultipleInter;
    u64 scratchMemBlockSize = maxTmpMemSize_;
    u64 transportBoundDataSize = UB_MAX_DATA_SIZE;
    if (totalScratchMultiple > 0) {
        scratchMemBlockSize = (maxTmpMemSize_ / HCCL_MIN_SLICE_ALIGN / totalScratchMultiple) * HCCL_MIN_SLICE_ALIGN;
        scratchMemBlockSize = std::min(scratchMemBlockSize, transportBoundDataSize);
    }
    u64 intraScratchOffset = 0;
    u64 interScratchOffset = scratchMultipleIntra * scratchMemBlockSize;

    u64 maxCountPerLoop =
        std::min(static_cast<u64>(scratchMemBlockSize), static_cast<u64>(UB_MAX_DATA_SIZE)) / dataTypeSize_;
    CHK_PRT_RET(
        maxCountPerLoop == 0, HCCL_ERROR("[InsV2AllGatherParallelExecutor][OrchestrateLoop] maxCountPerLoop is 0"),
        HcclResult::HCCL_E_INTERNAL);

    u64 alignSize = AICPU_ALIGN_SIZE;
    u32 loopTimes = dataCount_ / maxCountPerLoop + ((dataCount_ % maxCountPerLoop == 0) ? 0 : 1);

    TemplateResource interTempAlgRes;
    interTempAlgRes.channels = interLinkMap_;
    interTempAlgRes.threads = interThreads_;
    interTempAlgRes.aivCommInfoPtr = resCtx.aivCommInfoPtr;

    TemplateResource intraTempAlgRes;
    intraTempAlgRes.channels = intraLinkMap_;
    intraTempAlgRes.threads = intraThreads_;
    intraTempAlgRes.aivCommInfoPtr = resCtx.aivCommInfoPtr;

    TemplateDataParams tempAlgParamsIntra0;
    TemplateDataParams tempAlgParamsInter0;
    TemplateDataParams tempAlgParamsInter1;
    TemplateDataParams tempAlgParamsIntra1;

    if (param.engine == COMM_ENGINE_CCU) {
        intraTempAlgRes.ccuKernels.insert(
            intraTempAlgRes.ccuKernels.end(), resCtx.ccuKernels.begin(),
            resCtx.ccuKernels.begin() + resCtx.ccuKernelNum[0]);
        interTempAlgRes.ccuKernels.insert(
            interTempAlgRes.ccuKernels.end(), resCtx.ccuKernels.begin() + resCtx.ccuKernelNum[0],
            resCtx.ccuKernels.begin() + resCtx.ccuKernelNum[0] + resCtx.ccuKernelNum[1]);
    } else {
        intraTempAlgRes.channels = intraLinkMap_;
        interTempAlgRes.channels = interLinkMap_;
    }
    u64 processedCount = 0;
    u32 loopIndex = 0;
    while (processedCount < dataCount_) {
        u64 remainingCount = dataCount_ - processedCount;
        u32 remainingLoopTimes = (loopIndex < loopTimes) ? (loopTimes - loopIndex) : 1;
        u64 currCount = (remainingCount + remainingLoopTimes - 1) / remainingLoopTimes;
        currCount = std::min(currCount, maxCountPerLoop);
        u64 dataCountPerLoopAixs0 = static_cast<u64>(dataSplitSize[0] * currCount);
        u64 dataCountPerLoopAixs1 = currCount - dataCountPerLoopAixs0;

        if (remainingLoopTimes > 1) {
            // 对两块数据分别进行4K对齐（向下取整）
            if (dataCountPerLoopAixs0 * dataTypeSize_ >= alignSize) {
                dataCountPerLoopAixs0 = dataCountPerLoopAixs0 * dataTypeSize_ / alignSize * alignSize / dataTypeSize_;
            }
            if (dataCountPerLoopAixs1 * dataTypeSize_ >= alignSize) {
                dataCountPerLoopAixs1 = dataCountPerLoopAixs1 * dataTypeSize_ / alignSize * alignSize / dataTypeSize_;
            }
        } else {
            dataCountPerLoopAixs0 = static_cast<u64>(dataSplitSize[0] * currCount);
            dataCountPerLoopAixs1 = currCount - dataCountPerLoopAixs0;
        }
        CHK_PRT_RET(
            dataCountPerLoopAixs0 + dataCountPerLoopAixs1 == 0,
            HCCL_ERROR("[InsV2AllGatherParallelExecutor][OrchestrateLoop] currCount is 0"),
            HcclResult::HCCL_E_INTERNAL);

        // 第一步开始前同步
        CHK_RET(PreSyncInterThreads(mainThread_, templateMainThreads_, syncNotifyOnTemplates_));
        u64 dataOffset0 = processedCount * dataTypeSize_;
        u64 dataOffset1 = dataOffset0 + dataCountPerLoopAixs0 * dataTypeSize_;
        // 数据0的server内的mesh算法
        GenTemplateAlgParamsIntra0(
            param, resCtx, dataOffset0, dataCountPerLoopAixs0, intraScratchOffset, tempAlgParamsIntra0);
        // 把每个template需要的queue传进去，比如stars的mesh要传多条queue
        CHK_RET(tempAlgIntra.KernelRun(param, tempAlgParamsIntra0, intraTempAlgRes));
        // 数据1的server间的nhr算法
        GenTemplateAlgParamsInter1(
            param, resCtx, dataOffset1, dataCountPerLoopAixs1, interScratchOffset, tempAlgParamsInter1);
        CHK_RET(tempAlgInter.KernelRun(param, tempAlgParamsInter1, interTempAlgRes));
        // 第一步做完后回到主流做尾同步
        CHK_RET(PostSyncInterThreads(mainThread_, templateMainThreads_, syncNotifyOnMain_));

        // 第二步开始前同步
        CHK_RET(PreSyncInterThreads(mainThread_, templateMainThreads_, syncNotifyOnTemplates_));
        // 数据0的server间的nhr算法
        GenTemplateAlgParamsInter0(
            param, resCtx, dataOffset0, dataCountPerLoopAixs0, interScratchOffset, tempAlgParamsInter0);
        CHK_RET(tempAlgInter.KernelRun(param, tempAlgParamsInter0, interTempAlgRes));
        // 数据1的server内的mesh算法
        GenTemplateAlgParamsIntra1(
            param, resCtx, dataOffset1, dataCountPerLoopAixs1, intraScratchOffset, tempAlgParamsIntra1);
        CHK_RET(tempAlgIntra.KernelRun(param, tempAlgParamsIntra1, intraTempAlgRes));
        // 尾同步
        CHK_RET(PostSyncInterThreads(mainThread_, templateMainThreads_, syncNotifyOnMain_));

        processedCount += dataCountPerLoopAixs0 + dataCountPerLoopAixs1;
        loopIndex++;
    }
    return HcclResult::HCCL_SUCCESS;
};

REGISTER_EXECUTOR_BY_TWO_TEMPS(
    HcclCMDType::HCCL_CMD_ALLGATHER, AicpuAllGatherParallelMeshNHR, InsV2AllGatherParallelExecutor, TopoMatchMultilevel,
    InsTempAllGatherMesh1D, InsTempAllGatherNHR);
REGISTER_ALG_META(
    HcclCMDType::HCCL_CMD_ALLGATHER, AicpuAllGatherParallelMeshNHR, AlgEngine::AICPU, "parallel[mesh,nhr]", COND_NONE,
    kAicpuAllGatherParallelMeshNHRPatterns, 0);
REGISTER_EXECUTOR_BY_TWO_TEMPS(
    HcclCMDType::HCCL_CMD_ALLGATHER, AicpuAllGatherParallelMeshNHRMultiJetty, InsV2AllGatherParallelExecutor,
    TopoMatchUBX, InsTempAllGatherMesh1D, InsTempAllGatherNHR);
REGISTER_ALG_META(
    HcclCMDType::HCCL_CMD_ALLGATHER, AicpuAllGatherParallelMeshNHRMultiJetty, AlgEngine::AICPU,
    "parallel[mesh,nhr.multi_channel]", COND_NONE, kAicpuAllGatherParallelMeshNHRMultiJettyPatterns, 0);
REGISTER_EXECUTOR_BY_TWO_TEMPS(
    HcclCMDType::HCCL_CMD_ALLGATHER, InsAllGatherParallelMesh1DNHRPcie, InsV2AllGatherParallelExecutor,
    TopoMatchPcieMix, InsTempAllGatherMesh1D, InsTempAllGatherNHR);
REGISTER_ALG_META(
    HcclCMDType::HCCL_CMD_ALLGATHER, InsAllGatherParallelMesh1DNHRPcie, AlgEngine::AICPU, "parallel[mesh,nhr]",
    COND_NONE, kInsAllGatherParallelMesh1DNHRPciePatterns, 0);
#if !defined(AICPU_COMPILE) && MC2_CLIENT_ENABLE_CCU
REGISTER_EXECUTOR_BY_TWO_TEMPS(
    HcclCMDType::HCCL_CMD_ALLGATHER, CcuSchedAllGatherParallelMeshNHRMultiLink, InsV2AllGatherParallelExecutor,
    TopoMatchUBX, CcuTempKfcAllGatherMesh1DMem2Mem, CcuTempKfcAllGatherNHR1DMultiJettyMem2Mem);
REGISTER_ALG_META(
    HcclCMDType::HCCL_CMD_ALLGATHER, CcuSchedAllGatherParallelMeshNHRMultiLink, AlgEngine::CCU,
    "parallel[mesh,nhr.multi_channel]", COND_NONE, kCcuSchedAllGatherParallelMeshNHRMultiLinkPatterns, 0);
// 缺口②（PC16 两层 Mesh plain 档）：注册形态对照 hccl parallel_executor.cc:843-848 同构
// （TopoMatchTwoLevel + Mesh1DMem2Mem + plain NHR1DMem2Mem），devkit 侧落 KFC 形态
REGISTER_EXECUTOR_BY_TWO_TEMPS(
    HcclCMDType::HCCL_CMD_ALLGATHER, CcuSchedAllGatherParallelMeshNHR, InsV2AllGatherParallelExecutor,
    TopoMatchTwoLevel, CcuTempKfcAllGatherMesh1DMem2Mem, CcuTempKfcAllGatherNHR1DMem2Mem);
REGISTER_ALG_META(
    HcclCMDType::HCCL_CMD_ALLGATHER, CcuSchedAllGatherParallelMeshNHR, AlgEngine::CCU, "parallel[mesh,nhr]", COND_NONE,
    kCcuSchedAllGatherParallelMeshNHRPatterns, 0);
#endif
} // namespace mc2_ops_hccl
// 算法注册
