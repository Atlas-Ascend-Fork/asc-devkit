/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "mc2_server_stage_timing.h"
#include "comm_kfc_aicpu_server.h"
#include "task_cache/mc2_aicpu_task_cache.h"
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <limits>
#include <numeric>
#include "adapter_rts_common.h"
#include "alg_param.h"
#include "hccl_diag.h"
#include "hcomm_device_profiling_dl.h"
#include "hcomm_comm_status_dl.h"
#include "log.h"
#include "common/aicpu_kfc_utils.h"
#ifndef MC2_SERVER_ONLY
#include "hccl_mc2_ex.h"
#include "framework/aicpu_communicator.h"
#include "framework/aicpu_hccl_process.h"
#include "sqe_build_a5.h"
#endif
#include "asccomm_primitives_internal.h"
#include "asccomm_profiling_internal.h"
// 实体契约头按 asc-comm 树形择一包含（新版 hcomm_res_entity_defs.h / 中间版
// asccom_res_entity_defs.h / 旧版公共链），各份布局一致。
#if __has_include("hcomm_res_entity_defs.h")
#include "hcomm_res_entity_defs.h"
#elif __has_include("asccom_res_entity_defs.h")
#include "asccom_res_entity_defs.h"
#endif
#include "hccl_common.h"

extern "C" __attribute__((weak)) int32_t asccomm_diag_dump_sq(uint64_t threadHandle);

std::atomic<bool> g_mc2SuccessDumpDone{false};

using namespace HcclApi;
namespace {
// 状态查询失败一次性告警熔断；显式 false 初始化入 .data——AICPU 加载域 .bss 零初始化不可信。
std::atomic<bool> g_mc2StatusQueryFailLogged{false};

static constexpr u64 TIMEOUT_ERROR_THRESHOLD = 960UL;
static constexpr u32 AICPU_ORDER_DFX_INVALID_VALUE = 0xFFFFFFFFU;
static const std::vector<HcclCMDType> SUPPORT_OP_LIST{
    HCCL_CMD_ALLREDUCE, HCCL_CMD_ALLGATHER, HCCL_CMD_REDUCE_SCATTER, HCCL_CMD_ALLTOALLV, HCCL_CMD_ALLTOALL};

std::string SupportedOpsString()
{
    std::string ops;
    for (const auto& supportedOp : SUPPORT_OP_LIST) {
        ops += std::to_string(static_cast<u32>(supportedOp)) + ",";
    }
    return ops;
}

#define MC2_TIMEOUT_LOG(isHardTimeout, format, ...) \
    do {                                            \
        if (isHardTimeout) {                        \
            HCCL_ERROR(format, ##__VA_ARGS__);      \
        } else {                                    \
            HCCL_RUN_INFO(format, ##__VA_ARGS__);   \
        }                                           \
    } while (0)

#ifndef MC2_SERVER_ONLY
hccl::HcclCommAicpu* FindCommAicpuByName(const std::string& commName)
{
    std::vector<std::pair<std::string, hccl::HcclCommAicpu*>> aicpuCommInfo;
    if (AicpuHcclProcess::AicpuGetCommAll(aicpuCommInfo) != HCCL_SUCCESS) {
        return nullptr;
    }
    for (auto& commInfo : aicpuCommInfo) {
        if (commInfo.second != nullptr && commInfo.first == commName) {
            return commInfo.second;
        }
    }
    return nullptr;
}
#endif

HcclResult IsDevice950(bool& isDevice950)
{
    DevType deviceType = DevType::DEV_TYPE_COUNT;
    CHK_RET(hrtGetDeviceType(deviceType));
    isDevice950 = (deviceType == DevType::DEV_TYPE_950 || deviceType == DevType::DEV_TYPE_960);
    return HCCL_SUCCESS;
}

// 通信域挂起检查（唯一挂起信号，双读点：Orchestrate 轮内单检查点（BeforeKernel，
// 紧邻 kernel 提交）+ dispatcher 空闲轮询层）：按 commId 直查注册表，查询失败
// fail-open（首次 WARNING、后续 DEBUG），仅 SUSPENDING 触发拦截。
HcclResult CheckCommunicatorSuspending(
    const std::string& commName, const char* stage, u32 groupIdx, u32 msgPos, u32 repeatIdx)
{
    if (commName.empty()) {
        return HCCL_SUCCESS;
    }
    HcclCommStatus status = HcclCommStatus::HCCL_COMM_STATUS_READY;
    const HcclResult ret = Mc2HcclCommGetStatus(commName.c_str(), &status);
    if (ret != HCCL_SUCCESS) {
        if (!g_mc2StatusQueryFailLogged.exchange(true)) {
            HCCL_WARNING(
                "[MC2_COMM_SUSPENDING] status query failed, suspend interception degrades to fail-open, "
                "group %u, commName[%s], ret[%d].",
                groupIdx, commName.c_str(), ret);
        } else {
            HCCL_DEBUG(
                "[MC2_COMM_SUSPENDING] group %u, commName[%s], stage[%s], repeatIdx %u, query ret[%d].", groupIdx,
                commName.c_str(), stage, repeatIdx, ret);
        }
        return HCCL_SUCCESS;
    }
    if (status != HcclCommStatus::HCCL_COMM_STATUS_SUSPENDING) {
        return HCCL_SUCCESS;
    }
    HCCL_ERROR(
        "[MC2_COMM_SUSPENDING] group %u, commName[%s], stage[%s], msgPos %u, repeatIdx %u, status[%u].", groupIdx,
        commName.c_str(), stage, msgPos, repeatIdx, static_cast<u32>(status));
    return HCCL_E_SUSPENDING;
}

void LogOpenOpParamBrief(const char* stage, const std::vector<uint8_t>& opParam)
{
    if (opParam.size() < sizeof(mc2_ops_hccl::OpParam)) {
        HCCL_INFO(
            "[MC2_OPEN_DIAG][%s] opParamSize %zu is smaller than OpParam size %zu.", stage, opParam.size(),
            sizeof(mc2_ops_hccl::OpParam));
        return;
    }

    const auto* param = reinterpret_cast<const mc2_ops_hccl::OpParam*>(opParam.data());
    HCCL_INFO(
        "[MC2_OPEN_DIAG][%s] opParamSize %zu, opType %u, algName[%s], inputPtr %p, outputPtr %p, "
        "resCtx %p, ctxSize %llu, stream %p.",
        stage, opParam.size(), static_cast<u32>(param->opType), param->algName, param->inputPtr, param->outputPtr,
        param->resCtx, static_cast<unsigned long long>(param->ctxSize), param->stream);
    if (param->opType == HCCL_CMD_ALLTOALLV || param->opType == HCCL_CMD_ALLTOALL) {
        HCCL_INFO(
            "[MC2_OPEN_DIAG][FormatRun][AllToAllV] sendDataType %u, recvDataType %u, sendCounts %p, recvCounts %p, "
            "sdispls %p, rdispls %p.",
            static_cast<u32>(param->all2AllVDataDes.sendType), static_cast<u32>(param->all2AllVDataDes.recvType),
            param->all2AllVDataDes.sendCounts, param->all2AllVDataDes.recvCounts, param->all2AllVDataDes.sdispls,
            param->all2AllVDataDes.rdispls);
    } else {
        HCCL_INFO(
            "[MC2_OPEN_DIAG][Else] count %llu, dataType %u, outputType %u, strideCount %llu.",
            static_cast<unsigned long long>(param->DataDes.count), static_cast<u32>(param->DataDes.dataType),
            static_cast<u32>(param->DataDes.outputType), static_cast<unsigned long long>(param->DataDes.strideCount));
    }
}

u64 SafeMultiplyForDfx(u64 lhs, u64 rhs)
{
    if (lhs == 0U || rhs == 0U) {
        return 0U;
    }
    if (lhs > std::numeric_limits<u64>::max() / rhs) {
        HCCL_WARNING(
            "[%s] DFX value overflow, lhs[%llu], rhs[%llu], limit[%llu].", __func__,
            static_cast<unsigned long long>(lhs), static_cast<unsigned long long>(rhs),
            static_cast<unsigned long long>(std::numeric_limits<u64>::max() / rhs));
        return 0U;
    }
    return lhs * rhs;
}

u64 SafeAddForDfx(u64 lhs, u64 rhs)
{
    if (lhs > std::numeric_limits<u64>::max() - rhs) {
        HCCL_WARNING(
            "[%s] DFX value overflow, lhs[%llu], rhs[%llu], limit[%llu].", __func__,
            static_cast<unsigned long long>(lhs), static_cast<unsigned long long>(rhs),
            static_cast<unsigned long long>(std::numeric_limits<u64>::max() - rhs));
        return 0U;
    }
    return lhs + rhs;
}

u64 GetDfxDataTypeSize(HcclDataType dataType)
{
    switch (dataType) {
        case HCCL_DATA_TYPE_INT8:
        case HCCL_DATA_TYPE_UINT8:
        case HCCL_DATA_TYPE_HIF8:
        case HCCL_DATA_TYPE_FP8E5M2:
        case HCCL_DATA_TYPE_FP8E4M3:
        case HCCL_DATA_TYPE_FP8E8M0:
            return 1U;
        case HCCL_DATA_TYPE_INT16:
        case HCCL_DATA_TYPE_UINT16:
        case HCCL_DATA_TYPE_FP16:
        case HCCL_DATA_TYPE_BFP16:
            return 2U;
        case HCCL_DATA_TYPE_INT32:
        case HCCL_DATA_TYPE_UINT32:
        case HCCL_DATA_TYPE_FP32:
            return 4U;
        case HCCL_DATA_TYPE_INT64:
        case HCCL_DATA_TYPE_UINT64:
        case HCCL_DATA_TYPE_FP64:
            return 8U;
        case HCCL_DATA_TYPE_INT128:
            return 16U;
        default:
            return 0U;
    }
}

HcclResult BuildOpenDfxOpInfo(
    const mc2_ops_hccl::OpParam& param, const HcclMsg& msg, const HcclMsgExt& extMsg, u32 rankNum, u32 repeatCnt,
    u64 mainThread, HcclDfxOpInfo& dfxOpInfo)
{
    const bool isAllToAll = param.opType == HCCL_CMD_ALLTOALL || param.opType == HCCL_CMD_ALLTOALLV;
    const HcclDataType inputType = isAllToAll ? param.all2AllVDataDes.sendType : param.DataDes.dataType;
    const HcclDataType outputType =
        isAllToAll ? param.all2AllVDataDes.recvType :
                     (param.DataDes.outputType == HCCL_DATA_TYPE_RESERVED ? inputType : param.DataDes.outputType);
    const u64 repeat = static_cast<u64>(repeatCnt);
    u64 inputCount = SafeMultiplyForDfx(msg.dataCnt, repeat);
    u64 outputCount = inputCount;
    u64 dfxCount = inputCount;

    if (isAllToAll) {
        inputCount = 0U;
        outputCount = 0U;
        for (u32 i = 0U; i < rankNum; ++i) {
            inputCount = SafeAddForDfx(inputCount, extMsg.sendCounts[i]);
            outputCount = SafeAddForDfx(outputCount, extMsg.recvCounts[i]);
        }
        inputCount = SafeMultiplyForDfx(inputCount, repeat);
        outputCount = SafeMultiplyForDfx(outputCount, repeat);
        dfxCount = inputCount;
    } else if (param.opType == HCCL_CMD_ALLGATHER) {
        outputCount = SafeMultiplyForDfx(inputCount, rankNum);
    } else if (param.opType == HCCL_CMD_REDUCE_SCATTER) {
        inputCount = SafeMultiplyForDfx(outputCount, rankNum);
    }

    dfxOpInfo.opMode = static_cast<u32>(param.opMode);
    dfxOpInfo.opType = static_cast<u32>(param.opType);
    dfxOpInfo.reduceOp = static_cast<u32>(param.reduceType);
    dfxOpInfo.dataType = static_cast<u32>(inputType);
    dfxOpInfo.outputType = static_cast<u32>(outputType);
    dfxOpInfo.dataCount = param.dataCount == 0U ? dfxCount : static_cast<u64>(param.dataCount);
    dfxOpInfo.root = param.root;
    dfxOpInfo.engine = param.engine;
    // host 主流句柄，旧 host 未填时回落 mainThread
    dfxOpInfo.cpuTsThread = (param.hostWaitThread != 0U) ? param.hostWaitThread : mainThread;
    dfxOpInfo.cpuWaitAicpuNotifyIdx = param.aicpuRecordCpuIdx;
    dfxOpInfo.inputMemAddr = reinterpret_cast<u64>(param.inputPtr);
    dfxOpInfo.inputMemSize =
        param.inputSize == 0U ? SafeMultiplyForDfx(inputCount, GetDfxDataTypeSize(inputType)) : param.inputSize;
    dfxOpInfo.outputMemAddr = reinterpret_cast<u64>(param.outputPtr);
    dfxOpInfo.outputMemSize =
        param.outputSize == 0U ? SafeMultiplyForDfx(outputCount, GetDfxDataTypeSize(outputType)) : param.outputSize;
    const s32 sRet = strncpy_s(dfxOpInfo.algTag, sizeof(dfxOpInfo.algTag), param.algTag, sizeof(dfxOpInfo.algTag) - 1U);
    CHK_PRT_RET(
        sRet != EOK, HCCL_ERROR("[%s] copy algTag[%s] failed, ret[%d].", __func__, param.algTag, sRet), HCCL_E_MEMORY);
    HCCL_INFO(
        "[%s] commName[%s], algTag[%s], opType[%u], dataType[%u], outputType[%u], dataCount[%llu], "
        "mainControlThread[%#llx], notifyIdx[%u], input[%#llx, %llu], output[%#llx, %llu].",
        __func__, param.commName, dfxOpInfo.algTag, dfxOpInfo.opType, dfxOpInfo.dataType, dfxOpInfo.outputType,
        static_cast<unsigned long long>(dfxOpInfo.dataCount), static_cast<unsigned long long>(dfxOpInfo.cpuTsThread),
        dfxOpInfo.cpuWaitAicpuNotifyIdx, static_cast<unsigned long long>(dfxOpInfo.inputMemAddr),
        static_cast<unsigned long long>(dfxOpInfo.inputMemSize),
        static_cast<unsigned long long>(dfxOpInfo.outputMemAddr),
        static_cast<unsigned long long>(dfxOpInfo.outputMemSize));
    return HCCL_SUCCESS;
}

u32 ReadAicpuOrderDfxValue(u64 addr)
{
    if (addr == 0U) {
        return AICPU_ORDER_DFX_INVALID_VALUE;
    }
    return *reinterpret_cast<volatile const u32*>(addr);
}

u32 GetAicpuOrderDfxCommitCnt(const HcclMsgArea* msgArea, u32 pos)
{
    if (msgArea == nullptr || pos >= HCCL_MSG_CNT) {
        return AICPU_ORDER_DFX_INVALID_VALUE;
    }
    return static_cast<u32>(msgArea->commMsg.singleMsg.commitTurnCnt[pos].cnt);
}

u32 GetAicpuOrderDfxFinishedCnt(const HcclMsgArea* msgArea, u32 pos)
{
    if (msgArea == nullptr || pos >= HCCL_MSG_CNT) {
        return AICPU_ORDER_DFX_INVALID_VALUE;
    }
    return static_cast<u32>(msgArea->commMsg.singleMsg.finishedTurnCnt[pos].cnt);
}

void LogAicpuOrderDfxCounter(
    const char* stage, u32 groupIdx, const HcclMsgArea* msgArea, u32 msgPos, u32 repeatIdx, u32 turnIdx, u64 opParamKey,
    u64 waitAddr, u64 recordAddr, u64 turnNumsAddr, const ServerExecCtx* execCtx)
{
    if (LIKELY(!HcclCheckLogLevel(HCCL_LOG_DEBUG))) {
        return;
    }
    const u64 valueAddr = (turnNumsAddr == 0U) ? 0U : turnNumsAddr + static_cast<u64>(turnIdx) * sizeof(u32);
    const u32 resourceType =
        (execCtx == nullptr) ? AICPU_ORDER_DFX_INVALID_VALUE : static_cast<u32>(execCtx->resourceType);
    const u64 mainThread = (execCtx == nullptr) ? 0U : execCtx->mainThread;
    HCCL_DEBUG(
        "[AICPU_ORDER_DFX][Counter] stage[%s], group[%u], msgPos[%u], repeatIdx[%u], turnIdx[%u], "
        "opParamKey[%#llx], resourceType[%u], mainThread[%#llx], waitAddr[%#llx], waitVal[%u], "
        "commitTurnCnt[%u], recordAddr[%#llx], recordVal[%u], finishedTurnCnt[%u], valueAddr[%#llx], "
        "valueVal[%u], turnNumsAddr[%#llx].",
        stage, groupIdx, msgPos, repeatIdx, turnIdx, static_cast<unsigned long long>(opParamKey), resourceType,
        static_cast<unsigned long long>(mainThread), static_cast<unsigned long long>(waitAddr),
        ReadAicpuOrderDfxValue(waitAddr), GetAicpuOrderDfxCommitCnt(msgArea, msgPos),
        static_cast<unsigned long long>(recordAddr), ReadAicpuOrderDfxValue(recordAddr),
        GetAicpuOrderDfxFinishedCnt(msgArea, msgPos), static_cast<unsigned long long>(valueAddr),
        ReadAicpuOrderDfxValue(valueAddr), static_cast<unsigned long long>(turnNumsAddr));
}

void LogAicpuOrderDfxCounterWindow(const char* stage, u32 groupIdx, const HcclMsgArea* msgArea)
{
    if (LIKELY(!HcclCheckLogLevel(HCCL_LOG_DEBUG))) {
        return;
    }
    HCCL_DEBUG(
        "[AICPU_ORDER_DFX][Counter] stage[%s], group[%u], msgArea[%p], "
        "commitTurnCnt[0..7]=[%u,%u,%u,%u,%u,%u,%u,%u], "
        "finishedTurnCnt[0..7]=[%u,%u,%u,%u,%u,%u,%u,%u].",
        stage, groupIdx, msgArea, GetAicpuOrderDfxCommitCnt(msgArea, 0U), GetAicpuOrderDfxCommitCnt(msgArea, 1U),
        GetAicpuOrderDfxCommitCnt(msgArea, 2U), GetAicpuOrderDfxCommitCnt(msgArea, 3U),
        GetAicpuOrderDfxCommitCnt(msgArea, 4U), GetAicpuOrderDfxCommitCnt(msgArea, 5U),
        GetAicpuOrderDfxCommitCnt(msgArea, 6U), GetAicpuOrderDfxCommitCnt(msgArea, 7U),
        GetAicpuOrderDfxFinishedCnt(msgArea, 0U), GetAicpuOrderDfxFinishedCnt(msgArea, 1U),
        GetAicpuOrderDfxFinishedCnt(msgArea, 2U), GetAicpuOrderDfxFinishedCnt(msgArea, 3U),
        GetAicpuOrderDfxFinishedCnt(msgArea, 4U), GetAicpuOrderDfxFinishedCnt(msgArea, 5U),
        GetAicpuOrderDfxFinishedCnt(msgArea, 6U), GetAicpuOrderDfxFinishedCnt(msgArea, 7U));
}
} // namespace

HcclResult CommKfcAicpuServer::AddOpContext(const HcclApi::OpResCtx* ctx)
{
    CHK_PTR_NULL(ctx);
    CHK_PRT_RET(
        !IsValidHcclMsgRankSize(ctx->rankSize),
        HCCL_ERROR(
            "Group %u: invalid rank size %llu, valid range is [1, %u].", groupIdx_,
            static_cast<unsigned long long>(ctx->rankSize), HCCL_MAX_RANK_NUM_V2),
        HCCL_E_PARA);
    CHK_PRT_RET(
        msgArea_ != nullptr && reinterpret_cast<u64>(msgArea_) != ctx->workspace,
        HCCL_ERROR(
            "Group %u: message area addr should be %#llx, not %#llx.", groupIdx_,
            static_cast<unsigned long long>(reinterpret_cast<u64>(msgArea_)),
            static_cast<unsigned long long>(ctx->workspace)),
        HCCL_E_PARA);
    if (msgArea_ == nullptr) {
        msgArea_ = reinterpret_cast<HcclMsgArea*>(ctx->workspace);
        turnNumsAddr_ = reinterpret_cast<u64>(msgArea_ + 1);
        rankNum_ = static_cast<u32>(ctx->rankSize);
        std::iota(reinterpret_cast<u32*>(turnNumsAddr_), reinterpret_cast<u32*>(turnNumsAddr_) + UINT8_MAX + 1U, 0U);
        LogAicpuOrderDfxCounterWindow("AddOpContextInit", groupIdx_, msgArea_);
        KeepAlive();
    }

    for (u32 i = 0U; i < 8U; ++i) {
        const HcclApi::AlgInfo& algInfo = ctx->algInfo[i];
        const u64 opParamKey = algInfo.opParam;
        if (opParamKey == 0U) {
            continue;
        }
        if (MatchExecCtx(opParamKey) != nullptr) {
            HCCL_INFO("Group %u: opParamKey %#llx is already added.", groupIdx_, opParamKey);
            continue;
        }

        std::vector<uint8_t> baseOpParam{};
        std::string commName{};
        CHK_RET(LoadOpenOpParamData(opParamKey, ctx->opParamSize[i], commName, baseOpParam));
        CHK_PRT_RET(
            commName.empty(), HCCL_ERROR("Group %u: empty comm name for opParamKey %#llx.", groupIdx_, opParamKey),
            HCCL_E_PARA);
        CHK_PRT_RET(
            baseOpParam.size() < sizeof(mc2_ops_hccl::OpParam),
            HCCL_ERROR(
                "Group %u: base op param size %zu is smaller than OpParam size %zu for opParamKey %#llx.", groupIdx_,
                baseOpParam.size(), sizeof(mc2_ops_hccl::OpParam), opParamKey),
            HCCL_E_PARA);
        const auto* baseParam = reinterpret_cast<const mc2_ops_hccl::OpParam*>(baseOpParam.data());
        CHK_PTR_NULL(baseParam);

        mc2_open::OpenResCtxHolder resCtxHolder{};
        CHK_RET(mc2_open::AcquireOpenResCtx(opParamKey, *baseParam, resCtxHolder));
        CHK_PRT_RET(
            resCtxHolder == nullptr,
            HCCL_ERROR("Group %u: failed to acquire open resource ctx for opParamKey %#llx.", groupIdx_, opParamKey),
            HCCL_E_INTERNAL);

        ServerExecCtx execCtx{};
        execCtx.offset = algInfo.offset;
        execCtx.opParamKey = opParamKey;
        execCtx.commName = commName;
        execCtx.baseOpParam = std::move(baseOpParam);
        execCtx.resCtxHolder = std::move(resCtxHolder);

        bool isDevice950 = false;
        CHK_RET(IsDevice950(isDevice950));
        if (isDevice950) {
            CHK_PRT_RET(
                execCtx.resCtxHolder->threads.empty() || execCtx.resCtxHolder->threads[0] == 0U,
                HCCL_ERROR(
                    "Group %u: invalid open op resource ctx threads, thread num %zu (expected >= 1), mainThread %#llx "
                    "(expected non-zero), opParamKey %#llx.",
                    groupIdx_, execCtx.resCtxHolder->threads.size(),
                    static_cast<unsigned long long>(
                        execCtx.resCtxHolder->threads.empty() ? 0ULL : execCtx.resCtxHolder->threads[0]),
                    static_cast<unsigned long long>(opParamKey)),
                HCCL_E_PARA);
            execCtx.resourceType = ServerExecResourceType::NEXT_AICPU;
            execCtx.mainThread = execCtx.resCtxHolder->threads[0];
            if (execCtx.baseOpParam.size() >= sizeof(mc2_ops_hccl::OpParam)) {
                const void* baseOpParamBytes = static_cast<const void*>(execCtx.baseOpParam.data());
                const auto* param = static_cast<const mc2_ops_hccl::OpParam*>(baseOpParamBytes);
                execCtx.replayDomain = mc2_ops_hccl::BindMc2BinaryCacheDomain(param->hcclComm, execCtx.resCtxHolder);
            }
            HCCL_INFO(
                "[MC2_SQ_DIAG][ServerRes] group %u commName[%s] opParamKey[%#llx] threadNum[%zu] mainThread[%llu] "
                "unfoldThread[%llu].",
                groupIdx_, execCtx.commName.c_str(), static_cast<unsigned long long>(execCtx.opParamKey),
                execCtx.resCtxHolder->threads.size(), static_cast<unsigned long long>(execCtx.mainThread),
                static_cast<unsigned long long>(execCtx.resCtxHolder->unfoldThread));
        } else {
#ifdef MC2_SERVER_ONLY
            HCCL_ERROR(
                "Group %u: mc2_server does not support legacy resource for commName[%s], opParamKey %#llx.", groupIdx_,
                commName.c_str(), opParamKey);
            return HCCL_E_PARA;
#else
            hccl::HcclCommAicpu* commAicpu = FindCommAicpuByName(commName);
            CHK_PRT_RET(
                commAicpu == nullptr,
                HCCL_ERROR(
                    "Group %u: failed to find commAicpu for commName[%s], opParamKey %#llx.", groupIdx_,
                    commName.c_str(), opParamKey),
                HCCL_E_PARA);
            execCtx.commAicpu = commAicpu;
            execCtx.dispatcher = commAicpu->GetDispatcher();
            execCtx.mainStream = &commAicpu->GetMainStream();
#endif
        }
        execCtxList_.push_back(execCtx);
        HCCL_INFO(
            "Group %u: add exec ctx for opParamKey %#llx, commName[%s], resource type %u, "
            "mainThread %#llx, message area address %#llx.",
            groupIdx_, static_cast<unsigned long long>(opParamKey), commName.c_str(),
            static_cast<u32>(execCtx.resourceType), static_cast<unsigned long long>(execCtx.mainThread),
            static_cast<unsigned long long>(reinterpret_cast<u64>(msgArea_)));
        HCCL_INFO(
            "[AICPU_ORDER_DFX][HcommApi] AddExecCtx group[%u], opParamKey[%#llx], commName[%s], "
            "resourceType[%u], mainThread[%#llx], msgArea[%p], turnNumsAddr[%#llx].",
            groupIdx_, static_cast<unsigned long long>(opParamKey), commName.c_str(),
            static_cast<u32>(execCtx.resourceType), static_cast<unsigned long long>(execCtx.mainThread), msgArea_,
            static_cast<unsigned long long>(turnNumsAddr_));
    }

    CHK_PRT_RET(execCtxList_.empty(), HCCL_ERROR("Group %u: no exec ctx is added.", groupIdx_), HCCL_E_PARA);
    syncExecCtx_ = &execCtxList_.front();
    return HCCL_SUCCESS;
}

bool IsSupportedOp(HcclCMDType opType)
{
    return std::find(SUPPORT_OP_LIST.begin(), SUPPORT_OP_LIST.end(), opType) != SUPPORT_OP_LIST.end();
}

const ServerExecCtx* CommKfcAicpuServer::MatchExecCtx(u64 opParamKey) const
{
    for (const auto& execCtx : execCtxList_) {
        if (execCtx.opParamKey == opParamKey) {
            return &execCtx;
        }
    }
    return nullptr;
}

// 空闲轮询层读点：本组 execCtx 通信域去重后逐一探测，READY 路径无日志。
HcclResult CommKfcAicpuServer::CheckSuspending(u32 msgPos, u32 repeatIdx) const
{
    for (size_t i = 0U; i < execCtxList_.size(); ++i) {
        bool duplicated = false;
        for (size_t j = 0U; j < i; ++j) {
            if (execCtxList_[j].commName == execCtxList_[i].commName) {
                duplicated = true;
                break;
            }
        }
        if (duplicated) {
            continue;
        }
        CHK_RET(CheckCommunicatorSuspending(execCtxList_[i].commName, "PollLoop", groupIdx_, msgPos, repeatIdx));
    }
    return HCCL_SUCCESS;
}

void CommKfcAicpuServer::PoisonCommitTurnCountersOnSuspend()
{
    if (msgArea_ == nullptr) {
        HCCL_WARNING("[MC2_SUSPEND_POISON_COMMIT] group %u skipped: message area is null.", groupIdx_);
        return;
    }
    for (u32 i = 0U; i < HCCL_MSG_CNT; ++i) {
        msgArea_->commMsg.singleMsg.commitTurnCnt[i].cnt = 0xFFU;
    }
#ifdef __aarch64__
    __asm__ __volatile__("dsb st" : : : "memory");
#endif
    HCCL_RUN_INFO("[MC2_SUSPEND_POISON_COMMIT] group %u set all commitTurnCnt[%u] to 0xFF.", groupIdx_, HCCL_MSG_CNT);
}

HcclResult CommKfcAicpuServer::LaunchOpenCcoreWait(
    const ServerExecCtx& execCtx, u64 waitAddr, u32 turnNum, u64 turnNumsAddr, bool isLast)
{
    const u64 valueAddr = turnNumsAddr + static_cast<u64>(turnNum) * sizeof(u32);
    HCCL_INFO(
        "[MC2_OPEN_DIAG][CcoreWaitBegin] group %u, commName[%s], opParamKey %#llx, resourceType %u, "
        "turnNum %u, waitAddr %#llx, valueAddr %#llx, turnNumsAddr %#llx, isLast %u, mainThread %#llx, "
        "mainStream %p, dispatcher %p.",
        groupIdx_, execCtx.commName.c_str(), static_cast<unsigned long long>(execCtx.opParamKey),
        static_cast<u32>(execCtx.resourceType), turnNum, static_cast<unsigned long long>(waitAddr),
        static_cast<unsigned long long>(valueAddr), static_cast<unsigned long long>(turnNumsAddr),
        static_cast<u32>(isLast), static_cast<unsigned long long>(execCtx.mainThread), execCtx.mainStream,
        execCtx.dispatcher);
    if (execCtx.resourceType == ServerExecResourceType::NEXT_AICPU) {
        HCCL_INFO(
            "[AICPU_ORDER_DFX][Ccore] WaitNext group[%u], commName[%s], opParamKey[%#llx], mainThread[%#llx], "
            "waitAddr[%#llx], waitVal[%u], valueAddr[%#llx], valueVal[%u], turnNum[%u], isLast[%u].",
            groupIdx_, execCtx.commName.c_str(), static_cast<unsigned long long>(execCtx.opParamKey),
            static_cast<unsigned long long>(execCtx.mainThread), static_cast<unsigned long long>(waitAddr),
            ReadAicpuOrderDfxValue(waitAddr), static_cast<unsigned long long>(valueAddr),
            ReadAicpuOrderDfxValue(valueAddr), turnNum, static_cast<u32>(isLast));
        CHK_RET(static_cast<HcclResult>(
            asccomm_addr_notify_wait_on_thread(execCtx.mainThread, waitAddr, valueAddr, static_cast<uint8_t>(isLast))));
        HCCL_INFO(
            "[AICPU_ORDER_DFX][Ccore] WaitNextDone group[%u], commName[%s], opParamKey[%#llx], mainThread[%#llx], "
            "waitAddr[%#llx], waitVal[%u], valueAddr[%#llx], valueVal[%u], turnNum[%u].",
            groupIdx_, execCtx.commName.c_str(), static_cast<unsigned long long>(execCtx.opParamKey),
            static_cast<unsigned long long>(execCtx.mainThread), static_cast<unsigned long long>(waitAddr),
            ReadAicpuOrderDfxValue(waitAddr), static_cast<unsigned long long>(valueAddr),
            ReadAicpuOrderDfxValue(valueAddr), turnNum);
        return HCCL_SUCCESS;
    }

    HCCL_ERROR("Group %u: mc2_server does not support legacy CCore wait.", groupIdx_);
    return HCCL_E_INTERNAL;
}

HcclResult CommKfcAicpuServer::LaunchOpenCcorePost(
    const ServerExecCtx& execCtx, u64 recordAddr, u32 turnNum, u64 turnNumsAddr)
{
    const u64 valueAddr = turnNumsAddr + static_cast<u64>(turnNum) * sizeof(u32);
    HCCL_INFO(
        "[MC2_OPEN_DIAG][CcorePostBegin] group %u, commName[%s], opParamKey %#llx, resourceType %u, "
        "turnNum %u, recordAddr %#llx, valueAddr %#llx, turnNumsAddr %#llx, mainThread %#llx, "
        "mainStream %p, dispatcher %p.",
        groupIdx_, execCtx.commName.c_str(), static_cast<unsigned long long>(execCtx.opParamKey),
        static_cast<u32>(execCtx.resourceType), turnNum, static_cast<unsigned long long>(recordAddr),
        static_cast<unsigned long long>(valueAddr), static_cast<unsigned long long>(turnNumsAddr),
        static_cast<unsigned long long>(execCtx.mainThread), execCtx.mainStream, execCtx.dispatcher);
    if (execCtx.resourceType == ServerExecResourceType::NEXT_AICPU) {
        HCCL_INFO(
            "[AICPU_ORDER_DFX][Ccore] PostNext group[%u], commName[%s], opParamKey[%#llx], mainThread[%#llx], "
            "recordAddr[%#llx], recordVal[%u], valueAddr[%#llx], valueVal[%u], turnNum[%u].",
            groupIdx_, execCtx.commName.c_str(), static_cast<unsigned long long>(execCtx.opParamKey),
            static_cast<unsigned long long>(execCtx.mainThread), static_cast<unsigned long long>(recordAddr),
            ReadAicpuOrderDfxValue(recordAddr), static_cast<unsigned long long>(valueAddr),
            ReadAicpuOrderDfxValue(valueAddr), turnNum);
        CHK_RET(
            static_cast<HcclResult>(asccomm_addr_notify_record_on_thread(execCtx.mainThread, recordAddr, valueAddr)));
        HCCL_INFO(
            "[AICPU_ORDER_DFX][Ccore] PostNextDone group[%u], commName[%s], opParamKey[%#llx], mainThread[%#llx], "
            "recordAddr[%#llx], recordVal[%u], valueAddr[%#llx], valueVal[%u], turnNum[%u].",
            groupIdx_, execCtx.commName.c_str(), static_cast<unsigned long long>(execCtx.opParamKey),
            static_cast<unsigned long long>(execCtx.mainThread), static_cast<unsigned long long>(recordAddr),
            ReadAicpuOrderDfxValue(recordAddr), static_cast<unsigned long long>(valueAddr),
            ReadAicpuOrderDfxValue(valueAddr), turnNum);
        return HCCL_SUCCESS;
    }

    HCCL_ERROR("Group %u: mc2_server does not support legacy CCore post.", groupIdx_);
    return HCCL_E_INTERNAL;
}

HcclResult CommKfcAicpuServer::FormatOpParamFromMsg(
    const HcclMsg& msg, HcclMsgExt& extMsg, const ServerExecCtx& execCtx, u32 repeatIdx, std::vector<uint8_t>& opParam)
{
    void* stream = nullptr;
    if (execCtx.resourceType == ServerExecResourceType::LEGACY) {
        CHK_PTR_NULL(execCtx.mainStream);
        stream = execCtx.mainStream->ptr();
    } else {
        CHK_PRT_RET(
            execCtx.baseOpParam.size() < sizeof(mc2_ops_hccl::OpParam),
            HCCL_ERROR(
                "Base op param size %zu is smaller than OpParam size %zu.", execCtx.baseOpParam.size(),
                sizeof(mc2_ops_hccl::OpParam)),
            HCCL_E_PARA);
        const auto* baseParam = reinterpret_cast<const mc2_ops_hccl::OpParam*>(execCtx.baseOpParam.data());
        CHK_PTR_NULL(baseParam);
        stream = baseParam->stream;
    }
    return FormatOpenOpParamDataFromMsg(execCtx.baseOpParam, msg, extMsg, rankNum_, repeatIdx, stream, opParam);
}

HcclResult CommKfcAicpuServer::LaunchOpenAicpuKernelServer(
    std::vector<uint8_t>& opParam, const mc2_ops_hccl::AlgResourceCtxSerializable& resCtx)
{
    LogOpenOpParamBrief("KernelServerBegin", opParam);
    HcclResult ret = LaunchOpenOpParamData(opParam, resCtx);
    HCCL_INFO("[MC2_OPEN_DIAG][KernelServerEnd] ret %u, opParamSize %zu.", ret, opParam.size());
    return ret;
}

HcclResult CommKfcAicpuServer::Orchestrate(const HcclMsg& msg, HcclMsgExt& extMsg, u32 msgPos)
{
    KeepAlive();
    CHK_PTR_NULL(msgArea_);
    const HcclCMDType opType = static_cast<HcclCMDType>(msg.commType.prepareType);
    CHK_PRT_RET(
        !IsSupportedOp(opType),
        HCCL_ERROR(
            "Unsupported comm type %u, supported types are [%s].", static_cast<u32>(opType),
            SupportedOpsString().c_str()),
        HCCL_E_PARA);

    const u64 opParamKey = msg.addMsg.v1Msg.ccOpTilingData;
    const ServerExecCtx* execCtx = MatchExecCtx(opParamKey);
    CHK_PRT_RET(
        execCtx == nullptr, HCCL_ERROR("Group %u: exec ctx %#llx is not added by host.", groupIdx_, opParamKey),
        HCCL_E_PARA);
    CHK_PRT_RET(
        execCtx->resCtxHolder == nullptr,
        HCCL_ERROR("Group %u: open resource ctx is not cached for opParamKey %#llx.", groupIdx_, opParamKey),
        HCCL_E_INTERNAL);

    const HcclHandle handle = msg.addMsg.v1Msg.selfHandleID;
    CHK_PRT_RET(
        handle < 0, HCCL_ERROR("Group %u: invalid handle id %d, expected >= 0.", groupIdx_, handle), HCCL_E_INTERNAL);
    const u32 repeatCnt = static_cast<u32>(msg.addMsg.v1Msg.repeatCnt);
    const u64 waitAddr = reinterpret_cast<u64>(&(msgArea_->commMsg.singleMsg.commitTurnCnt[msgPos].cnt));
    const u64 recordAddr = reinterpret_cast<u64>(&(msgArea_->commMsg.singleMsg.finishedTurnCnt[msgPos].cnt));
    HCCL_INFO(
        "[MC2_OPEN_DIAG][ServerMsg] msgPos %u, handle %d, seqNum %u, repeatCnt %u, opParamKey %#llx, "
        "msgOpType %u, msgReduceType %u, sendBuffer %#llx, recvBuffer %#llx, dataCnt %llu, "
        "dataType %u, strideCount %llu, waitAddr %#llx, recordAddr %#llx, resourceType %u.",
        msgPos, handle, msg.addMsg.v1Msg.seqNum, repeatCnt, static_cast<unsigned long long>(opParamKey),
        static_cast<u32>(opType), static_cast<u32>(msg.opType), static_cast<unsigned long long>(msg.sendBuffer),
        static_cast<unsigned long long>(msg.recvBuffer), static_cast<unsigned long long>(msg.dataCnt),
        static_cast<u32>(msg.addMsg.v1Msg.hcclDataType), static_cast<unsigned long long>(msg.strideCount),
        static_cast<unsigned long long>(waitAddr), static_cast<unsigned long long>(recordAddr),
        static_cast<u32>(execCtx->resourceType));
    LogAicpuOrderDfxCounterWindow("ServerMsg", groupIdx_, msgArea_);
    LogAicpuOrderDfxCounter(
        "ServerMsg", groupIdx_, msgArea_, msgPos, 0U, 0U, opParamKey, waitAddr, recordAddr, turnNumsAddr_, execCtx);

    bool commAcquired = false;
    std::string acquiredCommName{};
    bool dfxRegistered = false;
    HcclResult executionRet = HCCL_SUCCESS;
    HcclResult profilingRet = HCCL_SUCCESS;
    mc2_ops_hccl::Mc2BinaryCacheResourceScope resourceScope(execCtx->resCtxHolder, execCtx->replayDomain, true);
    std::vector<uint8_t> runParam{};
    for (u32 i = 0U; i < repeatCnt; ++i) {
        const u32 turnIdx = i + 1U;
        UpdateProgress("LoopBegin", msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr);
        LogAicpuOrderDfxCounter(
            "LoopBegin", groupIdx_, msgArea_, msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr, turnNumsAddr_,
            execCtx);
        HCCL_DEBUG(
            "[MC2_OPEN_DIAG][LoopBegin] group %u, msgPos %u, repeatIdx %u, turnIdx %u, repeatCnt %u, "
            "opParamKey %#llx, resourceType %u.",
            groupIdx_, msgPos, i, turnIdx, repeatCnt, static_cast<unsigned long long>(opParamKey),
            static_cast<u32>(execCtx->resourceType));

        UpdateProgress("BeforeFormat", msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr);
        LogAicpuOrderDfxCounter(
            "BeforeFormat", groupIdx_, msgArea_, msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr, turnNumsAddr_,
            execCtx);
        HcclResult ret = FormatOpParamFromMsg(msg, extMsg, *execCtx, i, runParam);
        if (ret == HCCL_SUCCESS) {
            Mc2ServerStageTiming::Parsed();
        }
        UpdateProgress("AfterFormat", msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr);
        LogAicpuOrderDfxCounter(
            "AfterFormat", groupIdx_, msgArea_, msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr, turnNumsAddr_,
            execCtx);
        HCCL_DEBUG(
            "[MC2_OPEN_DIAG][LoopAfterFormat] group %u, msgPos %u, repeatIdx %u, ret %u, runParamSize %zu.", groupIdx_,
            msgPos, i, ret, runParam.size());
        if (ret != HCCL_SUCCESS) {
            executionRet = ret;
            break;
        }

        if (i == 0U && execCtx->resourceType == ServerExecResourceType::NEXT_AICPU) {
            if (runParam.size() < sizeof(mc2_ops_hccl::OpParam)) {
                HCCL_ERROR(
                    "Group %u: run op param size %zu is smaller than OpParam size %zu for DFX registration.", groupIdx_,
                    runParam.size(), sizeof(mc2_ops_hccl::OpParam));
                executionRet = HCCL_E_PARA;
                break;
            }
            const auto* dfxParam = reinterpret_cast<const mc2_ops_hccl::OpParam*>(runParam.data());
            HcclDfxOpInfo dfxOpInfo{};
            ret = BuildOpenDfxOpInfo(*dfxParam, msg, extMsg, rankNum_, repeatCnt, execCtx->mainThread, dfxOpInfo);
            if (ret == HCCL_SUCCESS) {
                acquiredCommName = dfxParam->commName;
                ret = static_cast<HcclResult>(HcommAcquireComm(acquiredCommName.c_str()));
                commAcquired = (ret == HCCL_SUCCESS);
            }
            if (ret == HCCL_SUCCESS) {
                const char* profName = nullptr;
                switch (dfxParam->opType) {
                    case HCCL_CMD_ALLGATHER:
                        profName = "OpType::ALLGATHER";
                        break;
                    case HCCL_CMD_ALLREDUCE:
                        profName = "OpType::ALLREDUCE";
                        break;
                    case HCCL_CMD_REDUCE_SCATTER:
                        profName = "OpType::REDUCESCATTER";
                        break;
                    case HCCL_CMD_ALLTOALL:
                        profName = "OpType::ALLTOALL";
                        break;
                    case HCCL_CMD_ALLTOALLV:
                        profName = "OpType::ALLTOALLV";
                        break;
                    default:
                        break;
                }
                if (profName == nullptr || !execCtx->resCtxHolder) {
                    ret = HCCL_E_NOT_SUPPORT;
                } else {
                    const auto& resources = *execCtx->resCtxHolder;
                    AsccommProfOp desc{
                        sizeof(AsccommProfOp),
                        resources.topoInfo.userRank,
                        resources.topoInfo.userRankSize,
                        dfxOpInfo.dataType,
                        0,
                        dfxOpInfo.dataCount,
                        dfxParam->commName,
                        profName,
                        dfxParam->algName};
                    const int profRet = asccomm_prof_begin(&desc);
                    ret = profRet == 0 ? HCCL_SUCCESS : HCCL_E_INTERNAL;
                    if (profRet == 0) {
                        dfxRegistered = true;
                        for (const auto& level : resources.channels) {
                            for (const auto& channel : level) {
                                if (channel.isValid &&
                                    asccomm_prof_bind_channel(channel.handle, channel.remoteRank) != 0) {
                                    ret = HCCL_E_INTERNAL;
                                }
                            }
                        }
                    }
                }
            }
            if (ret != HCCL_SUCCESS) {
                HCCL_ERROR(
                    "Group %u: failed to register DFX context for commName[%s], opParamKey %#llx, ret[%d].", groupIdx_,
                    execCtx->commName.c_str(), static_cast<unsigned long long>(opParamKey), ret);
                executionRet = ret;
                break;
            }
            dfxRegistered = true;
        }

        UpdateProgress("BeforeWait", msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr);
        LogAicpuOrderDfxCounter(
            "BeforeWait", groupIdx_, msgArea_, msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr, turnNumsAddr_,
            execCtx);
        HCCL_DEBUG(
            "[MC2_OPEN_DIAG][LoopBeforeWait] group %u, msgPos %u, repeatIdx %u, turnIdx %u.", groupIdx_, msgPos, i,
            turnIdx);
        ret = LaunchOpenCcoreWait(*execCtx, waitAddr, turnIdx, turnNumsAddr_, turnIdx == repeatCnt);
        UpdateProgress("AfterWait", msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr);
        LogAicpuOrderDfxCounter(
            "AfterWait", groupIdx_, msgArea_, msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr, turnNumsAddr_,
            execCtx);
        HCCL_DEBUG(
            "[MC2_OPEN_DIAG][LoopAfterWait] group %u, msgPos %u, repeatIdx %u, turnIdx %u, ret %u.", groupIdx_, msgPos,
            i, turnIdx, ret);
        if (ret != HCCL_SUCCESS) {
            executionRet = ret;
            break;
        }

        UpdateProgress("BeforeKernel", msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr);
        LogAicpuOrderDfxCounter(
            "BeforeKernel", groupIdx_, msgArea_, msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr, turnNumsAddr_,
            execCtx);
        HCCL_DEBUG(
            "[MC2_OPEN_DIAG][LoopBeforeKernel] group %u, msgPos %u, repeatIdx %u, turnIdx %u.", groupIdx_, msgPos, i,
            turnIdx);
        {
            ret = LaunchOpenAicpuKernelServer(runParam, *execCtx->resCtxHolder);
        }
        UpdateProgress("AfterKernel", msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr);
        LogAicpuOrderDfxCounter(
            "AfterKernel", groupIdx_, msgArea_, msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr, turnNumsAddr_,
            execCtx);
        HCCL_DEBUG(
            "[MC2_OPEN_DIAG][LoopAfterKernel] group %u, msgPos %u, repeatIdx %u, turnIdx %u, ret %u.", groupIdx_,
            msgPos, i, turnIdx, ret);
        if (ret != HCCL_SUCCESS) {
            executionRet = ret;
            break;
        }

        UpdateProgress("BeforePost", msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr);
        LogAicpuOrderDfxCounter(
            "BeforePost", groupIdx_, msgArea_, msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr, turnNumsAddr_,
            execCtx);
        HCCL_DEBUG(
            "[MC2_OPEN_DIAG][LoopBeforePost] group %u, msgPos %u, repeatIdx %u, turnIdx %u.", groupIdx_, msgPos, i,
            turnIdx);
        ret = LaunchOpenCcorePost(*execCtx, recordAddr, turnIdx, turnNumsAddr_);
        Mc2ServerStageTiming::Submitted(static_cast<int>(ret));
        UpdateProgress("AfterPost", msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr);
        LogAicpuOrderDfxCounter(
            "AfterPost", groupIdx_, msgArea_, msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr, turnNumsAddr_,
            execCtx);
        HCCL_DEBUG(
            "[MC2_OPEN_DIAG][LoopAfterPost] group %u, msgPos %u, repeatIdx %u, turnIdx %u, ret %u.", groupIdx_, msgPos,
            i, turnIdx, ret);
        if (ret != HCCL_SUCCESS) {
            executionRet = ret;
            break;
        }

        UpdateProgress("LoopEnd", msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr);
        LogAicpuOrderDfxCounter(
            "LoopEnd", groupIdx_, msgArea_, msgPos, i, turnIdx, opParamKey, waitAddr, recordAddr, turnNumsAddr_,
            execCtx);
        HCCL_DEBUG(
            "[MC2_OPEN_DIAG][LoopEnd] group %u, msgPos %u, repeatIdx %u, turnIdx %u.", groupIdx_, msgPos, i, turnIdx);
    }

    if (dfxRegistered) {
        HcclResult ret = asccomm_prof_end(static_cast<int>(executionRet)) == 0 ? HCCL_SUCCESS : HCCL_E_INTERNAL;
        if (ret != HCCL_SUCCESS) {
            HCCL_ERROR(
                "Group %u: failed to report DFX tasks for commName[%s], opParamKey %#llx, ret[%d].", groupIdx_,
                execCtx->commName.c_str(), static_cast<unsigned long long>(opParamKey), ret);
            if (profilingRet == HCCL_SUCCESS) {
                profilingRet = ret;
            }
        }
    }

    HcclResult releaseRet = HCCL_SUCCESS;
    if (commAcquired) {
        releaseRet = static_cast<HcclResult>(HcommReleaseComm(acquiredCommName.c_str()));
        if (releaseRet != HCCL_SUCCESS) {
            HCCL_ERROR(
                "Group %u: failed to release comm context for commName[%s], opParamKey %#llx, ret[%d].", groupIdx_,
                acquiredCommName.c_str(), static_cast<unsigned long long>(opParamKey), releaseRet);
        }
    }
    if (executionRet != HCCL_SUCCESS) {
        return executionRet;
    }
    CHK_RET(profilingRet);
    CHK_RET(releaseRet);
    SetMsgPosByHandle(handle, msgPos);
    SetRepeatByHandle(handle, repeatCnt);

    if (!g_mc2SuccessDumpDone.load(std::memory_order_relaxed)) {
        HCCL_INFO(
            "[SuccessDumpDiag] fuse[%d] weak[%d] ctx[%d] type[%u] threads[%zu] turnIdx[%u].",
            g_mc2SuccessDumpDone.load(std::memory_order_relaxed), asccomm_diag_dump_sq != nullptr,
            syncExecCtx_ != nullptr,
            (syncExecCtx_ != nullptr) ? static_cast<u32>(syncExecCtx_->resourceType) : AICPU_ORDER_DFX_INVALID_VALUE,
            (syncExecCtx_ != nullptr && syncExecCtx_->resCtxHolder != nullptr) ?
                syncExecCtx_->resCtxHolder->threads.size() :
                0U,
            repeatCnt);
        if (asccomm_diag_dump_sq != nullptr && syncExecCtx_ != nullptr &&
            syncExecCtx_->resourceType == ServerExecResourceType::NEXT_AICPU && syncExecCtx_->resCtxHolder != nullptr &&
            !syncExecCtx_->resCtxHolder->threads.empty()) {
            HCCL_INFO("[MC2_SQ_DIAG][SuccessDump] group %u turnIdx %u pid-side[Orchestrate].", groupIdx_, repeatCnt);
            const auto& threads = syncExecCtx_->resCtxHolder->threads;
            (void)asccomm_diag_dump_sq(threads[0]);
        }
        // 熔断置位在条件外：一次即永久
        g_mc2SuccessDumpDone.store(true, std::memory_order_relaxed);
    }
    return HCCL_SUCCESS;
}

HcclResult CommKfcAicpuServer::Finalize(u32 msgPos)
{
    KeepAlive();
    if (msgArea_ != nullptr && msgPos < HCCL_MSG_CNT) {
        const u64 waitAddr = reinterpret_cast<u64>(&(msgArea_->commMsg.singleMsg.commitTurnCnt[msgPos].cnt));
        const u64 recordAddr = reinterpret_cast<u64>(&(msgArea_->commMsg.singleMsg.finishedTurnCnt[msgPos].cnt));
        LogAicpuOrderDfxCounter(
            "Finalize", groupIdx_, msgArea_, msgPos, 0U, 0U, 0U, waitAddr, recordAddr, turnNumsAddr_, syncExecCtx_);
    }
    return HCCL_SUCCESS;
}

HcclResult CommKfcAicpuServer::IsAllTaskFinished(u32 msgPos, bool& isFinish)
{
    CHK_PTR_NULL(msgArea_);

    isFinish = false;
    if (syncExecCtx_ != nullptr && syncExecCtx_->resourceType == ServerExecResourceType::NEXT_AICPU) {
        const u64 waitAddr = reinterpret_cast<u64>(&(msgArea_->commMsg.singleMsg.commitTurnCnt[msgPos].cnt));
        const u64 recordAddr = reinterpret_cast<u64>(&(msgArea_->commMsg.singleMsg.finishedTurnCnt[msgPos].cnt));
        LogAicpuOrderDfxCounter(
            "IsAllTaskFinishedBeforeSet", groupIdx_, msgArea_, msgPos, 0U, 0U, 0U, waitAddr, recordAddr, turnNumsAddr_,
            syncExecCtx_);
        msgArea_->commMsg.singleMsg.finishedTurnCnt[msgPos].cnt = FINALIZE_FINISH_CNT;
#ifdef __aarch64__
        __asm__ __volatile__("dsb st" : : : "memory");
#endif
        isFinish = true;
        LogAicpuOrderDfxCounter(
            "IsAllTaskFinishedAfterSet", groupIdx_, msgArea_, msgPos, 0U, 0U, 0U, waitAddr, recordAddr, turnNumsAddr_,
            syncExecCtx_);
        HCCL_INFO("Group %u: next aicpu tasks are treated as finished at message pos %u.", groupIdx_, msgPos);
        return HCCL_SUCCESS;
    }

#ifdef MC2_SERVER_ONLY
    HCCL_ERROR("Group %u: mc2_server does not support legacy task finish check.", groupIdx_);
    return HCCL_E_INTERNAL;
#else
    // opHandles_能保证不为空，同一个通信域检查任何一个ophandle即可
    CHK_PRT_RET(ctxToOpHandle_.empty(), HCCL_ERROR("Group %u: legacy op handle is empty.", groupIdx_), HCCL_E_INTERNAL);
    void* firstHandle = ctxToOpHandle_.begin()->second;
    if (HcclCheckFinishByStream(firstHandle) != HCCL_SUCCESS) {
        return HCCL_SUCCESS;
    }

    HcclTaskStatus status = HcclTaskStatus::HCCL_NORMAL_STATUS;
    const HcclResult taskStatusRet = HcclGetTaskStatus(firstHandle, &status);
    if (taskStatusRet != HCCL_SUCCESS || status != HcclTaskStatus::HCCL_NORMAL_STATUS) {
        HCCL_ERROR(
            "Group %u: abnormal task status %u, expected %u, getRet[%d].", groupIdx_, static_cast<u32>(status),
            static_cast<u32>(HcclTaskStatus::HCCL_NORMAL_STATUS), static_cast<int>(taskStatusRet));
        return HCCL_E_INTERNAL;
    }

    msgArea_->commMsg.singleMsg.finishedTurnCnt[msgPos].cnt = FINALIZE_FINISH_CNT;
#ifdef __aarch64__
    __asm__ __volatile__("dsb st" : : : "memory");
#endif
    isFinish = true;
    {
        const u64 waitAddr = reinterpret_cast<u64>(&(msgArea_->commMsg.singleMsg.commitTurnCnt[msgPos].cnt));
        const u64 recordAddr = reinterpret_cast<u64>(&(msgArea_->commMsg.singleMsg.finishedTurnCnt[msgPos].cnt));
        LogAicpuOrderDfxCounter(
            "IsAllTaskFinishedLegacyAfterSet", groupIdx_, msgArea_, msgPos, 0U, 0U, 0U, waitAddr, recordAddr,
            turnNumsAddr_, syncExecCtx_);
    }
    HCCL_INFO("Group %u: all tasks are finished at message pos %u.", groupIdx_, msgPos);
    for (auto it : ctxToOpHandle_) {
        CHK_RET(HcclReleaseComm(it.second));
        HCCL_DEBUG(
            "Group %u: Op handle %#llx is released, HCCL context %#llx.", groupIdx_,
            static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(it.second)),
            static_cast<unsigned long long>(it.first));
    }
    return HCCL_SUCCESS;
#endif
}

HcclResult CommKfcAicpuServer::InterGroupSync(const CommKfcAicpuServer& otherServer, HcclHandle handle)
{
    KeepAlive();
    u32 msgPos, repeat;
    HcclResult ret = otherServer.GetServerInfoForSync(handle, msgPos, repeat);
    if (ret != HCCL_SUCCESS) {
        HCCL_INFO("Group %u: group sync info is not obtained, return code %u.", groupIdx_, ret);
        return ret;
    }
    CHK_PRT_RET(
        msgPos >= HCCL_MSG_CNT,
        HCCL_ERROR("Group %u: invalid message index %u, expected range is [0, %u).", groupIdx_, msgPos, HCCL_MSG_CNT),
        HCCL_E_PARA);

    HcclMsgArea* msgArea = otherServer.GetMsgAreaAddr();
    CHK_PTR_NULL(msgArea);
    const u64 waitAddr = reinterpret_cast<u64>(&(msgArea->commMsg.singleMsg.finishedTurnCnt[msgPos].cnt));
    HCCL_INFO(
        "Group %u: group sync for handle %d: message index %u, finish count %u.", groupIdx_, handle, msgPos, repeat);
    CHK_PTR_NULL(syncExecCtx_);
    if (syncExecCtx_->resourceType == ServerExecResourceType::NEXT_AICPU) {
        return LaunchOpenCcoreWait(*syncExecCtx_, waitAddr, repeat, turnNumsAddr_, false);
    }
#ifdef MC2_SERVER_ONLY
    HCCL_ERROR("Group %u: mc2_server does not support legacy inter-group sync.", groupIdx_);
    return HCCL_E_INTERNAL;
#else
    CHK_PRT_RET(ctxToOpHandle_.empty(), HCCL_ERROR("Group %u: legacy op handle is empty.", groupIdx_), HCCL_E_INTERNAL);
    return HcclLaunchCcoreWait(ctxToOpHandle_.begin()->second, waitAddr, repeat, turnNumsAddr_, false);
#endif
}

HcclResult CommKfcAicpuServer::CheckTimeOut(u32 msgPos)
{
    if (!IsTimeout()) {
        return HCCL_SUCCESS;
    }
    const bool error = (timeout_ >= TIMEOUT_ERROR_THRESHOLD);
    DumpTimeoutDfx(msgPos, error);
    HcclResult ret;
    if (error) {
        HCCL_ERROR("Group %u: timeout %u seconds at message pos %u.", groupIdx_, timeout_, msgPos);
        ret = HCCL_E_TIMEOUT;
    } else {
        HCCL_RUN_INFO("Group %u: timeout %u seconds at message pos %u.", groupIdx_, timeout_, msgPos);
        ret = HCCL_E_AGAIN;
    }
    timeout_ *= 2U;
    return ret;
}

void CommKfcAicpuServer::UpdateProgress(
    const char* stage, u32 msgPos, u32 repeatIdx, u32 turnIdx, u64 opParamKey, u64 waitAddr, u64 recordAddr)
{
    lastProgress_.stage = stage;
    lastProgress_.msgPos = msgPos;
    lastProgress_.repeatIdx = repeatIdx;
    lastProgress_.turnIdx = turnIdx;
    lastProgress_.opParamKey = opParamKey;
    lastProgress_.waitAddr = waitAddr;
    lastProgress_.recordAddr = recordAddr;
}

void CommKfcAicpuServer::AbortCurrentMessage(HcclHandle handle, u32 msgPos, u32 repeatIdx, const char* stage)
{
    // 纯诊断日志：句柄映射在消息成功结束时才注册，中止处无状态可清理。
    HCCL_ERROR(
        "[MC2_MESSAGE_ABORTED] group %u, msgPos %u, handle %d, repeatIdx %u, stage[%s], opParamKey %#llx.", groupIdx_,
        msgPos, handle, repeatIdx, stage == nullptr ? "UNKNOWN" : stage,
        static_cast<unsigned long long>(lastProgress_.opParamKey));
}

void CommKfcAicpuServer::DumpTimeoutDfx(u32 msgPos, bool isHardTimeout) const
{
    const u32 commitCnt = (msgArea_ != nullptr && msgPos < HCCL_MSG_CNT) ?
                              msgArea_->commMsg.singleMsg.commitTurnCnt[msgPos].cnt :
                              INVALID_UINT;
    const u32 finishedCnt = (msgArea_ != nullptr && msgPos < HCCL_MSG_CNT) ?
                                msgArea_->commMsg.singleMsg.finishedTurnCnt[msgPos].cnt :
                                INVALID_UINT;
    MC2_TIMEOUT_LOG(
        isHardTimeout,
        "[MC2_OPEN_TIMEOUT][Summary] group %u, msgPos %u, timeout %llu seconds, threshold %llu seconds, "
        "rankNum %u, msgArea %p, turnNumsAddr %#llx, commitCnt %u, finishedCnt %u.",
        groupIdx_, msgPos, static_cast<unsigned long long>(timeout_),
        static_cast<unsigned long long>(TIMEOUT_ERROR_THRESHOLD), rankNum_, msgArea_,
        static_cast<unsigned long long>(turnNumsAddr_), commitCnt, finishedCnt);
    MC2_TIMEOUT_LOG(
        isHardTimeout,
        "[MC2_OPEN_TIMEOUT][Progress] group %u, stage[%s], progressMsgPos %u, repeatIdx %u, turnIdx %u, "
        "opParamKey %#llx, waitAddr %#llx, recordAddr %#llx.",
        groupIdx_, lastProgress_.stage, lastProgress_.msgPos, lastProgress_.repeatIdx, lastProgress_.turnIdx,
        static_cast<unsigned long long>(lastProgress_.opParamKey),
        static_cast<unsigned long long>(lastProgress_.waitAddr),
        static_cast<unsigned long long>(lastProgress_.recordAddr));

    for (const auto& execCtx : execCtxList_) {
        MC2_TIMEOUT_LOG(
            isHardTimeout,
            "[MC2_OPEN_TIMEOUT][ExecCtx] group %u, commName[%s], opParamKey %#llx, resourceType %u, "
            "mainThread %#llx, mainStream %p, dispatcher %p.",
            groupIdx_, execCtx.commName.c_str(), static_cast<unsigned long long>(execCtx.opParamKey),
            static_cast<u32>(execCtx.resourceType), static_cast<unsigned long long>(execCtx.mainThread),
            execCtx.mainStream, execCtx.dispatcher);

        const ThreadEntity* threadEntity =
            reinterpret_cast<const ThreadEntity*>(static_cast<uintptr_t>(execCtx.mainThread));
        if (threadEntity == nullptr || threadEntity->abiHeader.magicWord != HCOMM_THREAD_ENTITY_MAGIC_WORD) {
            MC2_TIMEOUT_LOG(
                isHardTimeout, "[MC2_OPEN_TIMEOUT][Rtsq] comm %s, invalid entity header, magic[%x].",
                execCtx.commName.c_str(), threadEntity == nullptr ? 0U : threadEntity->abiHeader.magicWord);
            continue;
        }
        if (threadEntity->sqContextAddr == nullptr) {
            MC2_TIMEOUT_LOG(
                isHardTimeout, "[MC2_OPEN_TIMEOUT][Rtsq] comm %s, sqContextAddr is null.", execCtx.commName.c_str());
            continue;
        }
        const auto& rtsq = threadEntity->sqContextAddr->contextInfo.rtsqContext;
        MC2_TIMEOUT_LOG(
            isHardTimeout,
            "[MC2_OPEN_TIMEOUT][Rtsq] comm %s, sqHead %u, sqTail %u, sqDepth %u, taskId %u, pendingSqeCnt %u.",
            execCtx.commName.c_str(), rtsq.sqHead, rtsq.sqTail, rtsq.sqDepth, rtsq.taskId, rtsq.pendingSqeCnt);
    }
}

HcclResult CommKfcAicpuServer::GetServerInfoForSync(HcclHandle handle, u32& msgPos, u32& repeat) const
{
    CHK_PRT_RET(
        handle < 0, HCCL_ERROR("Group %u: invalid handle id %d, expected >= 0.", groupIdx_, handle), HCCL_E_PARA);
    auto it = handleIdToMsgPos_.find(handle);
    if (it == handleIdToMsgPos_.end()) {
        HCCL_INFO("Group %u: handle %d in this group is not ready.", groupIdx_, handle);
        return HCCL_E_AGAIN;
    }
    msgPos = it->second;

    it = handleIdToRepeat_.find(handle);
    CHK_PRT_RET(
        it == handleIdToRepeat_.end(), HCCL_ERROR("Group %u: handle %d in this group is not ready.", groupIdx_, handle),
        HCCL_E_INTERNAL);
    repeat = it->second;
    return HCCL_SUCCESS;
}

HcclResult CommKfcAicpuServer::ErrorDfxProcess(HcclResult errorCode)
{
    if (errorCode == HCCL_SUCCESS) {
        return errorCode;
    }

    if (syncExecCtx_ != nullptr && syncExecCtx_->resourceType == ServerExecResourceType::NEXT_AICPU) {
        // 错误码/消息区先落盘，dump 放最后
        HCCL_ERROR(
            "Group %u: next aicpu server error process, commName[%s], errorCode[%u].", groupIdx_,
            syncExecCtx_->commName.c_str(), static_cast<u32>(errorCode));
        AicpuKfcUtils::PrintAllHcclMsgArea(msgArea_, rankNum_, errorCode != HCCL_E_AGAIN);
        // 卡死窗口 dump SQ：遍历全部线程
        if (asccomm_diag_dump_sq != nullptr && syncExecCtx_->resCtxHolder != nullptr &&
            !syncExecCtx_->resCtxHolder->threads.empty()) {
            const auto& threads = syncExecCtx_->resCtxHolder->threads;
            for (size_t t = 0; t < threads.size(); ++t) {
                (void)asccomm_diag_dump_sq(threads[t]); // 失败静默，退避路径不可打断
            }
        }
        return (errorCode == HCCL_E_AGAIN) ? HCCL_SUCCESS : errorCode;
    }

    if (syncExecCtx_ == nullptr && ctxToOpHandle_.empty()) {
        AicpuKfcUtils::PrintAllHcclMsgArea(msgArea_, rankNum_, errorCode != HCCL_E_AGAIN);
        if (errorCode == HCCL_E_AGAIN) {
            HCCL_WARNING(
                "Group %u: server retry before exec ctx is ready, errorCode[%u].", groupIdx_,
                static_cast<u32>(errorCode));
        } else {
            HCCL_ERROR(
                "Group %u: server error before exec ctx is ready, errorCode[%u].", groupIdx_,
                static_cast<u32>(errorCode));
        }
        return (errorCode == HCCL_E_AGAIN) ? HCCL_SUCCESS : errorCode;
    }

#ifdef MC2_SERVER_ONLY
    AicpuKfcUtils::PrintAllHcclMsgArea(msgArea_, rankNum_, errorCode != HCCL_E_AGAIN);
    if (errorCode == HCCL_E_AGAIN) {
        HCCL_WARNING(
            "Group %u: mc2_server retry, legacy error process is unsupported, errorCode[%u].", groupIdx_,
            static_cast<u32>(errorCode));
    } else {
        HCCL_ERROR(
            "Group %u: mc2_server does not support legacy error process, errorCode[%u].", groupIdx_,
            static_cast<u32>(errorCode));
    }
    return (errorCode == HCCL_E_AGAIN) ? HCCL_SUCCESS : errorCode;
#else
    CHK_PRT_RET(ctxToOpHandle_.empty(), HCCL_ERROR("Group %u: legacy op handle is empty.", groupIdx_), HCCL_E_INTERNAL);
    void* firstHandle = ctxToOpHandle_.begin()->second;
    if (errorCode == HCCL_E_AGAIN) {
        AicpuKfcUtils::PrintAllHcclMsgArea(msgArea_, rankNum_);
        HcclPrintTaskExceptionAllComm(firstHandle);
        errorCode = HCCL_SUCCESS;
    } else {
        AicpuKfcUtils::PrintAllHcclMsgArea(msgArea_, rankNum_, true);
        HcclPrintTaskExceptionAllComm(firstHandle);
    }
    return errorCode;
#endif
}
