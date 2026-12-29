/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef ALL_TO_ALL_V_ALG_PATTERNS_H
#define ALL_TO_ALL_V_ALG_PATTERNS_H

#include "topo_pattern.h"

namespace mc2_ops_hccl {

// 不看层数
static const TopoPattern kAicpuAllToAllSoleMeshPatterns[] = {
    TopoPattern().SetLevel0(Level0Shape::MESH_1D).SetRankSize({2, kMaxU32}),
    TopoPattern().SetLevel0(Level0Shape::CLOS).SetRankSize({2, kMaxU32}),
    TopoPattern().SetLevel0(Level0Shape::MESH_1D_CLOS).SetLevel0PcieMix(Tri::Yes).SetRankSize({2, kMaxU32}),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_TO_ALL_SOLE_MESH = 3;
static_assert(
    sizeof(kAicpuAllToAllSoleMeshPatterns) / sizeof(TopoPattern) == PATTERN_NUM_AICPU_ALL_TO_ALL_SOLE_MESH,
    "A2A SoleMesh count drift");

// 的两半，
// 量纲为元素个数。Concurrent 留 >512 元素，UBX 的
// meshEq 且 rank 2..4 条目留 <=512 元素——数据量查询（传真 len）时两候选靠 ELEMENT 子句分界
static const TopoPattern kAicpuAllToAllSoleMeshConcurrentPatterns[] = {
    TopoPattern()
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetRankSize({2, 4})
        .AddLenClause({LenMetric::ELEMENT, LenCmp::GT, LenScale::NONE, 512}),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_TO_ALL_SOLE_MESH_CONCURRENT = 1;
static_assert(
    sizeof(kAicpuAllToAllSoleMeshConcurrentPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_ALL_TO_ALL_SOLE_MESH_CONCURRENT,
    "A2A Concur count drift");

static const TopoPattern kAicpuAllToAllSoleMeshMultiJettyPatterns[] = {
    TopoPattern()
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::No)
        .SetRankSize({2, kMaxU32}),
    TopoPattern()
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetRankSize({5, kMaxU32}),
    // mesh 相等且 rank 2..4：仅当 sendCounts[0] <= 512
    TopoPattern()
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetRankSize({2, 4})
        .AddLenClause({LenMetric::ELEMENT, LenCmp::LE, LenScale::NONE, 512}),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_TO_ALL_SOLE_MESH_MULTI_JETTY = 3;
static_assert(
    sizeof(kAicpuAllToAllSoleMeshMultiJettyPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_ALL_TO_ALL_SOLE_MESH_MULTI_JETTY,
    "A2A UBX count drift");

// MultiLink（未注册），只剩一层。Mesh 上 2die 两形态失败，剩 SINGLE_DIE/NOT_MESH，rank 上界
// 16；CLOS 上界 64；PCIe 全互联上界 16、未全互联失败
static const TopoPattern kCcuSchedAllToAllSoleMeshPatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::SINGLE_DIE)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 16}),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::NOT_MESH)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 16}),
    TopoPattern().SetLevel({1, 1}).SetLevel0(Level0Shape::CLOS).SetLevel2UbRtp(Tri::No).SetRankSize({0, 64}),
    // 多 server 纯 CLOS：level0Topo==CLOS 且 topoLevelNums==2。L0 每框一个 CLOS 实例，
    // L1 单实例覆盖通信域；模板按连通性探测取建链层（多 server 时为 L1），仍 DIE1-only 建链。
    // 层数上界 2 与执行器 TopoMatch1D 的 [1,2] 契约、selector 的 >=3 前置拒绝三者同口径。
    // pcieMix=No 与 selector 该分支的前置拒绝同口径，纯字节搬运支持 INT8
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 64}),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({0, 16}),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_SOLE_MESH = 5;
static_assert(
    sizeof(kCcuSchedAllToAllSoleMeshPatterns) / sizeof(TopoPattern) == PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_SOLE_MESH,
    "A2A CcuSoleMesh count drift");

// 同一 UBX 子函数非 PCIe 支的两半，量纲为字节（:76/:80
// dataSize = sendCounts[0]×dtypeSize 与 BIG_DATA_SIZE_LIMIT=512 比）。CheckClosNumMultipleOfMeshNum
// 未调用，closMultipleOfMesh 保持 Any
static const TopoPattern kCcuSchedAllToAllSoleMeshConcurrentPatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetRankSize({0, 4})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, 512}),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_SOLE_MESH_CONCURRENT = 1;
static_assert(
    sizeof(kCcuSchedAllToAllSoleMeshConcurrentPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_SOLE_MESH_CONCURRENT,
    "A2A CcuConcur count drift");

// A2AV Concurrent（CcuSched）：单层非混插 MESH_1D_CLOS，meshEqClos 且 rank≤4（>4 落 MultiJetty）
static const TopoPattern kCcuSchedAllToAllVSoleMeshConcurrentPatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetRankSize({0, 4}),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_V_SOLE_MESH_CONCURRENT = 1;
static_assert(
    sizeof(kCcuSchedAllToAllVSoleMeshConcurrentPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_V_SOLE_MESH_CONCURRENT,
    "A2AV CcuConcur count drift");

static const TopoPattern kCcuSchedAllToAllSoleMeshMultiJettyPatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::No),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetRankSize({5, kMaxU32}),
    // mesh 相等且 rank <= 4：仅当单卡 <= 512 字节
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetRankSize({0, 4})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, 512}),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_SOLE_MESH_MULTI_JETTY = 3;
static_assert(
    sizeof(kCcuSchedAllToAllSoleMeshMultiJettyPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_SOLE_MESH_MULTI_JETTY,
    "A2A CcuMultiJetty count drift");

// selector 共用守卫，ins_temp_all_to_all_v_pairwise.cc:51-58）——层数 > 1、level0 Mesh、每框
// 8 卡、level0 对称、rank 是 16 的倍数且落在 16..128。区间表达不了倍数，有限枚举保持静态
static const TopoPattern kAicpuAllToAllVSolePairwisePatterns[] = {
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({16, 16}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({32, 32}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({48, 48}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({64, 64}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({80, 80}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({96, 96}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({112, 112}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({128, 128}),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_TO_ALL_V_SOLE_PAIRWISE = 8;
static_assert(
    sizeof(kAicpuAllToAllVSolePairwisePatterns) / sizeof(TopoPattern) == PATTERN_NUM_AICPU_ALL_TO_ALL_V_SOLE_PAIRWISE,
    "A2AV Pairwise count drift");

// CLOS 1 + PCIe 1）：Pairwise 已返回的形状不能再命中（多级对称 8 卡的 16 倍数 rank 归
// sole[mesh.pairwise] 键）；Mesh 多级按区间掏空 8 个 Pairwise rank，每个 rank 按卡数/对称性
// 拆 3 条补回；CLOS 与 PCIe 混插与 Pairwise 不相交，任意层数
static const TopoPattern kAicpuAllToAllVSoleMeshPatterns[] = {
    // 单层 Mesh：Pairwise 需层数 > 1，全 rank 直收
    TopoPattern().SetLevel({1, 1}).SetLevel0(Level0Shape::MESH_1D).SetRankSize({2, kMaxU32}),
    // 多层 Mesh 非 Pairwise rank 的区间（掏空 16/32/48/64/80/96/112/128）
    TopoPattern().SetLevel({2, kMaxU32}).SetLevel0(Level0Shape::MESH_1D).SetRankSize({2, 15}),
    TopoPattern().SetLevel({2, kMaxU32}).SetLevel0(Level0Shape::MESH_1D).SetRankSize({17, 31}),
    TopoPattern().SetLevel({2, kMaxU32}).SetLevel0(Level0Shape::MESH_1D).SetRankSize({33, 47}),
    TopoPattern().SetLevel({2, kMaxU32}).SetLevel0(Level0Shape::MESH_1D).SetRankSize({49, 63}),
    TopoPattern().SetLevel({2, kMaxU32}).SetLevel0(Level0Shape::MESH_1D).SetRankSize({65, 79}),
    TopoPattern().SetLevel({2, kMaxU32}).SetLevel0(Level0Shape::MESH_1D).SetRankSize({81, 95}),
    TopoPattern().SetLevel({2, kMaxU32}).SetLevel0(Level0Shape::MESH_1D).SetRankSize({97, 111}),
    TopoPattern().SetLevel({2, kMaxU32}).SetLevel0(Level0Shape::MESH_1D).SetRankSize({113, 127}),
    TopoPattern().SetLevel({2, kMaxU32}).SetLevel0(Level0Shape::MESH_1D).SetRankSize({129, kMaxU32}),
    // 8 个 Pairwise rank：卡数不是 8（0..7 与 9..MAX 各一条）
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({16, 16}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({16, 16}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({32, 32}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({32, 32}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({48, 48}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({48, 48}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({64, 64}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({64, 64}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({80, 80}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({80, 80}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({96, 96}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({96, 96}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({112, 112}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({112, 112}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({128, 128}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({128, 128}),
    // 8 个 Pairwise rank：卡数是 8，但 level0 不对称
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::No)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({16, 16}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::No)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({32, 32}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::No)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({48, 48}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::No)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({64, 64}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::No)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({80, 80}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::No)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({96, 96}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::No)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({112, 112}),
    TopoPattern()
        .SetLevel({2, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Symmetric(Tri::No)
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({128, 128}),
    // CLOS 与 PCIe 混插（与 Pairwise 不相交）
    TopoPattern().SetLevel0(Level0Shape::CLOS).SetRankSize({2, kMaxU32}),
    TopoPattern().SetLevel0(Level0Shape::MESH_1D_CLOS).SetLevel0PcieMix(Tri::Yes).SetRankSize({2, kMaxU32}),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_TO_ALL_V_SOLE_MESH = 36;
static_assert(
    sizeof(kAicpuAllToAllVSoleMeshPatterns) / sizeof(TopoPattern) == PATTERN_NUM_AICPU_ALL_TO_ALL_V_SOLE_MESH,
    "A2AV SoleMesh count drift");

// rank <= 4，不读长度。HCCL_CANN_COMPAT_850 打开时该支
// NOT_MATCH，数组与注册同守卫；clos 倍数检查未调用。多级非 PCIe MESH_1D_CLOS
// 被 topoLevelNums != 1 拒绝，不进 Concurrent 也不回 SoleMesh
#if !defined(HCCL_CANN_COMPAT_850)
static const TopoPattern kAicpuAllToAllVSoleMeshConcurrentPatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetRankSize({2, 4}),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_TO_ALL_V_SOLE_MESH_CONCURRENT = 1;
static_assert(
    sizeof(kAicpuAllToAllVSoleMeshConcurrentPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_ALL_TO_ALL_V_SOLE_MESH_CONCURRENT,
    "A2AV Concur count drift");
#endif

// AicpuAllToAllVSoleMeshConcurrent 的 else 支——单层、非 PCIe、MESH_1D_CLOS、非
// （meshEq 且 rank <= 4）：mesh 不相等（任意 rank）或 mesh 相等且 rank >= 5
// A2AV CCU MultiJetty：单层非混插 MESH_1D_CLOS 非 Concurrent 剩余域，rank <= 64
static const TopoPattern kCcuSchedAllToAllVSoleMeshMultiJettyPatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::No)
        .SetRankSize({0, 64}),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetRankSize({5, 64}),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_V_SOLE_MESH_MULTI_JETTY = 2;
static_assert(
    sizeof(kCcuSchedAllToAllVSoleMeshMultiJettyPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_V_SOLE_MESH_MULTI_JETTY,
    "A2AV CcuMultiJetty count drift");

static const TopoPattern kAicpuAllToAllVSoleMeshMultiJettyPatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::No)
        .SetRankSize({2, kMaxU32}),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetRankSize({5, kMaxU32}),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_TO_ALL_V_SOLE_MESH_MULTI_JETTY = 2;
static_assert(
    sizeof(kAicpuAllToAllVSoleMeshMultiJettyPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_ALL_TO_ALL_V_SOLE_MESH_MULTI_JETTY,
    "A2AV MultiJetty count drift");

// MESH_1D_CLOS」时 MATCH；一层 Mesh 上界 16、CLOS 64、PCIe 全互联 16。两层 PCIe 全互联
// 按 meshType 拆 SINGLE_DIE/NOT_MESH（2die 已被拒绝，Any 会多算）；一层 PCIe 全互联在
// 2die 判断前按全互联直选，不限 meshType。单层非 pcieMix MESH_1D_CLOS 由已注册的
// Concurrent/MultiJetty 两数组承接（上方），本数组无该形态条目
static const TopoPattern kCcuSchedAllToAllVSoleMeshPatterns[] = {
    // 两层 Mesh（多层非 CLOS 支 INT8 门 → ExceptInt8：只剔 INT8 不剔 64bit、无 op 门）
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::SINGLE_DIE)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 4})
        .SetDtypeMask(kDtypeMaskExceptInt8),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::NOT_MESH)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 4})
        .SetDtypeMask(kDtypeMaskExceptInt8),
    // 两层 UBX，PCIe 全互联，非 2die
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetMeshType(Level0MeshType::SINGLE_DIE)
        .SetLevel0PcieMix(Tri::Yes)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({0, 4})
        .SetDtypeMask(kDtypeMaskExceptInt8),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetMeshType(Level0MeshType::NOT_MESH)
        .SetLevel0PcieMix(Tri::Yes)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({0, 4})
        .SetDtypeMask(kDtypeMaskExceptInt8),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::SINGLE_DIE)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 16}),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::NOT_MESH)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 16}),
    TopoPattern().SetLevel({1, 1}).SetLevel0(Level0Shape::CLOS).SetLevel2UbRtp(Tri::No).SetRankSize({0, 64}),
    // 多 server 纯 CLOS：level0Topo==CLOS 且 topoLevelNums==2。L0 每框一个 CLOS 实例，
    // L1 单实例覆盖通信域；模板按连通性探测取建链层（多 server 时为 L1），仍 DIE1-only 建链。
    // 层数上界 2 与执行器 TopoMatch1D 的 [1,2] 契约、selector 的 >=3 前置拒绝三者同口径。
    // pcieMix=No 与 selector 该分支的前置拒绝同口径，纯字节搬运支持 INT8
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 64}),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({0, 16}),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_V_SOLE_MESH = 9;
static_assert(
    sizeof(kCcuSchedAllToAllVSoleMeshPatterns) / sizeof(TopoPattern) == PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_V_SOLE_MESH,
    "A2AV CcuSoleMesh count drift");

// Mesh 也不是 UBX 时失败；rank > 8 失败
// （PostSync 源端保序上限）。不读长度、不分 pcieMix
static const TopoPattern kCcuHalfAll2AllVMesh1DPatterns[] = {
    TopoPattern().SetLevel({1, 2}).SetLevel0(Level0Shape::MESH_1D).SetLevel2UbRtp(Tri::No).SetRankSize({0, 8}),
    TopoPattern().SetLevel({1, 2}).SetLevel0(Level0Shape::MESH_1D_CLOS).SetLevel2UbRtp(Tri::No).SetRankSize({0, 8}),
};
constexpr size_t PATTERN_NUM_CCU_HALF_ALL2_ALL_V_MESH1_D = 2;
static_assert(
    sizeof(kCcuHalfAll2AllVMesh1DPatterns) / sizeof(TopoPattern) == PATTERN_NUM_CCU_HALF_ALL2_ALL_V_MESH1_D,
    "HalfA2AV count drift");

// 手写变体（selector 从不自动选中——devkit tiling 期无计数恒选多通道；仅外部名强制可达）。
// 150MB 总量分界镜像 hccl 分支；level={1,1}：注册面为 TopoMatch1D 扁平单层
static const TopoPattern kAicpuAllToAllSoleMeshSingleChannelPatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetRankSize({2, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k150MB}),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::CLOS)
        .SetRankSize({2, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k150MB}),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_TO_ALL_SOLE_MESH_SINGLE_CHANNEL = 2;
static_assert(
    sizeof(kAicpuAllToAllSoleMeshSingleChannelPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_ALL_TO_ALL_SOLE_MESH_SINGLE_CHANNEL,
    "A2A SingleChannel count drift");

// CcuSchedAllToAllSoleMeshMultiLink / CcuSchedAllToAllVSoleMeshMultiLink（A2A/A2AV MultiLink，2Die 壳）：
// 多层（两层）level0 MESH_1D，非 2die（2die 形态被模板的 die 分桶拒绝：每对端多通道判为 2Plus6，
// 三 kernel 超 KFC 双 mission 上限，按 meshType 拆 SINGLE_DIE/NOT_MESH，Any 会多算）。
// A2A 上界 64；A2AV dtype 全放行（kDtypeMaskAll），且 >4（<=4 落 SoleMesh，SoleMesh 条目仍 ExceptInt8）。
// level 下界 2 对齐 hccl attrs 的 minTopoLevelNum=2；配方串 sole[mesh.multi_channel]。
static const TopoPattern kCcuSchedAllToAllSoleMeshMultiLinkPatterns[] = {
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::SINGLE_DIE)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 64}),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::NOT_MESH)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 64}),
    TopoPattern().SetLevel({1, 1}).SetLevel0(Level0Shape::CLOS).SetLevel2UbRtp(Tri::No).SetRankSize({0, 64}),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_SOLE_MESH_MULTI_LINK = 3;
static_assert(
    sizeof(kCcuSchedAllToAllSoleMeshMultiLinkPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_SOLE_MESH_MULTI_LINK,
    "A2A CcuMultiLink count drift");

static const TopoPattern kCcuSchedAllToAllVSoleMeshMultiLinkPatterns[] = {
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::SINGLE_DIE)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({5, 64})
        .SetDtypeMask(kDtypeMaskAll),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::NOT_MESH)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({5, 64})
        .SetDtypeMask(kDtypeMaskAll),
    TopoPattern().SetLevel({1, 1}).SetLevel0(Level0Shape::CLOS).SetLevel2UbRtp(Tri::No).SetRankSize({0, 64}),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_V_SOLE_MESH_MULTI_LINK = 3;
static_assert(
    sizeof(kCcuSchedAllToAllVSoleMeshMultiLinkPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_ALL_TO_ALL_V_SOLE_MESH_MULTI_LINK,
    "A2AV CcuMultiLink count drift");

} // namespace mc2_ops_hccl
#endif // ALL_TO_ALL_V_ALG_PATTERNS_H
