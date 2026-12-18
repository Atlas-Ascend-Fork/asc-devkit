/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "include/adv_api/hccl/hccl_mc2.h"
#include "log.h"
#include "sal.h"
#include "alg_env_config.h"
#include "hccl_inner.h"
#include "param_check.h"
#include "hccl_alloc_ctx_res.h"
#include "external_alg_resolver.h"
#include "op_common.h"
#include "ccu_assist_pub.h"
#include "hccl_ccu_res.h"
#include "hccl_res.h"
#include "adapter_acl.h"
#include "include/adv_api/hccl/internal/hccl_msg.h"
#include "kfc_server_protocol.h"
#include "ccu/ccu_api/ccu_launch.h"
#include "ccu_launch_dl.h"
#include "ccu_kernel_utils.h"
#include "ccu_log.h"
#include "alg_meta_registry.h"
#include "topo_pattern.h"
#include "coll_alg_v2_exec_registry.h"
#include <new>
#include "mc2_comm_info_reporter.h"
#include "runtime/rt.h"
#include <cmath>
#include <cstdlib>
#include <ccu/ccu_api/ccu_types.h>
#include <set>
#include <sstream>
#include <securec.h>

using namespace mc2_ops_hccl;

namespace {
HcclResult SaveCcuHostOpResCtx(HcclComm comm, const void* deviceCtx, const OpResCtx& hostOpResCtx)
{
    // 以Device上下文地址标识Host副本，查询线程和launch时可直接反查，避免D2H。
    // 副本由通信域管理，其指向的Host参数和算法资源也保存在同一通信域中。
    std::ostringstream tag;
    tag << "mc2_ccu_host_" << deviceCtx;
    void* hostCtx = nullptr;
    CHK_RET(GetOrCreateCcuHostCtx(comm, tag.str(), sizeof(OpResCtx), &hostCtx));
    CHK_SAFETY_FUNC_RET(memcpy_s(hostCtx, sizeof(OpResCtx), &hostOpResCtx, sizeof(OpResCtx)));
    return HCCL_SUCCESS;
}

const char* GetMc2OpTypeName(HcclCMDType opType)
{
    switch (opType) {
        case HcclCMDType::HCCL_CMD_ALLGATHER:
            return "AllGather";
        case HcclCMDType::HCCL_CMD_ALLREDUCE:
            return "AllReduce";
        case HcclCMDType::HCCL_CMD_REDUCE_SCATTER:
            return "ReduceScatter";
        case HcclCMDType::HCCL_CMD_ALLTOALL:
            return "AllToAll";
        case HcclCMDType::HCCL_CMD_ALLTOALLV:
            return "AllToAllV";
        case HcclCMDType::HCCL_CMD_HALF_ALLTOALLV:
            return "AllToAllvWrite";
        default:
            return "Unknown";
    }
}
} // namespace

constexpr uint32_t ALG_CONFIG_SIZE = 128;

static HcclApi::Mc2LaunchVersion GetMc2LaunchVersionByCommEngine(uint8_t commEngine)
{
    switch (static_cast<OpExecuteConfig>(commEngine)) {
        case OpExecuteConfig::CCU_MS:
        case OpExecuteConfig::CCU_SCHED:
            return HcclApi::Mc2LaunchVersion::MC2_CCU_LAUNCH_VERSION;
        case OpExecuteConfig::AICPU:
        case OpExecuteConfig::AICPU_TS:
            return HcclApi::Mc2LaunchVersion::MC2_AICPU_LAUNCH_VERSION;
        default:
            return HcclApi::Mc2LaunchVersion::MC2_AICPU_LAUNCH_VERSION;
    }
}

struct HcclOpArgs {
    HcclDataType srcDataType;
    HcclDataType dstDataType;
    HcclReduceOp reduceType;
    uint64_t count;
    char algConfig[ALG_CONFIG_SIZE];
    CommEngine commEngine;
    uint64_t reverse;

    void Init()
    {
        srcDataType = HCCL_DATA_TYPE_FP16;
        dstDataType = HCCL_DATA_TYPE_FP16;
        reduceType = HCCL_REDUCE_SUM;
        count = 0;
    }
};

struct Mc2OpArgs {
    HcclApi::Mc2LaunchVersion version = HcclApi::Mc2LaunchVersion::MC2_AICPU_LAUNCH_VERSION;
    uint8_t commEngine = static_cast<uint8_t>(OpExecuteConfig::AICPU_TS);
    HcclDataType srcDataType = HCCL_DATA_TYPE_FP16;
    HcclDataType dstDataType = HCCL_DATA_TYPE_FP16;
    HcclReduceOp reduceType = HCCL_REDUCE_SUM;
    std::string algConfig;
    uint64_t dataLenMin = 0; // (0,0)=查询不校验长度；区间为单卡字节（count×dtypeSize）
    uint64_t dataLenMax = 0;
};

struct Mc2CcuBuiltinCtx {
    HcclComm comm = nullptr;
    Mc2OpArgs ccArgs;
    OpResCtx opResCtx{};
    OpResCtx hostOpResCtx{};
    std::string ctxTag;
    void* deviceOpResCtx = nullptr;
    uint32_t deviceOpResCtxSize = 0U;
};

static_assert(
    sizeof(OpResCtx) == sizeof(HcclApi::OpResCtx), "Host and device OpResCtx layouts must have the same size.");

bool IsSupportedMc2OpType(HcclCMDType opType)
{
    return opType == HcclCMDType::HCCL_CMD_ALLGATHER || opType == HcclCMDType::HCCL_CMD_ALLREDUCE ||
           opType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER || opType == HcclCMDType::HCCL_CMD_ALLTOALLV ||
           opType == HcclCMDType::HCCL_CMD_ALLTOALL || opType == HcclCMDType::HCCL_CMD_HALF_ALLTOALLV;
}

HcclResult CheckMc2CcDeviceType(const char* apiName)
{
    DevType deviceType = DevType::DEV_TYPE_COUNT;
    HcclResult ret = hrtGetDeviceType(deviceType);
    if (ret != HCCL_SUCCESS) {
        HCCL_ERROR("[%s] failed to get device type, ret[%d].", apiName, ret);
        return ret;
    }
    if (deviceType != DevType::DEV_TYPE_950 && deviceType != DevType::DEV_TYPE_960) {
        HCCL_ERROR(
            "[%s] unsupported device type[%u], MC2 CCU / AICPU path only supports device type[%u] and device type[%u].",
            apiName, static_cast<uint32_t>(deviceType), static_cast<uint32_t>(DevType::DEV_TYPE_950),
            static_cast<uint32_t>(DevType::DEV_TYPE_960));
        return HCCL_E_NOT_SUPPORT;
    }
    return HCCL_SUCCESS;
}

std::string BuildMc2Tag(HcclComm comm, HcclCMDType opType, const std::string& algConfig)
{
    char commName[COMM_INDENTIFIER_MAX_LENGTH] = {0};
    if (HcclGetCommName(comm, commName) != HCCL_SUCCESS) {
        (void)strcpy_s(commName, sizeof(commName), "mc2_ccu");
    }
    std::string tag = std::string(commName) + "_" + GetMc2OpTypeName(opType);
    if (!algConfig.empty()) {
        tag += "_" + algConfig;
    }
    return tag;
}

HcclResult BuildMc2CcTiling(HcclComm comm, uint8_t ccType, const Mc2OpArgs& ccArgs, Mc2CcTilingInner& ccTiling)
{
    const HcclCMDType opType = static_cast<HcclCMDType>(ccType);
    CHK_PRT_RET(
        !IsSupportedMc2OpType(opType),
        HCCL_ERROR(
            "[BuildMc2CcTiling] unsupported ccType[%u], supported ccTypes: ALLGATHER, ALLREDUCE, REDUCE_SCATTER, "
            "ALLTOALLV, ALLTOALL, HALF_ALLTOALLV",
            ccType),
        HCCL_E_NOT_SUPPORT);

    const std::string tag = BuildMc2Tag(comm, opType, ccArgs.algConfig);
    CHK_SAFETY_FUNC_RET(strcpy_s(ccTiling.groupName, sizeof(ccTiling.groupName), tag.c_str()));
    CHK_SAFETY_FUNC_RET(strcpy_s(ccTiling.algConfig, sizeof(ccTiling.algConfig), ccArgs.algConfig.c_str()));
    ccTiling.version = static_cast<uint8_t>(static_cast<uint32_t>(HcclApi::Mc2LaunchVersion::MC2_CCU_LAUNCH_VERSION));
    ccTiling.commEngine = ccArgs.commEngine;
    ccTiling.srcDataType = static_cast<uint8_t>(ccArgs.srcDataType);
    ccTiling.dstDataType = static_cast<uint8_t>(ccArgs.dstDataType);
    ccTiling.opType = static_cast<uint32_t>(opType);
    ccTiling.reduceType = static_cast<uint32_t>(ccArgs.reduceType);
    return HCCL_SUCCESS;
}

HcclResult BuildTagsAndValidate(
    const void* ccTilingList[], uint32_t tilingNum, const char* commName, u32 rankSize, u32 userRank,
    std::string topoTag[], std::string& ctxTag);

HcclResult BuildMc2BuiltinCtx(
    HcclComm comm, uint8_t ccType, const Mc2OpArgs& ccArgs, std::unique_ptr<Mc2CcuBuiltinCtx>& builtinCtx)
{
    CHK_PRT_RET(
        builtinCtx != nullptr, HCCL_ERROR("[BuildMc2BuiltinCtx] builtinCtx must be null before build"), HCCL_E_PARA);
    builtinCtx = std::make_unique<Mc2CcuBuiltinCtx>();
    builtinCtx->comm = comm;
    builtinCtx->ccArgs = ccArgs;

    Mc2CcTilingInner ccTiling{};
    CHK_RET(BuildMc2CcTiling(comm, ccType, ccArgs, ccTiling));

    uint32_t rankSize = 0U;
    uint32_t userRank = 0U;
    CHK_RET(HcclGetRankSize(comm, &rankSize));
    CHK_RET(HcclGetRankId(comm, &userRank));
    char commName[COMM_INDENTIFIER_MAX_LENGTH] = {0};
    CHK_RET(HcclGetCommName(comm, commName));

    const void* ccTilingList[Hccl::MC2_MAX_OP_NUM] = {&ccTiling};
    std::string topoTag[Hccl::MC2_MAX_OP_NUM];
    CHK_RET(BuildTagsAndValidate(ccTilingList, 1U, commName, rankSize, userRank, topoTag, builtinCtx->ctxTag));
    CHK_RET(AllocCcuOpResCtx(comm, builtinCtx->ctxTag, rankSize, userRank, builtinCtx->opResCtx));
    builtinCtx->opResCtx.version = static_cast<uint32_t>(HcclApi::Mc2LaunchVersion::MC2_CCU_LAUNCH_VERSION);

    Mc2InitTilingInner initTiling{};
    initTiling.version = INIT_TILING_CCU_NEW_VERSION;
    initTiling.mc2HcommCnt = 1U;
    initTiling.offset[0] = 0U;
    CHK_RET(CcuSelectAlg(
        comm, nullptr, topoTag, ccTilingList, 1U, &initTiling, builtinCtx->opResCtx, builtinCtx->hostOpResCtx));
    return HCCL_SUCCESS;
}

HcclResult CreateMc2DeviceOpResCtx(Mc2CcuBuiltinCtx& builtinCtx)
{
    const std::string tagOpResCtx = builtinCtx.ctxTag + "_opResCtx";
    void* opResCtxPtr = nullptr;
    constexpr uint64_t opResCtxSize = sizeof(OpResCtx);
    CHK_RET(GetOrCreateCcuCtx(builtinCtx.comm, tagOpResCtx, opResCtxSize, &opResCtxPtr));
    aclError aclRet =
        aclrtMemcpy(opResCtxPtr, opResCtxSize, &builtinCtx.opResCtx, opResCtxSize, ACL_MEMCPY_HOST_TO_DEVICE);
    CHK_PRT_RET(
        aclRet != ACL_SUCCESS,
        HCCL_ERROR(
            "[CreateMc2DeviceOpResCtx] aclrtMemcpy H2D failed, ret[%d], dst[%p], size[%llu].", aclRet, opResCtxPtr,
            static_cast<unsigned long long>(opResCtxSize)),
        HCCL_E_RUNTIME);

    builtinCtx.deviceOpResCtx = opResCtxPtr;
    builtinCtx.deviceOpResCtxSize = static_cast<uint32_t>(opResCtxSize);
    CHK_RET(SaveCcuHostOpResCtx(builtinCtx.comm, opResCtxPtr, builtinCtx.hostOpResCtx));
    HCCL_INFO(
        "[CreateMc2DeviceOpResCtx] opResCtx[%p], size[%u bytes], workspace[0x%llx], workspaceSize[%llu bytes], "
        "rank[%llu/%llu], xnAddr[0x%llx], ckeAddr[0x%llx], scratch[0x%llx].",
        builtinCtx.deviceOpResCtx, builtinCtx.deviceOpResCtxSize,
        static_cast<unsigned long long>(builtinCtx.opResCtx.workSpace),
        static_cast<unsigned long long>(builtinCtx.opResCtx.workSpaceSize),
        static_cast<unsigned long long>(builtinCtx.opResCtx.rankId),
        static_cast<unsigned long long>(builtinCtx.opResCtx.rankSize),
        static_cast<unsigned long long>(builtinCtx.opResCtx.xnAddr),
        static_cast<unsigned long long>(builtinCtx.opResCtx.ckeAddr),
        static_cast<unsigned long long>(builtinCtx.opResCtx.res[0]));
    return HCCL_SUCCESS;
}

HcclResult Mc2AcquireCcResCtxCcu(
    HcclComm comm, uint8_t ccType, const Mc2OpArgs& args, void** ccResCtx, uint32_t* ccResCtxSize)
{
    std::unique_ptr<Mc2CcuBuiltinCtx> builtinCtx;
    CHK_RET(BuildMc2BuiltinCtx(comm, ccType, args, builtinCtx));
    CHK_RET(CreateMc2DeviceOpResCtx(*builtinCtx));

    HCCL_INFO(
        "[Mc2AcquireCcResCtx] built ctx, ctxTag[%s], algConfig[%s], opType[%u], algorithmType[%u], "
        "isKfc[%u], rank[%llu/%llu], workspace[0x%llx], workspaceSize[%llu bytes], xnAddr[0x%llx], "
        "ckeAddr[0x%llx], opParam[0x%llx], opParamSize[%llu bytes], opResCtx[%p], ccResCtxSize[%u bytes].",
        builtinCtx->ctxTag.c_str(), builtinCtx->ccArgs.algConfig.c_str(), builtinCtx->opResCtx.opType[0],
        builtinCtx->opResCtx.algorithmType[0], static_cast<uint32_t>(builtinCtx->opResCtx.isKfc[0]),
        static_cast<unsigned long long>(builtinCtx->opResCtx.rankId),
        static_cast<unsigned long long>(builtinCtx->opResCtx.rankSize),
        static_cast<unsigned long long>(builtinCtx->opResCtx.workSpace),
        static_cast<unsigned long long>(builtinCtx->opResCtx.workSpaceSize),
        static_cast<unsigned long long>(builtinCtx->opResCtx.xnAddr),
        static_cast<unsigned long long>(builtinCtx->opResCtx.ckeAddr),
        static_cast<unsigned long long>(builtinCtx->opResCtx.algInfo[0].opParam),
        static_cast<unsigned long long>(builtinCtx->opResCtx.opParamSize[0]), builtinCtx->deviceOpResCtx,
        builtinCtx->deviceOpResCtxSize);

    *ccResCtxSize = builtinCtx->deviceOpResCtxSize;
    *ccResCtx = builtinCtx->deviceOpResCtx;
    HCCL_INFO("[Mc2AcquireCcResCtx] end, ccResCtx[%p], ccResCtxSize[%u].", *ccResCtx, *ccResCtxSize);
    return HCCL_SUCCESS;
}

HcclResult Mc2KfcAllocOpArgs(void** opArgs)
{
    CHK_PTR_NULL(opArgs);

    HcclOpArgs* opArgsMem = (HcclOpArgs*)malloc(sizeof(HcclOpArgs));
    if (opArgsMem == nullptr) {
        HCCL_ERROR("[Mc2KfcAllocOpArgs] malloc HcclOpArgs mem failed, please check.");
        return HCCL_E_INTERNAL;
    }
    opArgsMem->Init();
    *opArgs = opArgsMem;
    HCCL_RUN_INFO("[Mc2KfcAllocOpArgs] malloc HcclOpArgs success, please fill mem[%p->%p] in it.", opArgs, *opArgs);

    return HCCL_SUCCESS;
}

HcclResult Mc2KfcFreeOpArgs(void* opArgs)
{
    CHK_PTR_NULL(opArgs);

    free(opArgs);
    opArgs = nullptr;

    return HCCL_SUCCESS;
}

HcclResult Mc2KfcOpArgsSetSrcDataType(void* opArgs, uint8_t srcDataType)
{
    CHK_PTR_NULL(opArgs);
    CHK_RET(HcomCheckDataType(static_cast<HcclDataType>(srcDataType)));

    HcclOpArgs* opArgsPtr = static_cast<HcclOpArgs*>(opArgs);
    opArgsPtr->srcDataType = static_cast<HcclDataType>(srcDataType);

    return HCCL_SUCCESS;
}

HcclResult Mc2KfcOpArgsSetDstDataType(void* opArgs, uint8_t dstDataType)
{
    CHK_PTR_NULL(opArgs);
    CHK_RET(HcomCheckDataType(static_cast<HcclDataType>(dstDataType)));

    HcclOpArgs* opArgsPtr = static_cast<HcclOpArgs*>(opArgs);
    opArgsPtr->dstDataType = static_cast<HcclDataType>(dstDataType);

    return HCCL_SUCCESS;
}

HcclResult Mc2KfcOpArgsSetReduceType(void* opArgs, uint32_t reduceType)
{
    CHK_PTR_NULL(opArgs);
    CHK_RET(HcomCheckReductionOp(static_cast<HcclReduceOp>(reduceType)));

    HcclOpArgs* opArgsPtr = static_cast<HcclOpArgs*>(opArgs);
    opArgsPtr->reduceType = static_cast<HcclReduceOp>(reduceType);

    return HCCL_SUCCESS;
}

HcclResult Mc2KfcOpArgsSetCount(void* opArgs, uint64_t count)
{
    CHK_PTR_NULL(opArgs);
    if (count > SYS_MAX_COUNT) {
        HCCL_ERROR("[%s] count[%llu] is invalid (bigger than MAX count[%lu])", __func__, count, SYS_MAX_COUNT);
        return HCCL_E_PARA;
    }

    HcclOpArgs* opArgsPtr = static_cast<HcclOpArgs*>(opArgs);
    opArgsPtr->count = count;

    return HCCL_SUCCESS;
}

HcclResult Mc2KfcOpArgsSetAlgConfig(void* opArgs, char* algConfig)
{
    CHK_PTR_NULL(opArgs);
    CHK_PTR_NULL(algConfig);

    HcclOpArgs* opArgsPtr = static_cast<HcclOpArgs*>(opArgs);
    s32 ret = strcpy_s(opArgsPtr->algConfig, ALG_CONFIG_SIZE, algConfig);
    if (ret != EOK) {
        HCCL_ERROR("[%s] strcpy_s algConfig failed, ret[%d]", __func__, ret);
        return HCCL_E_PARA;
    }

    return HCCL_SUCCESS;
}

HcclResult Mc2KfcOpArgsSetCommEngine(void* opArgs, uint8_t commEngine)
{
    CHK_PTR_NULL(opArgs);
    // A3只支持AICPU和AIV场景
    if (commEngine != COMM_ENGINE_AICPU && commEngine != COMM_ENGINE_AIV) {
        HCCL_ERROR(
            "[%s] commEngine[%u] not supported, supported values are AICPU(%u) and AIV(%u)", __func__, commEngine,
            static_cast<uint8_t>(COMM_ENGINE_AICPU), static_cast<uint8_t>(COMM_ENGINE_AIV));
        return HCCL_E_NOT_SUPPORT;
    }

    HcclOpArgs* opArgsPtr = static_cast<HcclOpArgs*>(opArgs);
    opArgsPtr->commEngine = static_cast<CommEngine>(commEngine);

    return HCCL_SUCCESS;
}

HcclResult Mc2CreateOpResCtx(HcclComm comm, uint8_t opType, void* opArgs, void** opResCtx)
{
    CHK_PTR_NULL(comm);
    CHK_PTR_NULL(opArgs);
    CHK_PTR_NULL(opResCtx);
    if (opType >= static_cast<uint8_t>(HcclCMDType::HCCL_CMD_MAX)) {
        HCCL_ERROR(
            "[%s] invalid opType[%u], opType must be less than HCCL_CMD_MAX[%u]", __func__, opType,
            static_cast<uint8_t>(HcclCMDType::HCCL_CMD_MAX));
        return HCCL_E_PARA;
    }

    CHK_RET(InitEnvConfig());

    HcclOpArgs* opArgsPtr = static_cast<HcclOpArgs*>(opArgs);
    if (GetExternalInputHcclEnableEntryLog()) {
        HCCL_RUN_INFO(
            "Entry-Mc2KfcCreateOpResCtx, opType[%u], opArgs[%p], srcDataType[%u], dstDataType[%u], reduceType[%u], "
            "count[%llu], algConfig[%s], commEngine[%u], opResCtx[%p]",
            opType, opArgs, opArgsPtr->srcDataType, opArgsPtr->dstDataType, opArgsPtr->reduceType, opArgsPtr->count,
            opArgsPtr->algConfig, opArgsPtr->commEngine, opResCtx);
    }

    CHK_RET(HcclCreateOpResCtxInner(
        comm, opType, opArgsPtr->srcDataType, opArgsPtr->dstDataType, opArgsPtr->reduceType, opArgsPtr->count,
        opArgsPtr->algConfig, opArgsPtr->commEngine, opResCtx));

    return HCCL_SUCCESS;
}

// 公共逻辑：构造topoTag/ctxTag并校验ccTiling参数
HcclResult BuildTagsAndValidate(
    const void* ccTilingList[], uint32_t tilingNum, const char* commName, u32 rankSize, u32 userRank,
    std::string topoTag[], std::string& ctxTag)
{
    const std::string versionTag = "_ccuV" + std::to_string(static_cast<uint32_t>(GetCcuVersion()) + 1U);
    for (uint32_t i = 0U; i < tilingNum; ++i) {
        const Mc2CcTilingInner* ccTiling = static_cast<const Mc2CcTilingInner*>(ccTilingList[i]);
        topoTag[i] = std::to_string(ccTiling->opType) + "_" + std::to_string(ccTiling->srcDataType) + "_" +
                     std::string(commName) + versionTag;
        CHK_RET(HcclCheckTag(topoTag[i].c_str()));
        bool isReduce;
        CHK_RET(CheckIsReduce(ccTiling, &isReduce));
        CHK_RET(CheckDataType(static_cast<HcclDataType>(ccTiling->srcDataType), isReduce));

        if (i == 0) {
            ctxTag = std::string(ccTiling->groupName) + "_" + std::to_string(ccTiling->opType) + "_" +
                     std::string(ccTiling->algConfig) + "_" + std::to_string(ccTiling->commEngine);
        } else {
            ctxTag += "_" + std::to_string(ccTiling->opType) + "_" + std::string(ccTiling->algConfig) + "_" +
                      std::to_string(ccTiling->commEngine);
        }
    }
    ctxTag += versionTag;
    CHK_RET(HcomCheckUserRank(rankSize, userRank));
    return HCCL_SUCCESS;
}

bool HcclIsCcuAlgorithmRegistered(uint32_t opType, const char* algName)
{
    if (algName == nullptr || algorithmMap.count(algName) == 0U) {
        return false;
    }
    return CollAlgExecRegistryV2::Instance().IsRegistered(static_cast<HcclCMDType>(opType), algName);
}

bool CheckCcuAlgorithmsRegistered(const void* ccTilingList[], uint32_t tilingNum)
{
    for (uint32_t i = 0U; i < tilingNum; ++i) {
        if (ccTilingList[i] == nullptr) {
            HCCL_WARNING("[CheckCcuAlgorithmsRegistered] ccTilingList[%u] is null pointer.", i);
            return false;
        }
    }
    return true;
}

// AICPU引擎资源分配流程
HcclResult AllocComResourceByTilingAicpu(
    HcclComm comm, void* stream, void* mc2Tiling, const void* ccTilingList[], uint32_t tilingNum, const char* commName,
    u32 rankSize, u32 userRank, void** opResCtx, std::string& ctxTag)
{
    std::string topoTag[Hccl::MC2_MAX_OP_NUM];
    CHK_RET(BuildTagsAndValidate(ccTilingList, tilingNum, commName, rankSize, userRank, topoTag, ctxTag));

    const bool commandCacheEnabled = GetExternalInputHcclAicpuCacheEnable() != 0U;
    ctxTag += commandCacheEnabled ? ":asccomm-cache-on" : ":asccomm-cache-off";
    std::vector<OpParam> opParamVec(tilingNum);
    for (uint32_t i = 0U; i < tilingNum; ++i) {
        CHK_RET(
            GetOpParam(comm, stream, topoTag[i], static_cast<const Mc2CcTilingInner*>(ccTilingList[i]), opParamVec[i]));
        opParamVec[i].aicpuCacheEnable = commandCacheEnabled;
    }

    CHK_RET(HcclAllocOpResCtx(comm, ctxTag, opParamVec, mc2Tiling, ccTilingList, opResCtx));

    for (uint32_t i = 0U; i < tilingNum; ++i) {
        const Mc2CcTilingInner* ccTiling = static_cast<const Mc2CcTilingInner*>(ccTilingList[i]);
        const OpParam& opParam = opParamVec[i];
        const HcclDataType srcDataType = static_cast<HcclDataType>(ccTiling->srcDataType);
        const HcclDataType dstDataType = static_cast<HcclDataType>(ccTiling->dstDataType);
        const std::string srcDataTypeName = GetDataTypeEnumStr(srcDataType);
        const std::string dstDataTypeName = GetDataTypeEnumStr(dstDataType);
        HCCL_RUN_INFO(
            "[MC2_ALG_INFO] rank[%u], group[%s], opType[%s](%u), algName[%s], "
            "srcDataType[%s](%u), dstDataType[%s](%u), engine[%u].",
            userRank, ccTiling->groupName, GetMc2OpTypeName(opParam.opType), static_cast<uint32_t>(opParam.opType),
            opParam.algName, srcDataTypeName.c_str(), static_cast<uint32_t>(srcDataType), dstDataTypeName.c_str(),
            static_cast<uint32_t>(dstDataType), static_cast<uint32_t>(opParam.engine));
    }

    return HCCL_SUCCESS;
}

// CCU引擎资源分配流程
HcclResult AllocComResourceByTilingCcu(
    HcclComm comm, void* stream, void* mc2Tiling, const void* ccTilingList[], uint32_t tilingNum, const char* commName,
    u32 rankSize, u32 userRank, void** opResCtx, std::string& ctxTag, bool checkOnly = false)
{
    HCCL_INFO("[AllocComResourceByTilingCcu]start AllocComResourceByTilingCcu!");
    std::string topoTag[Hccl::MC2_MAX_OP_NUM];
    CHK_RET(BuildTagsAndValidate(ccTilingList, tilingNum, commName, rankSize, userRank, topoTag, ctxTag));
    HCCL_INFO("[AllocComResourceByTilingCcu]BuildTagsAndValidate successfully!");

    // 构建 OpResCtx 基础字段（workspace、XN、CKE等）
    OpResCtx resCtx{};
    resCtx.version = static_cast<uint32_t>(HcclApi::Mc2LaunchVersion::MC2_CCU_LAUNCH_VERSION);
    if (checkOnly) {
        resCtx.rankId = userRank;
        resCtx.rankSize = rankSize;
        HCCL_INFO("[AllocComResourceByTilingCcu]checkOnly, skip AllocCcuOpResCtx.");
    } else {
        CHK_RET(AllocCcuOpResCtx(comm, ctxTag, rankSize, userRank, resCtx));
        HCCL_INFO("[AllocComResourceByTilingCcu]AllocCcuOpResCtx successfully!");
        HCCL_INFO(
            "[AllocComResourceByTilingCcu]allocated: workspace[0x%llx], size[%llu] bytes",
            static_cast<unsigned long long>(resCtx.workSpace), static_cast<unsigned long long>(resCtx.workSpaceSize));
    }

    // 逐算子选择算法 + 资源准备（executor->CalcRes + GetAlgResCcu）
    OpResCtx hostOpResCtx{};
    CHK_RET(CcuSelectAlg(comm, stream, topoTag, ccTilingList, tilingNum, mc2Tiling, resCtx, hostOpResCtx, checkOnly));
    HCCL_INFO("[AllocComResourceByTilingCcu]CcuSelectAlg successfully!");
    if (checkOnly) {
        HCCL_INFO("[AllocComResourceByTilingCcu]checkOnly, end AllocComResourceByTilingCcu!");
        return HCCL_SUCCESS;
    }

    // 申请OpResCtx硬件内存并写入
    std::string tagOpResCtx = ctxTag + "_opResCtx";
    uint64_t opResCtxSize = sizeof(OpResCtx);
    CHK_RET(GetOrCreateCcuCtx(comm, tagOpResCtx, opResCtxSize, opResCtx));
    HcclResult hcclRet = haclrtMemcpy(*opResCtx, opResCtxSize, &resCtx, opResCtxSize, ACL_MEMCPY_HOST_TO_DEVICE);
    HCCL_INFO(
        "[CCU_DEBUG] opResCtxPtr=%p, *opResCtx=%p, size=%llu ws=0x%llx wsSize=0x%llx xn=0x%llx cke=0x%llx rankId=%llu "
        "rankSize=%llu",
        opResCtx, *opResCtx, opResCtxSize, resCtx.workSpace, resCtx.workSpaceSize, resCtx.xnAddr, resCtx.ckeAddr,
        resCtx.rankId, resCtx.rankSize);
    CHK_PRT_RET(
        hcclRet != HCCL_SUCCESS, HCCL_ERROR("[AllocComResourceByTilingCcu] haclrtMemcpy failed, ret[%d].", hcclRet),
        hcclRet);
    CHK_RET(SaveCcuHostOpResCtx(comm, *opResCtx, hostOpResCtx));
    HCCL_INFO("[AllocComResourceByTilingCcu]end AllocComResourceByTilingCcu!");
    return HCCL_SUCCESS;
}

namespace {
// 按commEngine分发到对应引擎的资源分配流程
HcclResult DispatchAllocByCommEngine(
    HcclComm comm, void* stream, void* mc2Tiling, const void* ccTilingList[], uint32_t tilingNum, const char* commName,
    u32 rankSize, u32 userRank, uint8_t commEngine, void** opResCtx, bool checkOnly, HcclUs startut)
{
    // 根据commEngine类型分发到对应的资源分配流程
    std::string ctxTag;
    if (commEngine == static_cast<uint8_t>(OpExecuteConfig::AICPU_TS)) {
        HCCL_INFO("[HcclAllocComResourceByTiling]commEngine == AICPU_TS!");
        CHK_RET(AllocComResourceByTilingAicpu(
            comm, stream, mc2Tiling, ccTilingList, tilingNum, commName, rankSize, userRank, opResCtx, ctxTag));
    } else if (commEngine == static_cast<uint8_t>(OpExecuteConfig::CCU_SCHED)) {
        HCCL_INFO("[HcclAllocComResourceByTiling]commEngine == CCU_SCHED!");
        if (GetCcuVersion() == CcuVersion::INVALID) {
            HCCL_ERROR(
                "[HcclAllocComResourceByTiling]Failed to resolve a supported CCU version; refusing V1 fallback.");
            return HCCL_E_NOT_SUPPORT;
        }
        if (checkOnly && !CheckCcuAlgorithmsRegistered(ccTilingList, tilingNum)) {
            HCCL_INFO("[HcclAllocComResourceByTiling]Current ccu algorithm is not supported in mc2_client.");
            return HCCL_E_ALG_NOT_SUPPORTED;
        }
        CHK_RET(CheckCcuKfcFlow(mc2Tiling, ccTilingList, tilingNum, rankSize));
        HCCL_INFO("[MC2_DEBUG] before AllocComResourceByTilingCcu.");
        HcclResult ret = AllocComResourceByTilingCcu(
            comm, stream, mc2Tiling, ccTilingList, tilingNum, commName, rankSize, userRank, opResCtx, ctxTag,
            checkOnly);
        HCCL_INFO("[MC2_DEBUG] after AllocComResourceByTilingCcu, ret[%d].", ret);
        CHK_PRT_RET(
            ret != HCCL_SUCCESS,
            HCCL_ERROR("[MC2_CCU_RESOURCE_ALLOC_FAIL] Failed to allocate CCU resource, please check topo information."),
            ret);
    } else {
        HCCL_ERROR(
            "[%s] unsupported commEngine[%u], supported values are CCU_SCHED(%u) and AICPU_TS(%u)", __func__,
            commEngine, static_cast<uint8_t>(OpExecuteConfig::CCU_SCHED),
            static_cast<uint8_t>(OpExecuteConfig::AICPU_TS));
        return HCCL_E_NOT_SUPPORT;
    }

    // 记录退出日志和性能统计信息
    CHK_RET(LogHcclExit("HcclAllocComResourceByTiling", ctxTag.c_str(), startut));
    return HCCL_SUCCESS;
}

// checkOnly为true时走真实资源链探测资源是否充足（供CheckOpResSufficient复用）
HcclResult HcclAllocComResourceByTilingImpl(
    HcclComm comm, void* stream, void* mc2Tiling, void** opResCtx, bool checkOnly = false)
{
    HCCL_RUN_INFO(
        "[MC2_CLIENT_A5A6] enter asc-devkit common HcclAllocComResourceByTiling, "
        "comm[%p], stream[%p], tiling[%p].",
        comm, stream, mc2Tiling);
    // 记录开始时间，用于性能统计
    HcclUs startut = TIME_NOW();

    // 获取设备类型
    DevType deviceType = DevType::DEV_TYPE_COUNT;
    CHK_RET(hrtGetDeviceType(deviceType));
    // 检查设备类型是否支持新流程，950或960支持新流程，其他设备走老流程
    if (deviceType != DevType::DEV_TYPE_950 && deviceType != DevType::DEV_TYPE_960) {
        HCCL_ERROR(
            "[%s] invalid deviceType[%u], supported values are DEV_TYPE_950[%u] and DEV_TYPE_960[%u].", __func__,
            static_cast<uint32_t>(deviceType), static_cast<uint32_t>(DevType::DEV_TYPE_950),
            static_cast<uint32_t>(DevType::DEV_TYPE_960));
        return HCCL_E_NOT_SUPPORT;
    }
    // 初始化环境变量配置，解析HCCL相关的环境变量
    // 包括算子展开模式、确定性计算、通信方式、日志开关等配置
    CHK_RET(InitEnvConfig());
    // 检查输入参数的合法性（comm、sendBuf、recvBuf、stream不能为空）
    CHK_RET(CheckInputParam(comm, mc2Tiling, stream));

    // 获取通信域中的rank数量
    u32 rankSize = INVALID_VALUE_RANKSIZE;
    CHK_RET(HcclGetRankSize(comm, &rankSize));

    // 获取当前rank的ID
    u32 userRank = INVALID_VALUE_RANKID;
    CHK_RET(HcclGetRankId(comm, &userRank));

    // 获取通信域名称
    char commName[COMM_INDENTIFIER_MAX_LENGTH];
    CHK_RET(HcclGetCommName(comm, commName));

    const void* ccTilingList[Hccl::MC2_MAX_OP_NUM];
    uint32_t tilingNum;
    CHK_RET(HcclGetTilingList(mc2Tiling, ccTilingList, tilingNum));

    // 校验commengine
    uint8_t commEngine;
    CHK_RET(ObtainCommEngine(ccTilingList, tilingNum, commEngine));

    // onlyCheck场景：单rank必然资源充足、非CCU_SCHED引擎（AICPU_TS等）暂不支持，直接返回SUCCESS
    // （rankSize为通信域属性，对所有tiling一致，此处统一提前返回）
    if (checkOnly && (rankSize == 1 || commEngine != static_cast<uint8_t>(OpExecuteConfig::CCU_SCHED))) {
        HCCL_INFO(
            "[HcclAllocComResourceByTiling]checkOnly, rankSize[%u], commEngine[%u], return SUCCESS.", rankSize,
            commEngine);
        return HCCL_SUCCESS;
    }
    return DispatchAllocByCommEngine(
        comm, stream, mc2Tiling, ccTilingList, tilingNum, commName, rankSize, userRank, commEngine, opResCtx, checkOnly,
        startut);
}
} // namespace

HcclResult __attribute__((visibility("default"))) HcclAllocComResourceByTiling(
    HcclComm comm, void* stream, void* mc2Tiling, void** opResCtx)
{
    return HcclAllocComResourceByTilingImpl(comm, stream, mc2Tiling, opResCtx);
}

HcclResult __attribute__((visibility("default"))) CheckOpResSufficient(HcclComm comm, void* stream, void* mc2Tiling)
{
    void* opResCtx = nullptr;
    HcclResult ret = HcclAllocComResourceByTilingImpl(comm, stream, mc2Tiling, &opResCtx, true);
    HCCL_RUN_INFO(
        "[CheckOpResSufficient] finished, comm[%p], stream[%p], tiling[%p], ret[%d].", comm, stream, mc2Tiling, ret);
    return ret;
}

namespace {
HcclResult HcclAllocCcResByArgsImpl(HcclComm comm, uint8_t ccType, void* ccArgs)
{
    HcclUs startut = TIME_NOW();
    DevType deviceType = DevType::DEV_TYPE_COUNT;
    CHK_RET(hrtGetDeviceType(deviceType));
    // 检查设备类型是否支持新流程，950或960支持新流程，其他设备走老流程
    if (deviceType != DevType::DEV_TYPE_950 && deviceType != DevType::DEV_TYPE_960) {
        HCCL_ERROR("[%s] invalid deviceType[%u]", __func__, deviceType);
        return HCCL_E_NOT_SUPPORT;
    }
    CHK_RET(InitEnvConfig());

    const auto* args = static_cast<const Mc2OpArgs*>(ccArgs);
    CHK_RET(HcomCheckReductionOp(args->reduceType));
    const uint8_t commEngine = args->commEngine;
    HCCL_INFO(
        "[%s] start, comm[%p], ccType[%u], args[%p], commEngine[%u], srcDataType[%u], dstDataType[%u], "
        "reduceType[%u], algConfig[%s].",
        __func__, comm, ccType, ccArgs, commEngine, static_cast<uint32_t>(args->srcDataType),
        static_cast<uint32_t>(args->dstDataType), static_cast<uint32_t>(args->reduceType), args->algConfig.c_str());
    u32 rankSize = INVALID_VALUE_RANKSIZE;
    CHK_RET(HcclGetRankSize(comm, &rankSize));
    u32 userRank = INVALID_VALUE_RANKID;
    CHK_RET(HcclGetRankId(comm, &userRank));
    char commName[COMM_INDENTIFIER_MAX_LENGTH];
    CHK_RET(HcclGetCommName(comm, commName));

    if (rankSize == 1 || commEngine != static_cast<uint8_t>(OpExecuteConfig::CCU_SCHED)) {
        HCCL_INFO("[%s]checkOnly, rankSize[%u], commEngine[%u], return SUCCESS.", __func__, rankSize, commEngine);
        return HCCL_SUCCESS;
    }

    Mc2CcTilingInner ccTiling{};
    CHK_RET(BuildMc2CcTiling(comm, ccType, *args, ccTiling));
    const void* ccTilingList[Hccl::MC2_MAX_OP_NUM] = {&ccTiling};

    Mc2InitTilingInner initTiling{}; // DispatchAllocByCommEngine内都是按照Mc2InitTilingInner类型去处理
    initTiling.version = INIT_TILING_CCU_NEW_VERSION; // check只支持是新版本
    initTiling.mc2HcommCnt = 1U; // CheckCcuKfcFlow 要求等于tilingNum 否则报错，tilingNum为1
    initTiling.offset[0] = 0U;   // 占位符，check场景下提前返回，不会被使用

    // stream参数在check且ccu场景使用不到，所以直接传nullptr；
    void* opResCtx = nullptr;
    return DispatchAllocByCommEngine(
        comm, nullptr, &initTiling, ccTilingList, 1U, commName, rankSize, userRank, commEngine, &opResCtx,
        /*checkOnly=*/true, startut);
}
} // namespace

extern "C" HcclResult __attribute__((visibility("default"))) HcclAllocComResourceByTilingA5Mc2(
    HcclComm comm, void* stream, void* mc2Tiling, void** opResCtx)
{
    HCCL_RUN_INFO(
        "[MC2_CLIENT_A5_AICPU] enter asc-devkit explicit A5 MC2 resource allocator, "
        "comm[%p], stream[%p], tiling[%p].",
        comm, stream, mc2Tiling);
    return HcclAllocComResourceByTilingImpl(comm, stream, mc2Tiling, opResCtx);
}

namespace {

HcclResult PrepareCcOpParam(
    uint8_t ccType, const Mc2OpArgs& args, const std::string& topoTag, const char* commName, uint32_t rankSize,
    OpParam& opParam)
{
    opParam.opType = static_cast<HcclCMDType>(ccType);
    const bool isReduce =
        opParam.opType == HcclCMDType::HCCL_CMD_ALLREDUCE || opParam.opType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    CHK_RET(CheckDataType(args.srcDataType, isReduce));
    CHK_RET(PrepareOpsCommParam(topoTag, opParam));
    CHK_SAFETY_FUNC_RET(strcpy_s(opParam.commName, sizeof(opParam.commName), commName));
    opParam.stream = nullptr;
    opParam.engine = OpExecuteConfigToCommEngine(args.commEngine);
    opParam.opExecuteConfig = static_cast<OpExecuteConfig>(args.commEngine);
    opParam.commOpExpansionMode = HcclOpExpansionMode::HCCL_OP_EXPANSION_MODE_AI_CPU;
    opParam.reduceType = isReduce ? args.reduceType : HCCL_REDUCE_SUM;

    if (opParam.opType == HcclCMDType::HCCL_CMD_ALLTOALL || opParam.opType == HcclCMDType::HCCL_CMD_ALLTOALLV ||
        opParam.opType == HcclCMDType::HCCL_CMD_HALF_ALLTOALLV) {
        opParam.varMemSize = ALL_TO_ALL_V_VECTOR_NUM * rankSize * sizeof(uint64_t);
        opParam.all2AllVDataDes.sendType = args.srcDataType;
        opParam.all2AllVDataDes.recvType = args.dstDataType;
        opParam.all2AllVDataDes.sendCounts = nullptr;
        opParam.all2AllVDataDes.recvCounts = nullptr;
        opParam.all2AllVDataDes.sdispls = nullptr;
        opParam.all2AllVDataDes.rdispls = nullptr;
    } else {
        opParam.DataDes.dataType = args.srcDataType;
        opParam.DataDes.count = 0;
        if (opParam.opType == HcclCMDType::HCCL_CMD_ALLREDUCE) {
            opParam.DataDes.outputType = args.srcDataType;
        }
    }
    return HCCL_SUCCESS;
}

HcclResult Mc2AcquireCcResCtxAicpu(HcclComm comm, uint8_t ccType, void* ccArgs, void** ccResCtx, uint32_t* ccResCtxSize)
{
    const auto& args = *static_cast<const Mc2OpArgs*>(ccArgs);
    // HalfAlltoAllV 仅有 CCU 执行路径，AICPU 直发入口直接拒绝
    CHK_PRT_RET(
        !IsSupportedMc2OpType(static_cast<HcclCMDType>(ccType)) ||
            ccType == static_cast<uint8_t>(HcclCMDType::HCCL_CMD_HALF_ALLTOALLV),
        HCCL_ERROR("[Mc2AcquireCcResCtxAicpu] unsupported ccType[%u] on AICPU engine", ccType), HCCL_E_NOT_SUPPORT);

    HcclUs startut = TIME_NOW();
    CHK_RET(InitEnvConfig());
    uint32_t rankSize = 0;
    uint32_t rankId = 0;
    CHK_RET(HcclGetRankSize(comm, &rankSize));
    CHK_RET(HcclGetRankId(comm, &rankId));
    CHK_RET(HcomCheckUserRank(rankSize, rankId));
    CHK_PRT_RET(
        rankSize <= 1U,
        HCCL_ERROR("[Mc2AcquireCcResCtxAicpu] single rank mc2 is not supported, rankSize[%u].", rankSize),
        HCCL_E_NOT_SUPPORT);

    char commName[COMM_INDENTIFIER_MAX_LENGTH]{};
    CHK_RET(HcclGetCommName(comm, commName));

    std::string ctxTag;
    OpParam opParam{};
    void* result = nullptr;
    const std::string topoTag = std::to_string(ccType) + "_" + std::to_string(args.srcDataType) + "_" + commName;
    CHK_RET(HcclCheckTag(topoTag.c_str()));
    ctxTag =
        BuildMc2Tag(comm, static_cast<HcclCMDType>(ccType), args.algConfig) + "_" + std::to_string(args.commEngine);
    CHK_RET(PrepareCcOpParam(ccType, args, topoTag, commName, rankSize, opParam));
    CHK_RET(PrepareCcAlgResources(comm, args.algConfig.c_str(), opParam, true));
    // The resource storage engine is AICPU; the selected execution engine is stored in opParam.
    CHK_RET(HcclAllocOpResCtx(comm, ctxTag, opParam, OpExecuteConfigToCommEngine(args.commEngine), &result));

    const std::string srcDataTypeName = GetDataTypeEnumStr(args.srcDataType);
    const std::string dstDataTypeName = GetDataTypeEnumStr(args.dstDataType);
    HCCL_RUN_INFO(
        "[MC2_ALG_INFO] rank[%u], group[%s], opType[%s](%u), algName[%s], "
        "srcDataType[%s](%u), dstDataType[%s](%u), engine[%u].",
        rankId, commName, GetMc2OpTypeName(opParam.opType), static_cast<uint32_t>(opParam.opType), opParam.algName,
        srcDataTypeName.c_str(), static_cast<uint32_t>(args.srcDataType), dstDataTypeName.c_str(),
        static_cast<uint32_t>(args.dstDataType), static_cast<uint32_t>(opParam.engine));
    CHK_RET(LogHcclExit("Mc2AcquireCcResCtx", ctxTag.c_str(), startut));
    *ccResCtx = result;
    *ccResCtxSize = sizeof(OpResCtx);
    return HCCL_SUCCESS;
}

} // namespace

namespace {
CcuResult CopyOpResCtxToHost(
    const void* opResCtx, OpResCtx& opResHost, aclrtMemcpyKind copyKind = ACL_MEMCPY_DEVICE_TO_HOST)
{
    HCCL_INFO("[CcuKernelLaunch]Obtain OpResCtx.");
    HcclResult hcclRet = haclrtMemcpy(&opResHost, sizeof(OpResCtx), opResCtx, sizeof(OpResCtx), copyKind);
    CHK_PRT_RET(
        hcclRet != HCCL_SUCCESS,
        HCCL_ERROR(
            "[CcuKernelLaunch] haclrtMemcpy opResCtx failed, ret[%d], src[%p], size[%zu].", hcclRet, opResCtx,
            sizeof(OpResCtx)),
        CCU_E_INTERNAL);
    CHK_PRT_RET(
        opResHost.algInfo[0].opParam == 0U,
        HCCL_ERROR("invalid op resource ctx, opParam[%llu].", opResHost.algInfo[0].opParam), CCU_E_PARA);
    CHK_PRT_RET(
        opResHost.workSpace == 0U || opResHost.workSpaceSize == 0U,
        HCCL_ERROR(
            "invalid op resource ctx, workSpace[%llu], workSpaceSize[%llu] bytes.", opResHost.workSpace,
            opResHost.workSpaceSize),
        CCU_E_PARA);
    return CCU_SUCCESS;
}

CcuResult CopyOpParamToHost(const OpResCtx& opResHost, OpParam& opParamHost)
{
    HCCL_INFO("[CcuKernelLaunch]Obtain OpParam.");
    const void* opParamSrc = reinterpret_cast<const void*>(opResHost.algInfo[0].opParam);
    const auto copyRet = memcpy_s(&opParamHost, sizeof(OpParam), opParamSrc, sizeof(OpParam));
    CHK_PRT_RET(
        copyRet != EOK,
        HCCL_ERROR(
            "[CcuKernelLaunch] memcpy_s OpParam failed, ret[%d], src[%p], size[%zu].", copyRet, opParamSrc,
            sizeof(OpParam)),
        CCU_E_INTERNAL);
    CHK_PRT_RET(
        opParamHost.resCtx == nullptr || opParamHost.ctxSize == 0U,
        HCCL_ERROR("invalid ccu op resource ctx, resCtx[%p], ctxSize[%llu].", opParamHost.resCtx, opParamHost.ctxSize),
        CCU_E_PARA);
    return CCU_SUCCESS;
}

CcuResult LoadResourceCtx(const OpParam& opParamHost, AlgResourceCtxSerializable& resourceCtx)
{
    HCCL_INFO("[CcuKernelLaunch]Obtain resCtx.");
    auto* resCtx = static_cast<char*>(opParamHost.resCtx);
    std::vector<char> seq(opParamHost.ctxSize);
    HCCL_INFO("[CcuKernelLaunch]Start memcpy_s H2H.");
    const auto copyRet = memcpy_s(seq.data(), opParamHost.ctxSize, resCtx, opParamHost.ctxSize);
    CHK_PRT_RET(
        copyRet != EOK,
        HCCL_ERROR(
            "[CcuKernelLaunch] memcpy_s failed, ret[%d], dst[%p], src[%p], size[%llu].", copyRet, seq.data(), resCtx,
            opParamHost.ctxSize),
        CCU_E_INTERNAL);
    HCCL_INFO("[CcuKernelLaunch]Start resourceCtx DeSerialize.");
    resourceCtx.DeSerialize(seq);
    return CCU_SUCCESS;
}

CcuResult LoadHostOpParam(HcclComm comm, const void* opResCtx, OpParam& opParamHost)
{
    std::ostringstream tag;
    tag << "mc2_ccu_host_" << opResCtx;
    void* hostCtx = nullptr;
    uint64_t hostCtxSize = sizeof(OpResCtx);
    CHK_PRT_RET(
        HcclEngineCtxGet(comm, tag.str().c_str(), COMM_ENGINE_CPU, &hostCtx, &hostCtxSize) != HCCL_SUCCESS ||
            hostCtx == nullptr || hostCtxSize < sizeof(OpResCtx),
        HCCL_ERROR("[%s] failed to get valid host OpResCtx.", __func__), CCU_E_INTERNAL);
    OpResCtx opResHost{};
    CCU_CHK_RET(CopyOpResCtxToHost(hostCtx, opResHost, ACL_MEMCPY_HOST_TO_HOST));
    return CopyOpParamToHost(opResHost, opParamHost);
}

CcuResult GetLaunchMissionNum(const AlgResourceCtxSerializable& resourceCtx, uint32_t& missionNum, bool useLegacyThread)
{
    CHK_PRT_RET(resourceCtx.ccuKernels.empty(), HCCL_ERROR("empty ccu kernels"), CCU_E_PARA);
    CHK_PRT_RET(
        resourceCtx.kfcServerArgSize != KFC_SERVER_ARG_NUM || resourceCtx.kfcServerArgs.size() < KFC_SERVER_ARG_NUM,
        HCCL_ERROR(
            "invalid kfcServerArgs, kfcServerArgSize[%u], argsSize[%zu], expected argSize[%u] and argsSize at "
            "least[%u].",
            resourceCtx.kfcServerArgSize, resourceCtx.kfcServerArgs.size(), KFC_SERVER_ARG_NUM, KFC_SERVER_ARG_NUM),
        CCU_E_PTR);
    missionNum = static_cast<uint32_t>(resourceCtx.kfcServerArgs[KFC_SERVER_MISSION_NUM_ARG_INDEX]);
    CHK_PRT_RET(
        missionNum == 0U || missionNum > KFC_SERVER_MAX_MISSION_NUM ||
            resourceCtx.kfcServerArgs.size() != missionNum * KFC_SERVER_ARG_NUM,
        HCCL_ERROR(
            "invalid mission layout, missionNum[%u] (valid range [1, %u]), args[%zu], expected args[%zu]", missionNum,
            KFC_SERVER_MAX_MISSION_NUM, resourceCtx.kfcServerArgs.size(),
            static_cast<size_t>(missionNum) * KFC_SERVER_ARG_NUM),
        CCU_E_PARA);
    if (useLegacyThread) {
        // 兼容路径（stream 为空）：threads 仍是 launch 输入，沿用旧版校验
        CHK_PRT_RET(
            resourceCtx.threads.size() < missionNum,
            HCCL_ERROR(
                "insufficient launch handles, missionNum[%u], threads[%zu]", missionNum, resourceCtx.threads.size()),
            CCU_E_PARA);
    }
    const uint64_t xnAddr = resourceCtx.kfcServerArgs[KFC_SERVER_XN_ADDR_ARG_INDEX];
    const uint64_t ckeAddr = resourceCtx.kfcServerArgs[KFC_SERVER_CKE_ADDR_ARG_INDEX];
    for (uint32_t missionIndex = 0; missionIndex < missionNum; ++missionIndex) {
        const size_t offset = missionIndex * KFC_SERVER_ARG_NUM;
        CHK_PRT_RET(
            resourceCtx.kfcServerArgs[offset + KFC_SERVER_XN_ADDR_ARG_INDEX] != xnAddr ||
                resourceCtx.kfcServerArgs[offset + KFC_SERVER_CKE_ADDR_ARG_INDEX] != ckeAddr ||
                resourceCtx.kfcServerArgs[offset + KFC_SERVER_MISSION_NUM_ARG_INDEX] != missionNum ||
                resourceCtx.kfcServerArgs[offset + KFC_SERVER_MISSION_INDEX_ARG_INDEX] != missionIndex,
            HCCL_ERROR(
                "inconsistent KFC launch args for mission[%u], expected xnAddr[0x%llx], ckeAddr[0x%llx], "
                "missionNum[%u], missionIndex[%u], actual xnAddr[0x%llx], ckeAddr[0x%llx], missionNum[%llu], "
                "missionIndex[%llu]",
                missionIndex, static_cast<unsigned long long>(xnAddr), static_cast<unsigned long long>(ckeAddr),
                missionNum, missionIndex,
                static_cast<unsigned long long>(resourceCtx.kfcServerArgs[offset + KFC_SERVER_XN_ADDR_ARG_INDEX]),
                static_cast<unsigned long long>(resourceCtx.kfcServerArgs[offset + KFC_SERVER_CKE_ADDR_ARG_INDEX]),
                static_cast<unsigned long long>(resourceCtx.kfcServerArgs[offset + KFC_SERVER_MISSION_NUM_ARG_INDEX]),
                static_cast<unsigned long long>(
                    resourceCtx.kfcServerArgs[offset + KFC_SERVER_MISSION_INDEX_ARG_INDEX])),
            CCU_E_PARA);
    }
    CHK_PRT_RET(
        resourceCtx.ccuKernels.size() < missionNum,
        HCCL_ERROR(
            "insufficient launch handles, missionNum[%u], kernels[%zu]", missionNum, resourceCtx.ccuKernels.size()),
        CCU_E_PARA);
    return CCU_SUCCESS;
}

void LogKernelLaunchArgs(
    const AlgResourceCtxSerializable& resourceCtx, uint32_t missionIndex, ThreadHandle threadHandle,
    CcuKernelHandle kernelHandle)
{
    const size_t offset = missionIndex * KFC_SERVER_ARG_NUM;
    if (resourceCtx.kfcServerArgs.size() >= offset + KFC_SERVER_ARG_NUM) {
        HCCL_INFO(
            "[CcuKernelLaunch] HcommCcuKernelLaunch args: "
            "mission[%u], threadHandle[0x%llx], kernelHandle[0x%llx], argSize[%u], "
            "xnAddr[0x%llx], ckeAddr[0x%llx], dieNum[%llu], missionNum[%llu], "
            "missionIndex[%llu], token[%llu]",
            missionIndex, static_cast<unsigned long long>(threadHandle), static_cast<unsigned long long>(kernelHandle),
            resourceCtx.kfcServerArgSize, static_cast<unsigned long long>(resourceCtx.kfcServerArgs[offset]),
            static_cast<unsigned long long>(resourceCtx.kfcServerArgs[offset + 1]),
            static_cast<unsigned long long>(resourceCtx.kfcServerArgs[offset + 2]),
            static_cast<unsigned long long>(resourceCtx.kfcServerArgs[offset + 3]),
            static_cast<unsigned long long>(resourceCtx.kfcServerArgs[offset + 4]),
            static_cast<unsigned long long>(resourceCtx.kfcServerArgs[offset + 5]));
    } else {
        HCCL_INFO(
            "[CcuKernelLaunch] HcommCcuKernelLaunch args: "
            "threadHandle[0x%llx], kernelHandle[0x%llx], argSize[%u], kfcServerArgsSize[%zu]",
            static_cast<unsigned long long>(threadHandle), static_cast<unsigned long long>(kernelHandle),
            resourceCtx.kfcServerArgSize, resourceCtx.kfcServerArgs.size());
    }
}
} // namespace

namespace {
static CcuResult ResolveStreamFromCcuThread(HcclComm comm, ThreadHandle threadHandle, aclrtStream& stream)
{
    ThreadResTypeStream streamRes = nullptr;
    HcclResult streamRet = HcclThreadResGetInfo(
        comm, threadHandle, THREAD_RES_TYPE_STREAM, sizeof(ThreadResTypeStream), reinterpret_cast<void**>(&streamRes));
    CHK_PRT_RET(
        streamRet != HCCL_SUCCESS,
        HCCL_ERROR(
            "[CcuKernelLaunch] resolve stream from thread failed, threadHandle[0x%llx], ret[%d]",
            static_cast<unsigned long long>(threadHandle), streamRet),
        CCU_E_INTERNAL);
    CHK_PRT_RET(
        streamRes == nullptr,
        HCCL_ERROR(
            "[CcuKernelLaunch] resolved stream is nullptr, threadHandle[0x%llx]",
            static_cast<unsigned long long>(threadHandle)),
        CCU_E_PTR);
    stream = streamRes;
    return CCU_SUCCESS;
}

CcuResult ValidateMissionStreams(void** streams, size_t streamCount, uint32_t missionNum)
{
    CHK_PRT_RET(streams == nullptr, HCCL_ERROR("streams is nullptr"), CCU_E_PTR);
    CHK_PRT_RET(
        streamCount < missionNum,
        HCCL_ERROR("[CcuKernelLaunch] streamCount[%u] is less than missionNum[%u].", streamCount, missionNum),
        CCU_E_PARA);
    for (uint32_t i = 0; i < missionNum; ++i) {
        void* stream = streams[i];
        CHK_PRT_RET(
            stream == nullptr, HCCL_ERROR("[CcuKernelLaunch] stream for mission[%u] is nullptr.", i), CCU_E_PTR);
        for (uint32_t j = 0; j < i; ++j) {
            CHK_PRT_RET(
                stream == streams[j], HCCL_ERROR("[CcuKernelLaunch] missions[%u] and [%u] use the same stream.", i, j),
                CCU_E_PARA);
        }
    }
    return CCU_SUCCESS;
}

CcuResult LaunchCcuKernel(const HcclComm comm, aclrtStream stream, const OpParam& opParamHost)
{
    CHK_PRT_RET(comm == nullptr, HCCL_ERROR("[%s] comm is nullptr.", __func__), CCU_E_PTR);
    // stream 非空：用 HcclThreadAcquireWithStream 将用户 stream 封装为通信 thread；
    // stream 为空：走资源上下文中预分配 threads 的流程。
    const bool useLegacyThread = (stream == nullptr);
    AlgResourceCtxSerializable resourceCtx;
    CcuResult ret = LoadResourceCtx(opParamHost, resourceCtx);
    if (ret != CCU_SUCCESS) {
        return ret;
    }
    uint32_t missionNum = 0;
    ret = GetLaunchMissionNum(resourceCtx, missionNum, useLegacyThread);
    if (ret != CCU_SUCCESS) {
        return ret;
    }
    HCCL_INFO(
        "[CcuKernelLaunch] start [%u] KFC server missions, stream[%p], mode[%s].", missionNum, stream,
        useLegacyThread ? "legacy-preallocated-thread" : "stream-acquired-thread");
    const bool collectLaunchInfo = HcclCheckLogLevel(HCCL_LOG_INFO, HCCL_LOG_MASK);
    std::stringstream ssLaunchInfo;
    for (uint32_t missionIndex = 0; missionIndex < missionNum; ++missionIndex) {
        ThreadHandle threadHandle = 0;
        if (useLegacyThread) {
            threadHandle = resourceCtx.threads[missionIndex];
        } else {
            HcclResult acquireRet = HcclThreadAcquireWithStream(
                comm, COMM_ENGINE_CCU, stream, resourceCtx.notifyNumOnMainThread, &threadHandle);
            if (acquireRet != HCCL_SUCCESS) {
                HCCL_ERROR(
                    "[CcuKernelLaunch] mission[%u] HcclThreadAcquireWithStream failed, ret[%d], stream[%p].",
                    missionIndex, acquireRet, stream);
                return static_cast<CcuResult>(acquireRet);
            }
        }
        const CcuKernelHandle kernelHandle = resourceCtx.ccuKernels[missionIndex];
        CHK_PRT_RET(
            threadHandle == 0 || kernelHandle == 0,
            HCCL_ERROR(
                "invalid launch handles for mission[%u], threadHandle[0x%llx], kernelHandle[0x%llx], expected "
                "non-zero handles.",
                missionIndex, static_cast<unsigned long long>(threadHandle),
                static_cast<unsigned long long>(kernelHandle)),
            CCU_E_PARA);
        LogKernelLaunchArgs(resourceCtx, missionIndex, threadHandle, kernelHandle);
        const void* kfcArgs =
            static_cast<const void*>(resourceCtx.kfcServerArgs.data() + missionIndex * KFC_SERVER_ARG_NUM);
        // 按芯片版本选 launch 通路：Ascend950(CCU_V1)走asc-comm launch；Ascend960(CCU_V2)走hcomm launch。
        if (GetCcuVersion() == CcuVersion::CCU_V1) {
            aclrtStream launchStream = nullptr;
            ret = ResolveStreamFromCcuThread(comm, threadHandle, launchStream);
            if (ret != CCU_SUCCESS) {
                return ret;
            }
            if (collectLaunchInfo) {
                ssLaunchInfo << "mission[" << missionIndex << "] stream[" << launchStream << "] kernelHandle[0x"
                             << std::hex << static_cast<unsigned long long>(kernelHandle) << std::dec << "] argSize["
                             << resourceCtx.kfcServerArgSize << " bytes]; ";
            }
            const ccu_result launchRet = asccomm_ccu_kernel_launch(
                reinterpret_cast<ccu_launch_stream>(launchStream), kernelHandle, kfcArgs, resourceCtx.kfcServerArgSize);
            ret = static_cast<CcuResult>(launchRet);
        } else {
            ret = HcommCcuKernelLaunch(threadHandle, kernelHandle, kfcArgs, resourceCtx.kfcServerArgSize);
        }
        if (ret != CCU_SUCCESS) {
            HCCL_ERROR("[CcuKernelLaunch] mission[%u] launch failed, ret[%d]", missionIndex, ret);
            return ret;
        }
    }
    if (collectLaunchInfo) {
        HCCL_RUN_INFO("[MC2_DATAPLANE] asccomm ccu kernel launch: %s", ssLaunchInfo.str().c_str());
    }
    return CCU_SUCCESS;
}

CcuResult LaunchCcuKernel(HcclComm comm, void** streams, size_t streamCount, const OpParam& opParamHost)
{
    CHK_PRT_RET(comm == nullptr, HCCL_ERROR("[%s] comm is nullptr.", __func__), CCU_E_PTR);
    // streamCount 非0：用 HcclThreadAcquireWithStream 将用户 stream 封装为通信 thread；
    // streamCount 为0：走资源上下文中预分配 threads 的流程。
    const bool useLegacyThread = (streamCount == 0U);
    AlgResourceCtxSerializable resourceCtx;
    CcuResult ret = LoadResourceCtx(opParamHost, resourceCtx);
    if (ret != CCU_SUCCESS) {
        return ret;
    }
    uint32_t missionNum = 0;
    ret = GetLaunchMissionNum(resourceCtx, missionNum, useLegacyThread);
    if (ret != CCU_SUCCESS) {
        return ret;
    }
    if (!useLegacyThread) {
        ret = ValidateMissionStreams(streams, streamCount, missionNum);
        if (ret != CCU_SUCCESS) {
            return ret;
        }
    }
    const bool collectLaunchInfo = HcclCheckLogLevel(HCCL_LOG_INFO, HCCL_LOG_MASK);
    std::stringstream ssLaunchInfo;
    for (uint32_t missionIndex = 0; missionIndex < missionNum; ++missionIndex) {
        ThreadHandle threadHandle = 0;
        if (useLegacyThread) {
            threadHandle = resourceCtx.threads[missionIndex];
        } else {
            auto stream = streams[missionIndex];
            HcclResult acquireRet = HcclThreadAcquireWithStream(
                comm, COMM_ENGINE_CCU, stream, resourceCtx.notifyNumOnMainThread, &threadHandle);
            if (acquireRet != HCCL_SUCCESS) {
                HCCL_ERROR(
                    "[CcuKernelLaunch] mission[%u] HcclThreadAcquireWithStream failed, ret[%d], stream[%p].",
                    missionIndex, acquireRet, stream);
                return static_cast<CcuResult>(acquireRet);
            }
        }
        const CcuKernelHandle kernelHandle = resourceCtx.ccuKernels[missionIndex];
        CHK_PRT_RET(
            threadHandle == 0 || kernelHandle == 0,
            HCCL_ERROR(
                "invalid launch handles for mission[%u], threadHandle[0x%llx], kernelHandle[0x%llx], expected "
                "non-zero handles.",
                missionIndex, static_cast<unsigned long long>(threadHandle),
                static_cast<unsigned long long>(kernelHandle)),
            CCU_E_PARA);
        LogKernelLaunchArgs(resourceCtx, missionIndex, threadHandle, kernelHandle);
        const void* kfcArgs =
            static_cast<const void*>(resourceCtx.kfcServerArgs.data() + missionIndex * KFC_SERVER_ARG_NUM);
        // 按芯片版本选 launch 通路：Ascend950(CCU_V1)走asc-comm launch；Ascend960(CCU_V2)走hcomm launch。
        if (GetCcuVersion() == CcuVersion::CCU_V1) {
            aclrtStream launchStream = nullptr;
            ret = ResolveStreamFromCcuThread(comm, threadHandle, launchStream);
            if (ret != CCU_SUCCESS) {
                return ret;
            }
            if (collectLaunchInfo) {
                ssLaunchInfo << "mission[" << missionIndex << "] stream[" << launchStream << "] kernelHandle[0x"
                             << std::hex << static_cast<unsigned long long>(kernelHandle) << std::dec << "] argSize["
                             << resourceCtx.kfcServerArgSize << " bytes]; ";
            }
            const ccu_result launchRet = asccomm_ccu_kernel_launch(
                reinterpret_cast<ccu_launch_stream>(launchStream), kernelHandle, kfcArgs, resourceCtx.kfcServerArgSize);
            ret = static_cast<CcuResult>(launchRet);
        } else {
            ret = HcommCcuKernelLaunch(threadHandle, kernelHandle, kfcArgs, resourceCtx.kfcServerArgSize);
        }
        if (ret != CCU_SUCCESS) {
            HCCL_ERROR("[CcuKernelLaunch] mission[%u] launch failed, ret[%d]", missionIndex, ret);
            return ret;
        }
    }
    if (collectLaunchInfo) {
        HCCL_RUN_INFO("[MC2_DATAPLANE] asccomm ccu kernel launch: %s", ssLaunchInfo.str().c_str());
    }
    return CCU_SUCCESS;
}

CcuResult LaunchCcuKernelCapture(const HcclComm comm, aclrtStream stream, const OpParam& opParamHost)
{
    AlgResourceCtxSerializable resourceCtx;
    CcuResult ret = LoadResourceCtx(opParamHost, resourceCtx);
    if (ret != CCU_SUCCESS) {
        return ret;
    }
    uint32_t missionNum = 0;
    // capture 复用资源准备阶段的预分配 threads，不在用户主流上重新申请通信 thread，
    // 因此按 legacy 线程布局校验 launch 输入。
    ret = GetLaunchMissionNum(resourceCtx, missionNum, true);
    if (ret != CCU_SUCCESS) {
        return ret;
    }
    // 此helper处理索引1及之后的流；opbase在同步阶段已将全部KFC辅流（含threads[0]）加入捕获图。
    if (resourceCtx.threads.size() > 1U) {
        HcclResult captureRet = CaptureSlaveStreams(comm, stream, resourceCtx.threads);
        if (captureRet != HCCL_SUCCESS) {
            HCCL_ERROR("[CcuKernelLaunch] CaptureSlaveStreams failed, ret[%d], stream[%p].", captureRet, stream);
            return static_cast<CcuResult>(captureRet);
        }
    }
    HCCL_INFO(
        "[CcuKernelLaunch] start [%u] KFC server missions, stream[%p], mode[capture-preallocated-thread].", missionNum,
        stream);
    const bool collectLaunchInfo = HcclCheckLogLevel(HCCL_LOG_INFO, HCCL_LOG_MASK);
    std::stringstream ssLaunchInfo;
    for (uint32_t missionIndex = 0; missionIndex < missionNum; ++missionIndex) {
        const ThreadHandle threadHandle = resourceCtx.threads[missionIndex];
        const CcuKernelHandle kernelHandle = resourceCtx.ccuKernels[missionIndex];
        CHK_PRT_RET(
            threadHandle == 0 || kernelHandle == 0,
            HCCL_ERROR(
                "invalid launch handles for mission[%u], threadHandle[0x%llx], kernelHandle[0x%llx], expected "
                "non-zero handles.",
                missionIndex, static_cast<unsigned long long>(threadHandle),
                static_cast<unsigned long long>(kernelHandle)),
            CCU_E_PARA);
        LogKernelLaunchArgs(resourceCtx, missionIndex, threadHandle, kernelHandle);
        const void* kfcArgs =
            static_cast<const void*>(resourceCtx.kfcServerArgs.data() + missionIndex * KFC_SERVER_ARG_NUM);
        // capture与普通launch保持一致，使用注册kernel时对应的数据面。
        if (GetCcuVersion() == CcuVersion::CCU_V1) {
            aclrtStream launchStream = nullptr;
            ret = ResolveStreamFromCcuThread(comm, threadHandle, launchStream);
            if (ret != CCU_SUCCESS) {
                return ret;
            }
            if (collectLaunchInfo) {
                ssLaunchInfo << "mission[" << missionIndex << "] stream[" << launchStream << "] kernelHandle[0x"
                             << std::hex << static_cast<unsigned long long>(kernelHandle) << std::dec << "] argSize["
                             << resourceCtx.kfcServerArgSize << " bytes]; ";
            }
            ret = static_cast<CcuResult>(asccomm_ccu_kernel_launch(
                reinterpret_cast<ccu_launch_stream>(launchStream), kernelHandle, kfcArgs,
                resourceCtx.kfcServerArgSize));
        } else {
            ret = HcommCcuKernelLaunch(threadHandle, kernelHandle, kfcArgs, resourceCtx.kfcServerArgSize);
        }
        if (ret != CCU_SUCCESS) {
            HCCL_ERROR("[CcuKernelLaunch] mission[%u] launch failed, ret[%d]", missionIndex, ret);
            return ret;
        }
    }
    if (collectLaunchInfo) {
        HCCL_RUN_INFO("[MC2_DATAPLANE] asccomm ccu kernel launch: %s", ssLaunchInfo.str().c_str());
    }
    return CCU_SUCCESS;
}
bool IsCcuGraphCapture(aclrtStream stream, CcuResult& ret)
{
    aclmdlRICaptureStatus captureStatus = ACL_MODEL_RI_CAPTURE_STATUS_NONE;
    u64 modelId = 0;
    bool isCapture = false;
    const HcclResult captureRet = haclrtGetCaptureInfo(stream, captureStatus, modelId, isCapture);
    if (captureRet != HCCL_SUCCESS) {
        HCCL_ERROR("[%s] haclrtGetCaptureInfo failed, ret[%d], stream[%p].", __func__, captureRet, stream);
        ret = static_cast<CcuResult>(captureRet);
        return false;
    }
    ret = CCU_SUCCESS;
    return isCapture;
}
} // namespace

namespace {
constexpr uint16_t MC2_AICPU_HCCL_DEFAULT_TIME = 1836U;
constexpr uint32_t MC2_AICPU_PARAM_LEN = 32U;
constexpr char MC2_AICPU_SERVER_SO_NAME[] = "libmc2_server.so";
constexpr char MC2_AICPU_SERVER_KERNEL_NAME[] = "Mc2ServerKernel";

struct Mc2AicpuHostArgs {
    uint64_t ctxArgs[2];
    char soName[MC2_AICPU_PARAM_LEN];
    char kernelName[MC2_AICPU_PARAM_LEN];
    char opName[MC2_AICPU_PARAM_LEN];
};
static_assert(offsetof(Mc2AicpuHostArgs, soName) == sizeof(uint64_t) * 2U, "ctxArgs must precede soName");

HcclResult Mc2GetAicpuTimeout(uint16_t* time)
{
    CHK_PTR_NULL(time);
    CHK_RET(InitEnvConfig());

    uint32_t opExecuteTimeoutMs = 0;
    if (aclrtGetOpExecuteTimeout(&opExecuteTimeoutMs) != ACL_SUCCESS) {
        HCCL_ERROR("[Mc2GetAicpuTimeout, %s] failed to get op execute timeout.", __func__);
        return HCCL_E_RUNTIME;
    }
    const double opExecuteTimeoutS = static_cast<double>(opExecuteTimeoutMs) / 1000.0;

    double hcclTimeoutS = static_cast<double>(MC2_AICPU_HCCL_DEFAULT_TIME);
    double externalHcclTimeoutS = 0.0;
    if (GetExternalInputExecTimeout(externalHcclTimeoutS)) {
        hcclTimeoutS = externalHcclTimeoutS;
    }

    const double totalTimeoutS = opExecuteTimeoutS + hcclTimeoutS;
    constexpr uint16_t maxLaunchTimeout = std::numeric_limits<uint16_t>::max() - 1U;
    const double maxTimeout = static_cast<double>(maxLaunchTimeout);
    const uint16_t launchTimeout =
        totalTimeoutS >= maxTimeout ? maxLaunchTimeout : static_cast<uint16_t>(std::lround(totalTimeoutS));
    if (totalTimeoutS > maxTimeout) {
        HCCL_WARNING(
            "[Mc2GetAicpuTimeout] timeout[%f]s exceeds max[%u]s, clamp to %u.", totalTimeoutS, maxLaunchTimeout,
            launchTimeout);
    }
    *time = launchTimeout;
    HCCL_INFO(
        "[Mc2GetAicpuTimeout] opExecuteTimeout is %ums, hcclTimeout is %fs, launchTimeout is %us.", opExecuteTimeoutMs,
        hcclTimeoutS, *time);
    return HCCL_SUCCESS;
}

HcclResult Mc2PrepareAicpuHostArgs(Mc2AicpuHostArgs& hostArgs, void* opResCtx)
{
    hostArgs = {};
    hostArgs.ctxArgs[0] = HcclApi::MC2_AICPU_SIMPLE_CTX_PROTOCOL;
    hostArgs.ctxArgs[1] = reinterpret_cast<uint64_t>(opResCtx);

    int32_t soRet = strcpy_s(hostArgs.soName, sizeof(hostArgs.soName), MC2_AICPU_SERVER_SO_NAME);
    int32_t kernelRet = strcpy_s(hostArgs.kernelName, sizeof(hostArgs.kernelName), MC2_AICPU_SERVER_KERNEL_NAME);
    int32_t opRet = strcpy_s(hostArgs.opName, sizeof(hostArgs.opName), MC2_AICPU_SERVER_KERNEL_NAME);
    CHK_PRT_RET(
        (soRet != EOK) || (kernelRet != EOK) || (opRet != EOK),
        HCCL_ERROR(
            "[%s] fill so/kernel/op name failed, soRet[%d], kernelRet[%d], opRet[%d].", __func__, soRet, kernelRet,
            opRet),
        HCCL_E_INTERNAL);
    return HCCL_SUCCESS;
}
} // namespace

HcclResult LaunchAicpuKernel(aclrtStream stream, void* opResCtx)
{
    std::unique_ptr<Mc2AicpuHostArgs> hostArgs = std::make_unique<Mc2AicpuHostArgs>();
    CHK_RET(Mc2PrepareAicpuHostArgs(*hostArgs, opResCtx));

    rtAicpuArgsEx_t aicpuArgs = {};
    aicpuArgs.args = hostArgs.get();
    aicpuArgs.argsSize = static_cast<uint32_t>(sizeof(Mc2AicpuHostArgs));
    aicpuArgs.soNameAddrOffset = static_cast<uint32_t>(offsetof(Mc2AicpuHostArgs, soName));
    aicpuArgs.kernelNameAddrOffset = static_cast<uint32_t>(offsetof(Mc2AicpuHostArgs, kernelName));
    aicpuArgs.isNoNeedH2DCopy = false;

    uint16_t time = 0;
    CHK_RET(Mc2GetAicpuTimeout(&time));
    aicpuArgs.timeout = time;

    const uint32_t launchBlocks = 1U;
    const uint64_t launchBeginTime = BeginMc2KernelProfiling();
    rtError_t rtRet = rtAicpuKernelLaunchExWithArgs(
        KERNEL_TYPE_AICPU_KFC, MC2_AICPU_SERVER_KERNEL_NAME, launchBlocks, &aicpuArgs, nullptr, stream,
        RT_KERNEL_USE_SPECIAL_TIMEOUT);
    CHK_PRT_RET(
        rtRet != RT_ERROR_NONE,
        HCCL_ERROR(
            "[%s] rtAicpuKernelLaunchExWithArgs failed, ret[%d], kernelName[%s], numBlocks[%u], stream[%p].", __func__,
            rtRet, MC2_AICPU_SERVER_KERNEL_NAME, launchBlocks, stream),
        HCCL_E_RUNTIME);

    ReportMc2Kernel(stream, launchBeginTime, MC2_AICPU_SERVER_KERNEL_NAME);

    HCCL_INFO(
        "[LaunchAicpuKernel] %s launch successfully, numBlocks is %u, ctx is %p.", MC2_AICPU_SERVER_KERNEL_NAME,
        launchBlocks, opResCtx);
    return HCCL_SUCCESS;
}

CcuResult CcuGetLaunchThreads(HcclComm comm, const void* opResCtx, uint64_t** threads, uint32_t* threadNum)
{
    CHK_PRT_RET(threads == nullptr, HCCL_ERROR("[%s] threads is nullptr.", __func__), CCU_E_PTR);
    CHK_PRT_RET(threadNum == nullptr, HCCL_ERROR("[%s] threadNum is nullptr.", __func__), CCU_E_PTR);
    CHK_PRT_RET(comm == nullptr, HCCL_ERROR("[%s] comm is nullptr.", __func__), CCU_E_PTR);
    CHK_PRT_RET(opResCtx == nullptr, HCCL_ERROR("[%s] opResCtx is nullptr.", __func__), CCU_E_PTR);
    uint32_t rankSize = 0U;
    CHK_PRT_RET(
        HcclGetRankSize(comm, &rankSize) != HCCL_SUCCESS, HCCL_ERROR("[%s] failed to get rank size.", __func__),
        CCU_E_INTERNAL);
    // 单 Rank 不创建 CCU launch 资源，仅跳过同步查询，保留后续 launch 的原有处理。
    if (rankSize == 1U) {
        return CCU_SUCCESS;
    }
    OpParam opParamHost{};
    AlgResourceCtxSerializable resourceCtx;
    CCU_CHK_RET(LoadHostOpParam(comm, opResCtx, opParamHost));
    CCU_CHK_RET(LoadResourceCtx(opParamHost, resourceCtx));
    uint32_t missionNum = 0U;
    CCU_CHK_RET(GetLaunchMissionNum(resourceCtx, missionNum, true));
    auto* launchThreads = static_cast<uint64_t*>(std::malloc(missionNum * sizeof(uint64_t)));
    CHK_PRT_RET(
        launchThreads == nullptr,
        HCCL_ERROR("[%s] allocate thread array failed, missionNum[%u].", __func__, missionNum), CCU_E_INTERNAL);
    for (uint32_t i = 0; i < missionNum; ++i) {
        launchThreads[i] = resourceCtx.threads[i];
    }
    if (HcclCheckLogLevel(HCCL_LOG_INFO)) {
        std::stringstream ssThreads;
        for (uint32_t i = 0; i < missionNum; ++i) {
            if (i > 0) {
                ssThreads << ",";
            }
            ssThreads << "0x" << std::hex << launchThreads[i];
        }
        HCCL_INFO(
            "[CCU_STREAM_SYNC][asc] get_thread success, opResCtx[%p], missionNum[%u], threads[%s].", opResCtx,
            missionNum, ssThreads.str().c_str());
    }
    *threads = launchThreads;
    *threadNum = missionNum;
    return CCU_SUCCESS;
}

CcuResult CcuKernelLaunch(const HcclComm comm, void* opResCtx)
{
    CHK_PRT_RET(comm == nullptr, HCCL_ERROR("[%s] comm is nullptr.", __func__), CCU_E_PTR);
    CHK_PRT_RET(opResCtx == nullptr, HCCL_ERROR("[%s] opResCtx is nullptr.", __func__), CCU_E_PTR);

    OpParam opParamHost{};
    CCU_CHK_RET(LoadHostOpParam(comm, opResCtx, opParamHost));
    CcuResult ret = CCU_SUCCESS;
    const bool isCapture = IsCcuGraphCapture(opParamHost.stream, ret);
    if (ret != CCU_SUCCESS) {
        return ret;
    }
    if (isCapture) {
        // 图捕获时传入用户主流，把 CCU 从流加入主流对应的捕获图中。
        return LaunchCcuKernelCapture(comm, opParamHost.stream, opParamHost);
    } else {
        // 传入空的 stream，默认走资源上下文中预分配 threads 的旧流程。
        return LaunchCcuKernel(comm, nullptr, opParamHost);
    }
}

HcclResult __attribute__((visibility("default"))) CheckOpResSufficient(HcclComm comm, uint8_t ccType, void* ccArgs)
{
    CHK_PTR_NULL(comm);
    CHK_PTR_NULL(ccArgs);
    HcclResult ret = HcclAllocCcResByArgsImpl(comm, ccType, ccArgs);
    HCCL_RUN_INFO(
        "[CheckOpResSufficient] finished, comm[%p], ccType[%u], ccArgs[%p], ret[%d].", comm, ccType, ccArgs, ret);
    return ret;
}

extern "C" {
uint32_t __attribute__((visibility("default"))) Mc2GetCcArgs(void** ccArgs)
{
    CHK_PTR_NULL(ccArgs);
    auto* args = new (std::nothrow) Mc2OpArgs();
    CHK_PRT_RET(args == nullptr, HCCL_ERROR("[Mc2GetCcArgs] allocate args failed"), HCCL_E_INTERNAL);
    *ccArgs = args;
    return HCCL_SUCCESS;
}

uint32_t __attribute__((visibility("default"))) Mc2FreeCcArgs(void* ccArgs)
{
    CHK_PTR_NULL(ccArgs);
    delete static_cast<Mc2OpArgs*>(ccArgs);
    return HCCL_SUCCESS;
}

uint32_t __attribute__((visibility("default"))) Mc2SetCcCommEngine(void* ccArgs, uint8_t commEngine)
{
    CHK_PTR_NULL(ccArgs);
    if (commEngine != static_cast<uint8_t>(OpExecuteConfig::CCU_MS) &&
        commEngine != static_cast<uint8_t>(OpExecuteConfig::CCU_SCHED) &&
        commEngine != static_cast<uint8_t>(OpExecuteConfig::AICPU_TS)) {
        HCCL_ERROR(
            "[Mc2SetCcCommEngine] unsupported commEngine[%u], supported values are CCU_MS(%u), CCU_SCHED(%u) and "
            "AICPU_TS(%u)",
            commEngine, static_cast<uint8_t>(OpExecuteConfig::CCU_MS), static_cast<uint8_t>(OpExecuteConfig::CCU_SCHED),
            static_cast<uint8_t>(OpExecuteConfig::AICPU_TS));
        return HCCL_E_NOT_SUPPORT;
    }
    auto* args = static_cast<Mc2OpArgs*>(ccArgs);
    args->commEngine = commEngine;
    args->version = GetMc2LaunchVersionByCommEngine(commEngine);
    return HCCL_SUCCESS;
}

uint32_t __attribute__((visibility("default"))) Mc2SetCcAlgConfig(void* ccArgs, const char* algConfig)
{
    CHK_PTR_NULL(ccArgs);
    CHK_PTR_NULL(algConfig);
    // algConfig最终要装入Mc2CcTilingInner::algConfig[ALG_CONFIG_SIZE]，
    // 超长在设置阶段就以E_PARA拒绝，避免延迟到BuildMc2CcTiling的strcpy_s才失败
    const size_t algConfigLen = strlen(algConfig);
    if (algConfigLen >= ALG_CONFIG_SIZE) {
        HCCL_ERROR("[Mc2SetCcAlgConfig] algConfig length[%zu] exceeds max[%u]", algConfigLen, ALG_CONFIG_SIZE);
        return HCCL_E_PARA;
    }
    auto* args = static_cast<Mc2OpArgs*>(ccArgs);
    args->algConfig = algConfig;
    return HCCL_SUCCESS;
}

uint32_t __attribute__((visibility("default"))) Mc2SetCcSrcDataType(void* ccArgs, uint8_t srcDataType)
{
    CHK_PTR_NULL(ccArgs);
    CHK_RET(HcomCheckDataType(static_cast<HcclDataType>(srcDataType)));
    auto* args = static_cast<Mc2OpArgs*>(ccArgs);
    args->srcDataType = static_cast<HcclDataType>(srcDataType);
    return HCCL_SUCCESS;
}

uint32_t __attribute__((visibility("default"))) Mc2SetCcDstDataType(void* ccArgs, uint8_t dstDataType)
{
    CHK_PTR_NULL(ccArgs);
    CHK_RET(HcomCheckDataType(static_cast<HcclDataType>(dstDataType)));
    auto* args = static_cast<Mc2OpArgs*>(ccArgs);
    args->dstDataType = static_cast<HcclDataType>(dstDataType);
    return HCCL_SUCCESS;
}

uint32_t __attribute__((visibility("default"))) Mc2SetCcReduceType(void* ccArgs, uint8_t reduceType)
{
    CHK_PTR_NULL(ccArgs);
    CHK_RET(HcomCheckReductionOp(static_cast<HcclReduceOp>(reduceType)));
    auto* args = static_cast<Mc2OpArgs*>(ccArgs);
    args->reduceType = static_cast<HcclReduceOp>(reduceType);
    return HCCL_SUCCESS;
}

uint32_t __attribute__((visibility("default"))) Mc2SetCcDataLenRange(void* ccArgs, uint64_t minLen, uint64_t maxLen)
{
    CHK_PTR_NULL(ccArgs);
    if (minLen > maxLen) {
        HCCL_ERROR(
            "[Mc2SetCcDataLenRange] invalid range: minLen[%llu] > maxLen[%llu]",
            static_cast<unsigned long long>(minLen), static_cast<unsigned long long>(maxLen));
        return HCCL_E_PARA;
    }
    auto* args = static_cast<Mc2OpArgs*>(ccArgs);
    args->dataLenMin = minLen;
    args->dataLenMax = maxLen;
    return HCCL_SUCCESS;
}

uint32_t __attribute__((visibility("default"))) Mc2AcquireCcResCtx(
    HcclComm comm, uint8_t ccType, void* ccArgs, void** ccResCtx, uint32_t* ccResCtxSize)
{
    CHK_PTR_NULL(comm);
    CHK_PTR_NULL(ccArgs);
    CHK_PTR_NULL(ccResCtx);
    CHK_PTR_NULL(ccResCtxSize);
    *ccResCtx = nullptr;
    *ccResCtxSize = 0U;

    auto* args = static_cast<Mc2OpArgs*>(ccArgs);
    HCCL_INFO(
        "[Mc2AcquireCcResCtx] start, comm[%p], ccType[%u], args[%p], version[%u], commEngine[%u], "
        "srcDataType[%u], dstDataType[%u], reduceType[%u], algConfig[%s].",
        comm, ccType, ccArgs, static_cast<uint32_t>(args->version), args->commEngine,
        static_cast<uint32_t>(args->srcDataType), static_cast<uint32_t>(args->dstDataType),
        static_cast<uint32_t>(args->reduceType), args->algConfig.c_str());
    const HcclApi::Mc2LaunchVersion expectedVersion = GetMc2LaunchVersionByCommEngine(args->commEngine);
    if (args->version != expectedVersion) {
        HCCL_ERROR(
            "[Mc2AcquireCcResCtx] unsupported args version[%u], expected[%u] for commEngine[%u].",
            static_cast<uint32_t>(args->version), static_cast<uint32_t>(expectedVersion), args->commEngine);
        return HCCL_E_NOT_SUPPORT;
    }
    CHK_RET(CheckMc2CcDeviceType(__func__));

    if (args->commEngine == static_cast<uint8_t>(OpExecuteConfig::CCU_MS) ||
        args->commEngine == static_cast<uint8_t>(OpExecuteConfig::CCU_SCHED)) {
        return Mc2AcquireCcResCtxCcu(comm, ccType, *args, ccResCtx, ccResCtxSize);
    } else if (args->commEngine == static_cast<uint8_t>(OpExecuteConfig::AICPU_TS)) {
        return Mc2AcquireCcResCtxAicpu(comm, ccType, ccArgs, ccResCtx, ccResCtxSize);
    }

    HCCL_ERROR(
        "[Mc2AcquireCcResCtx] unsupported commEngine[%u], supported values are CCU_MS(%u), CCU_SCHED(%u) and "
        "AICPU_TS(%u)",
        args->commEngine, static_cast<uint8_t>(OpExecuteConfig::CCU_MS),
        static_cast<uint8_t>(OpExecuteConfig::CCU_SCHED), static_cast<uint8_t>(OpExecuteConfig::AICPU_TS));
    return HCCL_E_NOT_SUPPORT;
}

uint32_t __attribute__((visibility("default"))) Mc2CcKernelLaunch(void* stream, void* ccResCtx, uint32_t ccResCtxSize)
{
    CHK_PTR_NULL(ccResCtx);
    if (ccResCtxSize < sizeof(OpResCtx)) {
        HCCL_ERROR(
            "[Mc2CcKernelLaunch] invalid ccResCtxSize[%u], expected at least[%zu].", ccResCtxSize, sizeof(OpResCtx));
        return HCCL_E_PARA;
    }

    OpResCtx opResHost{};
    CcuResult loadRet = CopyOpResCtxToHost(ccResCtx, opResHost);
    if (loadRet != CCU_SUCCESS) {
        HCCL_ERROR("[Mc2CcKernelLaunch] failed to load OpResCtx, ret[%d].", loadRet);
        return HCCL_E_INTERNAL;
    }

    CHK_RET(CheckMc2CcDeviceType(__func__));

    const CommEngine commEngine = static_cast<CommEngine>(opResHost.commEngine);
    switch (commEngine) {
        case COMM_ENGINE_CCU: {
            // 外层OpResCtx已在入口读回，CCU的OpParam和算法资源均从Host读取。
            OpParam opParamHost{};
            loadRet = CopyOpParamToHost(opResHost, opParamHost);
            if (loadRet != CCU_SUCCESS) {
                HCCL_ERROR("[Mc2CcKernelLaunch] failed to load OpParam, ret[%d].", loadRet);
                return HCCL_E_INTERNAL;
            }
            const HcclComm comm = static_cast<HcclComm>(opParamHost.hcclComm);
            // stream 非空：经 HcclThreadAcquireWithStream 封装为通信 thread（新路径）；
            // stream 为空：兼容老样例，走资源上下文中预分配 threads 的旧流程。
            CcuResult launchRet = LaunchCcuKernel(comm, static_cast<aclrtStream>(stream), opParamHost);
            if (launchRet != CCU_SUCCESS) {
                HCCL_ERROR("[Mc2CcKernelLaunch] CcuKernelLaunch failed, ret[%d].", launchRet);
                return HCCL_E_INTERNAL;
            }
            return HCCL_SUCCESS;
        }
        case COMM_ENGINE_AICPU: {
            CHK_PTR_NULL(stream);
            CHK_RET(LaunchAicpuKernel(stream, ccResCtx));
            return HCCL_SUCCESS;
        }
        default:
            HCCL_ERROR(
                "[Mc2CcKernelLaunch] unsupported commEngine[%d], supported values are CCU and AICPU.",
                static_cast<int>(commEngine));
            return HCCL_E_NOT_SUPPORT;
    }
}

Mc2Result Mc2CcKernelsLaunch(void** streams, size_t streamCount, void* ccResCtx, uint32_t ccResCtxSize)
{
    if (streamCount > 0U) {
        CHK_PTR_NULL(streams);
    }
    CHK_PTR_NULL(ccResCtx);
    if (ccResCtxSize < sizeof(OpResCtx)) {
        HCCL_ERROR(
            "[Mc2CcKernelsLaunch] invalid ccResCtxSize[%u], expected at least[%zu].", ccResCtxSize, sizeof(OpResCtx));
        return HCCL_E_PARA;
    }

    OpResCtx opResHost{};
    CcuResult loadRet = CopyOpResCtxToHost(ccResCtx, opResHost);
    if (loadRet != CCU_SUCCESS) {
        HCCL_ERROR("[Mc2CcKernelsLaunch] failed to load OpResCtx, ret[%d].", loadRet);
        return HCCL_E_INTERNAL;
    }

    CHK_RET(CheckMc2CcDeviceType(__func__));

    const CommEngine commEngine = static_cast<CommEngine>(opResHost.commEngine);
    switch (commEngine) {
        case COMM_ENGINE_CCU: {
            OpParam opParamHost{};
            loadRet = CopyOpParamToHost(opResHost, opParamHost);
            if (loadRet != CCU_SUCCESS) {
                HCCL_ERROR("[Mc2CcKernelsLaunch] failed to load OpParam, ret[%d].", loadRet);
                return HCCL_E_INTERNAL;
            }
            const HcclComm comm = static_cast<HcclComm>(opParamHost.hcclComm);
            const CcuResult launchRet = LaunchCcuKernel(comm, streams, streamCount, opParamHost);
            if (launchRet != CCU_SUCCESS) {
                HCCL_ERROR("[Mc2CcKernelsLaunch] CcuKernelLaunch failed, ret[%d].", launchRet);
                return HCCL_E_INTERNAL;
            }
            return HCCL_SUCCESS;
        }
        case COMM_ENGINE_AICPU: {
            CHK_PRT_RET(
                streamCount == 0U, HCCL_ERROR("[Mc2CcKernelsLaunch] AICPU requires a launch stream."), HCCL_E_PARA);
            const auto stream = streams[0];
            CHK_PTR_NULL(stream);
            CHK_RET(LaunchAicpuKernel(stream, ccResCtx));
            return HCCL_SUCCESS;
        }
        default:
            HCCL_ERROR(
                "[Mc2CcKernelsLaunch] unsupported commEngine[%d], supported values are CCU and AICPU.",
                static_cast<int>(commEngine));
            return HCCL_E_NOT_SUPPORT;
    }
}

namespace {
bool ResolveQueryEngine(uint8_t commEngine, AlgEngine& engine, std::string& errMsg)
{
    switch (static_cast<OpExecuteConfig>(commEngine)) {
        case OpExecuteConfig::CCU_SCHED:
            engine = AlgEngine::CCU;
            return true;
        case OpExecuteConfig::AICPU_TS:
            engine = AlgEngine::AICPU;
            return true;
        case OpExecuteConfig::CCU_MS:
            errMsg = "unsupported commEngine[" + std::to_string(commEngine) +
                     "] (CCU_MS): legacy-link engine, use CCU_SCHED";
            return false;
        default:
            errMsg = "unsupported commEngine[" + std::to_string(commEngine) + "]";
            return false;
    }
}

bool TryWriteJson(char* algs, uint32_t len, const std::string& json)
{
    if (algs == nullptr || len == 0U || json.size() + 1 > len) {
        return false;
    }
    if (memcpy_s(algs, len, json.c_str(), json.size()) != EOK) {
        return false;
    }
    algs[json.size()] = '\0';
    return true;
}

// msg 直接拼入 JSON 不做转义，须免 '"'、'\' 与控制字符
void WriteErrorJson(char* algs, uint32_t len, const std::string& msg)
{
    const std::string json = "{\"count\":0,\"alg_list\":[],\"error_msg\":[\"" + msg + "\"]}";
    if (algs == nullptr || len == 0U) {
        return;
    }
    if (!TryWriteJson(algs, len, json)) {
        algs[0] = '\0';
    }
}

Mc2Result WriteAlgListJson(char* algs, uint32_t len, const std::set<std::string>& uniq)
{
    std::string json = "{\"count\":" + std::to_string(uniq.size()) + ",\"alg_list\":[";
    bool first = true;
    for (const std::string& name : uniq) {
        if (!first) {
            json += ',';
        }
        json += '"';
        json += name;
        json += '"';
        first = false;
    }
    json += "],\"error_msg\":[]}";
    if (!TryWriteJson(algs, len, json)) {
        const std::string msg = "alg list buffer insufficient: need[" + std::to_string(json.size() + 1U) + "] len[" +
                                std::to_string(len) + "], recommended 16K";
        HCCL_ERROR("[WriteAlgListJson] %s", msg.c_str());
        WriteErrorJson(algs, len, msg);
        return HCCL_E_NOT_SUPPORT;
    }
    return HCCL_SUCCESS;
}
} // namespace

Mc2Result __attribute__((visibility("default"))) Mc2GetSupportAlgList(
    HcclComm comm, uint8_t ccType, void* ccArgs, char* algs, uint32_t len)
{
    CHK_PTR_NULL(comm);
    CHK_PTR_NULL(ccArgs);
    CHK_PRT_RET(
        algs == nullptr && len > 0U, HCCL_ERROR("[Mc2GetSupportAlgList] algs is null with len[%u]", len), HCCL_E_PTR);
    const HcclCMDType opType = static_cast<HcclCMDType>(ccType);
    if (!IsSupportedMc2OpType(opType)) {
        HCCL_ERROR(
            "[Mc2GetSupportAlgList] unsupported ccType[%u], supported ccTypes: ALLGATHER, ALLREDUCE, "
            "REDUCE_SCATTER, ALLTOALLV, ALLTOALL, HALF_ALLTOALLV",
            ccType);
        WriteErrorJson(algs, len, "unsupported ccType[" + std::to_string(ccType) + "]");
        return HCCL_E_NOT_SUPPORT;
    }
    auto* args = static_cast<Mc2OpArgs*>(ccArgs);
    AlgEngine engine;
    std::string engineErr;
    if (!ResolveQueryEngine(args->commEngine, engine, engineErr)) {
        HCCL_ERROR("[Mc2GetSupportAlgList] %s, commEngine[%u]", engineErr.c_str(), args->commEngine);
        WriteErrorJson(algs, len, engineErr);
        return HCCL_E_NOT_SUPPORT;
    }

    OpParam opParam{};
    opParam.hcclComm = comm;
    opParam.opType = opType;
    CHK_RET(HcclGetOpExpansionMode(comm, opParam));
    std::unique_ptr<TopoInfoWithNetLayerDetails> topoInfo = std::make_unique<TopoInfoWithNetLayerDetails>();
    CHK_RET(HcclCalcTopoInfo(comm, opParam, topoInfo));

    HCCL_INFO(
        "[Mc2GetSupportAlgList] input: opType[%u], commEngine[%u], srcDataType[%u], reduceType[%u], "
        "lenMin[%llu], lenMax[%llu], "
        "topo: level[%u], level0[%d], meshType[%d], rankSize[%u], "
        "nhr0[%d], nhr1[%d], pcieMix[%d], bigClos[%d], uboe[%d], ubRtp[%d], "
        "symm0[%d], symm1[%d], 2DieFmc[%d], inst0[%u], devPerMod[%u].",
        ccType, args->commEngine, static_cast<uint32_t>(args->srcDataType), static_cast<uint32_t>(args->reduceType),
        static_cast<unsigned long long>(args->dataLenMin), static_cast<unsigned long long>(args->dataLenMax),
        topoInfo->topoLevelNums, static_cast<int>(topoInfo->level0Topo), static_cast<int>(topoInfo->level0MeshType),
        topoInfo->userRankSize, static_cast<int>(topoInfo->Level0Nhr), static_cast<int>(topoInfo->Level1Nhr),
        static_cast<int>(topoInfo->level0PcieMix), static_cast<int>(topoInfo->level0BigClosRange),
        static_cast<int>(topoInfo->topLevelUboe), static_cast<int>(topoInfo->level2UbRtp),
        static_cast<int>(topoInfo->level0Symmetric), static_cast<int>(topoInfo->level1Symmetric),
        static_cast<int>(topoInfo->is2DieFullMesh),
        topoInfo->netLayerDetails.localNetInsSizeOfLayer.empty() ? 0U :
                                                                   topoInfo->netLayerDetails.localNetInsSizeOfLayer[0],
        topoInfo->deviceNumPerModule);

    std::set<std::string> uniq;
    // 对齐 selector 的引擎级守卫：pcieMix+bigClosRange 双开时 AICPU 引擎整体拒绝，空名单
    if (engine == AlgEngine::AICPU && topoInfo->level0PcieMix && topoInfo->level0BigClosRange) {
        HCCL_INFO(
            "[Mc2GetSupportAlgList] opType[%u], commEngine[%u], lenMin[%llu], lenMax[%llu], vetoed[1], algNum[0].",
            ccType, args->commEngine, static_cast<unsigned long long>(args->dataLenMin),
            static_cast<unsigned long long>(args->dataLenMax));
        return WriteAlgListJson(algs, len, uniq);
    }

    // 非归约任务的 reduceType 为占位字段
    const HcclReduceOp queryOp =
        (opType == HcclCMDType::HCCL_CMD_ALLREDUCE || opType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER) ?
            args->reduceType :
            HcclReduceOp::HCCL_REDUCE_SUM;
    for (const std::string& name : CollAlgExecRegistryV2::Instance().GetRegisteredTags(opType)) {
        const AlgMeta* meta = AlgMetaRegistry::Instance().Get(opType, name);
        if (meta == nullptr || meta->engine != engine ||
            !MatchAnyPattern(
                meta->patterns, meta->patternCount, *topoInfo, args->dataLenMin, args->dataLenMax, args->srcDataType,
                queryOp)) {
            continue;
        }
        uniq.insert(meta->externalName);
    }

    std::string algNames;
    for (const std::string& name : uniq) {
        if (!algNames.empty()) {
            algNames += ", ";
        }
        algNames += name;
    }
    HCCL_INFO(
        "[Mc2GetSupportAlgList] result: opType[%u], commEngine[%u], srcDataType[%u], reduceType[%u], "
        "lenMin[%llu], lenMax[%llu], algNum[%zu], algs[%s].",
        ccType, args->commEngine, static_cast<uint32_t>(args->srcDataType), static_cast<uint32_t>(args->reduceType),
        static_cast<unsigned long long>(args->dataLenMin), static_cast<unsigned long long>(args->dataLenMax),
        uniq.size(), algNames.c_str());
    return WriteAlgListJson(algs, len, uniq);
}
} // extern "C"
