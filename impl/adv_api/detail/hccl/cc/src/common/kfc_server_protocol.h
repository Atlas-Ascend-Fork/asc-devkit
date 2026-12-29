/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCL_KFC_SERVER_PROTOCOL_H
#define HCCL_KFC_SERVER_PROTOCOL_H

#include <cstdint>
#include <cstring>
#include <vector>
#include "../../../common/kfc_server_message.h"

namespace mc2_ops_hccl {

using namespace HcclKfcProtocol;

constexpr uint32_t KFC_SERVER_PROTOCOL_VERSION = 2U;
constexpr uint32_t KFC_SERVER_ARG_NUM = 6U;
constexpr uint32_t KFC_SERVER_XN_ADDR_ARG_INDEX = 0U;
constexpr uint32_t KFC_SERVER_CKE_ADDR_ARG_INDEX = 1U;
constexpr uint32_t KFC_SERVER_MISSION_NUM_ARG_INDEX = 3U;
constexpr uint32_t KFC_SERVER_MISSION_INDEX_ARG_INDEX = 4U;
constexpr uint32_t KFC_SERVER_TOKEN_ARG_INDEX = 5U;
constexpr uint32_t KFC_SERVER_MAX_MISSION_NUM = KFC_MAX_MISSION_NUM;
constexpr uint32_t KFC_SERVER_SIGNAL_REGION_NUM = KFC_SIGNAL_REGION_NUM;

constexpr char KFC_CONCURRENT_ALL_GATHER_ALG_NAME[] = "CcuSchedAllGatherConcurMeshNHRMultiLink";
constexpr char KFC_PARALLEL_ALL_GATHER_ALG_NAME[] = "CcuSchedAllGatherParallelMeshNHRMultiLink";
// plain 档（PC16 缺口②，两层 Mesh 形态）：inter 槽位为 plain NHR 模板（每对端 1 条链路），
// 复用 parallel 两阶段程序（mesh+NHR 双 mission 交叉），inter 双 die 超出双 mission 拓扑显式拒绝
constexpr char KFC_PARALLEL_ALL_GATHER_PLAIN_ALG_NAME[] = "CcuSchedAllGatherParallelMeshNHR";
constexpr char KFC_CONCURRENT_ALL_TO_ALL_ALG_NAME[] = "CcuSchedAllToAllSoleMeshConcurrent";
constexpr char KFC_CONCURRENT_ALL_TO_ALL_V_ALG_NAME[] = "CcuSchedAllToAllVSoleMeshConcurrent";
constexpr char KFC_A2A_MULTI_JETTY_ALG_NAME[] = "CcuSchedAllToAllSoleMeshMultiJetty";
constexpr char KFC_CONCURRENT_REDUCE_SCATTER_ALG_NAME[] = "CcuSchedReduceScatterConcurMeshNHRMultiLink";
constexpr char KFC_REDUCE_SCATTER_PEER_ONLY_ALG_NAME[] = "CcuSchedReduceScatterSoleMeshPeerOnly";
constexpr char KFC_REDUCE_SCATTER_PEER_ONLY_KERNEL_NAME[] = "CcuKernelKfcReduceScatterMesh1DMem2MemPeerOnly";
constexpr char KFC_RS_SOLE_NHR_ALG_NAME[] = "CcuSchedReduceScatterSoleNHRMultiLink";
constexpr char KFC_RS_SOLE_NHR_2DIE_ALG_NAME[] = "CcuSchedReduceScatterSoleNHR";
constexpr char KFC_RS_SEQUENCE_ALG_NAME[] = "CcuSchedReduceScatterSequenceMeshNHR";
constexpr char KFC_RS_SEQUENCE_INTRA_KERNEL_NAME[] = "CcuKernelKfcReduceScatterSequenceMesh1DMem2Mem";
constexpr char KFC_RS_SEQUENCE_INTER_KERNEL_NAME[] = "CcuKernelKfcReduceScatterSequenceNHR1DMem2Mem";
constexpr char KFC_AG_SOLE_NHR_ALG_NAME[] = "CcuSchedAllGatherSoleNHR";
constexpr char KFC_HALF_ALLTOALLV_ALG_NAME[] = "CcuHalfAll2AllVMesh1D";
constexpr char KFC_AR_SOLE_NHR_ALG_NAME[] = "CcuSchedAllReduceSoleNHR";
constexpr char KFC_AR_SOLE_NHR_MULTI_LINK_ALG_NAME[] = "CcuSchedAllReduceSoleNHRMultiLink";
constexpr char KFC_RS_SOLE_MESH_2DIE_ALG_NAME[] = "CcuSchedReduceScatterSoleMesh2Die";
constexpr char KFC_A2A_MULTILINK_ALG_NAME[] = "CcuSchedAllToAllSoleMeshMultiLink";
constexpr char KFC_A2AV_MULTILINK_ALG_NAME[] = "CcuSchedAllToAllVSoleMeshMultiLink";
constexpr char KFC_SEQUENCE_ALL_GATHER_ALG_NAME[] = "CcuSchedAllGatherSequenceMeshNHR";
constexpr char KFC_AR_SEQUENCE_ALG_NAME[] = "CcuSchedAllReduceSequenceMeshNHR";
// 折叠后段拷贝条目的 opId 哨兵：真实 opId 恒非 0，主循环永不匹配段拷贝
constexpr uint64_t KFC_AR_SEQ_SEGMENT_ARG_OP_ID = 0U;
// 折叠产物形状：4 段按 mission 分成两条目，每条目两段
constexpr size_t KFC_AR_SEQ_SEGMENT_NUM = 4U;
constexpr uint32_t KFC_AR_SEQ_SEGMENTS_PER_MISSION = 2U;
static_assert(
    KFC_AR_SEQ_SEGMENT_NUM == KFC_AR_SEQ_SEGMENTS_PER_MISSION * KFC_MAX_MISSION_NUM,
    "AR Sequence folds into one entry per mission");

struct KfcNhrStepInfo {
    uint32_t step = 0;
    uint32_t myRank = 0;
    uint32_t nSlices = 0;
    uint32_t toRank = 0;
    uint32_t fromRank = 0;
    std::vector<uint32_t> txSliceIdxs;
    std::vector<uint32_t> rxSliceIdxs;
};

inline uint32_t GetKfcServerMissionNum(const char* algName)
{
    if (algName == nullptr) {
        return 1U;
    }
    if (std::strcmp(algName, KFC_CONCURRENT_ALL_GATHER_ALG_NAME) == 0 ||
        std::strcmp(algName, KFC_PARALLEL_ALL_GATHER_ALG_NAME) == 0 ||
        std::strcmp(algName, KFC_PARALLEL_ALL_GATHER_PLAIN_ALG_NAME) == 0 ||
        std::strcmp(algName, KFC_SEQUENCE_ALL_GATHER_ALG_NAME) == 0 ||
        std::strcmp(algName, KFC_CONCURRENT_ALL_TO_ALL_ALG_NAME) == 0 ||
        std::strcmp(algName, KFC_CONCURRENT_ALL_TO_ALL_V_ALG_NAME) == 0 ||
        std::strcmp(algName, KFC_CONCURRENT_REDUCE_SCATTER_ALG_NAME) == 0 ||
        std::strcmp(algName, KFC_RS_SEQUENCE_ALG_NAME) == 0 || std::strcmp(algName, KFC_HALF_ALLTOALLV_ALG_NAME) == 0 ||
        std::strcmp(algName, KFC_AR_SEQUENCE_ALG_NAME) == 0) {
        return KFC_MAX_MISSION_NUM;
    }
    return 1U;
}

enum class KfcServerRole : uint32_t {
    DEFAULT = 0,
    ALL_GATHER_MESH = 1,
    ALL_GATHER_NHR = 2,
    ALL_TO_ALL_MULTI_JETTY = 3,
    REDUCE_SCATTER_MESH = 4,
    REDUCE_SCATTER_NHR = 5,
    REDUCE_SCATTER_SOLE_NHR = 6,
    ALL_TO_ALL_MESH = 7,
    ALL_TO_ALL_CLOS = 8,
    REDUCE_SCATTER_SOLE_NHR_2DIE = 9,
    ALL_GATHER_SOLE_NHR = 10,
    ALL_REDUCE_SOLE_NHR = 11,
    ALL_TO_ALL_V_MESH = 12,
    ALL_TO_ALL_V_CLOS = 13,
    ALL_REDUCE_SOLE_NHR_MULTI_LINK = 14,
    // Sequence Mesh+NHR AG（CcuSchedAllGatherSequenceMeshNHR）：mission 0 = inter（lane NHR
    // 聚合，先跑，置段序旗标）、mission 1 = intra（框内 Mesh 散布，轮询旗标后跑）。
    // 12/13 已被并发 A2AV（V_MESH/V_CLOS）占用，14 已被 AllReduce NHR MultiLink 占用，顺延 15/16。
    ALL_GATHER_SEQUENCE_NHR = 15,
    ALL_GATHER_SEQUENCE_MESH = 16,
    // 两级串行 RS（CcuSchedReduceScatterSequenceMeshNHR）：mission 0 = 框内 Mesh、mission 1 = 框间 NHR
    REDUCE_SCATTER_SEQ_MESH = 17,
    REDUCE_SCATTER_SEQ_NHR = 18,
    // A2A/A2AV MultiLink（2Die 壳）：双 die 双 kernel=2 mission，每 mission 一个 die 实例
    // 的 kernel（rankGroup/withMyRank 随 kernelArg 区分），role 不随 missionIndex 分叉；
    // mission 数由 die 分桶动态决定（kernelCount，不进 GetKfcServerMissionNum 静态双
    // mission 名单，由 CcuTempKfcServer::CalcRes 按源 kernel 数修正——同 SoleNHR 2Die 先例）。
    // 既有 Sequence role 保持 15-18，新增 MultiLink role 追加到 19/20。
    ALL_TO_ALL_MULTILINK = 19,
    ALL_TO_ALL_V_MULTILINK = 20,
    // RS SoleMesh2Die：两个 mission 按 die 分桶（mesh die 合并、clos die 置位，由 kernelArg 区分），
    // 置位侧在 MissionPostSync 等合并完成事件
    REDUCE_SCATTER_SOLE_MESH_2DIE = 21,
    // AR Sequence 双 mission 按链路所在 die 分组
    AR_SEQUENCE_MESH = 22,
    AR_SEQUENCE_NHR = 23
};

inline KfcServerRole GetKfcServerRole(const char* algName, uint32_t missionIndex)
{
    if (algName == nullptr) {
        return KfcServerRole::DEFAULT;
    }
    if (std::strcmp(algName, KFC_A2A_MULTI_JETTY_ALG_NAME) == 0) {
        return KfcServerRole::ALL_TO_ALL_MULTI_JETTY;
    }
    // Sequence AG 的 kernel 顺序 = 段序（inter NHR 在前、intra Mesh 在后），与 Parallel 的
    // mission 0=Mesh 相反——必须先于通用双 mission 分支定角色。
    if (std::strcmp(algName, KFC_SEQUENCE_ALL_GATHER_ALG_NAME) == 0) {
        return (missionIndex == 0U) ? KfcServerRole::ALL_GATHER_SEQUENCE_NHR : KfcServerRole::ALL_GATHER_SEQUENCE_MESH;
    }
    // 须先于通用双 mission 分支：该分支对名单内未识别的算法返回 AllGather 角色
    if (std::strcmp(algName, KFC_AR_SEQUENCE_ALG_NAME) == 0) {
        return (missionIndex == 0U) ? KfcServerRole::AR_SEQUENCE_MESH : KfcServerRole::AR_SEQUENCE_NHR;
    }
    if (GetKfcServerMissionNum(algName) == KFC_MAX_MISSION_NUM) {
        if (std::strcmp(algName, KFC_CONCURRENT_ALL_TO_ALL_ALG_NAME) == 0) {
            return missionIndex == 0U ? KfcServerRole::ALL_TO_ALL_MESH : KfcServerRole::ALL_TO_ALL_CLOS;
        }
        if (std::strcmp(algName, KFC_CONCURRENT_ALL_TO_ALL_V_ALG_NAME) == 0) {
            return missionIndex == 0U ? KfcServerRole::ALL_TO_ALL_V_MESH : KfcServerRole::ALL_TO_ALL_V_CLOS;
        }
        if (std::strcmp(algName, KFC_CONCURRENT_REDUCE_SCATTER_ALG_NAME) == 0) {
            return (missionIndex == 0U) ? KfcServerRole::REDUCE_SCATTER_MESH : KfcServerRole::REDUCE_SCATTER_NHR;
        }
        if (std::strcmp(algName, KFC_RS_SEQUENCE_ALG_NAME) == 0) {
            // Sequence Mesh+NHR：双 mission 串行（框内 Mesh → 框间 NHR），role 区分 dispatch 槽位段
            return (missionIndex == 0U) ? KfcServerRole::REDUCE_SCATTER_SEQ_MESH :
                                          KfcServerRole::REDUCE_SCATTER_SEQ_NHR;
        }
        if (missionIndex == 0U) {
            return KfcServerRole::ALL_GATHER_MESH;
        }
        if (missionIndex == 1U) {
            return KfcServerRole::ALL_GATHER_NHR;
        }
    }
    if (std::strcmp(algName, KFC_RS_SOLE_NHR_ALG_NAME) == 0) {
        return KfcServerRole::REDUCE_SCATTER_SOLE_NHR;
    }
    // SoleNHR 2Die：双 die 时两个 mission 跑同一 kernel（kernelArg.axisId 区分 die 实例），role 不随
    // missionIndex 分叉；mission 数由 dieNum 动态决定（不进 GetKfcServerMissionNum 静态双 mission 名单，
    // 由 CcuTempKfcServer::CalcRes 按源 kernel 数修正）
    if (std::strcmp(algName, KFC_RS_SOLE_NHR_2DIE_ALG_NAME) == 0) {
        return KfcServerRole::REDUCE_SCATTER_SOLE_NHR_2DIE;
    }
    // A2A/A2AV MultiLink：同 SoleNHR 2Die 的动态 mission 形态（role 不随 missionIndex 分叉）
    if (std::strcmp(algName, KFC_A2A_MULTILINK_ALG_NAME) == 0) {
        return KfcServerRole::ALL_TO_ALL_MULTILINK;
    }
    if (std::strcmp(algName, KFC_A2AV_MULTILINK_ALG_NAME) == 0) {
        return KfcServerRole::ALL_TO_ALL_V_MULTILINK;
    }
    if (std::strcmp(algName, KFC_AG_SOLE_NHR_ALG_NAME) == 0) {
        return KfcServerRole::ALL_GATHER_SOLE_NHR;
    }
    if (std::strcmp(algName, KFC_AR_SOLE_NHR_ALG_NAME) == 0) {
        return KfcServerRole::ALL_REDUCE_SOLE_NHR;
    }
    // SoleNHRMultiLink（CcuSchedAllReduceSoleNHRMultiLink）：单 mission，role 不随 missionIndex 分叉
    if (std::strcmp(algName, KFC_AR_SOLE_NHR_MULTI_LINK_ALG_NAME) == 0) {
        return KfcServerRole::ALL_REDUCE_SOLE_NHR_MULTI_LINK;
    }
    // SoleMesh2Die（CcuSchedReduceScatterSoleMesh2Die）：成员划分双 mission（中段槽组中转 / 另一
    // 组合并），role 不随 missionIndex 分叉（对齐 NHR2die）；mission 数恒 2，走尾计数动态路径
    if (std::strcmp(algName, KFC_RS_SOLE_MESH_2DIE_ALG_NAME) == 0) {
        return KfcServerRole::REDUCE_SCATTER_SOLE_MESH_2DIE;
    }
    return KfcServerRole::DEFAULT;
}

} // namespace mc2_ops_hccl

#endif
