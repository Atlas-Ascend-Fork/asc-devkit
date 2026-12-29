/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <algorithm>
#include <map>
#include <utility>

#include "channel.h"
#include "hccl_ccu_res.h"
#include "ccu_res_dl.h"
#include "alg_data_trans_wrapper.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_multi_jetty_mem2mem.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_mem2mem.h"
#include "ccu_temp_all_to_all_mesh1d_multi_jetty.h"
#include "ccu_temp_kfc_reduce_scatter_nhr_1D_multi_jetty_mem2mem.h"
#include "ccu_temp_kfc_reduce_scatter_nhr_1D_2die_mem2mem.h"
#include "ccu_temp_kfc_reduce_scatter_mesh1d_2die_mem2mem.h"
#include "ccu_temp_kfc_all_reduce_nhr_1d_mem2mem.h"
#include "ccu_temp_kfc_all_reduce_nhr_1d_multi_jetty_mem2mem.h"
#include "ccu_temp_kfc_reduce_scatter_sequence_intra.h"
#include "ccu_temp_kfc_reduce_scatter_sequence_inter.h"
#include "../../all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_mesh2die.h"
#include "../../all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_v_mesh1d_2die.h"
#include "kernel/ccu_kernel_kfc_server.h"
#include "ccu_temp_kfc_server.h"
#include "ccu_temp_all_to_all_v_mesh_1D.h"
#include "ccu_kernel_all_to_all_v_mesh1d_multi_jetty.h"
#include "ccu_temp_kfc_reduce_scatter_nhr_1D_multi_jetty_mem2mem.h"

namespace mc2_ops_hccl {
namespace {
// 源 kernel 名与 opType 的匹配对（两者各匹配一次才算命中）
struct SrcKernelMatch {
    const char* srcName;
    HcclCMDType opType;
};

bool MatchSrcKernel(const std::string& srcName, HcclCMDType opType, const SrcKernelMatch& match)
{
    return srcName == match.srcName && opType == match.opType;
}
} // namespace

// 从源 CcuKernelInfo 继承属性到 KfcServer 的 CcuKernelInfo
HcclResult InheritKfcServerKernelArg(
    const CcuKernelInfo& srcKernel, CcuKernelInfo& dstKernel, const OpParam& param, uint32_t rankId,
    const std::vector<std::vector<u32>>& subCommRanks, uint32_t missionIndex)
{
    std::string srcName(srcKernel.kernelFuncName);
    auto kfcArg = std::make_shared<CcuKernelArgKfcServer>();

    kfcArg->role = GetKfcServerRole(param.algName, missionIndex);
    // 构图期宿主常量：MissionPreSync 按 mission 选择同步 tag 依赖它（CCU_IF 是运行时分支，
    // 两个分支的 tag 注册都会执行，会造成双 mission kernel 间 exported tag 冲突）
    kfcArg->hostMissionIndex = missionIndex;
    const bool isParallelAllGather =
        param.algName != nullptr && (std::strcmp(param.algName, KFC_PARALLEL_ALL_GATHER_ALG_NAME) == 0 ||
                                     std::strcmp(param.algName, KFC_PARALLEL_ALL_GATHER_PLAIN_ALG_NAME) == 0);
    if (isParallelAllGather) {
        // MultiLink（jetty inter）与 plain（缺口②，Nhr inter）两档共用 KFC_PARALLEL_ALL_GATHER_SUB_TYPE
        // 两阶段程序：algSubType/algArg 由 parallel executor 的 KFC 分支在源 kernelArg 上统一置放
        const auto* baseArg = static_cast<const CcuKernelArgBase*>(srcKernel.kernelArg);
        CHK_PTR_NULL(baseArg);
        kfcArg->algSubType = baseArg->algSubType;
        kfcArg->algArg = baseArg->algArg;
        CHK_PRT_RET(
            kfcArg->algSubType != KFC_PARALLEL_ALL_GATHER_SUB_TYPE || !kfcArg->algArg,
            HCCL_ERROR(
                "[ParallelAllGather] missing algorithm arguments, algSubType[%u] (expect %u), algArg[%s]",
                static_cast<uint32_t>(kfcArg->algSubType), static_cast<uint32_t>(KFC_PARALLEL_ALL_GATHER_SUB_TYPE),
                kfcArg->algArg != nullptr ? "non-null" : "null"),
            HCCL_E_PARA);
    }
    if (param.algName != nullptr && std::strcmp(param.algName, KFC_SEQUENCE_ALL_GATHER_ALG_NAME) == 0) {
        // Sequence AG：两级 rank 布局经 executor 注入的 algArg（KfcSequenceAllGatherArg）
        // 透传；inter 段的 lane 步进/通道由下方 isAllGatherSoleNhr 源分支按源 kernelArg 继承。
        const auto* baseArg = static_cast<const CcuKernelArgBase*>(srcKernel.kernelArg);
        CHK_PTR_NULL(baseArg);
        kfcArg->algSubType = baseArg->algSubType;
        kfcArg->algArg = baseArg->algArg;
        CHK_PRT_RET(
            kfcArg->algSubType != KFC_SEQUENCE_ALL_GATHER_SUB_TYPE || !kfcArg->algArg,
            HCCL_ERROR("[SequenceAllGather] missing algorithm arguments"), HCCL_E_PARA);
    }

    const bool isAllGather =
        MatchSrcKernel(srcName, param.opType, {"CcuKernelAllGatherMesh1DMem2Mem", HcclCMDType::HCCL_CMD_ALLGATHER});
    const bool isAllGatherKfc =
        MatchSrcKernel(srcName, param.opType, {"CcuKernelKfcAllGatherMesh1DMem2Mem", HcclCMDType::HCCL_CMD_ALLGATHER});
    const bool isAllGatherNhr = MatchSrcKernel(
        srcName, param.opType, {"CcuKernelAllGatherNHR1DMultiJettyMem2Mem", HcclCMDType::HCCL_CMD_ALLGATHER});
    const bool isAllGatherSoleNhr =
        MatchSrcKernel(srcName, param.opType, {"CcuKernelKfcAllGatherNHR1DMem2Mem", HcclCMDType::HCCL_CMD_ALLGATHER});
    const bool isAlltoAllMultiJetty =
        MatchSrcKernel(srcName, param.opType, {"CcuAllToAllMesh1DMultiJettyKernel", HcclCMDType::HCCL_CMD_ALLTOALL});
    const bool isReduceScatter = MatchSrcKernel(
        srcName, param.opType, {"CcuKernelKfcReduceScatterMesh1DMem2Mem", HcclCMDType::HCCL_CMD_REDUCE_SCATTER});
    const bool isReduceScatterPeerOnly = MatchSrcKernel(
        srcName, param.opType, {KFC_REDUCE_SCATTER_PEER_ONLY_KERNEL_NAME, HcclCMDType::HCCL_CMD_REDUCE_SCATTER});
    const bool isReduceScatterNhr = MatchSrcKernel(
        srcName, param.opType, {"CcuKernelReduceScatterNHR1DMultiJettyMem2Mem", HcclCMDType::HCCL_CMD_REDUCE_SCATTER});
    const bool isReduceScatterNhr2Die = MatchSrcKernel(
        srcName, param.opType, {"CcuKernelKfcReduceScatterNHR1D2DieMem2Mem", HcclCMDType::HCCL_CMD_REDUCE_SCATTER});
    const bool isReduceScatterSeqIntra = MatchSrcKernel(
        srcName, param.opType, {KFC_RS_SEQUENCE_INTRA_KERNEL_NAME, HcclCMDType::HCCL_CMD_REDUCE_SCATTER});
    // 框间 mission 用专用模板（kernelFuncName 为 sequence 专用名），按名匹配，不依赖 algName/顺序
    const bool isReduceScatterSeqInter = MatchSrcKernel(
        srcName, param.opType, {KFC_RS_SEQUENCE_INTER_KERNEL_NAME, HcclCMDType::HCCL_CMD_REDUCE_SCATTER});
    const bool isReduceScatterMesh2Die = MatchSrcKernel(
        srcName, param.opType, {"CcuKernelKfcReduceScatterMesh1D2DieMem2Mem", HcclCMDType::HCCL_CMD_REDUCE_SCATTER});
    const bool isAllToAllV =
        MatchSrcKernel(srcName, param.opType, {"CcuKernelAlltoAllVMesh1D", HcclCMDType::HCCL_CMD_ALLTOALLV});
    const bool isAllToAllVMultiJetty =
        MatchSrcKernel(srcName, param.opType, {"CcuKernelAllToAllVMesh1DMultiJetty", HcclCMDType::HCCL_CMD_ALLTOALLV});
    const bool isAlltoAll =
        MatchSrcKernel(srcName, param.opType, {"CcuKernelAlltoAllMesh1D", HcclCMDType::HCCL_CMD_ALLTOALL});
    const bool isAlltoAllMultiLink =
        MatchSrcKernel(srcName, param.opType, {"CcuAllToAllMesh2DieKernel", HcclCMDType::HCCL_CMD_ALLTOALL});
    const bool isAllToAllVMultiLink =
        MatchSrcKernel(srcName, param.opType, {"CcuAlltoAllVMesh1D2DieKernel", HcclCMDType::HCCL_CMD_ALLTOALLV});
    const bool isAllReduce =
        MatchSrcKernel(srcName, param.opType, {"CcuKernelAllReduceMesh1DMem2Mem", HcclCMDType::HCCL_CMD_ALLREDUCE});
    const bool isHalfAlltoAllV =
        MatchSrcKernel(srcName, param.opType, {"CcuKernelHalfAlltoAllVMesh1D", HcclCMDType::HCCL_CMD_HALF_ALLTOALLV});
    const bool isAllReduceNhr =
        MatchSrcKernel(srcName, param.opType, {"CcuKernelKfcAllReduceNHR1DMem2Mem", HcclCMDType::HCCL_CMD_ALLREDUCE});
    const bool isAllReduceNhrMultiLink = MatchSrcKernel(
        srcName, param.opType, {"CcuKernelKfcAllReduceNHR1DMultiJettyMem2Mem", HcclCMDType::HCCL_CMD_ALLREDUCE});
    const bool isArSeqRSIntra = MatchSrcKernel(
        srcName, param.opType, {"CcuKernelKfcReduceScatterMesh1DMem2Mem", HcclCMDType::HCCL_CMD_ALLREDUCE});
    const bool isArSeqRSInter = MatchSrcKernel(
        srcName, param.opType, {"CcuKernelKfcReduceScatterNHR1D2DieMem2Mem", HcclCMDType::HCCL_CMD_ALLREDUCE});
    const bool isArSeqAGInter =
        MatchSrcKernel(srcName, param.opType, {"CcuKernelKfcAllGatherNHR1DMem2Mem", HcclCMDType::HCCL_CMD_ALLREDUCE});
    const bool isArSeqAGIntra =
        MatchSrcKernel(srcName, param.opType, {"CcuKernelAllGatherMesh1DMem2Mem", HcclCMDType::HCCL_CMD_ALLREDUCE});
    const CcuVersion ccuVersion = GetCcuVersion();
    if (isAllGatherNhr) {
        const auto* srcArg = static_cast<const CcuKernelArgKfcAllGatherNHR1DMultiJettyMem2Mem*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        kfcArg->rankSize = srcArg->rankSize;
        kfcArg->rankId = srcArg->rankId;
        kfcArg->jettyNum = srcArg->jettyNum;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
        kfcArg->nhrStepInfoVector = srcArg->stepInfoVector;
        kfcArg->nhrRank2ChannelIdx = srcArg->rank2ChannelIdx;
    } else if (isReduceScatterNhr2Die || isArSeqRSInter) {
        const auto* srcArg = static_cast<const CcuKernelArgKfcReduceScatterNHR1D2Die*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        kfcArg->rankSize = srcArg->rankSize;
        kfcArg->rankId = srcArg->rankId;
        kfcArg->axisId = srcArg->axisId;
        kfcArg->axisSize = srcArg->axisSize;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
        kfcArg->nhrStepInfoVector = srcArg->stepInfoVector;
        kfcArg->nhrRank2ChannelIdx = srcArg->rank2ChannelIdx;
    } else if (isReduceScatterSeqIntra) {
        const auto* srcArg = static_cast<const CcuKernelArgKfcRsSequenceMesh1DMem2Mem*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        // 组内口径对（与兄弟分支一致，rankSize/rankId 仅日志；实际维度经 algArg 透传给 dispatch）
        kfcArg->rankSize = srcArg->rankSizeLevel0;
        kfcArg->rankId = srcArg->rankIdxLevel0;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
        kfcArg->algArg = std::make_shared<CcuKernelArgKfcRsSequenceMesh1DMem2Mem>(*srcArg);
    } else if (isReduceScatterSeqInter) {
        const auto* srcArg = static_cast<const CcuKernelArgKfcRsSequenceInter*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        // 框间 NHR 注册期数据（stepInfo/通道映射/组内维度）经 algArg 转发（dispatch 消费）
        kfcArg->rankSize = srcArg->rankSize;
        kfcArg->rankId = srcArg->rankId;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
        kfcArg->algArg = std::make_shared<CcuKernelArgKfcRsSequenceInter>(*srcArg);
    } else if (isReduceScatterNhr) {
        const auto* srcArg =
            static_cast<const CcuKernelArgKfcReduceScatterNHR1DMultiJettyMem2Mem*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        kfcArg->rankSize = srcArg->rankSize;
        kfcArg->rankId = srcArg->rankId;
        kfcArg->jettyNum = srcArg->portNum;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
        kfcArg->nhrStepInfoVector = srcArg->stepInfoVector;
        kfcArg->nhrRank2ChannelIdx = srcArg->rank2ChannelIdx;
    } else if (isReduceScatterMesh2Die) {
        // SoleMesh2Die：双 mission 同 kernel，isReduceToOutput/isMerger/subRankGroup 按 mission 身份区分
        const auto* srcArg = static_cast<const CcuKernelArgKfcReduceScatterMesh1D2Die*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        kfcArg->rankSize = srcArg->rankSize;
        kfcArg->rankId = srcArg->rankId;
        kfcArg->rsMesh2DieIsReduceToOutput = srcArg->isReduceToOutput;
        kfcArg->rsMesh2DieIsMerger = srcArg->isMerger;
        kfcArg->subRankGroup = srcArg->subRankGroup;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
    } else if (isAllGatherSoleNhr || isArSeqAGInter) {
        const auto* srcArg = static_cast<const CcuKernelArgKfcAllGatherNHR1DMem2Mem*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        kfcArg->rankSize = srcArg->rankSize;
        kfcArg->rankId = srcArg->rankId;
        kfcArg->axisId = srcArg->axisId;
        kfcArg->axisSize = srcArg->axisSize;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
        kfcArg->nhrStepInfoVector = srcArg->stepInfoVector;
        kfcArg->nhrRank2ChannelIdx = srcArg->rank2ChannelIdx;
    } else if (isAllReduceNhr) {
        const auto* srcArg = static_cast<const CcuKernelArgKfcAllReduceNHR1D*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        kfcArg->rankSize = srcArg->rankSize;
        kfcArg->rankId = srcArg->rankId;
        kfcArg->axisId = srcArg->axisId;
        kfcArg->axisSize = srcArg->axisSize;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
        kfcArg->nhrStepInfoVector = srcArg->stepInfoVector;
        kfcArg->nhrRank2ChannelIdx = srcArg->rank2ChannelIdx;
    } else if (isAllReduceNhrMultiLink) {
        const auto* srcArg = static_cast<const CcuKernelArgKfcAllReduceNHR1DMultiJettyMem2Mem*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        kfcArg->rankSize = srcArg->rankSize;
        kfcArg->rankId = srcArg->rankId;
        kfcArg->jettyNum = srcArg->portNum;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
        kfcArg->nhrStepInfoVector = srcArg->stepInfoVector;
        kfcArg->nhrRank2ChannelIdx = srcArg->rank2ChannelIdx;
    } else if (isArSeqRSIntra || isArSeqAGIntra) {
        // Mesh 段：AG intra 源不设 kernelArg、RS intra 有 typed arg；统一泛型拷贝，
        // intra 域口径由 CcuTempKfcServer::CalcRes 的 AR Sequence 转换分支校正
        kfcArg->rankSize = subCommRanks[0].size();
        kfcArg->rankId = rankId;
        kfcArg->loadFromMem = false;
        kfcArg->opParam = param;
        kfcArg->subCommRanks = subCommRanks;
        kfcArg->localWinAddr = srcKernel.localWinAddr;
    } else if (isAllToAllV && ccuVersion == CcuVersion::CCU_V1) {
        const auto* srcArg = static_cast<const CcuKernelArgAlltoAllVMesh1D*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        kfcArg->rankSize = srcArg->rankSize;
        kfcArg->rankId = srcArg->rankId;
        kfcArg->loadFromMem = srcArg->loadFromMem;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
    } else if (isAlltoAllMultiJetty) {
        const auto* srcArg = static_cast<const CcuKernelArgAllToAllMesh1DMultiJetty*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        kfcArg->rankSize = srcArg->rankSize;
        kfcArg->rankId = srcArg->rankId;
        kfcArg->jettyNum = srcArg->jettyNum;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
    } else if (isAllToAllVMultiJetty) {
        const auto* srcArg = static_cast<const CcuKernelArgAllToAllVMesh1DMultiJetty*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        kfcArg->rankSize = srcArg->rankSize;
        kfcArg->rankId = srcArg->rankId;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
        // jettyNums 为 per-rank 注册期值，拷贝自持有后经 algArg 透传给 dispatch（emission 期读取）
        kfcArg->algArg = std::make_shared<std::vector<uint32_t>>(srcArg->jettyNums);
    } else if (
        isAllGather || isAllGatherKfc || isReduceScatter || isReduceScatterPeerOnly || isAlltoAll || isAllReduce ||
        isAllToAllV || isHalfAlltoAllV) {
        kfcArg->rankSize = subCommRanks[0].size();
        kfcArg->rankId = rankId;
        kfcArg->loadFromMem = false;
        kfcArg->opParam = param;
        kfcArg->subCommRanks = subCommRanks;
        kfcArg->localWinAddr = srcKernel.localWinAddr;
    } else if (isAlltoAllMultiLink) {
        // A2A MultiLink：die 分桶产物随源 kernelArg 继承（rankGroup/withMyRank/peerBatchSize）
        const auto* srcArg = static_cast<const CcuKernelArgAllToAllMesh2Die*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        kfcArg->rankSize = subCommRanks[0].size();
        kfcArg->rankId = srcArg->rankId;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
        kfcArg->withMyRank = srcArg->withMyRank;
        kfcArg->splitByDie = srcArg->splitByDie;
        kfcArg->dieId = srcArg->dieId;
        kfcArg->dieSplitRatioPermille = srcArg->dieSplitRatioPermille;
        kfcArg->rankGroup = srcArg->rankGroup;
        kfcArg->peerBatchSize = srcArg->peerBatchSize;
    } else if (isAllToAllVMultiLink) {
        // A2AV MultiLink：同上（变长数据面走 msgExt，die 分桶产物同款继承）
        const auto* srcArg = static_cast<const CcuKernelArgAllToAllVMesh1D2Die*>(srcKernel.kernelArg);
        CHK_PTR_NULL(srcArg);
        kfcArg->rankSize = subCommRanks[0].size();
        kfcArg->rankId = srcArg->rankId;
        kfcArg->opParam = srcArg->opParam;
        kfcArg->subCommRanks = srcArg->subCommRanks;
        kfcArg->withMyRank = srcArg->withMyRank;
        kfcArg->splitByDie = srcArg->splitByDie;
        kfcArg->dieId = srcArg->dieId;
        kfcArg->dieSplitRatioPermille = srcArg->dieSplitRatioPermille;
        kfcArg->rankGroup = srcArg->rankGroup;
        kfcArg->peerBatchSize = srcArg->peerBatchSize;
    } else {
        HCCL_WARNING(
            "[InheritKfcServerKernelArg] unknown src kernel type[%s], no attributes inherited", srcName.c_str());
    }

    dstKernel.setKernelArg(kfcArg);
    // 继承源 kernelInfo 的 channels（由 CalcChannelRequestMesh1D 在 CalcRes 中赋值）
    dstKernel.channels = srcKernel.channels;
    return HCCL_SUCCESS;
}

namespace {
// AR Sequence 段序：RS intra → RS inter → AG inter → AG intra
constexpr size_t KFC_AR_SEQ_SEG_RS_INTRA = 0U;
constexpr size_t KFC_AR_SEQ_SEG_RS_INTER = 1U;
constexpr size_t KFC_AR_SEQ_SEG_AG_INTER = 2U;
constexpr size_t KFC_AR_SEQ_SEG_AG_INTRA = 3U;
// mission 0 跑 Mesh 段，mission 1 跑 NHR 段；链路所在 die 见 FoldArSequenceSegments
constexpr uint32_t KFC_AR_SEQ_MISSION_MESH = 0U;
constexpr uint32_t KFC_AR_SEQ_MISSION_NHR = 1U;
static_assert(KFC_AR_SEQ_MISSION_NHR == KFC_MAX_MISSION_NUM - 1U, "AR Sequence uses every mission");

constexpr bool IsArSeqMeshSegment(size_t segment)
{
    return segment == KFC_AR_SEQ_SEG_RS_INTRA || segment == KFC_AR_SEQ_SEG_AG_INTRA;
}
const char* const KFC_AR_SEQ_SEGMENT_KERNELS[KFC_AR_SEQ_SEGMENT_NUM] = {
    "CcuKernelKfcReduceScatterMesh1DMem2Mem", "CcuKernelKfcReduceScatterNHR1D2DieMem2Mem",
    "CcuKernelKfcAllGatherNHR1DMem2Mem", "CcuKernelAllGatherMesh1DMem2Mem"};

uint32_t GetMySubCommRank(const std::vector<std::vector<u32>>& subCommRanks, const u32 rankId)
{
    auto it = std::find(subCommRanks[0].begin(), subCommRanks[0].end(), rankId);
    return (it != subCommRanks[0].end()) ? static_cast<uint32_t>(std::distance(subCommRanks[0].begin(), it)) : 0;
}

// 段条目 opId 置 0（真实 opId 恒非 0，主循环永不匹配），条目带真实 opId，是主循环唯一匹配项。
// 条目顺序即 mission 序号：mission 0 携带段①④（Mesh die），mission 1 携带段②③（NHR die），
// 各自顺序执行两段，跨 mission 的段序由帧内旗标交接。
HcclResult FoldArSequenceSegments(AlgResourceRequest& resRequest, const OpParam& param)
{
    // 其他算法到这里的条目名都已是 CcuKernelKfcServer，只有 AR Sequence 段保留源 kernel 名；
    // 按算法名进入，不靠条目名反推算法
    if (param.algName == nullptr || std::strcmp(param.algName, KFC_AR_SEQUENCE_ALG_NAME) != 0) {
        return HCCL_SUCCESS;
    }
    // 下游要求 ccuKernelNum 之和等于条目数。单 tiling 下 executor 每段压 1 个计数，必对齐，这里按折叠结果重建；
    // 多 tiling 下别的算法可能多条条目只压一个计数（如 SoleNHR 2Die），非对齐时不重建，后续 BuildKfcServer 会整体重写
    const bool kernelNumAligned = resRequest.ccuKernelNum.size() == resRequest.ccuKernelInfos.size();
    std::vector<CcuKernelInfo> foldedInfos;
    std::vector<uint32_t> foldedKernelNums;
    for (size_t i = 0; i < resRequest.ccuKernelInfos.size();) {
        const char* srcName = resRequest.ccuKernelInfos[i].kernelFuncName;
        if (std::strcmp(srcName, KFC_AR_SEQ_SEGMENT_KERNELS[KFC_AR_SEQ_SEG_RS_INTRA]) != 0) {
            foldedInfos.push_back(resRequest.ccuKernelInfos[i]);
            if (kernelNumAligned) {
                foldedKernelNums.push_back(resRequest.ccuKernelNum[i]);
            }
            ++i;
            continue;
        }
        CHK_PRT_RET(
            resRequest.ccuKernelInfos.size() - i < KFC_AR_SEQ_SEGMENT_NUM,
            HCCL_ERROR(
                "[FoldArSequenceSegments] AR_SEQUENCE segment group is incomplete, start[%zu], total[%zu]", i,
                resRequest.ccuKernelInfos.size()),
            HCCL_E_PARA);
        CHK_PRT_RET(
            GetCcuVersion() != CcuVersion::CCU_V1,
            HCCL_ERROR("[FoldArSequenceSegments] AR_SEQUENCE is V1-only (2Die RS kernel DSL), refuses on non-V1"),
            HCCL_E_NOT_SUPPORT);
        for (size_t segment = 0; segment < KFC_AR_SEQ_SEGMENT_NUM; ++segment) {
            const CcuKernelInfo& segmentInfo = resRequest.ccuKernelInfos[i + segment];
            CHK_PRT_RET(
                std::strcmp(segmentInfo.kernelFuncName, KFC_AR_SEQ_SEGMENT_KERNELS[segment]) != 0,
                HCCL_ERROR(
                    "[FoldArSequenceSegments] AR_SEQUENCE segment[%zu] is [%s], expected [%s]", segment,
                    segmentInfo.kernelFuncName, KFC_AR_SEQ_SEGMENT_KERNELS[segment]),
                HCCL_E_PARA);
            const auto* segmentArg = static_cast<const CcuKernelArgKfcServer*>(segmentInfo.kernelArg);
            CHK_PRT_RET(
                segmentArg == nullptr,
                HCCL_ERROR("[FoldArSequenceSegments] AR_SEQUENCE segment[%zu] kernelArg is null", segment),
                HCCL_E_PARA);
            // 段①④属 mission 0（Mesh die），段②③属 mission 1（NHR die）
            const KfcServerRole expectedRole =
                IsArSeqMeshSegment(segment) ? KfcServerRole::AR_SEQUENCE_MESH : KfcServerRole::AR_SEQUENCE_NHR;
            CHK_PRT_RET(
                segmentArg->role != expectedRole,
                HCCL_ERROR(
                    "[FoldArSequenceSegments] AR_SEQUENCE segment[%zu] role[%u], expected[%u]", segment,
                    static_cast<uint32_t>(segmentArg->role), static_cast<uint32_t>(expectedRole)),
                HCCL_E_PARA);
        }
        // 一个 mission 只能用所在 die 的通道：同一 mission 的两段必须在同一 die 上
        const uint32_t meshDieId = resRequest.ccuKernelInfos[i + KFC_AR_SEQ_SEG_RS_INTRA].dieId;
        const uint32_t nhrDieId = resRequest.ccuKernelInfos[i + KFC_AR_SEQ_SEG_RS_INTER].dieId;
        CHK_PRT_RET(
            resRequest.ccuKernelInfos[i + KFC_AR_SEQ_SEG_AG_INTRA].dieId != meshDieId,
            HCCL_ERROR(
                "[FoldArSequenceSegments] AR_SEQUENCE segment 0 and 3 are on different dies[%u, %u]", meshDieId,
                resRequest.ccuKernelInfos[i + KFC_AR_SEQ_SEG_AG_INTRA].dieId),
            HCCL_E_NOT_SUPPORT);
        CHK_PRT_RET(
            resRequest.ccuKernelInfos[i + KFC_AR_SEQ_SEG_AG_INTER].dieId != nhrDieId,
            HCCL_ERROR(
                "[FoldArSequenceSegments] AR_SEQUENCE segment 1 and 2 are on different dies[%u, %u]", nhrDieId,
                resRequest.ccuKernelInfos[i + KFC_AR_SEQ_SEG_AG_INTER].dieId),
            HCCL_E_NOT_SUPPORT);
        // 条目 0 = 段①④，条目 1 = 段②③；opParam、opId 取所属 mission 的首段
        const size_t segmentIndexOfEntry[KFC_MAX_MISSION_NUM][KFC_AR_SEQ_SEGMENTS_PER_MISSION] = {
            {KFC_AR_SEQ_SEG_RS_INTRA, KFC_AR_SEQ_SEG_AG_INTRA}, {KFC_AR_SEQ_SEG_RS_INTER, KFC_AR_SEQ_SEG_AG_INTER}};
        const KfcServerRole roleOfEntry[KFC_MAX_MISSION_NUM] = {
            KfcServerRole::AR_SEQUENCE_MESH, KfcServerRole::AR_SEQUENCE_NHR};
        const uint32_t dieIdOfEntry[KFC_MAX_MISSION_NUM] = {meshDieId, nhrDieId};
        for (uint32_t mission = 0U; mission < KFC_MAX_MISSION_NUM; ++mission) {
            const auto* lead = static_cast<const CcuKernelArgKfcServer*>(
                resRequest.ccuKernelInfos[i + segmentIndexOfEntry[mission][0]].kernelArg);
            auto entryArg = std::make_shared<CcuKernelArgKfcServer>();
            entryArg->role = roleOfEntry[mission];
            entryArg->hostMissionIndex = mission;
            entryArg->opParam = lead->opParam;
            entryArg->opId = lead->opId;
            for (size_t index = 0U; index < KFC_AR_SEQ_SEGMENTS_PER_MISSION; ++index) {
                const auto* segmentArg = static_cast<const CcuKernelArgKfcServer*>(
                    resRequest.ccuKernelInfos[i + segmentIndexOfEntry[mission][index]].kernelArg);
                auto foldedSegment = std::make_shared<CcuKernelArgKfcServer>(*segmentArg);
                foldedSegment->opId = KFC_AR_SEQ_SEGMENT_ARG_OP_ID;
                entryArg->tilingArgs.push_back(foldedSegment);
            }
            CcuKernelInfo entry{};
            CHK_SAFETY_FUNC_RET(strcpy_s(entry.kernelFuncName, sizeof(entry.kernelFuncName), "CcuKernelKfcServer"));
            entry.kernelFunc = reinterpret_cast<void*>(CcuKfcServerKernel);
            entry.dieId = dieIdOfEntry[mission];
            entry.setKernelArg(entryArg);
            foldedInfos.push_back(std::move(entry));
            // 一个条目对应一个 server
            if (kernelNumAligned) {
                foldedKernelNums.push_back(1U);
            }
        }
        i += KFC_AR_SEQ_SEGMENT_NUM;
    }
    resRequest.ccuKernelInfos = std::move(foldedInfos);
    if (kernelNumAligned) {
        resRequest.ccuKernelNum = std::move(foldedKernelNums);
    }
    return HCCL_SUCCESS;
}
} // namespace

CcuTempKfcServer::CcuTempKfcServer(
    const OpParam& param, const u32 rankId, const std::vector<std::vector<u32>>& subCommRanks)
    : CcuAlgTemplateBase(param, rankId, subCommRanks),
      mySubCommRank_(GetMySubCommRank(subCommRanks, rankId)),
      tempRankSize_(static_cast<uint32_t>(subCommRanks[0].size()))
{}

CcuTempKfcServer::~CcuTempKfcServer() {}

HcclResult CcuTempKfcServer::CalcRes(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    AlgResourceRequest& resourceRequest)
{
    HCCL_INFO("[CcuTempKfcServer::CalcRes start]");
    if (param.opType != HcclCMDType::HCCL_CMD_ALLGATHER && param.opType != HcclCMDType::HCCL_CMD_REDUCE_SCATTER &&
        param.opType != HcclCMDType::HCCL_CMD_ALLTOALL && param.opType != HcclCMDType::HCCL_CMD_ALLTOALLV &&
        param.opType != HcclCMDType::HCCL_CMD_ALLREDUCE && param.opType != HcclCMDType::HCCL_CMD_HALF_ALLTOALLV) {
        HCCL_ERROR("[CcuTempKfcServer::CalcRes] unsupported opType[%u]", static_cast<uint32_t>(param.opType));
        return HCCL_E_NOT_SUPPORT;
    }
    resourceRequest.notifyNumOnMainThread = 0;
    resourceRequest.notifyNumPerThread.clear();
    HCCL_DEBUG(
        "[CcuTempKfcServer::CalcRes] notifyNumOnMainThread[%u] slaveThreadNum[%u]",
        resourceRequest.notifyNumOnMainThread, resourceRequest.slaveThreadNum);

    const uint32_t missionNum = GetKfcServerMissionNum(param.algName);
    // 动态 mission 算法（RS SoleNHR 2Die / AG SoleNHR / AR SoleNHR / RS SoleMesh2Die）：mission 数 = 源 kernel 数
    // （由各模板 CalcRes 按链路探测决定，静态名单不可知），按尾部同名源 kernel 计数修正
    const bool isSoleNhr2Die =
        param.algName != nullptr && std::strcmp(param.algName, KFC_RS_SOLE_NHR_2DIE_ALG_NAME) == 0;
    const bool isAgSoleNhrDynDie =
        param.algName != nullptr && std::strcmp(param.algName, KFC_AG_SOLE_NHR_ALG_NAME) == 0;
    const bool isArSoleNhrDynDie =
        param.algName != nullptr && std::strcmp(param.algName, KFC_AR_SOLE_NHR_ALG_NAME) == 0;
    // A2A/A2AV MultiLink 动态 mission：mission 数 = kernelCount（die 分桶，非 2Plus6 为 2），
    // 静态名单不可知，按尾部同名源 kernel 计数修正——同 SoleNHR 2Die 先例
    const bool isRsSoleMesh2Die =
        param.algName != nullptr && std::strcmp(param.algName, KFC_RS_SOLE_MESH_2DIE_ALG_NAME) == 0;
    const bool isA2aMultiLink = param.algName != nullptr && std::strcmp(param.algName, KFC_A2A_MULTILINK_ALG_NAME) == 0;
    const bool isA2avMultiLink =
        param.algName != nullptr && std::strcmp(param.algName, KFC_A2AV_MULTILINK_ALG_NAME) == 0;
    const bool isSoleNhrDynDie = isSoleNhr2Die || isAgSoleNhrDynDie || isArSoleNhrDynDie;
    const bool isMultilinkDynDie = isA2aMultiLink || isA2avMultiLink;
    uint32_t soleNhr2DieMissionNum = missionNum;
    if (isSoleNhrDynDie || isRsSoleMesh2Die) {
        const char* dynMissionKernelName =
            isRsSoleMesh2Die ?
                "CcuKernelKfcReduceScatterMesh1D2DieMem2Mem" :
                (isSoleNhr2Die ?
                     "CcuKernelKfcReduceScatterNHR1D2DieMem2Mem" :
                     (isAgSoleNhrDynDie ? "CcuKernelKfcAllGatherNHR1DMem2Mem" : "CcuKernelKfcAllReduceNHR1DMem2Mem"));
        uint32_t trailingCount = 0;
        for (auto it = resourceRequest.ccuKernelInfos.rbegin(); it != resourceRequest.ccuKernelInfos.rend(); ++it) {
            if (std::strcmp(it->kernelFuncName, dynMissionKernelName) != 0) {
                break;
            }
            ++trailingCount;
        }
        CHK_PRT_RET(
            trailingCount == 0U,
            HCCL_ERROR(
                "[CcuTempKfcServer::CalcRes] dyn-mission expects at least one source kernel, "
                "kernelFuncName[%s], trailingKernelNum[%u] (expect >= 1), totalKernelNum[%zu]",
                dynMissionKernelName, trailingCount, resourceRequest.ccuKernelInfos.size()),
            HCCL_E_PARA);
        soleNhr2DieMissionNum = std::min(trailingCount, KFC_MAX_MISSION_NUM);
    } else if (isMultilinkDynDie) {
        const char* dynMissionKernelName =
            isA2aMultiLink ? "CcuAllToAllMesh2DieKernel" : "CcuAlltoAllVMesh1D2DieKernel";
        uint32_t trailingCount = 0;
        for (auto it = resourceRequest.ccuKernelInfos.rbegin(); it != resourceRequest.ccuKernelInfos.rend(); ++it) {
            if (std::strcmp(it->kernelFuncName, dynMissionKernelName) != 0) {
                break;
            }
            ++trailingCount;
        }
        CHK_PRT_RET(
            trailingCount == 0U,
            HCCL_ERROR(
                "[CcuTempKfcServer::CalcRes] MultiLink dyn-mission expects at least one source kernel, got [%zu]",
                resourceRequest.ccuKernelInfos.size()),
            HCCL_E_PARA);
        // 超 KFC 双 mission 上限即 2Plus6 形态（三 kernel）：host 侧劈分计算未迁，显式拒绝而非
        // 截断——截断会只改写尾部两个源 kernel，最前一个以直调调用约定残留在资源请求里
        CHK_PRT_RET(
            trailingCount > KFC_MAX_MISSION_NUM,
            HCCL_ERROR(
                "[CcuTempKfcServer::CalcRes] MultiLink source kernel count[%u] exceeds KFC_MAX_MISSION_NUM[%u] "
                "(2Plus6 not supported yet), kernel[%s], total[%zu]",
                trailingCount, KFC_MAX_MISSION_NUM, dynMissionKernelName, resourceRequest.ccuKernelInfos.size()),
            HCCL_E_NOT_SUPPORT);
        soleNhr2DieMissionNum = trailingCount;
    }
    const uint32_t effectiveMissionNum =
        (isSoleNhrDynDie || isMultilinkDynDie || isRsSoleMesh2Die) ? soleNhr2DieMissionNum : missionNum;
    CHK_PRT_RET(
        resourceRequest.ccuKernelInfos.size() < effectiveMissionNum,
        HCCL_ERROR(
            "[CcuTempKfcServer::CalcRes] kernel count[%zu] is less than mission count[%u]",
            resourceRequest.ccuKernelInfos.size(), effectiveMissionNum),
        HCCL_E_PARA);
    // AR Sequence 转换分支：本 tiling 的 4 段源 kernelArg 原地转换为 CcuKernelArgKfcServer（折叠在
    // BuildKfcServer，此时 HcclGetChannelForCcu 已填充各段 channels）。多 tiling 时请求里还有其他 tiling
    // 的条目，本 tiling 追加的 4 条位于尾部。提前返回跳过 per-mission 包装
    if (param.algName != nullptr && std::strcmp(param.algName, KFC_AR_SEQUENCE_ALG_NAME) == 0) {
        CHK_PRT_RET(
            GetKfcServerRole(param.algName, 0U) != KfcServerRole::AR_SEQUENCE_MESH,
            HCCL_ERROR(
                "[CcuTempKfcServer::CalcRes] AR_SEQUENCE mission 0 must map to AR_SEQUENCE_MESH, algName[%s]",
                param.algName),
            HCCL_E_NOT_SUPPORT);
        CHK_PRT_RET(
            resourceRequest.ccuKernelInfos.size() < KFC_AR_SEQ_SEGMENT_NUM,
            HCCL_ERROR(
                "[CcuTempKfcServer::CalcRes] AR_SEQUENCE expects [%zu] source kernels, got [%zu]",
                KFC_AR_SEQ_SEGMENT_NUM, resourceRequest.ccuKernelInfos.size()),
            HCCL_E_PARA);
        const size_t firstKernelIndex = resourceRequest.ccuKernelInfos.size() - KFC_AR_SEQ_SEGMENT_NUM;
        for (size_t segment = 0; segment < KFC_AR_SEQ_SEGMENT_NUM; ++segment) {
            CcuKernelInfo& source = resourceRequest.ccuKernelInfos[firstKernelIndex + segment];
            CHK_PRT_RET(
                std::strcmp(source.kernelFuncName, KFC_AR_SEQ_SEGMENT_KERNELS[segment]) != 0,
                HCCL_ERROR(
                    "[CcuTempKfcServer::CalcRes] AR_SEQUENCE source kernel[%zu] is [%s], expected [%s]",
                    firstKernelIndex + segment, source.kernelFuncName, KFC_AR_SEQ_SEGMENT_KERNELS[segment]),
                HCCL_E_PARA);
        }
        for (size_t segment = 0; segment < KFC_AR_SEQ_SEGMENT_NUM; ++segment) {
            CcuKernelInfo& source = resourceRequest.ccuKernelInfos[firstKernelIndex + segment];
            CcuKernelInfo converted{};
            // 段①④属 mission 0（Mesh die），段②③属 mission 1（NHR die）
            const bool isMeshSegment = IsArSeqMeshSegment(segment);
            CHK_RET(InheritKfcServerKernelArg(
                source, converted, param, mySubCommRank_, subCommRanks_,
                isMeshSegment ? KFC_AR_SEQ_MISSION_MESH : KFC_AR_SEQ_MISSION_NHR));
            const auto* srcConvertedArg = static_cast<const CcuKernelArgKfcServer*>(converted.kernelArg);
            CHK_PTR_NULL(srcConvertedArg);
            auto convertedArg = std::make_shared<CcuKernelArgKfcServer>(*srcConvertedArg);
            // Mesh 段 intra 域口径校正（泛型分支填的是全局口径）
            if (isMeshSegment) {
                convertedArg->rankSize = resourceRequest.rankSizeLevel0;
                convertedArg->rankId = resourceRequest.rankIdxLevel0;
            }
            // 原地替换 kernelArg（funcName/channels 请求保留原条目——各自独立建链）
            source.setKernelArg(convertedArg);
        }
        // 提前返回跳过了通用路径的线程数计算：两个 mission 需要两条线程
        resourceRequest.slaveThreadNum = effectiveMissionNum - 1U;
        return HCCL_SUCCESS;
    }
    resourceRequest.slaveThreadNum = effectiveMissionNum - 1U;
    const size_t firstKernelIndex = resourceRequest.ccuKernelInfos.size() - effectiveMissionNum;

    for (uint32_t missionIndex = 0; missionIndex < effectiveMissionNum; ++missionIndex) {
        const size_t kernelIndex = firstKernelIndex + missionIndex;
        CcuKernelInfo kernelInfo{};
        CHK_SAFETY_FUNC_RET(
            strcpy_s(kernelInfo.kernelFuncName, sizeof(kernelInfo.kernelFuncName), "CcuKernelKfcServer"));
        kernelInfo.kernelFunc = reinterpret_cast<void*>(CcuKfcServerKernel);
        const std::string sourceName(resourceRequest.ccuKernelInfos[kernelIndex].kernelFuncName);
        const bool isAllGather =
            sourceName == "CcuKernelAllGatherMesh1DMem2Mem" && param.opType == HcclCMDType::HCCL_CMD_ALLGATHER;
        const bool isAllGatherKfc =
            sourceName == "CcuKernelKfcAllGatherMesh1DMem2Mem" && param.opType == HcclCMDType::HCCL_CMD_ALLGATHER;
        const bool isAllGatherNhr =
            sourceName == "CcuKernelAllGatherNHR1DMultiJettyMem2Mem" && param.opType == HcclCMDType::HCCL_CMD_ALLGATHER;
        const bool isAllGatherSoleNhr =
            sourceName == "CcuKernelKfcAllGatherNHR1DMem2Mem" && param.opType == HcclCMDType::HCCL_CMD_ALLGATHER;
        const bool isReduceScatter = sourceName == "CcuKernelKfcReduceScatterMesh1DMem2Mem" &&
                                     param.opType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        const bool isReduceScatterPeerOnly = sourceName == KFC_REDUCE_SCATTER_PEER_ONLY_KERNEL_NAME &&
                                             param.opType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        const bool isReduceScatterNhr = sourceName == "CcuKernelReduceScatterNHR1DMultiJettyMem2Mem" &&
                                        param.opType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        const bool isReduceScatterNhr2Die = sourceName == "CcuKernelKfcReduceScatterNHR1D2DieMem2Mem" &&
                                            param.opType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        const bool isReduceScatterMesh2Die = sourceName == "CcuKernelKfcReduceScatterMesh1D2DieMem2Mem" &&
                                             param.opType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        const bool isReduceScatterSeqIntra =
            sourceName == KFC_RS_SEQUENCE_INTRA_KERNEL_NAME && param.opType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        const bool isReduceScatterSeqInter =
            sourceName == KFC_RS_SEQUENCE_INTER_KERNEL_NAME && param.opType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        const bool isAlltoAll =
            sourceName == "CcuKernelAlltoAllMesh1D" && param.opType == HcclCMDType::HCCL_CMD_ALLTOALL;
        const bool isAllToAllV =
            sourceName == "CcuKernelAlltoAllVMesh1D" && param.opType == HcclCMDType::HCCL_CMD_ALLTOALLV;
        const bool isAllToAllVMultiJetty =
            sourceName == "CcuKernelAllToAllVMesh1DMultiJetty" && param.opType == HcclCMDType::HCCL_CMD_ALLTOALLV;
        const bool isAlltoAllKfcMultiJetty =
            sourceName == "CcuKernelKfcAllToAllMesh1DMultiJetty" && param.opType == HcclCMDType::HCCL_CMD_ALLTOALL;
        const bool isAlltoAllMultiJetty =
            sourceName == "CcuAllToAllMesh1DMultiJettyKernel" && param.opType == HcclCMDType::HCCL_CMD_ALLTOALL;
        const bool isAllReduce =
            sourceName == "CcuKernelAllReduceMesh1DMem2Mem" && param.opType == HcclCMDType::HCCL_CMD_ALLREDUCE;
        const bool isHalfAlltoAllV =
            sourceName == "CcuKernelHalfAlltoAllVMesh1D" && param.opType == HcclCMDType::HCCL_CMD_HALF_ALLTOALLV;
        const bool isAllReduceNhr =
            sourceName == "CcuKernelKfcAllReduceNHR1DMem2Mem" && param.opType == HcclCMDType::HCCL_CMD_ALLREDUCE;
        const bool isAllReduceNhrMultiLink = sourceName == "CcuKernelKfcAllReduceNHR1DMultiJettyMem2Mem" &&
                                             param.opType == HcclCMDType::HCCL_CMD_ALLREDUCE;
        const bool isAlltoAllMultiLink =
            sourceName == "CcuAllToAllMesh2DieKernel" && param.opType == HcclCMDType::HCCL_CMD_ALLTOALL;
        const bool isAllToAllVMultiLink =
            sourceName == "CcuAlltoAllVMesh1D2DieKernel" && param.opType == HcclCMDType::HCCL_CMD_ALLTOALLV;
        // Sequence AG（CcuSchedAllGatherSequenceMeshNHR）：kernel 顺序 = 段序——
        // mission 0 = inter（plain NHR 模板，源名 CcuKernelKfcAllGatherNHR1DMem2Mem）、
        // mission 1 = intra（Mesh 模板，源名 CcuKernelAllGatherMesh1DMem2Mem）。
        const bool isSequenceAg =
            param.algName != nullptr && std::strcmp(param.algName, KFC_SEQUENCE_ALL_GATHER_ALG_NAME) == 0;
        const bool roleMatches =
            missionNum == 1U || (missionIndex == 0U && (isAllGather || isAllGatherKfc || isReduceScatter)) ||
            (missionIndex == 1U && (isAllGatherNhr || isReduceScatterNhr || isAllGatherSoleNhr)) ||
            (missionNum == KFC_MAX_MISSION_NUM && isAlltoAllKfcMultiJetty) || isAlltoAllMultiJetty ||
            isAllToAllVMultiJetty || (isSoleNhr2Die && isReduceScatterNhr2Die) ||
            (missionNum == KFC_MAX_MISSION_NUM && isHalfAlltoAllV) || (isSoleNhrDynDie && isAllReduceNhr) ||
            isAllReduceNhrMultiLink ||
            (isMultilinkDynDie && (isA2aMultiLink ? isAlltoAllMultiLink : isAllToAllVMultiLink)) ||
            (isRsSoleMesh2Die && isReduceScatterMesh2Die) ||
            (isSequenceAg && missionIndex == 0U && isAllGatherSoleNhr) ||
            (isSequenceAg && missionIndex == 1U && isAllGather) || (missionIndex == 0U && isReduceScatterSeqIntra) ||
            (missionIndex == 1U && isReduceScatterSeqInter);
        if ((!isAllGather && !isAllGatherKfc && !isAllGatherNhr && !isReduceScatter && !isReduceScatterPeerOnly &&
             !isReduceScatterNhr && !isReduceScatterNhr2Die && !isReduceScatterMesh2Die && !isAlltoAll &&
             !isAlltoAllKfcMultiJetty && !isAllReduce && !isAllToAllV && !isAlltoAllMultiJetty && !isAllGatherSoleNhr &&
             !isAllToAllVMultiJetty && !isHalfAlltoAllV && !isAllReduceNhr && !isAllReduceNhrMultiLink &&
             !isAlltoAllMultiLink && !isAllToAllVMultiLink && !isReduceScatterSeqIntra && !isReduceScatterSeqInter) ||
            !roleMatches) {
            HCCL_ERROR(
                "[CcuTempKfcServer::CalcRes] unsupported or misordered source kernel[%s] at mission[%u]",
                resourceRequest.ccuKernelInfos[kernelIndex].kernelFuncName, missionIndex);
            return HCCL_E_NOT_SUPPORT;
        }
        HCCL_DEBUG(
            "[CcuTempKfcServer::CalcRes] mission[%u] inheriting kernelargs from[%s]", missionIndex,
            resourceRequest.ccuKernelInfos[kernelIndex].kernelFuncName);
        CHK_RET(InheritKfcServerKernelArg(
            resourceRequest.ccuKernelInfos[kernelIndex], kernelInfo, param, mySubCommRank_, subCommRanks_,
            missionIndex));
        resourceRequest.ccuKernelInfos[kernelIndex] = kernelInfo;
    }

    HCCL_DEBUG(
        "[CcuTempKfcServer::CalcRes] dimsize=%zu, ccuKernelInfos.size()=%zu", subCommRanks_[0].size(),
        resourceRequest.ccuKernelInfos.size());

    return HcclResult::HCCL_SUCCESS;
}

HcclResult BuildKfcServer(
    AlgResourceRequest& resRequest, std::unique_ptr<AlgResourceCtxSerializable>& resCtxHost, const OpParam& param)
{
    CHK_RET(FoldArSequenceSegments(resRequest, param));
    CHK_PRT_RET(
        param.isMultiTiling &&
            (resRequest.ccuKernelInfos.empty() || resCtxHost->kfcServerArgs.size() < KFC_SERVER_ARG_NUM),
        HCCL_ERROR(
            "Invalid multi-tiling KFC resource request, isMultiTiling[%u], ccuKernelInfoNum[%zu], "
            "kfcServerArgNum[%zu], requiredKfcServerArgNum[%u]",
            static_cast<uint32_t>(param.isMultiTiling), resRequest.ccuKernelInfos.size(),
            resCtxHost->kfcServerArgs.size(), KFC_SERVER_ARG_NUM),
        HCCL_E_PARA);
    std::map<std::pair<uint32_t, uint32_t>, CcuKernelInfo> servers;
    for (const auto& source : resRequest.ccuKernelInfos) {
        CHK_PRT_RET(
            source.kernelArg == nullptr || std::strcmp(source.kernelFuncName, "CcuKernelKfcServer") != 0,
            HCCL_ERROR(
                "Invalid multi-tiling KFC source kernel, isKernelArgNull[%u], kernelFuncName[%s], expected[%s]",
                static_cast<uint32_t>(source.kernelArg == nullptr), source.kernelFuncName, "CcuKernelKfcServer"),
            HCCL_E_PARA);
        auto* sourceArg = static_cast<CcuKernelArgKfcServer*>(source.kernelArg);
        if (!param.isMultiTiling) {
            sourceArg->tilingArgs.push_back(std::make_shared<CcuKernelArgKfcServer>(*sourceArg));
            continue;
        }
        const uint32_t missionIndex = sourceArg->hostMissionIndex;
        CHK_PRT_RET(
            missionIndex >= KFC_MAXIMUM_MISSION_NUM, HCCL_ERROR("Invalid KFC mission index[%u].", missionIndex),
            HCCL_E_PARA);
        const std::pair<uint32_t, uint32_t> key{source.dieId, missionIndex};
        if (servers.find(key) == servers.end()) {
            CcuKernelInfo server{};
            CHK_SAFETY_FUNC_RET(strcpy_s(server.kernelFuncName, sizeof(server.kernelFuncName), "CcuKernelKfcServer"));
            server.kernelFunc = reinterpret_cast<void*>(CcuKfcServerKernel);
            server.dieId = source.dieId;
            auto arg = std::make_shared<CcuKernelArgKfcServer>(*sourceArg);
            arg->tilingArgs.clear();
            server.setKernelArg(arg);
            servers[key] = std::move(server);
        }
        auto& server = servers.find(key)->second;
        auto* arg = static_cast<CcuKernelArgKfcServer*>(server.kernelArg);
        arg->tilingArgs.push_back(std::make_shared<CcuKernelArgKfcServer>(*sourceArg));
    }
    HCCL_INFO(
        "[BuildKfcServer] tilingArgs prepared, isMultiTiling[%u], sourceKernelNum[%zu]",
        static_cast<uint32_t>(param.isMultiTiling), resRequest.ccuKernelInfos.size());
    if (!param.isMultiTiling) {
        return HCCL_SUCCESS;
    }
    const uint32_t serverNum = static_cast<uint32_t>(servers.size());
    CHK_PRT_RET(
        serverNum > KFC_MAX_MISSION_NUM,
        HCCL_ERROR("Invalid KFC server count[%u], maximum supported[%u].", serverNum, KFC_MAX_MISSION_NUM),
        HCCL_E_NOT_SUPPORT);
    resRequest.ccuKernelInfos.clear();
    for (auto& server : servers) {
        resRequest.ccuKernelInfos.push_back(std::move(server.second));
    }
    resRequest.ccuKernelNum.assign(1U, serverNum);
    resRequest.slaveThreadNum = serverNum - 1U;
    resRequest.notifyNumPerThread.clear();
    resCtxHost->notifyNumPerThread.clear();
    std::vector<uint64_t> args(serverNum * KFC_SERVER_ARG_NUM);
    for (uint32_t serverIndex = 0U; serverIndex < serverNum; ++serverIndex) {
        const uint32_t offset = serverIndex * KFC_SERVER_ARG_NUM;
        for (uint32_t argIndex = 0U; argIndex < KFC_SERVER_ARG_NUM; ++argIndex) {
            args[offset + argIndex] = resCtxHost->kfcServerArgs[argIndex];
        }
        args[offset + KFC_SERVER_MISSION_NUM_ARG_INDEX] = serverNum;
        args[offset + KFC_SERVER_MISSION_INDEX_ARG_INDEX] = serverIndex;
    }
    resCtxHost->kfcServerArgs = std::move(args);
    resCtxHost->kfcServerArgSize = KFC_SERVER_ARG_NUM;
    return HCCL_SUCCESS;
}

HcclResult CcuTempKfcServer::KernelRun(
    const OpParam& param, const TemplateDataParams& templateDataParams, TemplateResource& templateResource)
{
    // 此处仅用于当CCU-KFC作为通信算子时使用
    uint64_t xnAddr = templateDataParams.ccuKfcArgs[0];
    uint64_t ckeAddr = templateDataParams.ccuKfcArgs[1];
    uint64_t workSpace = templateDataParams.ccuKfcArgs[2];
    uint64_t workSpaceSize = templateDataParams.ccuKfcArgs[3];
    uint64_t token = 0;
    CcuResult tokenRet = HcommCcuGetMemToken(workSpace, workSpaceSize, &token);
    CHK_PRT_RET(
        tokenRet != CCU_SUCCESS,
        HCCL_ERROR(
            "[%s] get workspace token failed, ret[%d], size[%llu].", __func__, static_cast<int32_t>(tokenRet),
            static_cast<unsigned long long>(workSpaceSize)),
        static_cast<HcclResult>(tokenRet));

    // 临时用于参数测试
    uint64_t dieNum = 1;
    uint64_t missionNum = 1;
    uint64_t missionIndex = 0;

    std::unique_ptr<CcuTaskArgKfcServer> taskArg =
        std::make_unique<CcuTaskArgKfcServer>(xnAddr, ckeAddr, dieNum, missionNum, missionIndex, token);
    void* taskArgPtr = static_cast<void*>(taskArg.get());

    HCCL_INFO("[CcuTempKfcServer] KernelRun End.");
    return HcclResult::HCCL_SUCCESS;
}

u64 CcuTempKfcServer::CalcScratchMultiple(BufferType inBuffType, BufferType outBuffType)
{
    (void)inBuffType;
    (void)outBuffType;
    return 0;
}

} // namespace mc2_ops_hccl
