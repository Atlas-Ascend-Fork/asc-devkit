/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ins_v2_all_reduce_sequence_executor.h"
#include "ccu_temp_kfc_reduce_scatter_mesh_1D_mem2mem.h"
#include "ccu_temp_kfc_reduce_scatter_nhr_1D_2die_mem2mem.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_mem2mem.h"
#include "ccu_temp_kfc_all_gather_mesh_1D_mem2mem.h"
#include "topo_match_two_level.h"
#include "alg_meta_registry.h"
#include "all_reduce_alg_patterns.h"
#include "external_alg_rules.h"

namespace mc2_ops_hccl {

constexpr u32 AR_SEQUENCE_EXECUTOR_LEVEL_NUM = 2;

template <
    typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1, typename InsAlgTemplate2,
    typename InsAlgTemplate3>
// clang-format off
HcclResult
InsV2AllReduceSequenceExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1, InsAlgTemplate2, InsAlgTemplate3>::
    CalcAlgHierarchyInfo(
    HcclComm comm, TopoInfoWithNetLayerDetails* topoInfo, AlgHierarchyInfoForAllLevel& algHierarchyInfo)
// clang-format on
{
    myRank_ = topoInfo->userRank;
    rankSize_ = topoInfo->userRankSize;

    AlgTopoMatch topoMatch;
    CHK_RET(topoMatch.MatchTopo(comm, topoInfo, algHierarchyInfo));
    return HCCL_SUCCESS;
}

template <
    typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1, typename InsAlgTemplate2,
    typename InsAlgTemplate3>
// clang-format off
HcclResult
InsV2AllReduceSequenceExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1, InsAlgTemplate2, InsAlgTemplate3>::
    InitCommInfo(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const AlgHierarchyInfoForAllLevel& algHierarchyInfo)
// clang-format on
{
    (void)comm;
    myRank_ = topoInfo->userRank;
    rankSize_ = topoInfo->userRankSize;
    dataType_ = param.DataDes.dataType;
    dataTypeSize_ = SIZE_TABLE[param.DataDes.dataType];

    HCCL_INFO(
        "[InsV2AllReduceSequenceExecutor][InitCommInfo] myRank[%u], rankSize[%u], dataType[%u]", myRank_, rankSize_,
        dataType_);
    return HCCL_SUCCESS;
}

template <
    typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1, typename InsAlgTemplate2,
    typename InsAlgTemplate3>
// clang-format off
HcclResult
InsV2AllReduceSequenceExecutor<AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1, InsAlgTemplate2, InsAlgTemplate3>::
    CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const AlgHierarchyInfoForAllLevel& algHierarchyInfo, AlgResourceRequest& resourceRequest)
// clang-format on
{
    CHK_RET(InitCommInfo(comm, param, topoInfo, algHierarchyInfo));
    if (param.engine != CommEngine::COMM_ENGINE_CCU) {
        HCCL_ERROR(
            "[InsV2AllReduceSequenceExecutor] engine[%u] is not supported by CCU-only executor",
            static_cast<u32>(param.engine));
        return HCCL_E_NOT_SUPPORT;
    }
    if (algHierarchyInfo.infos.size() != AR_SEQUENCE_EXECUTOR_LEVEL_NUM || algHierarchyInfo.infos[0].empty() ||
        algHierarchyInfo.infos[0][0].empty() || algHierarchyInfo.infos[1].empty() ||
        algHierarchyInfo.infos[1][0].empty()) {
        HCCL_ERROR(
            "[InsV2AllReduceSequenceExecutor] invalid algHierarchyInfo, requires 2-level topology but "
            "topoLevelNums[%u], infos size[%zu]",
            topoInfo->topoLevelNums, algHierarchyInfo.infos.size());
        return HCCL_E_INTERNAL;
    }
    rankSizeLevel0_ = static_cast<uint32_t>(algHierarchyInfo.infos[0][0].size());
    rankSizeLevel1_ = static_cast<uint32_t>(algHierarchyInfo.infos[1][0].size());
    rankIdxLevel0_ = myRank_ % rankSizeLevel0_;
    rankIdxLevel1_ = myRank_ / rankSizeLevel0_;
    resourceRequest.rankSizeLevel0 = rankSizeLevel0_;
    resourceRequest.rankSizeLevel1 = rankSizeLevel1_;
    resourceRequest.rankIdxLevel0 = rankIdxLevel0_;
    resourceRequest.rankIdxLevel1 = rankIdxLevel1_;
    // AIV prepare 与 dispatch 按 myRank % L0、/ L0 推框内位置与框号，只对 rank 编号连续成块的矩形布局成立；
    // kernel 走的是真实分组，假设不成立时切片归属对不上且不报错。强制指定算法会绕过选择器，此处必须校验
    CHK_PRT_RET(
        static_cast<uint64_t>(rankSizeLevel0_) * rankSizeLevel1_ != rankSize_,
        HCCL_ERROR(
            "[InsV2AllReduceSequenceExecutor] unsupported rank layout: L0[%u] x L1[%u] != rankSize[%u]",
            rankSizeLevel0_, rankSizeLevel1_, rankSize_),
        HCCL_E_PARA);
    for (u32 i = 0; i < rankSizeLevel0_; ++i) {
        CHK_PRT_RET(
            algHierarchyInfo.infos[0][0][i] != rankIdxLevel1_ * rankSizeLevel0_ + i,
            HCCL_ERROR(
                "[InsV2AllReduceSequenceExecutor] level-0 ranks are not contiguous at index[%u], rank[%u]", i,
                algHierarchyInfo.infos[0][0][i]),
            HCCL_E_PARA);
    }
    for (u32 i = 0; i < rankSizeLevel1_; ++i) {
        CHK_PRT_RET(
            algHierarchyInfo.infos[1][0][i] != i * rankSizeLevel0_ + rankIdxLevel0_,
            HCCL_ERROR(
                "[InsV2AllReduceSequenceExecutor] level-1 ranks are not contiguous at index[%u], rank[%u]", i,
                algHierarchyInfo.infos[1][0][i]),
            HCCL_E_PARA);
    }

    InsAlgTemplate0 rsIntraTempAlg(param, myRank_, algHierarchyInfo.infos[0]);
    InsAlgTemplate1 rsInterTempAlg(param, myRank_, algHierarchyInfo.infos[1]);
    InsAlgTemplate2 agInterTempAlg(param, myRank_, algHierarchyInfo.infos[1]);
    InsAlgTemplate3 agIntraTempAlg(param, myRank_, algHierarchyInfo.infos[0]);
    AlgResourceRequest resReqRsIntra;
    AlgResourceRequest resReqRsInter;
    AlgResourceRequest resReqAgInter;
    AlgResourceRequest resReqAgIntra;
    CHK_RET(rsIntraTempAlg.CalcRes(comm, param, topoInfo, resReqRsIntra));
    CHK_RET(rsInterTempAlg.CalcRes(comm, param, topoInfo, resReqRsInter));
    CHK_RET(agInterTempAlg.CalcRes(comm, param, topoInfo, resReqAgInter));
    CHK_RET(agIntraTempAlg.CalcRes(comm, param, topoInfo, resReqAgIntra));
    // 四段各须恰好 1 条 kernel（kernelInfo 与 kernelNum 各 1 条）：折叠按固定段序取 4 条；
    // inter 级链路跨两个 die 时段②③按 dieNum 各产 2 条
    CHK_PRT_RET(
        resReqRsIntra.ccuKernelInfos.size() != 1U || resReqRsInter.ccuKernelInfos.size() != 1U ||
            resReqAgInter.ccuKernelInfos.size() != 1U || resReqAgIntra.ccuKernelInfos.size() != 1U ||
            resReqRsIntra.ccuKernelNum.size() != 1U || resReqRsInter.ccuKernelNum.size() != 1U ||
            resReqAgInter.ccuKernelNum.size() != 1U || resReqAgIntra.ccuKernelNum.size() != 1U,
        HCCL_ERROR(
            "[InsV2AllReduceSequenceExecutor] each segment must yield exactly one kernel, got info[%zu][%zu][%zu][%zu] "
            "kernelNum[%zu][%zu][%zu][%zu]",
            resReqRsIntra.ccuKernelInfos.size(), resReqRsInter.ccuKernelInfos.size(),
            resReqAgInter.ccuKernelInfos.size(), resReqAgIntra.ccuKernelInfos.size(), resReqRsIntra.ccuKernelNum.size(),
            resReqRsInter.ccuKernelNum.size(), resReqAgInter.ccuKernelNum.size(), resReqAgIntra.ccuKernelNum.size()),
        HCCL_E_NOT_SUPPORT);

    for (auto& kernelInfo : resReqRsIntra.ccuKernelInfos) {
        kernelInfo.resGroup = 0;
    }
    for (auto& kernelInfo : resReqRsInter.ccuKernelInfos) {
        kernelInfo.resGroup = 0;
    }
    for (auto& kernelInfo : resReqAgInter.ccuKernelInfos) {
        kernelInfo.resGroup = 1;
    }
    for (auto& kernelInfo : resReqAgIntra.ccuKernelInfos) {
        kernelInfo.resGroup = 1;
    }
    resourceRequest.ccuKernelNum.emplace_back(resReqRsIntra.ccuKernelNum[0]);
    resourceRequest.ccuKernelNum.emplace_back(resReqRsInter.ccuKernelNum[0]);
    resourceRequest.ccuKernelNum.emplace_back(resReqAgInter.ccuKernelNum[0]);
    resourceRequest.ccuKernelNum.emplace_back(resReqAgIntra.ccuKernelNum[0]);
    resourceRequest.ccuKernelInfos.insert(
        resourceRequest.ccuKernelInfos.end(), resReqRsIntra.ccuKernelInfos.begin(), resReqRsIntra.ccuKernelInfos.end());
    resourceRequest.ccuKernelInfos.insert(
        resourceRequest.ccuKernelInfos.end(), resReqRsInter.ccuKernelInfos.begin(), resReqRsInter.ccuKernelInfos.end());
    resourceRequest.ccuKernelInfos.insert(
        resourceRequest.ccuKernelInfos.end(), resReqAgInter.ccuKernelInfos.begin(), resReqAgInter.ccuKernelInfos.end());
    resourceRequest.ccuKernelInfos.insert(
        resourceRequest.ccuKernelInfos.end(), resReqAgIntra.ccuKernelInfos.begin(), resReqAgIntra.ccuKernelInfos.end());
    return HCCL_SUCCESS;
}

template <
    typename AlgTopoMatch, typename InsAlgTemplate0, typename InsAlgTemplate1, typename InsAlgTemplate2,
    typename InsAlgTemplate3>
HcclResult InsV2AllReduceSequenceExecutor<
    AlgTopoMatch, InsAlgTemplate0, InsAlgTemplate1, InsAlgTemplate2,
    InsAlgTemplate3>::Orchestrate(const OpParam& param, const AlgResourceCtxSerializable& resCtx)
{
    (void)param;
    (void)resCtx;
    return HCCL_E_NOT_SUPPORT;
}

#if !defined(AICPU_COMPILE) && MC2_CLIENT_ENABLE_CCU
// temps 槽位 = 段序契约：①RS intra(Mesh) ②RS inter(NHR 2Die) ③AG inter(NHR) ④AG intra(Mesh)
REGISTER_EXECUTOR_BY_FOUR_TEMPS(
    HcclCMDType::HCCL_CMD_ALLREDUCE, CcuSchedAllReduceSequenceMeshNHR, InsV2AllReduceSequenceExecutor,
    TopoMatchTwoLevel, CcuTempKfcReduceScatterMesh1DMem2Mem, CcuTempKfcReduceScatterNHR1D2DieMem2Mem,
    CcuTempKfcAllGatherNHR1DMem2Mem, CcuTempKfcAllGatherMesh1DMem2Mem);
REGISTER_ALG_META(
    HcclCMDType::HCCL_CMD_ALLREDUCE, CcuSchedAllReduceSequenceMeshNHR, AlgEngine::CCU, "sequence[mesh,nhr]", COND_NONE,
    kCcuSchedAllReduceSequenceMeshNHRPatterns, 0);
#endif

} // namespace mc2_ops_hccl
