/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef HCCL_ALLOC_CTX_RES_H
#define HCCL_ALLOC_CTX_RES_H

#include "topo_host.h"
#include "adapter_error_manager_pub.h"
#include "alg_param.h"
#include "op_common.h"
#include "alg_env_config.h"
#include "hccl_res_expt.h"
#include "hccl_msg.h"
#include "load_kernel.h"
#include "coll_alg_v2_exec_registry.h"
#include "hcomm_primitives_dl.h"
#include "mc2_type.h"
#include "hccl_tiling_msg.h"
#include "external_alg_parser.h"
#include "kfc_server_protocol.h"

#include <vector>
#include <memory>
#include <string>

using namespace mc2_ops_hccl;

// Forward declarations for types that might not be fully defined
namespace mc2_ops_hccl {
struct OpParam;
struct TopoInfoWithNetLayerDetails;
struct AlgResourceCtxSerializable;
class ExecuteSelector;
class InsCollAlgBase;
class CollAlgExecRegistryV2;
} // namespace mc2_ops_hccl

constexpr uint32_t MC2_TILING_VERSION = 2U;
constexpr uint32_t MAX_HCOM_NUM = 3U;

constexpr uint32_t INIT_TILING_VERSION = 100U;
constexpr uint32_t INIT_TILING_CCU_NEW_VERSION = 101U;
constexpr uint32_t MAX_CC_TILING_NUM = 8U;

constexpr uint32_t RES_IDX_CCL_BUFFER_ADDR = 3U;
constexpr uint32_t RES_IDX_CCL_BUFFER_SIZE = 4U;
constexpr uint32_t RES_IDX_AR_SEQ_LEVEL_SIZE =
    6U; // 低 32 位 L0 组大小，高 32 位 L1 组大小；槽位 5 为并行 AllGather 切分千分比

// AR Sequence 的 4 条源 kernel 在 BuildKfcServer 按 die 折成 2 条条目，mission 数按折叠后计
inline size_t GetKfcMissionNumAfterMerge(const std::string& algName, size_t sourceKernelNum)
{
    return algName == KFC_AR_SEQUENCE_ALG_NAME ? KFC_MAX_MISSION_NUM : sourceKernelNum;
}

struct Mc2ServerCfg {
    uint32_t version;
    uint8_t debugMode;
    uint8_t sendArgIndex;
    uint8_t recvArgIndex;
    uint8_t commOutArgIndex;
    uint8_t reserved[8];
};

using Mc2InitTilingInner = HcclApi::Mc2InitTilingInner;
using Mc2CcTilingInner = HcclApi::Mc2CcTilingInner;

struct AlgInfo {
    uint64_t offset;
    uint64_t opParam;
};

struct OpResCtx {
    uint64_t version;
    uint64_t workSpace;
    uint64_t workSpaceSize;
    uint64_t rankId;
    uint64_t rankSize;
    AlgInfo algInfo[MAX_CC_TILING_NUM];

    // for ccu
    uint64_t xnAddr;                    // xn寄存器起始地址
    uint64_t ckeAddr;                   // cke寄存器起始地址
    uint64_t sprAddr;                   // spr寄存器起始地址
    uint64_t res[Hccl::MC2_MAX_OP_NUM]; // MS地址，预留
    uint64_t resCtx;                    // 资源地址，用于资源下发时的处理
    uint32_t opType[Hccl::MC2_MAX_OP_NUM];
    uint32_t algorithmType[Hccl::MC2_MAX_OP_NUM];
    uint64_t opParamSize[Hccl::MC2_MAX_OP_NUM];
    uint8_t missionNum[Hccl::MC2_MAX_OP_NUM]; // 每个 tiling 的 mission 数，0 表示未提供
    uint64_t commEngine;
};

enum class AlgorithmType {
    CcuAllGatherMesh1D = 0,
    CcuAllGatherMeshMem2Mem1D = 1,
    CcuAllGatherMesh2D = 2,
    CcuSchedAllGatherConcurMeshNHRMultiLink = 3,
    CcuSchedAllGatherParallelMeshNHRMultiLink = 4,
    // 缺口②（PC16 两层 Mesh plain 档，每对端 1 条链路；与 MultiLink=4 同族 plain 形态）
    CcuSchedAllGatherParallelMeshNHR = 5,
    // 以下为本轮一并钉位的迁移预留（算法未注册、algorithmMap 暂不登记，落地时补名映射即可；
    // 钉位目的：避免并行迁移批次各自追加时编号冲突）：
    // AG 组 6 预留：SequenceMeshMesh（缺口①，两层 Mesh 接力档）
    CcuSchedAllGatherSequenceMeshMesh = 6,
    // AG 组 7 预留：Concur 域级并发挂档（§9.1，devkit 侧命名待定，仅占号）
    CcuReduceScatterMesh1D = 50,
    CcuReduceScatterMeshMem2Mem1D = 51,
    CcuReduceScatterMesh2D = 52,
    // 53 号成员名沿用旧名（algorithmMap 键/设备镜像 hccl_ccu_v0_def.h/test_ccu_mc2.cpp 均已固化，勿改名）
    CcuReduceScatterMeshMem2Mem1DPeerOnly = 53,
    // RS 组 54 预留（钉位，避免并行迁移批次追加冲突；算法未注册、algorithmMap 暂不登记）：
    // 54 预留 RS SequenceMeshMesh（缺口⑤）
    CcuSchedReduceScatterSequenceMeshMesh = 54,
    // 与设备侧 hccl_ccu_v0_def.h 的 AlgorithmType 同值（55，ReduceScatter SoleMesh2Die，已注册）
    CcuSchedReduceScatterSoleMesh2Die = 55,
    CcuAllReduceMesh1D = 100,
    CcuAllReduceMeshMem2Mem1D = 101,
    CcuAllReduceMesh2DOneShot = 102,
    CcuReduceMesh1D,
    CcuReduceMesh2D,
    CcuSchedAllToAllSoleMesh = 150,
    CcuSchedAllToAllVSoleMesh = 151,
    CcuHalfAll2AllVMesh1D,
    CcuSchedAllGatherSoleMesh,
    CcuSchedReduceScatterSoleNHRMultiLink = 154,
    CcuSchedAllToAllSoleMeshConcurrent,
    // 153/155 已被 master 尾部隐式编号占用（AllGatherSoleMesh/AllToAllSoleMeshConcurrent），ConcurRS 顺延 156。
    CcuSchedReduceScatterConcurMeshNHRMultiLink = 156,
    CcuSchedAllToAllSoleMeshMultiJetty = 157,
    // 与设备侧 hccl_ccu_v0_def.h 的 AlgorithmType 同值（158，两级拓扑 L1 NHR 中继 RS）
    CcuSchedReduceScatterSoleNHR = 158,
    CcuSchedAllGatherSoleNHR = 159,
    // 与设备侧 hccl_ccu_v0_def.h 的 AlgorithmType 同值（160，AllReduce NHR 1D Mem2Mem）
    CcuSchedAllReduceSoleNHR = 160,
    // 与设备侧 hccl_ccu_v0_def.h 的 AlgorithmType 同值（161，并发 A2AV；160 已被 AllReduceSoleNHR 占用）
    CcuSchedAllToAllVSoleMeshConcurrent = 161,
    CcuSchedAllToAllVSoleMeshMultiJetty = 162,
    // 与设备侧 hccl_ccu_v0_def.h 的 AlgorithmType 同值（163，AllReduce NHR 1D MultiJetty MultiLink）
    CcuSchedAllReduceSoleNHRMultiLink = 163,
    // 保留既有 Sequence AG/RS 的协议值，兼容 Host 与 AIV 分开升级
    CcuSchedAllGatherSequenceMeshNHR = 164,
    CcuSchedReduceScatterSequenceMeshNHR = 165,
    // 新增算法追加编号
    CcuSchedAllToAllSoleMeshMultiLink = 166,
    CcuSchedAllToAllVSoleMeshMultiLink = 167,
    // 与设备侧 hccl_ccu_v0_def.h 的 AlgorithmType 同值（168，AR two-shot 四段 Sequence，按 die 双 mission）
    CcuSchedAllReduceSequenceMeshNHR = 168
};

static const std::unordered_map<std::string, AlgorithmType> algorithmMap = {
    {"CcuAllGatherMesh1DMem2Mem", AlgorithmType::CcuAllGatherMeshMem2Mem1D},
    {"CcuAllGatherMeshMem2Mem1D", AlgorithmType::CcuAllGatherMeshMem2Mem1D},
    {"CcuSchedAllGatherConcurMeshNHRMultiLink", AlgorithmType::CcuSchedAllGatherConcurMeshNHRMultiLink},
    {"CcuSchedAllGatherParallelMeshNHRMultiLink", AlgorithmType::CcuSchedAllGatherParallelMeshNHRMultiLink},
    {"CcuSchedAllGatherParallelMeshNHR", AlgorithmType::CcuSchedAllGatherParallelMeshNHR},
    {"CcuSchedReduceScatterSoleMesh", AlgorithmType::CcuReduceScatterMeshMem2Mem1D},
    {"CcuSchedReduceScatterSoleMeshPeerOnly", AlgorithmType::CcuReduceScatterMeshMem2Mem1DPeerOnly},
    {"CcuSchedAllToAllSoleMesh", AlgorithmType::CcuSchedAllToAllSoleMesh},
    {"CcuSchedAllToAllVSoleMesh", AlgorithmType::CcuSchedAllToAllVSoleMesh},
    {"CcuSchedAllToAllVSoleMeshMultiJetty", AlgorithmType::CcuSchedAllToAllVSoleMeshMultiJetty},
    {"CcuSchedAllToAllSoleMeshConcurrent", AlgorithmType::CcuSchedAllToAllSoleMeshConcurrent},
    {"CcuSchedAllToAllVSoleMeshConcurrent", AlgorithmType::CcuSchedAllToAllVSoleMeshConcurrent},
    {"CcuSchedAllToAllSoleMeshMultiJetty", AlgorithmType::CcuSchedAllToAllSoleMeshMultiJetty},
    {"CcuSchedAllReduceSoleMesh", AlgorithmType::CcuAllReduceMeshMem2Mem1D},
    {"CcuSchedAllGatherMesh1DMem2Mem", AlgorithmType::CcuAllGatherMeshMem2Mem1D},
    {"CcuSchedAllGatherSoleMesh", AlgorithmType::CcuSchedAllGatherSoleMesh},
    {"CcuSchedAllGatherSoleNHR", AlgorithmType::CcuSchedAllGatherSoleNHR},
    {"CcuSchedAllGatherSequenceMeshNHR", AlgorithmType::CcuSchedAllGatherSequenceMeshNHR},
    {"CcuSchedAllReduceSoleNHR", AlgorithmType::CcuSchedAllReduceSoleNHR},
    {"CcuSchedAllReduceSoleNHRMultiLink", AlgorithmType::CcuSchedAllReduceSoleNHRMultiLink},
    {"CcuSchedAllReduceSequenceMeshNHR", AlgorithmType::CcuSchedAllReduceSequenceMeshNHR},
    {"CcuSchedReduceScatterConcurMeshNHRMultiLink", AlgorithmType::CcuSchedReduceScatterConcurMeshNHRMultiLink},
    {"CcuSchedReduceScatterSoleNHRMultiLink", AlgorithmType::CcuSchedReduceScatterSoleNHRMultiLink},
    {"CcuSchedReduceScatterSoleNHR", AlgorithmType::CcuSchedReduceScatterSoleNHR},
    {"CcuSchedAllToAllSoleMeshMultiLink", AlgorithmType::CcuSchedAllToAllSoleMeshMultiLink},
    {"CcuSchedAllToAllVSoleMeshMultiLink", AlgorithmType::CcuSchedAllToAllVSoleMeshMultiLink},
    {"CcuSchedReduceScatterSequenceMeshNHR", AlgorithmType::CcuSchedReduceScatterSequenceMeshNHR},
    {"CcuHalfAll2AllVMesh1D", AlgorithmType::CcuHalfAll2AllVMesh1D},
    {"CcuSchedReduceScatterSoleMesh2Die", AlgorithmType::CcuSchedReduceScatterSoleMesh2Die}};

typedef HcclResult (*OpParamPrepareFunc)(
    HcclComm comm, const std::string& tag, const Mc2CcTilingInner* ccTiling, OpParam& param);

CommEngine OpExecuteConfigToCommEngine(uint8_t commEngine);

HcclResult CheckInputParam(const void* comm, const void* mc2Tiling, const void* stream);

HcclResult HcclGetTilingList(const void* mc2Tiling, const void* p[], uint32_t& cnt);

HcclResult CheckIsReduce(const Mc2CcTilingInner* ccTiling, bool* isReduce);

HcclResult ObtainCommEngine(const void* ccTilingList[], uint32_t tilingNum, uint8_t& commEngine);

HcclResult CheckCcuKfcFlow(const void* mc2Tiling, const void* ccTilingList[], uint32_t tilingNum, uint32_t rankSize);

// 构建 opResCtx 基础字段
HcclResult AllocCcuOpResCtx(HcclComm comm, const std::string& ctxTag, u32 rankSize, u32 userRank, OpResCtx& opResCtx);

HcclResult HcclAllocOpResCtx(
    const HcclComm comm, const std::string& ctxTag, const std::vector<OpParam>& opParamVec, const void* mc2Tiling,
    const void* ccTilingList[], void** opResCtxPtr);

HcclResult HcclAllocOpResCtx(
    HcclComm comm, const std::string& ctxTag, const OpParam& opParam, CommEngine commEngine, void** opResCtxPtr);
// 快恢清理：按登记 tag 现查 workspace，从 512B 对齐基址清零 HcclMsgArea。
HcclResult ClearMc2Workspaces(const HcclComm comm);
// 销毁时反登记 workspace 记录。comm 仅作 opaque key（DESTROY_POST 时对象已释放，不可解引用）。
void UnregisterMc2Workspaces(const HcclComm comm);

// AllToAll适配AllToAllV
HcclResult ConvertAlltoAllParam(
    const u64 recvCount, const u32 rankSize, std::vector<u64>& sdispls, std::vector<u64>& rdispls);

HcclResult PrepareOpsCommParam(const std::string& tag, OpParam& param);

HcclResult PrintOpsCommParam(OpParam& param);

HcclResult PrepareParamForAllGather(
    HcclComm comm, const std::string& tag, const Mc2CcTilingInner* ccTiling, OpParam& param);

HcclResult PrepareParamForAllReduce(
    HcclComm comm, const std::string& tag, const Mc2CcTilingInner* ccTiling, OpParam& param);

HcclResult PrepareParamForReduceScatter(
    HcclComm comm, const std::string& tag, const Mc2CcTilingInner* ccTiling, OpParam& param);

HcclResult PrepareParamForAlltoAll(
    HcclComm comm, const std::string& tag, const Mc2CcTilingInner* ccTiling, OpParam& param);

HcclResult PrepareParamForAlltoAllV(
    HcclComm comm, const std::string& tag, const Mc2CcTilingInner* ccTiling, OpParam& param);

HcclResult PrepareParamForHalfAlltoAllV(
    HcclComm comm, const std::string& tag, const Mc2CcTilingInner* ccTiling, OpParam& param);

HcclResult PrepareOpParams(HcclComm comm, const std::string& tag, const Mc2CcTilingInner* ccTiling, OpParam& opParam);

HcclResult InitOpParamByTiling(
    HcclComm comm, void* stream, const std::string& tag, const Mc2CcTilingInner* ccTiling, OpParam& opParam);

HcclResult PrepareTopoInfoForOp(
    HcclComm comm, OpParam& opParam, std::unique_ptr<TopoInfoWithNetLayerDetails>& topoInfo);

HcclResult PrepareEngineForAlg(OpParam& opParam, const std::string& algName);

std::unique_ptr<InsCollAlgBase> GetAlgExecutorForOp(const OpParam& opParam, const std::string& algName);

HcclResult CheckForcedAlgResource(
    HcclComm comm, const OpParam& opParam, TopoInfoWithNetLayerDetails* topoInfo, const std::string& algName);

bool GetForcedAlgName(const Mc2CcTilingInner* ccTiling, std::string& algName);

HcclResult TryForcedAlgAndPrepareEngine(
    HcclComm comm, const Mc2CcTilingInner* ccTiling, OpParam& opParam, std::string& algName,
    std::unique_ptr<TopoInfoWithNetLayerDetails>& topoInfo, bool& forcedAlgAccepted);

HcclResult SelectAlgAndPrepareEngine(
    HcclComm comm, OpParam& opParam, std::string& algName, std::unique_ptr<TopoInfoWithNetLayerDetails>& topoInfo);

HcclResult FillOpParamAlgName(OpParam& opParam, const std::string& algName);

HcclResult HandleSingleRankAndCommMode(HcclComm comm, OpParam& opParam, bool& skipGetRes);

HcclResult GetOpParamResCtx(
    HcclComm comm, const std::string& algName, OpParam& opParam, TopoInfoWithNetLayerDetails* topoInfo,
    void** resCtxOut);

HcclResult GetCcuOpParamResCtx(
    HcclComm comm, const std::string& algName, OpParam& opParam, TopoInfoWithNetLayerDetails* topoInfo,
    OpResCtx& opResCtx, void** resCtxOut, AlgResourceRequest* request, const std::string& resourceTag = "");

HcclResult GetOpParam(
    HcclComm comm, void* stream, const std::string& tag, const Mc2CcTilingInner* ccTiling, OpParam& opParam);

HcclResult PrepareCcAlgResources(HcclComm comm, const char* algConfig, OpParam& opParam, bool skipStreamCheck = false);

HcclResult CcuSelectAlgCheck(const Mc2CcTilingInner* ccTiling, uint32_t tilingIndex);

// CCU路径逐算子：算法选择 + 资源准备（参照GetOpParam形式）
// checkOnly为true时逐算子走真实资源链探测资源是否充足（UNAVAIL统一映射为HCCL_E_RES_NOT_SUFFICIENT）
HcclResult CcuSelectAlg(
    HcclComm comm, void* stream, const std::string topoTag[], const void* ccTilingList[], uint32_t tilingNum,
    void* mc2Tiling, OpResCtx& opResCtx, OpResCtx& hostOpResCtx, bool checkOnly = false);

#endif
