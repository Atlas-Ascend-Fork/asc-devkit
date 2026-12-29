/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*!
 * \file hccl_ccu_d100.h
 * \brief
 */
#ifndef IMPL_V310_HCCL_CCU_D100_H
#define IMPL_V310_HCCL_CCU_D100_H

#include "../../common/hccl_utils.h"
#include "../../ccu/hccl_ccu_v0_prepare.h"

namespace AscendC {
template <const auto& config>
template <bool commit>
__aicore__ inline HcclHandle HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::AllReduce(
    GM_ADDR sendBuf, GM_ADDR recvBuf, uint64_t count, HcclDataType dataType, HcclReduceOp op, uint8_t repeat)
{
    ASCENDC_HCCL_API_ASSERT(
        op >= HCCL_REDUCE_SUM && op < HCCL_REDUCE_RESERVED, { return INVALID_HANDLE_ID; },
        "Call AllReduce failed, invalid reduceOp[%d], valid range [%d, %d]", static_cast<int32_t>(op),
        static_cast<int32_t>(HCCL_REDUCE_SUM), static_cast<int32_t>(HCCL_REDUCE_RESERVED) - 1);

    return CommonPrepareImpl<commit>(
        {HcclCMDType::HCCL_CMD_ALLREDUCE, sendBuf, recvBuf, count, dataType, dataType, op, 0, repeat});
}

template <const auto& config>
template <bool commit>
__aicore__ inline HcclHandle HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::AllGather(
    GM_ADDR sendBuf, GM_ADDR recvBuf, uint64_t sendCount, HcclDataType dataType, uint64_t strideCount, uint8_t repeat)
{
    return CommonPrepareImpl<commit>(
        {HcclCMDType::HCCL_CMD_ALLGATHER, sendBuf, recvBuf, sendCount, dataType, dataType, HCCL_REDUCE_RESERVED,
         strideCount, repeat});
}

template <const auto& config>
template <bool commit>
__aicore__ inline HcclHandle HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::ReduceScatter(
    GM_ADDR sendBuf, GM_ADDR recvBuf, uint64_t recvCount, HcclDataType dataType, HcclReduceOp op, uint64_t strideCount,
    uint8_t repeat)
{
    ASCENDC_HCCL_API_ASSERT(
        op >= HCCL_REDUCE_SUM && op < HCCL_REDUCE_RESERVED, { return INVALID_HANDLE_ID; },
        "Call ReduceScatter failed, invalid reduceOp[%d], valid range [%d, %d]", static_cast<int32_t>(op),
        static_cast<int32_t>(HCCL_REDUCE_SUM), static_cast<int32_t>(HCCL_REDUCE_RESERVED) - 1);
    return CommonPrepareImpl<commit>(
        {HcclCMDType::HCCL_CMD_REDUCE_SCATTER, sendBuf, recvBuf, recvCount, dataType, dataType, op, strideCount,
         repeat});
}

template <const auto& config>
template <bool commit>
__aicore__ inline HcclHandle HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::AlltoAll(
    GM_ADDR sendBuf, GM_ADDR recvBuf, uint64_t dataCount, HcclDataType dataType, uint64_t strideCount, uint8_t repeat)
{
    return CommonPrepareImpl<commit>(
        {HcclCMDType::HCCL_CMD_ALLTOALL, sendBuf, recvBuf, dataCount, dataType, dataType, HCCL_REDUCE_RESERVED,
         strideCount, repeat});
}

template <const auto& config>
template <bool commit>
__aicore__ inline HcclHandle HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::AlltoAllV(
    GM_ADDR sendBuf, void* sendCounts, void* sdispls, HcclDataType sendType, GM_ADDR recvBuf, void* recvCounts,
    void* rdispls, HcclDataType recvType, uint8_t repeat)
{
    ASCENDC_HCCL_API_ASSERT(
        sendType == recvType, { return INVALID_HANDLE_ID; },
        "Call AlltoAllV failed, param sendType[%d] is not equal to recvType[%d], invalid.",
        static_cast<int32_t>(sendType), static_cast<int32_t>(recvType));
    return CommonPrepareImpl<commit>(
        {HcclCMDType::HCCL_CMD_ALLTOALLV,
         sendBuf,
         recvBuf,
         0U,
         sendType,
         recvType,
         HCCL_REDUCE_RESERVED,
         0U,
         repeat,
         {static_cast<uint64_t*>(sendCounts), static_cast<uint64_t*>(sdispls), static_cast<uint64_t*>(recvCounts),
          static_cast<uint64_t*>(rdispls)}});
}

template <const auto& config>
template <bool commit>
__aicore__ inline HcclHandle HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::AlltoAllvWrite(
    GM_ADDR usrIn, GM_ADDR sendOffsets, GM_ADDR sendSizes, uint64_t remoteWinOffset, uint64_t localDataSize)
{
    CommonPrepareParam commonPrepareParam = {
        HcclCMDType::HCCL_CMD_HALF_ALLTOALLV,
        usrIn,
        usrIn,
        localDataSize,
        HCCL_DATA_TYPE_INT8,
        HCCL_DATA_TYPE_INT8,
        HCCL_REDUCE_RESERVED,
        0,
        1,
        {},
        {reinterpret_cast<uint64_t>(sendOffsets), reinterpret_cast<uint64_t>(sendSizes), remoteWinOffset}};

    return CommonPrepareImpl<commit>(commonPrepareParam);
}

template <const auto& config>
__aicore__ inline void HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::InitWorkingFlag()
{
    using T = decltype(config);
    static_assert(std::is_same<T, const HcclServerConfig&>::value);
    KERNEL_LOG(KERNEL_INFO, "Working core type %u id %u.", static_cast<uint8_t>(config.type), config.blockId);
    if constexpr (config.type == CoreType::ON_AIV) {
        workingFlag_ = (g_coreType == AscendC::AIV && GetBlockIdx() == config.blockId);
    } else if constexpr (config.type == CoreType::ON_AIC) {
        workingFlag_ = (g_coreType == AscendC::AIC && GetBlockIdx() == config.blockId);
    } else {
        workingFlag_ = (GetBlockIdx() == config.blockId);
    }
}

template <const auto& config>
__aicore__ inline void HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::InitInner(
    GM_ADDR context, HcclTilingVersion version)
{
    isInited_ = false;
    ASCENDC_HCCL_API_ASSERT(context != nullptr, { return; }, "Init Hccl failed, context addr is nullptr.");
    // 只有 alltoall 且 ccu的会走到这里，并设为true
    if (newCcuFlag_) {
        hcclNewContext_ = (__gm__ HcclApi::OpResCtx*)context;
    } else {
        hcclContext_ = (__gm__ HcclCombineOpParam*)context;
    }
    constexpr uint64_t workspaceAlignMask = 0x1ffU;
    constexpr uint64_t layoutSize =
        MAX_DCCI_CNT + sizeof(CommonPrepareParamCcu) * static_cast<uint64_t>(HCCL_MAX_HANDLE_ID) +
        sizeof(AlltoAllVParamCcu) * static_cast<uint64_t>(HCCL_MAX_HANDLE_ID) + CCU_MSG_EXT_MAX_OFFSET;
    static_assert(
        sizeof(CommonPrepareParamCcu) % ALIGN_64_BYTE == 0U && sizeof(AlltoAllVParamCcu) % ALIGN_64_BYTE == 0U,
        "CCU workspace layout is unaligned");

    const uint64_t workspaceAddr = newCcuFlag_ ? hcclNewContext_->workspace : hcclContext_->workSpace;
    const uint64_t workspaceSize = newCcuFlag_ ? hcclNewContext_->workspaceSize : hcclContext_->workSpaceSize;
    const uint64_t alignPadding = (workspaceAlignMask + 1U - (workspaceAddr & workspaceAlignMask)) & workspaceAlignMask;
    const uint64_t requiredSize = alignPadding + layoutSize;
    if (unlikely(workspaceAddr > UINT64_MAX - alignPadding || workspaceSize < requiredSize)) {
        return;
    }
    const uint64_t msgAddr = workspaceAddr + alignPadding;
    KERNEL_LOG(
        KERNEL_INFO, "ApiClient InitInner msgAddr[0x%llx], workSpaceSize[%llu](B)",
        static_cast<unsigned long long>(msgAddr), static_cast<unsigned long long>(workspaceSize));

    uint64_t xnAddr = newCcuFlag_ ? hcclNewContext_->xnAddr : reinterpret_cast<uint64_t>(hcclContext_->xnOffset);
    uint64_t ckeAddr = newCcuFlag_ ? hcclNewContext_->ckeAddr : reinterpret_cast<uint64_t>(hcclContext_->ckeOffset);
#ifndef ASCENDC_CPU_DEBUG
    ASCENDC_ASSERT((reinterpret_cast<uintptr_t>(xnAddr) % ALIGN_64_BYTE == 0), {
        KERNEL_LOG(
            KERNEL_ERROR, "ApiClient InitInner xnAddr[0x%llx] is not 64-byte aligned",
            static_cast<unsigned long long>(xnAddr));
    });
#endif

    finishCntGM_ = reinterpret_cast<__gm__ uint64_t*>(msgAddr);
    uint64_t finishCntGMOffset = msgAddr + MAX_DCCI_CNT;
    handleParamGM_ = reinterpret_cast<__gm__ CommonPrepareParamCcu*>(finishCntGMOffset);
    uint64_t handleParamGMOffset = finishCntGMOffset + (uint64_t)sizeof(CommonPrepareParamCcu) * HCCL_MAX_HANDLE_ID;
    allToAllVParam_ = reinterpret_cast<__gm__ AlltoAllVParamCcu*>(handleParamGMOffset);
    uint64_t allToAllVParamGMOffset = handleParamGMOffset + (uint64_t)sizeof(AlltoAllVParamCcu) * HCCL_MAX_HANDLE_ID;
    ccuParam_.ccuMsgExt = reinterpret_cast<__gm__ CCUMsgExt*>(allToAllVParamGMOffset);

    InitWorkingFlag();
    if (workingFlag_) {
        WriteHBMData(finishCntGM_, uint64_t(0));
    }
    curVersion_ = version;
    curHandleId_ = 0;
    finishNum_ = 0;
    finishNumTemp_ = 0;

    globalCurWaitId_ = 0;
    globalCurResId_ = 0;

    for (uint8_t i = 0; i < CCU_MAX_MSG_NUM; ++i) {
        msgQueueIsAvailable_[i] = true;
    }

    // 性能优化(A2)：per-handle mission 缓存预置单 mission（真实值由 CcuPrepareForOp 按算法写入）
    for (uint32_t i = 0; i < HCCL_MAX_HANDLE_ID; ++i) {
        handleMissionNum_[i] = 1U;
    }

    isInited_ = true;
    KERNEL_LOG(
        KERNEL_INFO, "ApiClient InitInner rankId:%d, rankNum:%d, xnAddr:0x%llx, ckeAddr:0x%llx, ccuMsgExt:0x%llx",
        newCcuFlag_ ? hcclNewContext_->rankId : hcclContext_->rankId,
        newCcuFlag_ ? hcclNewContext_->rankSize : hcclContext_->rankNum, xnAddr, ckeAddr,
        reinterpret_cast<uint64_t>(ccuParam_.ccuMsgExt));
}

template <const auto& config>
__aicore__ inline void HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::Init(
    GM_ADDR context, __gm__ void* initTiling)
{
    HcclTilingVersion version =
        (initTiling != nullptr ? HcclTilingVersion::NEW_TILING_VERSION : HcclTilingVersion::DEPRECATED_TILING_VERSION);
    InitInner(context, version);
}

template <const auto& config>
__aicore__ inline void HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::InitV2(
    GM_ADDR context, const void* initTiling)
{
    newCcuFlag_ = false;
    HcclTilingVersion version = HcclTilingVersion::DEPRECATED_TILING_VERSION;
    if (initTiling != nullptr) {
        version = HcclTilingVersion::ONLINE_COMPILATION_TILING_VERSION;
        const Mc2InitTilingInner* tilingInner = static_cast<const Mc2InitTilingInner*>(initTiling);
        if (tilingInner->version == INIT_TILING_CCU_NEW_VERSION) {
            newCcuFlag_ = true;
            if (tilingInner->devType == HCCL_CCU_DEV_TYPE_A5) {
                ccuProtocolVersion_ = CcuProtocolVersion::CCU_V1;
            } else if (tilingInner->devType == HCCL_CCU_DEV_TYPE_A6) {
                ccuProtocolVersion_ = CcuProtocolVersion::CCU_V2;
            } else {
                ccuProtocolVersion_ = CcuProtocolVersion::INVALID;
                KERNEL_LOG(
                    KERNEL_ERROR,
                    "ApiClient InitV2 invalid CCU devType[%d], expected HCCL_CCU_DEV_TYPE_A5[%d] or "
                    "HCCL_CCU_DEV_TYPE_A6[%d]",
                    static_cast<int>(tilingInner->devType), HCCL_CCU_DEV_TYPE_A5, HCCL_CCU_DEV_TYPE_A6);
            }
        }
    } else if (context != nullptr) {
        __gm__ const HcclApi::OpResCtx* opResCtx = reinterpret_cast<__gm__ const HcclApi::OpResCtx*>(context);
        if (opResCtx->version == static_cast<uint32_t>(HcclApi::Mc2LaunchVersion::MC2_CCU_LAUNCH_VERSION)) {
            newCcuFlag_ = true;
            version = HcclTilingVersion::CONTEXT_DECOUPLE_VERSION;
            ccuProtocolVersion_ = GetArchCcuProtocolVersion();
        }
    }
    InitInner(context, version);
    tilingBaseAddr_ = reinterpret_cast<uint64_t>(initTiling);
}

template <const auto& config>
__aicore__ inline int32_t HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::SetCcTiling(
    __gm__ void* ccOpTilingData)
{
    ASCENDC_HCCL_API_ASSERT(
        curVersion_ == HcclTilingVersion::NEW_TILING_VERSION, { return HCCL_FAILED; },
        "Call SetCcTiling failed, ensure Hccl::InitV1 func has been called successfully!");
    ASCENDC_HCCL_API_ASSERT(
        ccOpTilingData != nullptr, { return HCCL_FAILED; },
        "Call SetCcTiling failed, ensure ccOpTilingData is not nullptr");
    const uint32_t opType = (static_cast<__gm__ Mc2CcTilingInner*>(ccOpTilingData))->opType;
    if (unlikely(opType >= static_cast<uint32_t>(HcclCMDType::HCCL_CMD_ALL))) {
        return HCCL_FAILED;
    }
    KERNEL_LOG(KERNEL_INFO, "CmdType = %d, ccOpTilingData = %lu ", opType, reinterpret_cast<uint64_t>(ccOpTilingData));
    ccOpTilingDataTable_[opType] = reinterpret_cast<uint64_t>(ccOpTilingData);
    return HCCL_SUCCESS;
}

template <const auto& config>
__aicore__ inline int32_t HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::SetCcTilingV2(uint64_t offset)
{
    ASCENDC_HCCL_API_ASSERT(
        curVersion_ == HcclTilingVersion::ONLINE_COMPILATION_TILING_VERSION, { return HCCL_FAILED; },
        "Call SetCcTiling failed, ensure Hccl::InitV2 func has been called successfully!");
    const uint32_t opType = (reinterpret_cast<Mc2CcTilingInner*>(tilingBaseAddr_ + offset))->opType;
    if (unlikely(opType >= static_cast<uint32_t>(HcclCMDType::HCCL_CMD_ALL))) {
        return HCCL_FAILED;
    }
    ccOpTilingDataTable_[opType] = offset;
    return HCCL_SUCCESS;
}

template <const auto& config>
__aicore__ inline void HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::CcuPrepareForOp(
    const HcclHandle handleId)
{
    ccuUsedXnNum_ = 8; // 算法默认使用的xn num
    // 性能优化(A1/A2)：algorithmType/missionNum 单次求值——原 else-if 链逐支重复求值
    // （GetAlgorithmType = prepareType GM 读 + opType 表扫描；GetKfcMissionNum 内部再次求值），
    // SoleNHR AG 命中前最多 ~3 组重复；missionNum 写入 per-handle 缓存供 CcuSendMsg/Wait/Finalize 复用
    const uint32_t algorithmType = GetAlgorithmType(handleId);
    const uint8_t missionNum = newCcuFlag_ && handleMissionNum_[handleId] != 0U ? handleMissionNum_[handleId] :
                                                                                  GetKfcMissionNumByType(algorithmType);
    handleMissionNum_[handleId] = missionNum;
    if (handleParamGM_[handleId].commType.prepareType == HcclCMDType::HCCL_CMD_ALLGATHER) {
        if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllGatherParallelMeshNHRMultiLink) ||
            algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllGatherParallelMeshNHR)) {
            // plain 档（缺口②）与 MultiLink 档共用 parallel 两阶段参数帧（parts 0/1 + 相位完成槽，
            // NHR 侧 jettyNum=1 口径一致）
            ccuUsedXnNum_ = KFC_PARALLEL_AG_STORAGE_NUM;
            CcuPrepareForParallelAllGatherM2M(&handleParamGM_[handleId]);
        } else if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllGatherSequenceMeshNHR)) {
            // Sequence Mesh+NHR AG：双 mission 接力（mission 0 = inter NHR 聚合，mission 1 =
            // intra Mesh 散布，段序由帧内旗标保证）。帧布局见 KfcSequenceAllGatherParamIndex。
            // 须先于通用双 mission（ConcurrentAllGatherM2M）分支判别。
            ccuUsedXnNum_ = KFC_SEQUENCE_AG_STORAGE_NUM;
            CcuPrepareForSequenceAllGatherM2M(&handleParamGM_[handleId]);
        } else if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllGatherSoleNHR)) {
            ccuUsedXnNum_ = KFC_AG_SOLE_NHR_PARAM_NUM;
            CcuPrepareForAllGatherSoleNhrM2M(&handleParamGM_[handleId]);
        } else if (missionNum == KFC_MAX_MISSION_NUM) {
            ccuUsedXnNum_ = KFC_CONCURRENT_AG_PARAM_NUM;
            CcuPrepareForConcurrentAllGatherM2M(&handleParamGM_[handleId]);
        } else {
            ccuUsedXnNum_ = KFC_CONCURRENT_AG_MESH_PARAM_NUM;
            CcuPrepareForAllGatherM2M(&handleParamGM_[handleId]);
        }
    } else if (handleParamGM_[handleId].commType.prepareType == HcclCMDType::HCCL_CMD_ALLREDUCE) {
        if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllReduceSoleNHR)) {
            ccuUsedXnNum_ = KFC_AR_SOLE_NHR_PARAM_NUM;
            CcuPrepareForAllReduceSoleNhrM2M(&handleParamGM_[handleId]);
        } else if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllReduceSoleNHRMultiLink)) {
            ccuUsedXnNum_ = KFC_AR_SOLE_NHR_ML_PARAM_NUM;
            CcuPrepareForAllReduceSoleNhrMultiLinkM2M(&handleParamGM_[handleId]);
        } else if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllReduceSequenceMeshNHR)) {
            ccuUsedXnNum_ = KFC_AR_SEQ_PARAM_NUM;
            CcuPrepareForAllReduceSequenceM2M(&handleParamGM_[handleId]);
        } else {
            ccuUsedXnNum_ = 26;
            CcuPrepareForAllReduceM2M(&handleParamGM_[handleId]);
        }
    } else if (handleParamGM_[handleId].commType.prepareType == HcclCMDType::HCCL_CMD_ALLTOALL) {
        if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllToAllSoleMeshMultiJetty)) {
            ccuUsedXnNum_ = KFC_A2A_MJ_PARAM_NUM;
            CcuPrepareForAllToAllMultiJetty(&handleParamGM_[handleId]);
        } else if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllToAllSoleMeshMultiLink)) {
            // MultiLink 双 die：帧布局同 plain A2A 的 11 槽（双 mission 共享同一参数帧，
            // kernelArg 的 rankGroup/withMyRank 区分 die 实例）
            ccuUsedXnNum_ = 11;
            CcuPrepareForAllToAll(&handleParamGM_[handleId]);
        } else if (missionNum == KFC_MAX_MISSION_NUM) {
            ccuUsedXnNum_ = KFC_CONCURRENT_A2A_PARAM_NUM;
            CcuPrepareForConcurrentAllToAll(&handleParamGM_[handleId]);
        } else {
            ccuUsedXnNum_ = 11;
            CcuPrepareForAllToAll(&handleParamGM_[handleId]);
        }
    } else if (handleParamGM_[handleId].commType.prepareType == HcclCMDType::HCCL_CMD_ALLTOALLV) {
        if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllToAllVSoleMeshMultiLink)) {
            // MultiLink 双 die：帧布局在 plain A2AV 的 10 槽上追加 xn10（等分快路径切片字节数，
            // 0 表示走 msgExt 变长路径）；双 mission 共享同一参数帧，kernelArg 的 rankGroup/withMyRank
            // 区分 die 实例
            ccuUsedXnNum_ = 11;
            FlushDataCache(&allToAllVParam_[handleId]);
            KERNEL_LOG(
                KERNEL_INFO, "ApiClient CcuPrepareForOp handleId:%u, dataType:%d, dstDataType:%d, count:%llu", handleId,
                static_cast<int>(handleParamGM_[handleId].dataType),
                static_cast<int>(handleParamGM_[handleId].dstDataType),
                (unsigned long long)handleParamGM_[handleId].count);
            CcuPrepareForAllToAllV(&handleParamGM_[handleId], &allToAllVParam_[handleId]);
        } else if (missionNum == KFC_MAX_MISSION_NUM) {
            // MultiLink 判定须先于 missionNum（双 die 时其 missionNum 亦为 2，勿路由到并发 prepare）
            ccuUsedXnNum_ = KFC_CONCURRENT_A2AV_PARAM_NUM;
            FlushDataCache(&allToAllVParam_[handleId]);
            KERNEL_LOG(
                KERNEL_INFO, "ApiClient CcuPrepareForOp handleId:%u, dataType:%d, dstDataType:%d, count:%llu", handleId,
                static_cast<int>(handleParamGM_[handleId].dataType),
                static_cast<int>(handleParamGM_[handleId].dstDataType),
                (unsigned long long)handleParamGM_[handleId].count);
            CcuPrepareForConcurrentAllToAllV(&handleParamGM_[handleId], &allToAllVParam_[handleId]);
        } else {
            ccuUsedXnNum_ = 10;
            FlushDataCache(&allToAllVParam_[handleId]);
            KERNEL_LOG(
                KERNEL_INFO, "ApiClient CcuPrepareForOp handleId:%u, dataType:%d, dstDataType:%d, count:%llu", handleId,
                static_cast<int>(handleParamGM_[handleId].dataType),
                static_cast<int>(handleParamGM_[handleId].dstDataType),
                (unsigned long long)handleParamGM_[handleId].count);
            CcuPrepareForAllToAllV(&handleParamGM_[handleId], &allToAllVParam_[handleId]);
        }
    } else if (handleParamGM_[handleId].commType.prepareType == HcclCMDType::HCCL_CMD_HALF_ALLTOALLV) {
        ccuUsedXnNum_ = 9;
        FlushDataCache(reinterpret_cast<__gm__ uint8_t*>(&handleParamGM_[handleId]) + MAX_DCCI_CNT);
        CcuPrepareForAllToAllVWrite(&handleParamGM_[handleId]);
    } else if (handleParamGM_[handleId].commType.prepareType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER) {
        if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSoleNHR)) {
            // 2die 判定先于 missionNum（其 mission 数为动态 dieNum，勿路由到并发 prepare）
            ccuUsedXnNum_ = KFC_RS_SOLE_NHR_2DIE_PARAM_NUM;
            CcuPrepareForReduceScatterSoleNhr2DieM2M(&handleParamGM_[handleId]);
        } else if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSoleMesh2Die)) {
            // 同为 2die 家族：恒双 mission，判定先于 missionNum
            ccuUsedXnNum_ = KFC_RS_SOLE_MESH_2DIE_PARAM_NUM;
            CcuPrepareForReduceScatterMesh1D2DieM2M(&handleParamGM_[handleId]);
        } else if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSequenceMeshNHR)) {
            // 双 mission RS 算法须在 missionNum 兜底之前按 algorithmType 显式路由（sequence/2die 同理）
            ccuUsedXnNum_ = KFC_RS_SEQ_PARAM_NUM;
            CcuPrepareForReduceScatterSequenceM2M(&handleParamGM_[handleId]);
        } else if (missionNum == KFC_MAX_MISSION_NUM) {
            ccuUsedXnNum_ = KFC_CONCURRENT_RS_PARAM_NUM;
            CcuPrepareForConcurrentReduceScatterM2M(&handleParamGM_[handleId]);
        } else if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuReduceScatterMeshMem2Mem1DPeerOnly)) {
            ccuUsedXnNum_ = 9;
            CcuPrepareForReduceScatterPeerOnlyM2M(&handleParamGM_[handleId]);
        } else if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSoleNHRMultiLink)) {
            ccuUsedXnNum_ = KFC_RS_SOLE_NHR_PARAM_NUM;
            CcuPrepareForReduceScatterSoleNhrM2M(&handleParamGM_[handleId]);
        } else {
            ccuUsedXnNum_ = 24;
            CcuPrepareForReduceScatterM2M(&handleParamGM_[handleId]);
        }
    }
}

template <const auto& config>
__aicore__ inline void HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::CommitMsgInner(const HcclHandle handleId)
{
    handleNeedCommitCnt_[handleId] += handleRepeatCnt_[handleId];
    for (uint32_t i = 0U; i < handleRepeatCnt_[handleId]; ++i) {
        if (msgQueueIsAvailable_[globalCurResId_] == false) {
            break;
        }
        KERNEL_LOG(KERNEL_DEBUG, "ApiClient do ccu prepare repeatIdx[%u], globalCurResId[%u]", i, globalCurResId_);

        ccuParam_.repeatIndex = i;
        ccuParam_.alltoallvCnt = globalCurResId_;

        if (workingFlag_) {
            CcuPrepareForOp(handleId);
            CcuSendMsg(globalCurResId_, handleId);
        }

        msgQueueIsAvailable_[globalCurResId_] = false;
        handleCommitCnt_[handleId]++;
        globalCurCommitCnt_++;
        globalCurResId_++;
        globalCurResId_ %= CCU_MAX_MSG_NUM;
    }
}

template <const auto& config>
__aicore__ inline void HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::InitCcuParam(const HcclHandle handleId)
{
    // Snapshot the tiling mode per handle, including deferred Commit and legacy callers.
    handleParamGM_[handleId].skipLocalRankCopy = 0U;
    uint64_t ccTiling = 0;
    if (curVersion_ == HcclTilingVersion::NEW_TILING_VERSION) {
        ccTiling = ccOpTilingDataTable_[static_cast<uint32_t>(handleParamGM_[handleId].commType.prepareType)];
    } else if (curVersion_ == HcclTilingVersion::ONLINE_COMPILATION_TILING_VERSION) {
        ccTiling = ccOpTilingDataTable_[static_cast<uint32_t>(handleParamGM_[handleId].commType.prepareType)] +
                   tilingBaseAddr_;
    }
    handleMissionNum_[handleId] = 0U;
    if (newCcuFlag_) {
        for (uint32_t i = 0U; i < KFC_MAX_TILING_NUM; ++i) {
            if (hcclNewContext_->opType[i] == static_cast<uint32_t>(handleParamGM_[handleId].commType.prepareType)) {
                handleMissionNum_[handleId] = hcclNewContext_->missionNum[i];
                break;
            }
        }
    }
    if (ccTiling != 0) {
        __gm__ Mc2CcTilingInner* tilingPtr = reinterpret_cast<__gm__ Mc2CcTilingInner*>(ccTiling);
        KERNEL_LOG(
            KERNEL_INFO,
            "ApiClient InitCcuParam handleId:%u, prepareType:%d, tiling srcDataType:%d, dstDataType:%d, reduceType:%d",
            handleId, static_cast<int>(handleParamGM_[handleId].commType.prepareType),
            static_cast<int>(tilingPtr->srcDataType), static_cast<int>(tilingPtr->dstDataType),
            static_cast<int>(tilingPtr->reduceType));
        handleParamGM_[handleId].dataType = static_cast<HcclDataType>(tilingPtr->srcDataType);
        handleParamGM_[handleId].dstDataType = static_cast<HcclDataType>(tilingPtr->dstDataType);
        handleParamGM_[handleId].op = static_cast<HcclReduceOp>(tilingPtr->reduceType);
        if (handleParamGM_[handleId].commType.prepareType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER) {
            handleParamGM_[handleId].skipLocalRankCopy = (tilingPtr->skipLocalRankCopy == 1U) ? 1U : 0U;
        }
    }

    ccuParam_.rankNum = newCcuFlag_ ? hcclNewContext_->rankSize : hcclContext_->rankNum;
    ccuParam_.rankId = newCcuFlag_ ? hcclNewContext_->rankId : hcclContext_->rankId;
    ccuParam_.scratchAddr = newCcuFlag_ ? hcclNewContext_->res[0] : hcclContext_->windowsOut[0];
    // res[1]=die 切分千分比（1000/0=不切分），host 侧 GetCcuOpParamResCtx 写入
    ccuParam_.dieSplitRatioPermille = newCcuFlag_ ? hcclNewContext_->res[1] : 1000U;
    // res[5]=并行 AllGather 数据切分千分比（0=未设置），host 侧 GetCcuOpParamResCtx 写入
    ccuParam_.parallelDataSplitRatioPermille = newCcuFlag_ ? hcclNewContext_->res[5] : 0U;
}

template <const auto& config>
__aicore__ inline void HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::InitHandleInfo(uint8_t handleId)
{
    handleReqId_[handleId] = 0;
    handleRepeatCnt_[handleId] = 0;
    handleNeedCommitCnt_[handleId] = 0;
    handleCommitCnt_[handleId] = 0;
    handleFinishCnt_[handleId] = 0;
}

template <const auto& config>
template <bool commit>
__aicore__ inline HcclHandle HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::CommonPrepareImpl(
    const CommonPrepareParam& commonPrepareParam)
{
    ASCENDC_HCCL_API_ASSERT(
        isInited_, { return INVALID_HANDLE_ID; },
        "Call Prepare failed, please ensure Hccl::Init func has been called successfully already!");
    if (unlikely(commonPrepareParam.repeat == 0U)) {
        return INVALID_HANDLE_ID;
    }

    const uint32_t prepareType = static_cast<uint32_t>(commonPrepareParam.commType.prepareType);
    if (unlikely(prepareType >= static_cast<uint32_t>(HcclCMDType::HCCL_CMD_ALL))) {
        return INVALID_HANDLE_ID;
    }
    if (unlikely(
            (commonPrepareParam.commType.prepareType != HcclCMDType::HCCL_CMD_BATCH_WRITE) &&
            (GetHcclDataTypeSize(commonPrepareParam.dataType) == 0U))) {
        return INVALID_HANDLE_ID;
    }
    uint32_t rankNum = 0U;
    if (commonPrepareParam.commType.prepareType == HcclCMDType::HCCL_CMD_ALLTOALLV) {
        rankNum = newCcuFlag_ ? hcclNewContext_->rankSize : hcclContext_->rankNum;
        if (unlikely(!IsValidCcuRankNum(rankNum))) {
            return INVALID_HANDLE_ID;
        }
    }

    HcclHandle handleId = curHandleId_;

    const uint64_t dataTypeSize = GetHcclDataTypeSize(commonPrepareParam.dataType);
    const bool invalidPrepareParam =
        (dataTypeSize == 0U) || (commonPrepareParam.count > CCU_MAX_COMM_DATA / dataTypeSize);
    ascendc_assert(
        !invalidPrepareParam, "Call Prepare failed, dataType[%d], dataTypeSize[%llu](B), count[%llu], maxCount[%llu]",
        static_cast<int32_t>(commonPrepareParam.dataType), static_cast<unsigned long long>(dataTypeSize),
        static_cast<unsigned long long>(commonPrepareParam.count),
        static_cast<unsigned long long>(dataTypeSize == 0U ? 0U : CCU_MAX_COMM_DATA / dataTypeSize));

    const bool invalidHandleId = (handleId >= HCCL_MAX_HANDLE_ID);
    ascendc_assert(
        !invalidHandleId, "Call Prepare failed, handleId[%u] is out of range, maxHandleNum[%u]",
        static_cast<uint32_t>(handleId), static_cast<uint32_t>(HCCL_MAX_HANDLE_ID));

    const bool scratchOverflow = IsCcuScratchOverflow(commonPrepareParam);
    ascendc_assert(
        !scratchOverflow, "Call Prepare failed, input bytes exceed ccu scratch, count[%llu], scratchSize[%llu](B)",
        static_cast<unsigned long long>(commonPrepareParam.count), static_cast<unsigned long long>(CCU_SCRATCH_SIZE));

    // Return early for invalid type, oversized payload, handle overflow, or single-round scratch overflow.
    if (unlikely(invalidPrepareParam || invalidHandleId || scratchOverflow)) {
        return INVALID_HANDLE_ID;
    }

    // AR Sequence 入口门禁，L0/L1 取自 res 槽位（host 打包），prepare 同口径解码。
    // 拒载条件：层级缺失；cclBuff 半区小于 level-0 域末块（前后半区都存放本 rank 的块，末块为域内最大块，
    // 各 rank 判定一致）。count 不整除与 count < L0×L1 由尾块切分支持，不拒载。
    if (newCcuFlag_ &&
        GetAlgorithmType(handleId) == static_cast<uint32_t>(AlgorithmType::CcuSchedAllReduceSequenceMeshNHR)) {
        uint64_t l0 = 0U;
        uint64_t l1 = 0U;
        ArSeqDecodeLevelSize(hcclNewContext_->res[KFC_AR_SEQ_RES_IDX_LEVEL_SIZE], l0, l1);
        if (l0 == 0U || l1 == 0U) {
            KERNEL_LOG(
                KERNEL_ERROR, "AR Sequence requires non-zero L0xL1[%llux%llu].", static_cast<unsigned long long>(l0),
                static_cast<unsigned long long>(l1));
            return INVALID_HANDLE_ID;
        }
        const uint64_t tailBytes = ArSeqTailCount(commonPrepareParam.count, l0) * dataTypeSize;
        const uint64_t cclHalf = hcclNewContext_->res[4] / KFC_AR_SEQ_CCL_BUFF_REGIONS;
        if (cclHalf < tailBytes) {
            KERNEL_LOG(
                KERNEL_ERROR, "AR Sequence count[%llu] L0xL1[%llux%llu] tailBlock[%llu] exceeds cclBuff half[%llu].",
                static_cast<unsigned long long>(commonPrepareParam.count), static_cast<unsigned long long>(l0),
                static_cast<unsigned long long>(l1), static_cast<unsigned long long>(tailBytes),
                static_cast<unsigned long long>(cclHalf));
            return INVALID_HANDLE_ID;
        }
    }

    InitHandleInfo(handleId);
    uint64_t reqId = handleId == 0 ? 0 : handleReqId_[handleId - 1] + handleRepeatCnt_[handleId - 1];
    handleReqId_[handleId] = (uint8_t)(reqId % CCU_MAX_MSG_NUM);

    handleRepeatCnt_[handleId] = commonPrepareParam.repeat;

    if (workingFlag_) {
        handleParamGM_[handleId].commType.prepareType = commonPrepareParam.commType.prepareType;
        handleParamGM_[handleId].sendBuf = commonPrepareParam.sendBuf;
        handleParamGM_[handleId].recvBuf = commonPrepareParam.recvBuf;
        handleParamGM_[handleId].count = commonPrepareParam.count;
        handleParamGM_[handleId].dataType = commonPrepareParam.dataType;
        handleParamGM_[handleId].dstDataType = commonPrepareParam.dstDataType;
        handleParamGM_[handleId].op = commonPrepareParam.op;
        handleParamGM_[handleId].strideCount = commonPrepareParam.strideCount;
        InitCcuParam(handleId);
        if (commonPrepareParam.commType.prepareType == HcclCMDType::HCCL_CMD_ALLTOALLV) {
            for (uint32_t i = 0; i < rankNum; i++) {
                allToAllVParam_[handleId].sendCounts[i] = commonPrepareParam.paramExt.sendCounts[i];
                allToAllVParam_[handleId].sdispls[i] = commonPrepareParam.paramExt.sdispls[i];
                allToAllVParam_[handleId].recvCounts[i] = commonPrepareParam.paramExt.recvCounts[i];
                allToAllVParam_[handleId].rdispls[i] = commonPrepareParam.paramExt.rdispls[i];
            }

            for (uint32_t j = 0; j < rankNum; j += MAX_DCCI_CNT / sizeof(uint64_t)) {
                FlushDataCache(allToAllVParam_[handleId].sendCounts + j);
                FlushDataCache(allToAllVParam_[handleId].sdispls + j);
                FlushDataCache(allToAllVParam_[handleId].recvCounts + j);
                FlushDataCache(allToAllVParam_[handleId].rdispls + j);
            }
        } else if (commonPrepareParam.commType.prepareType == HcclCMDType::HCCL_CMD_HALF_ALLTOALLV) {
            handleParamGM_[handleId].wParamExt.sendOffsets = commonPrepareParam.wParamExt.sendOffsets;
            handleParamGM_[handleId].wParamExt.sendSizes = commonPrepareParam.wParamExt.sendSizes;
            handleParamGM_[handleId].wParamExt.remoteWinOffset = commonPrepareParam.wParamExt.remoteWinOffset;
            FlushDataCache(reinterpret_cast<__gm__ uint8_t*>(&handleParamGM_[handleId]) + MAX_DCCI_CNT);
        }
    }

    if constexpr (commit) {
        CommitMsgInner(handleId);
    }
    curHandleId_++;
    return handleId;
}

template <const auto& config>
__aicore__ inline void HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::CcuSendMsg(
    uint8_t resourceId, HcclHandle handleId)
{
    ASCENDC_HCCL_API_ASSERT(
        resourceId >= 0 && resourceId < CCU_MAX_MSG_NUM, { return; },
        "ApiClient CcuSendMsg resourceId[%d] is invalid, valid range [0, %d]", resourceId, CCU_MAX_MSG_NUM - 1);
    GM_ADDR xnAddr = newCcuFlag_ ? reinterpret_cast<GM_ADDR>(hcclNewContext_->xnAddr) : hcclContext_->xnOffset;
    ccuMsg_.xnAddr = xnAddr + static_cast<uint64_t>(resourceId) * CCU_MSG_XN_NUM * CCU_XN_DATA_SIZE;
    for (int i = 0; i < ccuUsedXnNum_; i++) {
        *(reinterpret_cast<__gm__ uint64_t*>(ccuMsg_.xnAddr + CCU_XN_DATA_SIZE * i)) = xnData_[i];
    }

    // 循环刷新xn, ccuUsedXnNum_ + 7) / 8 向上取整
    for (int i = 0; i < ((ccuUsedXnNum_ + 7) / 8); i++) {
        FlushDataCache(ccuMsg_.xnAddr + MAX_DCCI_CNT * i);
    }

    // 性能优化：原 26 参日志的参数表达式（26 次 __gm__ 读）在日志级别过滤前
    // 无条件求值，每轮必付 26 次 GM 读；降为 0 GM 读的单行摘要。
    KERNEL_LOG(
        KERNEL_INFO, "ApiClient CcuSendMsg xnAddr: 0x%llx, xnNum: %u", ccuMsg_.xnAddr,
        static_cast<uint32_t>(ccuUsedXnNum_));

    const uint8_t missionNum =
        newCcuFlag_ ? static_cast<uint8_t>(hcclNewContext_->res[2]) : handleMissionNum_[handleId];
    for (uint8_t mission = 0; mission < missionNum; ++mission) {
        ccuMsg_.commitCKEAddr = GetCommitCkeAddr(resourceId, mission);
        WriteHBMData(reinterpret_cast<__gm__ uint64_t*>(ccuMsg_.commitCKEAddr), CCU_MSG_CKE_SET_VALUE);
    }
}

template <const auto& config>
__aicore__ inline bool HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::IsCcuScratchOverflow(
    const CommonPrepareParam& param) const
{
    if (!newCcuFlag_) {
        return false;
    }
    const uint32_t prepareType = static_cast<uint32_t>(param.commType.prepareType);
    for (uint32_t index = 0U; index < HCCL_API_MAX_OP_NUM; ++index) {
        if (hcclNewContext_->opType[index] != prepareType) {
            continue;
        }
        if (hcclNewContext_->algorithmType[index] !=
            static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSoleMesh2Die)) {
            return false;
        }
        // SoleMesh2Die 单轮：count 为每 rank 输出份，scratch 建 rankSize 个槽，占用 = rankSize × count × 元素大小
        return param.count * GetHcclDataTypeSize(param.dataType) * hcclNewContext_->rankSize > CCU_SCRATCH_SIZE;
    }
    return false;
}

template <const auto& config>
__aicore__ inline uint32_t HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::GetAlgorithmType(
    HcclHandle handleId) const
{
    if (!newCcuFlag_ || handleId < 0 || handleId >= HCCL_MAX_HANDLE_ID) {
        return UINT32_MAX;
    }
    const uint32_t prepareType = static_cast<uint32_t>(handleParamGM_[handleId].commType.prepareType);
    for (uint32_t index = 0U; index < HCCL_API_MAX_OP_NUM; ++index) {
        if (prepareType != static_cast<uint32_t>(HcclCMDType::HCCL_CMD_INVALID) &&
            hcclNewContext_->opType[index] == prepareType) {
            return hcclNewContext_->algorithmType[index];
        }
    }
    return UINT32_MAX;
}

template <const auto& config>
__aicore__ inline uint8_t HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::GetKfcMissionNum(
    HcclHandle handleId) const
{
    // 性能优化(A1)：单次求值算法类型后按类型映射（原实现内嵌求值）
    return GetKfcMissionNumByType(GetAlgorithmType(handleId));
}

template <const auto& config>
__aicore__ inline uint8_t HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::GetKfcMissionNumByType(
    const uint32_t algorithmType) const
{
    uint8_t missionNum = 1U;
    if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllGatherConcurMeshNHRMultiLink) ||
        algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllGatherParallelMeshNHRMultiLink) ||
        algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllGatherParallelMeshNHR) ||
        algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllGatherSequenceMeshNHR) ||
        algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllReduceSequenceMeshNHR) ||
        algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllToAllSoleMeshConcurrent) ||
        algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterConcurMeshNHRMultiLink) ||
        algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllToAllVSoleMeshConcurrent) ||
        algorithmType == static_cast<uint32_t>(AlgorithmType::CcuHalfAll2AllVMesh1D) ||
        algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSequenceMeshNHR)) {
        // Sequence RS 为固定双 mission
        missionNum = KFC_MAX_MISSION_NUM;
    } else if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSoleMesh2Die)) {
        // 与 host 同取 OpResCtx.res[2]；非法值回退 2，模板按 meshDie/closDie 恒产出两个 mission
        const uint64_t missionCnt = newCcuFlag_ ? hcclNewContext_->res[2] : 0U;
        missionNum = (missionCnt >= 1U && missionCnt <= KFC_MAX_MISSION_NUM) ? static_cast<uint8_t>(missionCnt) :
                                                                               KFC_MAX_MISSION_NUM;
    } else if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedReduceScatterSoleNHR) && newCcuFlag_) {
        // 2die 的 mission 数 = dieNum（资源期动态探测），host 经 OpResCtx.res[2] 下发；0/越界回退 1（兼容旧 host lib）
        const uint64_t missionCnt = hcclNewContext_->res[2];
        if (missionCnt >= 1U && missionCnt <= KFC_MAX_MISSION_NUM) {
            missionNum = static_cast<uint8_t>(missionCnt);
        }
    } else if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllGatherSoleNHR) && newCcuFlag_) {
        // D4：AG SoleNHR 双 die——mission 数 = dieNum（res[2]，注册期按通道探测修正）；
        // 0/越界回退 1（兼容旧 host lib）
        const uint64_t missionCnt = hcclNewContext_->res[2];
        if (missionCnt >= 1U && missionCnt <= KFC_MAX_MISSION_NUM) {
            missionNum = static_cast<uint8_t>(missionCnt);
        }
    } else if (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllReduceSoleNHR) && newCcuFlag_) {
        // AllReduce SoleNHR 双 die：mission 数 = dieNum（res[2]，注册期按通道探测修正）；
        // 0/越界回退 1（兼容旧 host lib）
        const uint64_t missionCnt = hcclNewContext_->res[2];
        if (missionCnt >= 1U && missionCnt <= KFC_MAX_MISSION_NUM) {
            missionNum = static_cast<uint8_t>(missionCnt);
        }
    } else if (
        (algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllToAllSoleMeshMultiLink) ||
         algorithmType == static_cast<uint32_t>(AlgorithmType::CcuSchedAllToAllVSoleMeshMultiLink)) &&
        newCcuFlag_) {
        // A2A/A2AV MultiLink 双 die：mission 数 = kernelCount（die 分桶动态决定，非 2Plus6
        // 为 2），host 经 OpResCtx.res[2] 下发；0/越界回退 1（兼容旧 host lib）
        const uint64_t missionCnt = hcclNewContext_->res[2];
        if (missionCnt >= 1U && missionCnt <= KFC_MAX_MISSION_NUM) {
            missionNum = static_cast<uint8_t>(missionCnt);
        }
    }
    return missionNum;
}

template <const auto& config>
__aicore__ inline GM_ADDR HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::GetCommitCkeAddr(
    uint8_t msgId, uint8_t missionIndex)
{
    GM_ADDR ckeAddr = newCcuFlag_ ? reinterpret_cast<GM_ADDR>(hcclNewContext_->ckeAddr) : hcclContext_->ckeOffset;
    const uint64_t region =
        static_cast<uint64_t>(missionIndex) * KFC_SIGNAL_REGIONS_PER_MISSION + KFC_COMMIT_REGION_INDEX;
    const uint64_t regionOffset = region * CCU_MAX_MSG_NUM * CCU_CKE_SIZE;
    return ckeAddr + regionOffset + static_cast<uint64_t>(msgId) * CCU_CKE_SIZE;
}

template <const auto& config>
__aicore__ inline GM_ADDR HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::GetWaitCkeAddr(
    uint8_t msgId, uint8_t missionIndex)
{
    const uint64_t region =
        static_cast<uint64_t>(missionIndex) * KFC_SIGNAL_REGIONS_PER_MISSION + KFC_WAIT_REGION_INDEX;
    uint64_t offset = region * CCU_MAX_MSG_NUM * CCU_CKE_SIZE + static_cast<uint64_t>(msgId) * CCU_CKE_SIZE;
    GM_ADDR ckeAddr = newCcuFlag_ ? reinterpret_cast<GM_ADDR>(hcclNewContext_->ckeAddr) : hcclContext_->ckeOffset;
    return ckeAddr + offset;
}

template <const auto& config>
__aicore__ inline void HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::CommitMsg(HcclHandle handleId)
{
    ccuParam_.repeatIndex = handleCommitCnt_[handleId];
    ccuParam_.alltoallvCnt = globalCurResId_;
    if (workingFlag_) {
        CcuPrepareForOp(handleId);
        CcuSendMsg(globalCurResId_, handleId);
    }

    msgQueueIsAvailable_[globalCurResId_] = false;
    handleCommitCnt_[handleId]++;
    globalCurCommitCnt_++;
    globalCurResId_++;
    globalCurResId_ %= CCU_MAX_MSG_NUM;
}

template <const auto& config>
__aicore__ inline void HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::Commit(HcclHandle handleId)
{
    ASCENDC_HCCL_API_ASSERT(
        isInited_, { return; },
        "Call Commit failed, please ensure Hccl::Init func has been called successfully already!");

    if (unlikely(handleId >= HCCL_MAX_HANDLE_ID || handleId <= INVALID_HANDLE_ID)) {
        KERNEL_LOG(
            KERNEL_ERROR, "ApiClient Commit failed, handleId[%u] is invalid, valid range [0, %u]", handleId,
            HCCL_MAX_HANDLE_ID - 1U);
        return;
    }

    handleNeedCommitCnt_[handleId]++;
    if (msgQueueIsAvailable_[globalCurResId_] == false) {
        KERNEL_LOG(
            KERNEL_ERROR, "Call Commit failed, msg for globalResId %d is not available, handleId = %u.",
            globalCurResId_, handleId);
        return;
    }

    CommitMsg(handleId);
}

template <const auto& config>
__aicore__ inline int32_t HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::Wait(HcclHandle handleId)
{
    ASCENDC_HCCL_API_ASSERT(
        isInited_, { return HCCL_FAILED; },
        "Call Wait failed, please ensure Hccl::Init func has been called successfully already!");
    if (unlikely(handleId >= HCCL_MAX_HANDLE_ID || handleId <= INVALID_HANDLE_ID)) {
        KERNEL_LOG(
            KERNEL_ERROR,
            "Call Wait failed, handleId[%u] is invalid, valid range [0, %u], must be less than curHandleId[%u]",
            handleId, HCCL_MAX_HANDLE_ID - 1U, curHandleId_);
        return HCCL_FAILED;
    }
    ASCENDC_HCCL_API_ASSERT(
        handleId < curHandleId_, { return HCCL_FAILED; },
        "Call Wait failed, handleId[%u] is invalid, curHandleId[%u], please call Prepare Interface before Wait",
        handleId, curHandleId_);
    ASCENDC_HCCL_API_ASSERT(
        handleCommitCnt_[handleId] > 0, { return HCCL_FAILED; },
        "Call Wait failed, handleId[%u], commitCnt[%u] is invalid, expected greater than 0", handleId,
        handleCommitCnt_[handleId]);

    if (unlikely(handleNeedCommitCnt_[handleId] <= 0)) {
        KERNEL_LOG(
            KERNEL_ERROR, "Call Wait failed, handleId[%u], handleNeedCommitCnt[%u] is invalid, expected greater than 0",
            handleId, handleNeedCommitCnt_[handleId]);
        return HCCL_FAILED;
    }
    uint8_t reqId = handleReqId_[handleId] + handleFinishCnt_[handleId];
    reqId %= CCU_MAX_MSG_NUM;

#ifndef ASCENDC_CPU_DEBUG
    if (workingFlag_) {
        const uint8_t missionNum =
            newCcuFlag_ ? static_cast<uint8_t>(hcclNewContext_->res[2]) : handleMissionNum_[handleId];
        for (uint8_t mission = 0; mission < missionNum; ++mission) {
            GM_ADDR waitCKEAddr = GetWaitCkeAddr(reqId, mission);
            while (true) {
                uint64_t waitCke = ReadHBMData(waitCKEAddr);
                if (waitCke != 0) {
                    WriteHBMData(reinterpret_cast<__gm__ uint64_t*>(waitCKEAddr), CCU_MSG_CKE_INIT_VALUE);
                    break;
                }
            }
        }
        finishNumTemp_++;
        WriteHBMData(finishCntGM_, finishNumTemp_);
    } else {
        while (true) {
            uint64_t finshCnt = ReadHBMData(finishCntGM_);
            if (finshCnt > finishNum_) {
                break;
            }
        }
    }
#endif

    msgQueueIsAvailable_[reqId] = true;
    handleFinishCnt_[handleId]++;
    finishNum_++;
    globalCurWaitId_++;
    globalCurWaitId_ %= CCU_MAX_MSG_NUM;

    // 补发消息
    // 场景1:同一个handleId需要补发
    if (handleCommitCnt_[handleId] < handleNeedCommitCnt_[handleId]) {
        CommitMsg(handleId);
    } else { // 场景2:下一个handleId需要补发
        uint32_t nextHandleId = handleId + 1;
        if (nextHandleId < curHandleId_ && (handleCommitCnt_[nextHandleId] < handleNeedCommitCnt_[nextHandleId])) {
            CommitMsg(nextHandleId);
        }
    }

    KERNEL_LOG(
        KERNEL_INFO, "ApiClient Wait finish finishCntGM_:%d, finishCnt_:%d", *finishCntGM_, handleFinishCnt_[handleId]);
    return HCCL_SUCCESS;
}

template <const auto& config>
template <bool sync>
__aicore__ inline void HcclImpl<HcclServerType::HCCL_SERVER_TYPE_CCU, config>::Finalize()
{
    ASCENDC_HCCL_API_ASSERT(
        isInited_, { return; },
        "Call Finalize failed, please ensure Hccl::Init func has been called successfully already!");

    if (workingFlag_) {
        HcclHandle handleId = curHandleId_ - 1;

        while (handleFinishCnt_[handleId] < handleCommitCnt_[handleId]) {
            Wait(handleId);
        }

        KERNEL_LOG(KERNEL_INFO, "ApiClient Finalize handleId:%d, globalCurWaitId_:%d", handleId, globalCurWaitId_);

        GM_ADDR xnAddr = newCcuFlag_ ? reinterpret_cast<GM_ADDR>(hcclNewContext_->xnAddr) : hcclContext_->xnOffset;
        ccuMsg_.xnAddr = xnAddr + CCU_MSG_XN_NUM * CCU_XN_DATA_SIZE * globalCurWaitId_;
        *reinterpret_cast<__gm__ uint64_t*>(ccuMsg_.xnAddr) = 0xffffffffffffffff;
        FlushDataCache(ccuMsg_.xnAddr);
        const uint8_t missionNum =
            newCcuFlag_ ? static_cast<uint8_t>(hcclNewContext_->res[2]) : handleMissionNum_[handleId];
        for (uint8_t mission = 0; mission < missionNum; ++mission) {
            ccuMsg_.commitCKEAddr = GetCommitCkeAddr(globalCurWaitId_, mission);
            WriteHBMData(reinterpret_cast<__gm__ uint64_t*>(ccuMsg_.commitCKEAddr), CCU_MSG_CKE_SET_VALUE);
        }
        KERNEL_LOG(
            KERNEL_INFO, "ApiClient Finalize success handleId:%d, globalCurWaitId_:%d", handleId, globalCurWaitId_);
    }
}

} // namespace AscendC
#endif
