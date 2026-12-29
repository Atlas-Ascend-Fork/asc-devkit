/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_kernel_alg_base.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_multi_jetty_mem2mem.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_mem2mem.h"
#include "../../../../all_gather/template/ccu/kernel/ccu_kernel_kfc_all_gather_mesh1d_mem2mem.h"
#include "../../../../all_gather/template/ccu/kernel/ccu_kernel_kfc_all_gather_nhr1d_mem2mem.h"
#include "../../../../all_gather/template/ccu/kernel/ccu_kernel_kfc_all_gather_nhr1d_multi_jetty_mem2mem.h"
#include "../../../../all_reduce/template/ccu/kernel/ccu_kernel_kfc_all_reduce_mesh1d_mem2mem.h"
#include "../../../../all_reduce/template/ccu/kernel/ccu_kernel_kfc_all_reduce_nhr1d_mem2mem.h"
#include "../../../../all_reduce/template/ccu/kernel/ccu_kernel_kfc_all_reduce_nhr1d_multi_jetty_mem2mem.h"
#include "../../../../reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_mesh1d_mem2mem.h"
#include "../../../../reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_nhr1d_multi_jetty_mem2mem.h"
#include "../../../../reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_nhr1d_2die_mem2mem.h"
#include "../../../../reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_mesh1d_2die_mem2mem.h"
#include "../../../../reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_mesh1d_mem2mem_peer_only.h"
#include "../../../../reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_nhr1d_multi_jetty_mem2mem.h"
#include "../../../../reduce_scatter/template/ccu/kernel/ccu_kernel_kfc_reduce_scatter_sequence_nhr1d_mem2mem.h"
#include "../../../../reduce_scatter/template/ccu/ccu_temp_kfc_reduce_scatter_nhr_1D_multi_jetty_mem2mem.h"
#include "../../../../reduce_scatter/template/ccu/ccu_temp_kfc_reduce_scatter_sequence_intra.h"
#include "../../../../reduce_scatter/template/ccu/ccu_temp_kfc_reduce_scatter_sequence_inter.h"
#include "../../../../all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_mesh1d.h"
#include "../../../../all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_v_mesh1d.h"
#include "../../../../all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_v_mesh1d_multi_jetty.h"
#include "../../../../all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_mesh1d_multi_jetty.h"
#include "../../../../all_to_all_v/template/ccu/kernel/ccu_kernel_kfc_half_alltoallv_mesh1d.h"
#include "../../../../all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_mesh2die.h"
#include "../../../../all_to_all_v/template/ccu/kernel/ccu_kernel_all_to_all_v_mesh1d_2die.h"
#include "ccu_kernel_kfc_server.h"
#include "mc2_type.h"
#include "hccl_alloc_ctx_res.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <utility>
#include <vector>

namespace mc2_ops_hccl {

using namespace std;

static bool CcuKfcProbesEnabled()
{
    static const bool probeEnabled = [] {
        const char* mode = std::getenv("PROFILING_MODE");
        const char* options = std::getenv("PROFILING_OPTIONS");
        return mode != nullptr && (std::strcmp(mode, "true") == 0 || std::strcmp(mode, "dynamic") == 0) &&
               options != nullptr && options[0] != '\0';
    }();
    return probeEnabled;
}

using CcuProbePattern = std::vector<uint32_t>;
static constexpr uint32_t kProbeGapCount = 7;
const uint32_t probePatternCount = 14;
const uint32_t firstCkeLoadStartProbe = 7;
const uint32_t firstCkeLoadEndProbe = 8;
const uint32_t startSignalClearStartProbe = 9;
const uint32_t startSignalClearEndProbe = 10;
const uint32_t paramXnLoadStartProbe = 11;
const uint32_t paramXnLoadEndProbe = 12;
const uint32_t afterParamLoadCallProbe = 13;

static std::array<CcuProbePattern, probePatternCount> probePatterns = {{
    {4, 3, 1, 1, 2, 3, 3}, // algorithm start
    {4, 3, 1, 1, 3, 3, 2}, // algorithm end
    {4, 3, 1, 2, 1, 3, 3}, // queue head start
    {4, 3, 1, 2, 3, 3, 1}, // queue head end
    {4, 3, 1, 3, 3, 1, 2}, // parameter load start
    {4, 3, 1, 3, 3, 2, 1}, // turn-end signal complete
    {4, 3, 2, 1, 1, 3, 3}, // queue end
    {4, 3, 2, 1, 3, 1, 3}, // first CKE load start
    {4, 3, 2, 1, 3, 3, 1}, // first CKE load end
    {4, 3, 2, 3, 1, 1, 3}, // start-signal CKE clear start
    {4, 3, 2, 3, 1, 3, 1}, // start-signal CKE clear end
    {4, 3, 2, 3, 3, 1, 1}, // parameter XN load start
    {4, 3, 3, 1, 1, 2, 3}, // parameter XN load end
    {4, 3, 3, 1, 1, 3, 2}, // after LoadFuncParamFromMemory call
}};
static std::mutex probePatternMutex;
static bool probePatternsFrozen = false;

// Configure all seven instruction ID gaps between consecutive Record/Wait instructions before
// the first probe-enabled KFC kernel is generated in the process.
extern "C" __attribute__((visibility("default"))) HcclResult
Mc2CcuSetProbePattern(uint32_t kind, uint32_t n, const uint32_t* arr)
{
    constexpr uint32_t maxGap = 255;
    if (kind >= probePatterns.size() || n != kProbeGapCount || arr == nullptr) {
        return HCCL_E_PARA;
    }
    CcuProbePattern pattern(arr, arr + n);
    if (std::any_of(pattern.begin(), pattern.end(), [](uint32_t gap) { return gap == 0 || gap > maxGap; })) {
        return HCCL_E_PARA;
    }
    std::lock_guard<std::mutex> lock(probePatternMutex);
    if (probePatternsFrozen) {
        return HCCL_E_UNAVAIL;
    }
    const auto existing = std::find(probePatterns.begin(), probePatterns.end(), pattern);
    if (existing != probePatterns.end() && existing != probePatterns.begin() + kind) {
        return HCCL_E_PARA;
    }
    probePatterns[kind] = std::move(pattern);
    return HCCL_SUCCESS;
}

static CcuResult CcuKfcAlgorithmBoundaryProbe(uint32_t kind)
{
    if (kind >= probePatterns.size()) {
        return CCU_E_PARA;
    }
    if (!CcuKfcProbesEnabled()) {
        return CCU_SUCCESS;
    }
    static const auto& patterns = []() -> const auto& {
        std::lock_guard<std::mutex> lock(probePatternMutex);
        probePatternsFrozen = true;
        return probePatterns;
    }();
    ccu::event event;
    ccu::variable padding;
    // Emit four alternating Record/Wait pairs, counted as eight instructions.
    // Padding assignments are additional instructions and are not counted in eight.
    // The profiler represents both Record and Wait as Wait events. Their instruction
    // ID deltas identify the marker without relying on a fixed starting ID.
    // Each gap of D between consecutive instructions needs D-1 padding assignments. Each assignment
    // emits an instruction even though it writes the same value. Nothing is
    // appended after the final Wait. The private event uses mask 0x02 and does
    // not wait for another mission or participate in communication completion.
    for (uint32_t inst = 0; inst <= kProbeGapCount; ++inst) {
        CCU_CHK_RET(inst % 2 == 0 ? ccu::event_record(event, 0x02) : ccu::event_wait(event, 0x02));
        if (inst < kProbeGapCount) {
            for (uint32_t i = 0; i < patterns[kind][inst] - 1; ++i) {
                padding = 0;
            }
        }
    }
    return CCU_SUCCESS;
}

static_assert(
    KFC_CONCURRENT_AG_PARAM_NUM <= CCU_PARAM_NUM_PER_DIE,
    "Concurrent AllGather parameters exceed the KFC server load width");
static_assert(
    KFC_AG_SOLE_NHR_PARAM_NUM <= CCU_PARAM_NUM_PER_DIE,
    "SoleNHR AllGather parameters exceed the KFC server load width");
static_assert(
    KFC_AR_SOLE_NHR_PARAM_NUM <= CCU_PARAM_NUM_PER_DIE,
    "SoleNHR AllReduce parameters exceed the KFC server load width");
static_assert(
    KFC_AR_SOLE_NHR_ML_PARAM_NUM <= CCU_PARAM_NUM_PER_DIE,
    "SoleNHRMultiLink AllReduce parameters exceed the KFC server load width");
static_assert(
    KFC_CONCURRENT_A2A_PARAM_NUM <= CCU_PARAM_NUM_PER_DIE,
    "Concurrent AllToAll parameters exceed the KFC server load width");
static_assert(
    KFC_CONCURRENT_A2AV_PARAM_NUM <= CCU_PARAM_NUM_PER_DIE,
    "Concurrent AllToAllV parameters exceed the KFC server load width");
static_assert(
    KFC_SEQUENCE_AG_PARAM_NUM <= CCU_PARAM_NUM_PER_DIE,
    "Sequence AllGather parameters exceed the KFC server load width");
static_assert(
    KFC_A2A_MJ_PARAM_NUM <= CCU_PARAM_NUM_PER_DIE, "AllToAll MultiJetty parameters exceed the KFC server load width");
static_assert(
    KFC_CONCURRENT_RS_PARAM_NUM <= CCU_PARAM_NUM_PER_DIE,
    "Concurrent ReduceScatter parameters exceed the KFC server load width");
static_assert(
    KFC_RS_SEQ_PARAM_NUM <= CCU_PARAM_NUM_PER_DIE,
    "Sequence MeshNHR ReduceScatter parameters exceed the KFC server load width");
static_assert(
    KFC_RS_SOLE_MESH_2DIE_PARAM_NUM <= CCU_PARAM_NUM_PER_DIE,
    "SoleMesh2Die ReduceScatter parameters exceed the KFC server load width");
static_assert(KFC_MAX_MISSION_NUM == 2U, "KFC server CKE partitioning expects two missions");
static_assert(KFC_SIGNAL_REGIONS_PER_MISSION == 2U, "Each KFC mission requires commit and done regions");

const uint32_t HBM_PARAM_IDX_0 = 0;
const uint32_t HBM_PARAM_IDX_1 = 1;
const uint32_t HBM_PARAM_IDX_2 = 2;
const uint32_t HBM_PARAM_IDX_3 = 3;
const uint32_t HBM_PARAM_IDX_4 = 4;
const uint32_t HBM_PARAM_IDX_5 = 5;
const uint32_t HBM_PARAM_IDX_6 = 6;
const uint32_t HBM_PARAM_IDX_7 = 7;
const uint32_t HBM_PARAM_IDX_8 = 8;
const uint32_t HBM_PARAM_IDX_9 = 9;
const uint32_t HBM_PARAM_IDX_10 = 10;
const uint32_t HBM_PARAM_IDX_11 = 11;
const uint32_t HBM_PARAM_IDX_12 = 12;
const uint32_t HBM_PARAM_IDX_13 = 13;
const uint32_t HBM_PARAM_IDX_14 = 14;
const uint32_t HBM_PARAM_IDX_15 = 15;
const uint32_t HBM_PARAM_IDX_16 = 16;
const uint32_t HBM_PARAM_IDX_17 = 17;
const uint32_t HBM_PARAM_IDX_18 = 18;
const uint32_t HBM_PARAM_IDX_19 = 19;
const uint32_t HBM_PARAM_IDX_20 = 20;
const uint32_t HBM_PARAM_IDX_21 = 21;
const uint32_t HBM_PARAM_IDX_22 = 22;
const uint32_t HBM_PARAM_IDX_23 = 23;
const uint32_t HBM_PARAM_IDX_24 = 24;
const uint32_t HBM_PARAM_IDX_25 = 25;
// KFC reduce_scatter specific parameters (at positions [13..23], not used by homm CCU server template)
const uint32_t HBM_PARAM_IDX_KFC_CHUNK_SIZE = 13;
const uint32_t HBM_PARAM_IDX_KFC_CHUNK_LOOP_NUM = 14;
const uint32_t HBM_PARAM_IDX_KFC_TAIL_SIZE = 15;
const uint32_t HBM_PARAM_IDX_KFC_FULL_GO_ADDR_OFFSET = 16;
const uint32_t HBM_PARAM_IDX_KFC_FULL_GO_LOOP_PARAM = 17;
const uint32_t HBM_PARAM_IDX_KFC_FULL_GO_PARALLEL_PARAM = 18;
const uint32_t HBM_PARAM_IDX_KFC_FULL_GO_RESIDUAL = 19;
const uint32_t HBM_PARAM_IDX_KFC_TAIL_GO_ADDR_OFFSET = 20;
const uint32_t HBM_PARAM_IDX_KFC_TAIL_GO_LOOP_PARAM = 21;
const uint32_t HBM_PARAM_IDX_KFC_TAIL_GO_PARALLEL_PARAM = 22;
const uint32_t HBM_PARAM_IDX_KFC_TAIL_GO_RESIDUAL = 23;

const uint32_t SINGLE_DIE = 1;
const uint32_t DOUBLE_DIE = 2;
const uint32_t DIE0_ID = 0;
const uint32_t DIE1_ID = 1;
constexpr const char* DIE1_START_SIG = "Die1StartSig";
constexpr const char* DIE1_END_SIG = "Die1EndSig";

namespace {
struct KfcServerContext : CcuKernelCtxBase {
    const CcuKernelArgKfcServer* arg;

    ccu::variable xnAddr; // HBM上的算子执行参数首地址
    ccu::variable ckeAddr;
    ccu::variable waitAddr;   // HBM上的每轮开始信号的首地址
    ccu::variable recordAddr; // HBM上的每轮完成信号的首地址

    ccu::variable token;
    ccu::variable dieNum; // Die数量，用于判断单双Die，默认为1即单Die

    ccu::variable missionNum;
    ccu::variable missionIndex;

    // 用于Die间同步信号[missionId=0]
    const char* exportDieSig;
    const char* importDieSig;

    // 当前missionNum_=1，missionIndex_=0，用于Mission间同步信号
    std::vector<const char*> exportMissoinSig;
    std::vector<const char*> importMissionSig;
    // 用于Mission间同步变量
    std::vector<ccu::variable> exportMissionVar;
    std::vector<ccu::variable> importMissionVar;
};
} // namespace

static CcuResult ParseKernelArg(KfcServerContext& ctx, const CcuKernelArgKfcServer* kernelArg)
{
    ctx.arg = kernelArg;
    return CCU_SUCCESS;
}

static CcuResult InitResource(const KfcServerContext& ctx)
{
    (void)ctx;
    return CCU_SUCCESS;
}

static CcuResult LoadArgs(KfcServerContext& ctx)
{
    uint32_t argId = 0;

    // 顺序需与 kfcServerArgs 中的字段顺序一致：xnAddr, ckeAddr, dieNum, missionNum, missionIndex, token
    CCU_CHK_RET(ccu::load_arg(ctx.xnAddr, argId++));
    CCU_CHK_RET(ccu::load_arg(ctx.ckeAddr, argId++));
    CCU_CHK_RET(ccu::load_arg(ctx.dieNum, argId++));
    CCU_CHK_RET(ccu::load_arg(ctx.missionNum, argId++));
    CCU_CHK_RET(ccu::load_arg(ctx.missionIndex, argId++));
    CCU_CHK_RET(ccu::load_arg(ctx.token, argId++));

    return CCU_SUCCESS;
}

static CcuResult CompArgs(KfcServerContext& ctx)
{
    ccu::variable regionSize;
    ctx.waitAddr = ctx.ckeAddr;
    regionSize = CCU_TASK_NUM_MAX * CCU_ONE_PARAM_SIZE;
    ctx.recordAddr = ctx.ckeAddr + regionSize;
    CCU_IF(ctx.missionIndex == 1)
    {
        ctx.waitAddr = ctx.recordAddr + regionSize;
        ctx.recordAddr = ctx.waitAddr + regionSize;
    }
    return CCU_SUCCESS;
}

CcuResult MissionPreSync(const ccu::variable& func, KfcServerContext& ctx)
{
    (void)func;

    // 单 mission 时短路；门控必须用宿主常量（CCU_IF 两分支构图期都会执行）。
    const uint32_t hostMissionNum = GetKfcServerMissionNum(ctx.arg->opParam.algName);
    if (hostMissionNum == 1) {
        return CCU_SUCCESS;
    }

    // Sequence AG 双 mission 为旗标接力（inter 置位、intra 轮询后才进数据面），段序不经
    // MiSync；两 mission 通道集不相交（lane 域/框内域）、CKE 区间按 mission 独立划分，
    // MiSync 互斥栅栏对其是纯冗余握手（每 mission 1 record + 1 wait），还引入"inter 需
    // 等 intra server 到场"的起步耦合。构图期短路，缩短 DispatchKfcSubKernel 前的派发序列。
    if (ctx.arg->algSubType == KFC_SEQUENCE_ALL_GATHER_SUB_TYPE) {
        return CCU_SUCCESS;
    }
    // AR Sequence 双 mission 为旗标接力：段序由帧内旗标保证，启动互等是冗余握手
    if (ctx.arg->role == KfcServerRole::AR_SEQUENCE_MESH || ctx.arg->role == KfcServerRole::AR_SEQUENCE_NHR) {
        return CCU_SUCCESS;
    }

    // RS sequence 框间 NHR 等本轮框内 Mesh 完成；框内 Mesh 起手不等，框间完成在 PostSync 收口。
    if (ctx.arg->role == KfcServerRole::REDUCE_SCATTER_SEQ_MESH) {
        return CCU_SUCCESS;
    }
    if (ctx.arg->role == KfcServerRole::REDUCE_SCATTER_SEQ_NHR) {
        CCU_CHK_RET(ccu::event_wait("RsSeqMeshDone", 1U << 0));
        return CCU_SUCCESS;
    }

    // tag 栅栏实现 mission 间互斥等待。tag 按发出方 mission 命名，每个 kernel 只
    // export 一个 tag（同名 tag 会在 ProcessInterCtxRes 合并时冲突）；record 注册到
    // imported（发信号侧）、wait 注册到 exported（等信号侧），跨 mission 配对。
    if (ctx.arg->hostMissionIndex == 0) {
        // mission 0: post bit 0, wait bit 1
        CCU_CHK_RET(ccu::event_record("MiSync_m0", 1U << 0));
        CCU_CHK_RET(ccu::event_wait("MiSync_m1", 1U << 1));
    } else {
        // mission 1: post bit 1, wait bit 0
        CCU_CHK_RET(ccu::event_record("MiSync_m1", 1U << 1));
        CCU_CHK_RET(ccu::event_wait("MiSync_m0", 1U << 0));
    }
    return CCU_SUCCESS;
}

CcuResult MissionPostSync(KfcServerContext& ctx)
{
    // SoleMesh2Die 走动态 mission 数，hostMissionNum 为 1，须在单 mission 短路之前按 mission 身份处理
    if (ctx.arg->role == KfcServerRole::REDUCE_SCATTER_SOLE_MESH_2DIE && !ctx.arg->rsMesh2DieIsMerger) {
        // 置位侧等到合并完成（合并侧 kernel 内 record）才结束本轮，server 才派发下一帧，中段槽不被覆盖
        CCU_CHK_RET(ccu::event_wait(RS_2DIE_MERGE_DONE_TAG, 1U << 0));
        return CCU_SUCCESS;
    }

    // 单 mission 时短路；双 mission 下远程 Post 由算子 kernel 的 PostSync 实现。
    const uint32_t hostMissionNum = GetKfcServerMissionNum(ctx.arg->opParam.algName);
    if (hostMissionNum == 1) {
        return CCU_SUCCESS;
    }
    // RS sequence 每轮成对 record/wait，不依赖 launch 间 notify 清零。
    if (ctx.arg->role == KfcServerRole::REDUCE_SCATTER_SEQ_MESH) {
        CCU_CHK_RET(ccu::event_record("RsSeqMeshDone", 1U << 0));
        CCU_CHK_RET(ccu::event_wait("RsSeqNhrDone", 1U << 0));
    } else if (ctx.arg->role == KfcServerRole::REDUCE_SCATTER_SEQ_NHR) {
        CCU_CHK_RET(ccu::event_record("RsSeqNhrDone", 1U << 0));
    }
    return CCU_SUCCESS;
}

CcuResult WaitTurnStartSig(
    const ccu::variable& hbmSigAddr, ccu::variable& turnStartSig, const KfcServerContext& ctx, ccu::variable& queueIdx)
{
    (void)ctx;
    const uint32_t getDieId = 1;
    // 单Die场景：等待HBM中的信号
    ccu::variable firstLoad;
    firstLoad = 1;
    CCU_IF(queueIdx == 0) { firstLoad = 0; }
    CCU_WHILE(turnStartSig != 1)
    {
        if (CcuKfcProbesEnabled()) {
            CCU_IF(firstLoad == 0) { CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(firstCkeLoadStartProbe)); }
        }
        CCU_CHK_RET(ccu::load(hbmSigAddr, turnStartSig)); // 循环读HBM对应地址的信号到Xn，直到Xn中的信号值为1
        if (CcuKfcProbesEnabled()) {
            CCU_IF(firstLoad == 0) { CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(firstCkeLoadEndProbe)); }
        }
        firstLoad = 1;
    }
    turnStartSig = 0; // reset Xn
    if (CcuKfcProbesEnabled()) {
        CCU_IF(queueIdx == 0) { CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(startSignalClearStartProbe)); }
    }
    CCU_CHK_RET(ccu::store(hbmSigAddr, turnStartSig)); // reset HBM
    if (CcuKfcProbesEnabled()) {
        CCU_IF(queueIdx == 0) { CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(startSignalClearEndProbe)); }
    }
    return CCU_SUCCESS;
}

CcuResult SetTurnEndSig(const ccu::variable& hbmSigAddr, const ccu::variable& turnEndSig, const KfcServerContext& ctx)
{
    (void)ctx;
    const uint32_t getDieId = 1;
    CCU_CHK_RET(ccu::store(hbmSigAddr, turnEndSig));
    return CCU_SUCCESS;
}

CcuResult LoadFuncParamFromMemory(
    const ccu::variable& paramAddr, ccu::array<ccu::variable>& param, const KfcServerContext& ctx,
    ccu::variable& queueIdx)
{
    (void)ctx;
    // 双Die场景Die1需要读后32个参数，其他场景都是读取前32个参数
    ccu::variable doubleDie;
    doubleDie = CCU_PARAM_NUM_PER_DIE * CCU_ONE_PARAM_SIZE;
    ccu::variable addr;
    addr = paramAddr;

    // 一次性读取本轮32个参数
    if (CcuKfcProbesEnabled()) {
        CCU_IF(queueIdx == 0) { CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(paramXnLoadStartProbe)); }
    }
    CCU_CHK_RET(ccu::load(addr, param, CCU_PARAM_NUM_PER_DIE));
    if (CcuKfcProbesEnabled()) {
        CCU_IF(queueIdx == 0) { CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(paramXnLoadEndProbe)); }
    }
    return CCU_SUCCESS;
}

// SoleNHR AG kernel 在内部（末步同步后、PostSync 前）提前写 turn-end，server 侧跳过
// 本轮 SetTurnEndSig（D3）。判断须与 DispatchKfcSubKernel 的 SoleNHR AG 分支严格一致
// （opType+role，二者由 algName 唯一决定，不会交叉）。不可对同一 WAIT 槽二次置位：
// AIV 检测清零后残留的 1 会在 64 轮槽位回绕时造成假完成信号。
// Sequence AG 的 inter mission（ALL_GATHER_SEQUENCE_NHR）同款：其 wrapper 内部经 SoleNHR
// kernel 提前写 turn-end（早写让 AIV 在 intra 段仍跑时先行排队下一轮；段序旗标与 turn-end 无关）。
static bool KernelEmitsEarlyTurnEnd(const KfcServerContext& ctx)
{
    return ctx.arg->opParam.opType == HcclCMDType::HCCL_CMD_ALLGATHER &&
           (ctx.arg->role == KfcServerRole::ALL_GATHER_SOLE_NHR ||
            ctx.arg->role == KfcServerRole::ALL_GATHER_SEQUENCE_NHR);
}

// AR Sequence 双 mission 旗标：位于本轮参数记录的固定槽，AIV 每轮 prepare 复位为 0。
static CcuResult ArSeqFlagAddr(ccu::variable& flagAddr, const ccu::variable& paramAddr, uint32_t flagSlot)
{
    ccu::variable offset;
    offset = flagSlot * CCU_ONE_PARAM_SIZE;
    flagAddr = paramAddr + offset;
    return CCU_SUCCESS;
}

static CcuResult ArSeqMarkDone(const ccu::variable& paramAddr, uint32_t flagSlot)
{
    ccu::variable flagAddr;
    ccu::variable one;
    CCU_CHK_RET(ArSeqFlagAddr(flagAddr, paramAddr, flagSlot));
    one = 1U;
    CCU_CHK_RET(ccu::store(flagAddr, one));
    return CCU_SUCCESS;
}

static CcuResult ArSeqWaitDone(const ccu::variable& paramAddr, uint32_t flagSlot)
{
    ccu::variable flagAddr;
    ccu::variable done;
    CCU_CHK_RET(ArSeqFlagAddr(flagAddr, paramAddr, flagSlot));
    done = 0U;
    CCU_WHILE(done != 1U) { CCU_CHK_RET(ccu::load(flagAddr, done)); }
    return CCU_SUCCESS;
}

// 并发 A2AV 双 mission 共帧取段：base 为各 mission 段首槽（MESH_INPUT/CLOS_INPUT），
// 段内 9 槽布局见 KfcConcurrentAllToAllVParamIndex；jettyNums 经 algArg 透传（注册期值）
static CcuResult DispatchConcurrentAllToAllVMission(
    ccu::array<ccu::variable>& param, KfcServerContext& ctx, uint32_t base)
{
    const auto* jettyNums = static_cast<const std::vector<uint32_t>*>(ctx.arg->algArg.get());
    return CcuAllToAllVMesh1DMultiJettyKernel(
        param[base], param[base + 1U], ctx.token, param[base + 2U], param[base + 3U], param[base + 4U],
        param[base + 5U], param[base + 6U], param[base + 7U], param[base + 8U], ctx.arg->channels,
        ctx.arg->channelCount, static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId, jettyNums->data());
}

// turnEndAddr：本轮完成信号的 HBM 地址（WAIT 槽 CKE），仅 SoleNHR AG 分支消费（D3）；
// 双 die 两 mission 共享参数帧、各 server 传入自己的 recordAddr（各写各的完成区）。
// paramAddr：本轮参数记录的 HBM 地址，AR Sequence 的接力旗标按槽位偏移位于该记录内。
static CcuResult DispatchKfcSubKernel(
    ccu::array<ccu::variable>& param, KfcServerContext& ctx, const ccu::variable& turnEndAddr,
    const ccu::variable& paramAddr)
{
    if (ctx.arg->opParam.opType == HcclCMDType::HCCL_CMD_ALLGATHER) {
        const auto* arg = static_cast<const KfcParallelAllGatherArg*>(ctx.arg->algArg.get());
        if (ctx.arg->algSubType == KFC_PARALLEL_ALL_GATHER_SUB_TYPE && ctx.arg->role == KfcServerRole::ALL_GATHER_NHR) {
            CCU_CHK_RET(CcuKfcParallelAllGatherNHR1DMultiJettyMem2MemKernel(
                param[KFC_PARALLEL_AG_INPUT], param[KFC_PARALLEL_AG_OUTPUT], ctx.token,
                param[KFC_PARALLEL_AG_OUTPUT_STRIDE], param[KFC_PARALLEL_AG_PART0_SIZE],
                param[KFC_PARALLEL_AG_PART1_SIZE], param[KFC_PARALLEL_AG_PART1_OFFSET],
                param[KFC_PARALLEL_AG_MESH_PHASE_DONE_ADDR], param[KFC_PARALLEL_AG_NHR_PHASE_DONE_ADDR],
                param[KFC_PARALLEL_AG_PART0_SLICE_PER_JETTY], param[KFC_PARALLEL_AG_PART0_LAST_SLICE_PER_JETTY],
                param[KFC_PARALLEL_AG_PART1_SLICE_PER_JETTY], param[KFC_PARALLEL_AG_PART1_LAST_SLICE_PER_JETTY],
                param[KFC_PARALLEL_AG_PART0_GO_SIZE_0], param[KFC_PARALLEL_AG_PART0_GO_SIZE_1],
                param[KFC_PARALLEL_AG_PART0_GO_SIZE_2], param[KFC_PARALLEL_AG_PART0_GO_SIZE_3],
                param[KFC_PARALLEL_AG_PART1_GO_SIZE_0], param[KFC_PARALLEL_AG_PART1_GO_SIZE_1],
                param[KFC_PARALLEL_AG_PART1_GO_SIZE_2], param[KFC_PARALLEL_AG_PART1_GO_SIZE_3], ctx.arg->channels,
                ctx.arg->channelCount, arg->rankSizeLevel0, arg->rankIdxLevel0, arg->rankSizeLevel1, arg->rankIdxLevel1,
                arg->jettyNum, arg->stepInfoVector, arg->rank2ChannelIdx));
        } else if (ctx.arg->algSubType == KFC_PARALLEL_ALL_GATHER_SUB_TYPE) {
            CCU_CHK_RET(CcuKfcParallelAllGatherMesh1DMem2MemKernel(
                param[KFC_PARALLEL_AG_INPUT], param[KFC_PARALLEL_AG_OUTPUT], ctx.token,
                param[KFC_PARALLEL_AG_OUTPUT_STRIDE], param[KFC_PARALLEL_AG_PART0_SIZE],
                param[KFC_PARALLEL_AG_PART1_SIZE], param[KFC_PARALLEL_AG_PART1_OFFSET],
                param[KFC_PARALLEL_AG_MESH_PHASE_DONE_ADDR], param[KFC_PARALLEL_AG_NHR_PHASE_DONE_ADDR],
                param[KFC_PARALLEL_AG_PART0_GO_SIZE_0], param[KFC_PARALLEL_AG_PART0_GO_SIZE_1],
                param[KFC_PARALLEL_AG_PART0_GO_SIZE_2], param[KFC_PARALLEL_AG_PART0_GO_SIZE_3],
                param[KFC_PARALLEL_AG_PART1_GO_SIZE_0], param[KFC_PARALLEL_AG_PART1_GO_SIZE_1],
                param[KFC_PARALLEL_AG_PART1_GO_SIZE_2], param[KFC_PARALLEL_AG_PART1_GO_SIZE_3], ctx.arg->channels,
                ctx.arg->channelCount, arg->rankSizeLevel0, arg->rankIdxLevel0, arg->rankSizeLevel1,
                arg->rankIdxLevel1));
        } else if (
            ctx.arg->algSubType == KFC_SEQUENCE_ALL_GATHER_SUB_TYPE &&
            ctx.arg->role == KfcServerRole::ALL_GATHER_SEQUENCE_NHR) {
            // Sequence AG mission 0（inter 段）：lane 组 NHR 聚合，kernel 返回后置段序旗标。
            // turn-end 由 wrapper 内部提前写（见 KernelEmitsEarlyTurnEnd）。
            const auto* seqArg = static_cast<const KfcSequenceAllGatherArg*>(ctx.arg->algArg.get());
            CCU_CHK_RET(CcuKfcSequenceAllGatherNHRKernel(
                param[KFC_SEQUENCE_AG_INPUT], param[KFC_SEQUENCE_AG_OUTPUT], ctx.token,
                param[KFC_SEQUENCE_AG_TOTAL_SIZE], param[KFC_SEQUENCE_AG_OUTPUT_STRIDE],
                param[KFC_SEQUENCE_AG_NHR_PHASE_DONE_ADDR], param[KFC_SEQUENCE_AG_GO_SIZE_0],
                param[KFC_SEQUENCE_AG_GO_SIZE_1], param[KFC_SEQUENCE_AG_GO_SIZE_2], param[KFC_SEQUENCE_AG_GO_SIZE_3],
                ctx.arg->channels, ctx.arg->channelCount, seqArg->rankSizeLevel0, seqArg->rankIdxLevel0,
                seqArg->rankSizeLevel1, seqArg->rankIdxLevel1, ctx.arg->nhrStepInfoVector, ctx.arg->nhrRank2ChannelIdx,
                turnEndAddr));
        } else if (ctx.arg->algSubType == KFC_SEQUENCE_ALL_GATHER_SUB_TYPE) {
            // Sequence AG mission 1（intra 段）：轮询 inter 段序旗标后做框内 Mesh 散布
            // （input=output 中转、isInputOutputEqual=1）。帧布局见 KfcSequenceAllGatherParamIndex。
            const auto* seqArg = static_cast<const KfcSequenceAllGatherArg*>(ctx.arg->algArg.get());
            CCU_CHK_RET(CcuKfcSequenceAllGatherMeshKernel(
                param[KFC_SEQUENCE_AG_INPUT], param[KFC_SEQUENCE_AG_OUTPUT], ctx.token,
                param[KFC_SEQUENCE_AG_TOTAL_SIZE], param[KFC_SEQUENCE_AG_OUTPUT_STRIDE],
                param[KFC_SEQUENCE_AG_NHR_PHASE_DONE_ADDR], ctx.arg->channels, ctx.arg->channelCount,
                seqArg->rankSizeLevel0, seqArg->rankIdxLevel0, seqArg->rankSizeLevel1));
        } else if (ctx.arg->role == KfcServerRole::ALL_GATHER_NHR) {
            CCU_CHK_RET(CcuKfcAllGatherNHR1DMultiJettyMem2MemKernel(
                param[KFC_CONCURRENT_AG_NHR_INPUT], param[KFC_CONCURRENT_AG_NHR_OUTPUT], ctx.token,
                param[KFC_CONCURRENT_AG_NHR_SLICE_SIZE], param[KFC_CONCURRENT_AG_NHR_SLICE_SIZE_PER_JETTY],
                param[KFC_CONCURRENT_AG_NHR_LAST_SLICE_SIZE_PER_JETTY], param[KFC_CONCURRENT_AG_NHR_REPEAT_NUM_INV],
                param[KFC_CONCURRENT_AG_NHR_INPUT_SLICE_STRIDE], param[KFC_CONCURRENT_AG_NHR_OUTPUT_SLICE_STRIDE],
                param[KFC_CONCURRENT_AG_NHR_INPUT_REPEAT_STRIDE], param[KFC_CONCURRENT_AG_NHR_OUTPUT_REPEAT_STRIDE],
                param[KFC_CONCURRENT_AG_NHR_INPUT_OUTPUT_EQUAL], param[KFC_CONCURRENT_AG_NHR_GO_SIZE_0],
                param[KFC_CONCURRENT_AG_NHR_GO_SIZE_1], param[KFC_CONCURRENT_AG_NHR_GO_SIZE_2],
                param[KFC_CONCURRENT_AG_NHR_GO_SIZE_3], ctx.arg->channels, ctx.arg->channelCount,
                static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId, ctx.arg->jettyNum,
                ctx.arg->nhrStepInfoVector, ctx.arg->nhrRank2ChannelIdx));
        } else if (ctx.arg->role == KfcServerRole::ALL_GATHER_SOLE_NHR) {
            // SoleNHR（CcuSchedAllGatherSoleNHR）单帧布局见 KfcAllGatherSoleNhrParamIndex
            // （14 槽，[0]=opId 哨兵，repeatNum/stride 常量 kernel 内联，双 die 参数 die1Size/GO_D1，
            //  goSize 组按 kernelArg.axisId 选档；token 由 server ctx 注入；turnEndAddr 由
            //  server 传入，kernel 末步同步后、PostSync 前写 turn-end——D3）。
            const uint32_t goSizeBase =
                (ctx.arg->axisId == 0U) ? KFC_AG_SOLE_NHR_GO_D0_SIZE_0 : KFC_AG_SOLE_NHR_GO_D1_SIZE_0;
            // 末片与普通片同尺寸：die0LastSize/die1LastSize 以 DIE0_SIZE/DIE1_SIZE 重传
            CCU_CHK_RET(CcuKernelKfcAllGatherNHR1DMem2MemKernel(
                param[KFC_AG_SOLE_NHR_INPUT], param[KFC_AG_SOLE_NHR_OUTPUT], ctx.token,
                param[KFC_AG_SOLE_NHR_DIE0_SIZE], param[KFC_AG_SOLE_NHR_DIE1_SIZE], param[KFC_AG_SOLE_NHR_DIE0_SIZE],
                param[KFC_AG_SOLE_NHR_DIE1_SIZE], param[KFC_AG_SOLE_NHR_OUTPUT_SLICE_STRIDE], param[goSizeBase],
                param[goSizeBase + 1U], param[goSizeBase + 2U], param[goSizeBase + 3U], ctx.arg->channels,
                ctx.arg->channelCount, static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId, ctx.arg->axisId,
                ctx.arg->nhrStepInfoVector, ctx.arg->nhrRank2ChannelIdx, turnEndAddr));
        } else {
            // The queue payload layout is
            // [0]=op, [1]=input, [2]=output, [3]=outputOffset, [4]=sliceSize,
            // [5..8]=goSize, [9]=inputOffset, [10]=repeat, [11..12]=strides,
            // [13]=lastSliceSize, [14]=inplace.  The memory token is immutable
            // for the KFC server lifetime and comes from ctx.token.
            HCCL_INFO("[KFC][AllGather][Dispatch] route queue payload to CcuKfcAllGatherMesh1DMem2MemKernel, "
                      "token=serverContext");

            CCU_CHK_RET(CcuKfcAllGatherMesh1DMem2MemKernel(
                param[KFC_CONCURRENT_AG_MESH_INPUT], param[KFC_CONCURRENT_AG_MESH_OUTPUT], ctx.token,
                param[KFC_CONCURRENT_AG_MESH_OUTPUT_OFFSET], param[KFC_CONCURRENT_AG_MESH_SLICE_SIZE],
                param[KFC_CONCURRENT_AG_MESH_GO_SIZE_0], param[KFC_CONCURRENT_AG_MESH_GO_SIZE_1],
                param[KFC_CONCURRENT_AG_MESH_GO_SIZE_2], param[KFC_CONCURRENT_AG_MESH_GO_SIZE_3],
                param[KFC_CONCURRENT_AG_MESH_CURRENT_RANK_SLICE_INPUT_OFFSET],
                param[KFC_CONCURRENT_AG_MESH_REPEAT_NUM_INV], param[KFC_CONCURRENT_AG_MESH_INPUT_REPEAT_STRIDE],
                param[KFC_CONCURRENT_AG_MESH_OUTPUT_REPEAT_STRIDE], param[KFC_CONCURRENT_AG_MESH_LAST_SLICE_SIZE],
                param[KFC_CONCURRENT_AG_MESH_INPUT_OUTPUT_EQUAL], ctx.arg->channels, ctx.arg->channelCount,
                static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId));
        }
    } else if (ctx.arg->opParam.opType == HcclCMDType::HCCL_CMD_REDUCE_SCATTER) {
        if (ctx.arg->opParam.algName != nullptr &&
            std::strcmp(ctx.arg->opParam.algName, KFC_REDUCE_SCATTER_PEER_ONLY_ALG_NAME) == 0) {
            CCU_CHK_RET(CcuReduceScatterMeshMem2Mem1DPeerOnlyKernel(
                param[HBM_PARAM_IDX_1], param[HBM_PARAM_IDX_2], ctx.token, param[HBM_PARAM_IDX_4],
                param[HBM_PARAM_IDX_5], param[HBM_PARAM_IDX_7], param[HBM_PARAM_IDX_8], ctx.arg->channels,
                ctx.arg->channelCount, static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId,
                ctx.arg->opParam.DataDes.dataType, ctx.arg->opParam.reduceType));
        } else if (ctx.arg->role == KfcServerRole::REDUCE_SCATTER_SOLE_NHR) {
            // SoleNHRMultiLink 单帧布局见 KfcReduceScatterSoleNhrParamIndex（[0]=opId，[1..9] 为 NHR 参数，
            // [10..13] 为收尾 GroupCopy 的 goSize）。
            CCU_CHK_RET(CcuKfcReduceScatterNHR1DMultiJettyMem2MemKernel(
                param[KFC_RS_SOLE_NHR_INPUT], param[KFC_RS_SOLE_NHR_OUTPUT], ctx.token,
                param[KFC_RS_SOLE_NHR_SLICE_SIZE], param[KFC_RS_SOLE_NHR_INPUT_SLICE_STRIDE],
                param[KFC_RS_SOLE_NHR_SLICE_ONE_JETTY_SIZE], param[KFC_RS_SOLE_NHR_SLICE_LAST_JETTY_SIZE],
                param[KFC_RS_SOLE_NHR_REPEAT_NUM_INV], param[KFC_RS_SOLE_NHR_INPUT_REPEAT_STRIDE],
                param[KFC_RS_SOLE_NHR_OUTPUT_REPEAT_STRIDE], param[KFC_RS_SOLE_NHR_GO_SIZE_0],
                param[KFC_RS_SOLE_NHR_GO_SIZE_1], param[KFC_RS_SOLE_NHR_GO_SIZE_2], param[KFC_RS_SOLE_NHR_GO_SIZE_3],
                ctx.arg->channels, ctx.arg->channelCount, static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId,
                ctx.arg->jettyNum, ctx.arg->opParam.DataDes.dataType, ctx.arg->opParam.DataDes.outputType,
                ctx.arg->opParam.reduceType, ctx.arg->nhrStepInfoVector, ctx.arg->nhrRank2ChannelIdx));
        } else if (ctx.arg->role == KfcServerRole::REDUCE_SCATTER_SOLE_NHR_2DIE) {
            // SoleNHR 2Die 单帧布局见 KfcReduceScatterSoleNhr2DieParamIndex（[0]=opId，[1..20] 共 20 参数，
            // token 走 ctx.token）；双 die 两 mission 共享区间，axisId/axisSize 来自 kernelArg 区分实例。
            CCU_CHK_RET(CcuKfcReduceScatterNHR1D2DieMem2MemKernel(
                param[KFC_RS_SOLE_NHR_2DIE_INPUT], param[KFC_RS_SOLE_NHR_2DIE_OUTPUT], ctx.token,
                param[KFC_RS_SOLE_NHR_2DIE_DIE0_SIZE], param[KFC_RS_SOLE_NHR_2DIE_DIE1_SIZE],
                param[KFC_RS_SOLE_NHR_2DIE_DIE0_LAST_SLICE_SIZE], param[KFC_RS_SOLE_NHR_2DIE_DIE1_LAST_SLICE_SIZE],
                param[KFC_RS_SOLE_NHR_2DIE_INPUT_SLICE_STRIDE],
                param[KFC_RS_SOLE_NHR_2DIE_CURRENT_RANK_SLICE_OUTPUT_OFFSET],
                param[KFC_RS_SOLE_NHR_2DIE_INPUT_REPEAT_STRIDE], param[KFC_RS_SOLE_NHR_2DIE_OUTPUT_REPEAT_STRIDE],
                param[KFC_RS_SOLE_NHR_2DIE_REPEAT_NUM_VAR], param[KFC_RS_SOLE_NHR_2DIE_IS_INPUT_OUTPUT_EQUAL],
                param[KFC_RS_SOLE_NHR_2DIE_GO_SIZE_NORMAL_0], param[KFC_RS_SOLE_NHR_2DIE_GO_SIZE_NORMAL_1],
                param[KFC_RS_SOLE_NHR_2DIE_GO_SIZE_NORMAL_2], param[KFC_RS_SOLE_NHR_2DIE_GO_SIZE_NORMAL_3],
                param[KFC_RS_SOLE_NHR_2DIE_GO_SIZE_LAST_0], param[KFC_RS_SOLE_NHR_2DIE_GO_SIZE_LAST_1],
                param[KFC_RS_SOLE_NHR_2DIE_GO_SIZE_LAST_2], param[KFC_RS_SOLE_NHR_2DIE_GO_SIZE_LAST_3],
                param[KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_NORMAL_0], param[KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_NORMAL_1],
                param[KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_NORMAL_2], param[KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_NORMAL_3],
                param[KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_LAST_0], param[KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_LAST_1],
                param[KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_LAST_2], param[KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_LAST_3],
                ctx.arg->channels, ctx.arg->channelCount, static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId,
                ctx.arg->axisId, ctx.arg->axisSize, ctx.arg->opParam.DataDes.dataType,
                ctx.arg->opParam.DataDes.outputType, ctx.arg->opParam.reduceType, ctx.arg->nhrStepInfoVector,
                ctx.arg->nhrRank2ChannelIdx));
        } else if (ctx.arg->role == KfcServerRole::REDUCE_SCATTER_SOLE_MESH_2DIE) {
            // SoleMesh2Die 单帧布局见 KfcRsSoleMesh2DieParamIndex（[0]=opId 哨兵，[1..18] 共 19 槽）；
            // token 走 ctx.token；双 mission 共帧，
            // rsMesh2DieIsReduceToOutput/rsMesh2DieIsMerger/subRankGroup/rankSize 来自 kernelArg 按 mission 身份区分。
            // goSize 数组实参按 braced-init-list 构造临时 variable[4] 绑定数组引用形参。
            CcuKfcReduceScatterMesh1D2DieMem2MemKernel(
                param[KFC_RS_SOLE_MESH_2DIE_INPUT], param[KFC_RS_SOLE_MESH_2DIE_OUTPUT], ctx.token,
                param[KFC_RS_SOLE_MESH_2DIE_SCRATCH], param[KFC_RS_SOLE_MESH_2DIE_CURRANK_SLICE_INPUT_OFFSET],
                param[KFC_RS_SOLE_MESH_2DIE_INPUT_SLICE_STRIDE], param[KFC_RS_SOLE_MESH_2DIE_SLICE_SIZE],
                param[KFC_RS_SOLE_MESH_2DIE_INPUT_REPEAT_STRIDE], param[KFC_RS_SOLE_MESH_2DIE_OUTPUT_REPEAT_STRIDE],
                param[KFC_RS_SOLE_MESH_2DIE_REPEAT_NUM_VAR], param[KFC_RS_SOLE_MESH_2DIE_IS_INPUT_OUTPUT_EQUAL],
                {param[KFC_RS_SOLE_MESH_2DIE_GO_SIZE_NORMAL_0], param[KFC_RS_SOLE_MESH_2DIE_GO_SIZE_NORMAL_1],
                 param[KFC_RS_SOLE_MESH_2DIE_GO_SIZE_NORMAL_2], param[KFC_RS_SOLE_MESH_2DIE_GO_SIZE_NORMAL_3]},
                {param[KFC_RS_SOLE_MESH_2DIE_GO_SIZE_LAST_0], param[KFC_RS_SOLE_MESH_2DIE_GO_SIZE_LAST_1],
                 param[KFC_RS_SOLE_MESH_2DIE_GO_SIZE_LAST_2], param[KFC_RS_SOLE_MESH_2DIE_GO_SIZE_LAST_3]},
                ctx.arg->channels, ctx.arg->channelCount, static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId,
                ctx.arg->opParam.DataDes.dataType, ctx.arg->opParam.DataDes.outputType, ctx.arg->opParam.reduceType,
                ctx.arg->subRankGroup.data(), static_cast<uint32_t>(ctx.arg->subRankGroup.size()),
                ctx.arg->rsMesh2DieIsReduceToOutput, ctx.arg->rsMesh2DieIsMerger);
        } else if (ctx.arg->role == KfcServerRole::REDUCE_SCATTER_SEQ_MESH) {
            // Sequence 框内 mission：复用共享 mesh kernel，窗口参数按 kernelArg 维度（L0/idx0/L1）
            // 发射期派生（窗口数=L1、input 步进=L0*slice、transit 槽步进=slice、landing 槽步进=L0*chunk）
            const auto* seqArg = static_cast<const CcuKernelArgKfcRsSequenceMesh1DMem2Mem*>(ctx.arg->algArg.get());
            if (seqArg == nullptr) {
                HCCL_ERROR("[KFC][SeqMesh] algArg is null, skip dispatch.");
                return CCU_E_INTERNAL;
            }
            ccu::variable zeroOffset;
            zeroOffset = 0;
            ccu::variable sliceInputOffset;
            sliceInputOffset = 0;
            for (uint32_t i = 0; i < seqArg->rankIdxLevel0; ++i) {
                sliceInputOffset += param[KFC_RS_SEQ_INPUT_STRIDE];
            }
            ccu::variable inputWindowStride;
            inputWindowStride = 0;
            for (uint32_t i = 0; i < seqArg->rankSizeLevel0; ++i) {
                inputWindowStride += param[KFC_RS_SEQ_INPUT_STRIDE];
            }
            ccu::variable repeatNumInv;
            repeatNumInv = UINT64_MAX - static_cast<uint64_t>(seqArg->rankSizeLevel1);
            ccu::variable scratchWindowStride;
            scratchWindowStride = 0;
            for (uint32_t i = 0; i < seqArg->rankSizeLevel0; ++i) {
                scratchWindowStride += param[KFC_RS_SEQ_INTRA_CHUNK_SIZE];
            }
            CCU_CHK_RET(CcuKfcReduceScatterSequenceMesh1DMem2MemKernel(
                param[KFC_RS_SEQ_INTRA_INPUT], param[KFC_RS_SEQ_INTRA_TRANSIT], ctx.token,
                param[KFC_RS_SEQ_INTRA_SCRATCH], sliceInputOffset, zeroOffset, repeatNumInv, inputWindowStride,
                param[KFC_RS_SEQ_INTRA_SLICE_SIZE], scratchWindowStride, param[KFC_RS_SEQ_INTRA_CHUNK_SIZE],
                param[KFC_RS_SEQ_INTRA_CHUNK_LOOP_NUM], param[KFC_RS_SEQ_INTRA_TAIL_SIZE],
                param[KFC_RS_SEQ_INTRA_FULL_GO_ADDR_OFFSET], param[KFC_RS_SEQ_INTRA_FULL_GO_LOOP_PARAM],
                param[KFC_RS_SEQ_INTRA_FULL_GO_PARALLEL_PARAM], param[KFC_RS_SEQ_INTRA_FULL_GO_RESIDUAL],
                param[KFC_RS_SEQ_INTRA_TAIL_GO_ADDR_OFFSET], param[KFC_RS_SEQ_INTRA_TAIL_GO_LOOP_PARAM],
                param[KFC_RS_SEQ_INTRA_TAIL_GO_PARALLEL_PARAM], param[KFC_RS_SEQ_INTRA_TAIL_GO_RESIDUAL],
                ctx.arg->channels, ctx.arg->channelCount, seqArg->rankSizeLevel0, seqArg->rankIdxLevel0,
                ctx.arg->opParam.DataDes.dataType, ctx.arg->opParam.DataDes.outputType, ctx.arg->opParam.reduceType));
        } else if (ctx.arg->role == KfcServerRole::REDUCE_SCATTER_SEQ_NHR) {
            // Sequence 框间 mission：薄包装复用 NHR kernel；stepInfo/通道经 algArg 转发
            const auto* nhrArg =
                static_cast<const CcuKernelArgKfcReduceScatterNHR1DMultiJettyMem2Mem*>(ctx.arg->algArg.get());
            if (nhrArg == nullptr) {
                HCCL_ERROR("[KFC][SeqNHR] algArg is null, skip dispatch.");
                return CCU_E_INTERNAL;
            }
            CCU_CHK_RET(CcuKfcReduceScatterSequenceNHR1DMem2MemKernel(
                param[KFC_RS_SEQ_INTER_INPUT], param[KFC_RS_SEQ_INTER_OUTPUT], ctx.token,
                param[KFC_RS_SEQ_INTRA_SLICE_SIZE], param[KFC_RS_SEQ_INTRA_CHUNK_SIZE],
                param[KFC_RS_SEQ_INTER_FULL_CHUNK_LOOP_NUM], param[KFC_RS_SEQ_INTER_TAIL_INPUT],
                param[KFC_RS_SEQ_INTER_TAIL_SIZE], param[KFC_RS_SEQ_INTER_FULL_GO_0], param[KFC_RS_SEQ_INTER_FULL_GO_1],
                param[KFC_RS_SEQ_INTER_FULL_GO_2], param[KFC_RS_SEQ_INTER_FULL_GO_3], param[KFC_RS_SEQ_INTER_TAIL_GO_0],
                param[KFC_RS_SEQ_INTER_TAIL_GO_1], param[KFC_RS_SEQ_INTER_TAIL_GO_2], param[KFC_RS_SEQ_INTER_TAIL_GO_3],
                ctx.arg->channels, ctx.arg->channelCount, nhrArg->rankSize, nhrArg->rankId,
                ctx.arg->opParam.DataDes.dataType, ctx.arg->opParam.DataDes.outputType, ctx.arg->opParam.reduceType,
                nhrArg->stepInfoVector, nhrArg->rank2ChannelIdx));
        } else if (ctx.arg->role == KfcServerRole::REDUCE_SCATTER_NHR) {
            // 并发 RS 的 NHR mission 读 [16..28] 区间（见 KfcConcurrentReduceScatterParamIndex）。
            CCU_CHK_RET(CcuKfcReduceScatterNHR1DMultiJettyMem2MemKernel(
                param[KFC_CONCURRENT_RS_NHR_INPUT], param[KFC_CONCURRENT_RS_NHR_OUTPUT], ctx.token,
                param[KFC_CONCURRENT_RS_NHR_SLICE_SIZE], param[KFC_CONCURRENT_RS_NHR_INPUT_SLICE_STRIDE],
                param[KFC_CONCURRENT_RS_NHR_SLICE_ONE_JETTY_SIZE], param[KFC_CONCURRENT_RS_NHR_SLICE_LAST_JETTY_SIZE],
                param[KFC_CONCURRENT_RS_NHR_REPEAT_NUM_INV], param[KFC_CONCURRENT_RS_NHR_INPUT_REPEAT_STRIDE],
                param[KFC_CONCURRENT_RS_NHR_OUTPUT_REPEAT_STRIDE], param[KFC_CONCURRENT_RS_NHR_GO_SIZE_0],
                param[KFC_CONCURRENT_RS_NHR_GO_SIZE_1], param[KFC_CONCURRENT_RS_NHR_GO_SIZE_2],
                param[KFC_CONCURRENT_RS_NHR_GO_SIZE_3], ctx.arg->channels, ctx.arg->channelCount,
                static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId, ctx.arg->jettyNum,
                ctx.arg->opParam.DataDes.dataType, ctx.arg->opParam.DataDes.outputType, ctx.arg->opParam.reduceType,
                ctx.arg->nhrStepInfoVector, ctx.arg->nhrRank2ChannelIdx));
        } else if (ctx.arg->role == KfcServerRole::REDUCE_SCATTER_MESH) {
            // 并发 RS 的 Mesh mission 读 [1..15] 紧凑区间，形参顺序与 kernel 定义一致；
            // 窗口 repeat 死值（sole 语义：单窗口、零步进），发射期常量不占 xnData 槽。
            ccu::variable zeroStride;
            zeroStride = 0;
            ccu::variable oneShotRepeat;
            oneShotRepeat = UINT64_MAX - 1U;
            CCU_CHK_RET(CcuReduceScatterMesh1DMem2MemKernel(
                param[KFC_CONCURRENT_RS_MESH_INPUT], param[KFC_CONCURRENT_RS_MESH_OUTPUT], ctx.token,
                param[KFC_CONCURRENT_RS_MESH_SCRATCH], param[KFC_CONCURRENT_RS_MESH_RANK_SLICE_OFFSET], zeroStride,
                oneShotRepeat, zeroStride, zeroStride, zeroStride, param[KFC_CONCURRENT_RS_MESH_CHUNK_SIZE],
                param[KFC_CONCURRENT_RS_MESH_CHUNK_LOOP_NUM], param[KFC_CONCURRENT_RS_MESH_TAIL_SIZE],
                param[KFC_CONCURRENT_RS_MESH_FULL_GO_ADDR_OFFSET], param[KFC_CONCURRENT_RS_MESH_FULL_GO_LOOP_PARAM],
                param[KFC_CONCURRENT_RS_MESH_FULL_GO_PARALLEL_PARAM], param[KFC_CONCURRENT_RS_MESH_FULL_GO_RESIDUAL],
                param[KFC_CONCURRENT_RS_MESH_TAIL_GO_ADDR_OFFSET], param[KFC_CONCURRENT_RS_MESH_TAIL_GO_LOOP_PARAM],
                param[KFC_CONCURRENT_RS_MESH_TAIL_GO_PARALLEL_PARAM], param[KFC_CONCURRENT_RS_MESH_TAIL_GO_RESIDUAL],
                ctx.arg->channels, ctx.arg->channelCount, static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId,
                ctx.arg->opParam.DataDes.dataType, ctx.arg->opParam.DataDes.outputType, ctx.arg->opParam.reduceType));
        } else {
            // SoleMesh 路径保持 homm 兼容布局：[0..12] homm 专用 + [13..23] KFC chunk 参数；
            // 窗口 repeat 死值同并发分支（发射期常量，行为与历史 kernel 内写死一致）。
            ccu::variable zeroStride;
            zeroStride = 0;
            ccu::variable oneShotRepeat;
            oneShotRepeat = UINT64_MAX - 1U;
            CCU_CHK_RET(CcuReduceScatterMesh1DMem2MemKernel(
                param[HBM_PARAM_IDX_1], param[HBM_PARAM_IDX_2], ctx.token, param[HBM_PARAM_IDX_3],
                param[HBM_PARAM_IDX_4], zeroStride, oneShotRepeat, zeroStride, zeroStride, zeroStride,
                param[HBM_PARAM_IDX_KFC_CHUNK_SIZE], param[HBM_PARAM_IDX_KFC_CHUNK_LOOP_NUM],
                param[HBM_PARAM_IDX_KFC_TAIL_SIZE], param[HBM_PARAM_IDX_KFC_FULL_GO_ADDR_OFFSET],
                param[HBM_PARAM_IDX_KFC_FULL_GO_LOOP_PARAM], param[HBM_PARAM_IDX_KFC_FULL_GO_PARALLEL_PARAM],
                param[HBM_PARAM_IDX_KFC_FULL_GO_RESIDUAL], param[HBM_PARAM_IDX_KFC_TAIL_GO_ADDR_OFFSET],
                param[HBM_PARAM_IDX_KFC_TAIL_GO_LOOP_PARAM], param[HBM_PARAM_IDX_KFC_TAIL_GO_PARALLEL_PARAM],
                param[HBM_PARAM_IDX_KFC_TAIL_GO_RESIDUAL], ctx.arg->channels, ctx.arg->channelCount,
                static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId, ctx.arg->opParam.DataDes.dataType,
                ctx.arg->opParam.DataDes.outputType, ctx.arg->opParam.reduceType));
        }
    } else if (ctx.arg->opParam.opType == HcclCMDType::HCCL_CMD_ALLREDUCE) {
        if (ctx.arg->role == KfcServerRole::AR_SEQUENCE_MESH || ctx.arg->role == KfcServerRole::AR_SEQUENCE_NHR) {
            // AR Sequence 双 mission 按链路所在 die 分组。mission 0（Mesh die）：段① → 置 f1 → 等 f2 → 段④；
            // mission 1（NHR die）：等 f1 → 段② → 段③ → 置 f2。turn-end 由主循环在各 mission 派发后写；
            // 段③ kernel 无条件写 turnEndAddr，传 scratch 死写
            auto& segs = ctx.arg->tilingArgs;
            // 折叠产生的段条目（opId 为 0、不带嵌套段）在构图期也会进入本分支；它们运行期永不匹配，不派发
            if (ctx.arg->opId == KFC_AR_SEQ_SEGMENT_ARG_OP_ID) {
                return CCU_SUCCESS;
            }
            // 构图期校验：两段由 BuildKfcServer 折叠写入，条目不足说明该 kernelArg 未经折叠
            if (segs.size() < KFC_AR_SEQ_SEGMENTS_PER_MISSION) {
                HCCL_ERROR(
                    "[DispatchKfcSubKernel] AR_SEQUENCE mission needs [%u] segment args, got [%zu]",
                    KFC_AR_SEQ_SEGMENTS_PER_MISSION, segs.size());
                return CCU_E_INTERNAL;
            }
            ccu::variable zero; // 段间 offset 恒 0（每卡紧凑布局）；段② isInputOutputEqual 恒 0：
            // front≠rear 恒非就地（收尾 GroupCopy 执行）
            // 段②③ die1 两参恒 0（inter 级单 die）
            zero = 0;
            ccu::variable repeatNumInv; // repeatNum=1 编码（UINT64_MAX-1，2Die prepare 同口径）
            repeatNumInv = UINT64_MAX - 1U;
            if (ctx.arg->role == KfcServerRole::AR_SEQUENCE_NHR) {
                const auto* segRsInter = segs[0].get();
                const auto* segAgInter = segs[1].get();
                // 段②③ inter 槽位偏移 = rankIdxLevel1 × slice2 字节。CCU 无变量×常量乘法，
                // 按 kernel 的 inputSliceOffset 同款 host 循环发射累加 IR。段② park 落
                // rear+本 rank 槽；段③ input 同槽（in-place：own 槽直发/收尾自拷贝均在此槽，
                // 对端写入只落 j' 槽——与 rear+0 直收的写读竞争窗口不相交）
                ccu::variable interSlotOffset;
                interSlotOffset = 0;
                for (uint32_t i = 0; i < segRsInter->rankId; ++i) {
                    interSlotOffset += param[KFC_AR_SEQ_RS_AG_INTER_SLICE_SIZE];
                }
                ccu::variable agInterInputBase;
                agInterInputBase = param[KFC_AR_SEQ_CCL_REAR];
                agInterInputBase += interSlotOffset;
                CCU_CHK_RET(ArSeqWaitDone(paramAddr, KFC_AR_SEQ_FLAG_MESH_DONE));
                CCU_CHK_RET(CcuKfcReduceScatterNHR1D2DieMem2MemKernel(
                    param[KFC_AR_SEQ_CCL_FRONT], param[KFC_AR_SEQ_CCL_REAR], ctx.token,
                    param[KFC_AR_SEQ_RS_AG_INTER_SLICE_SIZE], zero, param[KFC_AR_SEQ_RS_AG_INTER_LAST_SLICE_SIZE], zero,
                    param[KFC_AR_SEQ_RS_AG_INTER_SLICE_SIZE], interSlotOffset, zero, zero, repeatNumInv, zero,
                    param[KFC_AR_SEQ_RS_AG_INTER_GO_0], param[KFC_AR_SEQ_RS_AG_INTER_GO_1],
                    param[KFC_AR_SEQ_RS_AG_INTER_GO_2], param[KFC_AR_SEQ_RS_AG_INTER_GO_3],
                    param[KFC_AR_SEQ_RS_AG_INTER_GO_0], param[KFC_AR_SEQ_RS_AG_INTER_GO_1],
                    param[KFC_AR_SEQ_RS_AG_INTER_GO_2], param[KFC_AR_SEQ_RS_AG_INTER_GO_3], zero, zero, zero, zero,
                    zero, zero, zero, zero, segRsInter->channels, segRsInter->channelCount,
                    static_cast<uint32_t>(segRsInter->rankSize), segRsInter->rankId, segRsInter->axisId,
                    segRsInter->axisSize, segRsInter->opParam.DataDes.dataType, segRsInter->opParam.DataDes.outputType,
                    segRsInter->opParam.reduceType, segRsInter->nhrStepInfoVector, segRsInter->nhrRank2ChannelIdx));
                CCU_CHK_RET(CcuKernelKfcAllGatherNHR1DMem2MemKernel(
                    agInterInputBase, param[KFC_AR_SEQ_CCL_REAR], ctx.token, param[KFC_AR_SEQ_RS_AG_INTER_SLICE_SIZE],
                    zero, param[KFC_AR_SEQ_RS_AG_INTER_LAST_SLICE_SIZE], zero, param[KFC_AR_SEQ_RS_AG_INTER_SLICE_SIZE],
                    param[KFC_AR_SEQ_RS_AG_INTER_GO_0], param[KFC_AR_SEQ_RS_AG_INTER_GO_1],
                    param[KFC_AR_SEQ_RS_AG_INTER_GO_2], param[KFC_AR_SEQ_RS_AG_INTER_GO_3], segAgInter->channels,
                    segAgInter->channelCount, static_cast<uint32_t>(segAgInter->rankSize), segAgInter->rankId,
                    segAgInter->axisId, segAgInter->nhrStepInfoVector, segAgInter->nhrRank2ChannelIdx,
                    param[KFC_AR_SEQ_SCRATCH]));
                CCU_CHK_RET(ArSeqMarkDone(paramAddr, KFC_AR_SEQ_FLAG_NHR_DONE));
                return CCU_SUCCESS;
            }
            const auto* segRsIntra = segs[0].get();
            const auto* segAgIntra = segs[1].get();
            CCU_CHK_RET(CcuReduceScatterMesh1DMem2MemKernel(
                param[KFC_AR_SEQ_INPUT], param[KFC_AR_SEQ_CCL_FRONT], ctx.token, param[KFC_AR_SEQ_SCRATCH],
                param[KFC_AR_SEQ_RS_INTRA_RANK_SLICE_OFFSET], zero, repeatNumInv, zero, zero, zero,
                param[KFC_AR_SEQ_RS_INTRA_CHUNK_SIZE], param[KFC_AR_SEQ_RS_INTRA_CHUNK_LOOP_NUM],
                param[KFC_AR_SEQ_RS_INTRA_CHUNK_TAIL_SIZE], param[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_FULL_0],
                param[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_FULL_1], param[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_FULL_2],
                param[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_FULL_3], param[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_0],
                param[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_1], param[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_2],
                param[KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_3], segRsIntra->channels, segRsIntra->channelCount,
                static_cast<uint32_t>(segRsIntra->rankSize), segRsIntra->rankId, segRsIntra->opParam.DataDes.dataType,
                segRsIntra->opParam.DataDes.outputType, segRsIntra->opParam.reduceType));
            CCU_CHK_RET(ArSeqMarkDone(paramAddr, KFC_AR_SEQ_FLAG_MESH_DONE));
            ccu::variable nhrDoneFlagAddr;
            ArSeqFlagAddr(nhrDoneFlagAddr, paramAddr, KFC_AR_SEQ_FLAG_NHR_DONE);
            CCU_CHK_RET(CcuKfcArSeqAllGatherMesh1DMem2MemKernel(
                param[KFC_AR_SEQ_CCL_REAR], param[KFC_AR_SEQ_OUTPUT], ctx.token,
                param[KFC_AR_SEQ_RS_INTRA_RANK_SLICE_OFFSET], param[KFC_AR_SEQ_AG_INTRA_SLICE_SIZE],
                param[KFC_AR_SEQ_AG_INTRA_GO_0], param[KFC_AR_SEQ_AG_INTRA_GO_1], param[KFC_AR_SEQ_AG_INTRA_GO_2],
                param[KFC_AR_SEQ_AG_INTRA_GO_3], zero, repeatNumInv, zero, zero,
                param[KFC_AR_SEQ_AG_INTRA_LAST_SLICE_SIZE], zero, nhrDoneFlagAddr, segAgIntra->channels,
                segAgIntra->channelCount, static_cast<uint32_t>(segAgIntra->rankSize), segAgIntra->rankId));
            return CCU_SUCCESS;
        }
        if (ctx.arg->role == KfcServerRole::ALL_REDUCE_SOLE_NHR) {
            // SoleNHR（CcuSchedAllReduceSoleNHR）单帧布局见 KfcAllReduceSoleNhrParamIndex
            // （[0]=opId 哨兵；die 切分/分片尺寸/末片尺寸由 AIV prepare 写入；token 走 ctx.token）。
            CCU_CHK_RET(CcuKernelKfcAllReduceNHR1DMem2MemKernel(
                param[KFC_AR_SOLE_NHR_INPUT], param[KFC_AR_SOLE_NHR_OUTPUT], ctx.token,
                param[KFC_AR_SOLE_NHR_IS_INPUT_OUTPUT_EQUAL], param[KFC_AR_SOLE_NHR_DIE0_SIZE],
                param[KFC_AR_SOLE_NHR_DIE1_SIZE], param[KFC_AR_SOLE_NHR_DIE0_SLICE_SIZE],
                param[KFC_AR_SOLE_NHR_DIE1_SLICE_SIZE], param[KFC_AR_SOLE_NHR_DIE0_LAST_SLICE_SIZE],
                param[KFC_AR_SOLE_NHR_DIE1_LAST_SLICE_SIZE], ctx.arg->channels, ctx.arg->channelCount,
                static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId, ctx.arg->axisId, ctx.arg->axisSize,
                ctx.arg->opParam.DataDes.dataType, ctx.arg->opParam.DataDes.outputType, ctx.arg->opParam.reduceType,
                ctx.arg->nhrStepInfoVector, ctx.arg->nhrRank2ChannelIdx));
        } else if (ctx.arg->role == KfcServerRole::ALL_REDUCE_SOLE_NHR_MULTI_LINK) {
            // SoleNHRMultiLink（CcuSchedAllReduceSoleNHRMultiLink）单帧布局见
            // KfcAllReduceSoleNhrMultiLinkParamIndex（[0]=opId 哨兵，[1..7] 为 NHR 分片参数；
            // token 走 ctx.token）。
            CCU_CHK_RET(CcuKernelKfcAllReduceNHR1DMultiJettyMem2MemKernel(
                param[KFC_AR_SOLE_NHR_ML_INPUT], param[KFC_AR_SOLE_NHR_ML_OUTPUT], ctx.token,
                param[KFC_AR_SOLE_NHR_ML_IS_INPUT_OUTPUT_EQUAL], param[KFC_AR_SOLE_NHR_ML_DATA_SIZE_PER_RANK],
                param[KFC_AR_SOLE_NHR_ML_DATA_SIZE_PER_PORT], param[KFC_AR_SOLE_NHR_ML_LAST_RANK_SLICE_SIZE],
                param[KFC_AR_SOLE_NHR_ML_LAST_PORT_SLICE_SIZE], ctx.arg->channels, ctx.arg->channelCount,
                static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId, ctx.arg->jettyNum,
                ctx.arg->opParam.DataDes.dataType, ctx.arg->opParam.DataDes.outputType, ctx.arg->opParam.reduceType,
                ctx.arg->nhrStepInfoVector, ctx.arg->nhrRank2ChannelIdx));
        } else {
            CCU_CHK_RET(CcuKfcAllReduceMesh1DMem2MemKernel(
                param[HBM_PARAM_IDX_1], param[HBM_PARAM_IDX_2], ctx.token, param[HBM_PARAM_IDX_3],
                param[HBM_PARAM_IDX_4], param[HBM_PARAM_IDX_5], param[HBM_PARAM_IDX_6], param[HBM_PARAM_IDX_7],
                param[HBM_PARAM_IDX_8], param[HBM_PARAM_IDX_9], param[HBM_PARAM_IDX_10], param[HBM_PARAM_IDX_11],
                param[HBM_PARAM_IDX_12], param[HBM_PARAM_IDX_13], param[HBM_PARAM_IDX_14], param[HBM_PARAM_IDX_15],
                param[HBM_PARAM_IDX_16], param[HBM_PARAM_IDX_17], param[HBM_PARAM_IDX_18], param[HBM_PARAM_IDX_19],
                param[HBM_PARAM_IDX_20], param[HBM_PARAM_IDX_21], param[HBM_PARAM_IDX_22], param[HBM_PARAM_IDX_23],
                param[HBM_PARAM_IDX_24], param[HBM_PARAM_IDX_25], ctx.arg->channels, ctx.arg->channelCount,
                static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId, ctx.arg->opParam.DataDes.dataType,
                ctx.arg->opParam.DataDes.outputType, ctx.arg->opParam.reduceType));
        }
    } else if (ctx.arg->opParam.opType == HcclCMDType::HCCL_CMD_ALLTOALLV) {
        if (ctx.arg->role == KfcServerRole::ALL_TO_ALL_V_MESH) {
            CCU_CHK_RET(DispatchConcurrentAllToAllVMission(param, ctx, KFC_CONCURRENT_A2AV_MESH_INPUT));
        } else if (ctx.arg->role == KfcServerRole::ALL_TO_ALL_V_CLOS) {
            CCU_CHK_RET(DispatchConcurrentAllToAllVMission(param, ctx, KFC_CONCURRENT_A2AV_CLOS_INPUT));
        } else if (ctx.arg->role == KfcServerRole::ALL_TO_ALL_V_MULTILINK) {
            // A2AV MultiLink：帧布局在 plain A2AV 的 10 槽上追加 param[10]（等分快路径切片
            // 字节数，0 表示走 msgExt 变长路径：extAddr=param[9]；双 mission 共享同一参数帧，
            // rankGroup/withMyRank 区分实例）
            return CcuAlltoAllVMesh1D2DieKernel(
                param[HBM_PARAM_IDX_1], param[HBM_PARAM_IDX_2], ctx.token, param[HBM_PARAM_IDX_9],
                (ctx.arg->splitByDie && ctx.arg->dieId == 1U) ? param[HBM_PARAM_IDX_14] : param[HBM_PARAM_IDX_10],
                (ctx.arg->splitByDie && ctx.arg->dieId == 1U) ? param[HBM_PARAM_IDX_15] : param[HBM_PARAM_IDX_11],
                (ctx.arg->splitByDie && ctx.arg->dieId == 1U) ? param[HBM_PARAM_IDX_16] : param[HBM_PARAM_IDX_12],
                (ctx.arg->splitByDie && ctx.arg->dieId == 1U) ? param[HBM_PARAM_IDX_17] : param[HBM_PARAM_IDX_13],
                ctx.arg->channels, ctx.arg->channelCount, ctx.arg->rankId, ctx.arg->withMyRank, ctx.arg->splitByDie,
                ctx.arg->dieId, static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->peerBatchSize, ctx.arg->rankGroup);
        } else {
            CCU_CHK_RET(CcuAlltoAllVMesh1DKernel(
                param[HBM_PARAM_IDX_1], param[HBM_PARAM_IDX_2], ctx.token, param[HBM_PARAM_IDX_3],
                param[HBM_PARAM_IDX_4], param[HBM_PARAM_IDX_9], param[HBM_PARAM_IDX_5], param[HBM_PARAM_IDX_6],
                param[HBM_PARAM_IDX_7], param[HBM_PARAM_IDX_8], ctx.arg->channels, ctx.arg->channelCount,
                static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId));
        }
    } else if (ctx.arg->opParam.opType == HcclCMDType::HCCL_CMD_ALLTOALL) {
        if (ctx.arg->role == KfcServerRole::ALL_TO_ALL_MULTI_JETTY) {
            CCU_CHK_RET(CcuAllToAllMesh1DMultiJettyKernel(
                param[KFC_A2A_MJ_INPUT], param[KFC_A2A_MJ_OUTPUT], ctx.token, param[KFC_A2A_MJ_SLICE_SIZE],
                param[KFC_A2A_MJ_SRC_STRIDE], param[KFC_A2A_MJ_SRC_OFFSET], param[KFC_A2A_MJ_DST_OFFSET],
                param[KFC_A2A_MJ_GO_SIZE_0], param[KFC_A2A_MJ_GO_SIZE_1], param[KFC_A2A_MJ_GO_SIZE_2],
                param[KFC_A2A_MJ_GO_SIZE_3], param[KFC_A2A_MJ_SLICE_SIZE_PER_JETTY],
                param[KFC_A2A_MJ_LAST_SLICE_SIZE_PER_JETTY], ctx.arg->channels, ctx.arg->channelCount,
                static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId, ctx.arg->jettyNum));
        } else if (ctx.arg->role == KfcServerRole::ALL_TO_ALL_MESH) {
            CCU_CHK_RET(CcuAllToAllMesh1DMultiJettyKernel(
                param[KFC_CONCURRENT_A2A_MESH_INPUT], param[KFC_CONCURRENT_A2A_MESH_OUTPUT], ctx.token,
                param[KFC_CONCURRENT_A2A_MESH_SLICE_SIZE], param[KFC_CONCURRENT_A2A_MESH_SRC_STRIDE],
                param[KFC_CONCURRENT_A2A_MESH_SRC_OFFSET], param[KFC_CONCURRENT_A2A_MESH_DST_OFFSET],
                param[KFC_CONCURRENT_A2A_MESH_GO_SIZE_0], param[KFC_CONCURRENT_A2A_MESH_GO_SIZE_1],
                param[KFC_CONCURRENT_A2A_MESH_GO_SIZE_2], param[KFC_CONCURRENT_A2A_MESH_GO_SIZE_3],
                param[KFC_CONCURRENT_A2A_MESH_SLICE_SIZE_PER_JETTY],
                param[KFC_CONCURRENT_A2A_MESH_LAST_SLICE_SIZE_PER_JETTY], ctx.arg->channels, ctx.arg->channelCount,
                static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId, ctx.arg->jettyNum));
        } else if (ctx.arg->role == KfcServerRole::ALL_TO_ALL_CLOS) {
            CCU_CHK_RET(CcuAllToAllMesh1DMultiJettyKernel(
                param[KFC_CONCURRENT_A2A_CLOS_INPUT], param[KFC_CONCURRENT_A2A_CLOS_OUTPUT], ctx.token,
                param[KFC_CONCURRENT_A2A_CLOS_SLICE_SIZE], param[KFC_CONCURRENT_A2A_CLOS_SRC_STRIDE],
                param[KFC_CONCURRENT_A2A_CLOS_SRC_OFFSET], param[KFC_CONCURRENT_A2A_CLOS_DST_OFFSET],
                param[KFC_CONCURRENT_A2A_CLOS_GO_SIZE_0], param[KFC_CONCURRENT_A2A_CLOS_GO_SIZE_1],
                param[KFC_CONCURRENT_A2A_CLOS_GO_SIZE_2], param[KFC_CONCURRENT_A2A_CLOS_GO_SIZE_3],
                param[KFC_CONCURRENT_A2A_CLOS_SLICE_SIZE_PER_JETTY],
                param[KFC_CONCURRENT_A2A_CLOS_LAST_SLICE_SIZE_PER_JETTY], ctx.arg->channels, ctx.arg->channelCount,
                static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId, ctx.arg->jettyNum));
        } else if (ctx.arg->role == KfcServerRole::ALL_TO_ALL_MULTILINK) {
            // A2A MultiLink：帧布局同 plain A2A 的 11 槽，逐槽转发（含 prepare 恒写 0 的
            // srcOffset=param[5]）；双 mission 共享同一参数帧，非 2Plus6 下 FULLMESH/CLOS kernel
            // 参数逐槽全同，rankGroup/withMyRank 区分实例；sliceSize=full（2Plus6 劈分未启用）
            return CcuAllToAllMesh2DieKernel(
                param[HBM_PARAM_IDX_1], param[HBM_PARAM_IDX_2], ctx.token, param[HBM_PARAM_IDX_3],
                param[HBM_PARAM_IDX_4], param[HBM_PARAM_IDX_5], param[HBM_PARAM_IDX_6], param[HBM_PARAM_IDX_7],
                param[HBM_PARAM_IDX_8], param[HBM_PARAM_IDX_9], param[HBM_PARAM_IDX_10], ctx.arg->channels,
                param[HBM_PARAM_IDX_11], param[HBM_PARAM_IDX_12], param[HBM_PARAM_IDX_13], param[HBM_PARAM_IDX_14],
                param[HBM_PARAM_IDX_15], param[HBM_PARAM_IDX_16], param[HBM_PARAM_IDX_17], param[HBM_PARAM_IDX_18],
                param[HBM_PARAM_IDX_19], param[HBM_PARAM_IDX_20], param[HBM_PARAM_IDX_21], param[HBM_PARAM_IDX_22],
                param[HBM_PARAM_IDX_23], param[HBM_PARAM_IDX_24], ctx.arg->channelCount, ctx.arg->rankId,
                ctx.arg->withMyRank, ctx.arg->splitByDie, ctx.arg->dieId, ctx.arg->peerBatchSize, ctx.arg->rankGroup);
        } else {
            CCU_CHK_RET(CcuAlltoAllMesh1DKernel(
                param[HBM_PARAM_IDX_1], param[HBM_PARAM_IDX_2], ctx.token, param[HBM_PARAM_IDX_3],
                param[HBM_PARAM_IDX_4], param[HBM_PARAM_IDX_5], param[HBM_PARAM_IDX_6], param[HBM_PARAM_IDX_7],
                param[HBM_PARAM_IDX_8], param[HBM_PARAM_IDX_9], param[HBM_PARAM_IDX_10], ctx.arg->channels,
                ctx.arg->channelCount, static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId,
                ctx.arg->loadFromMem));
        }
    } else if (ctx.arg->opParam.opType == HcclCMDType::HCCL_CMD_HALF_ALLTOALLV) {
        CCU_CHK_RET(CcuKfcHalfAlltoAllVMesh1DKernel(
            param[HBM_PARAM_IDX_1], param[HBM_PARAM_IDX_2], param[HBM_PARAM_IDX_3], param[HBM_PARAM_IDX_4],
            param[HBM_PARAM_IDX_5], param[HBM_PARAM_IDX_6], param[HBM_PARAM_IDX_7], param[HBM_PARAM_IDX_8], ctx.token,
            ctx.arg->channels, ctx.arg->channelCount, static_cast<uint32_t>(ctx.arg->rankSize), ctx.arg->rankId,
            ctx.arg->localWinAddr, ctx.missionNum, ctx.missionIndex, ctx.arg->hostMissionIndex,
            GetKfcServerMissionNum(ctx.arg->opParam.algName)));
    }
    return CCU_SUCCESS;
}

CcuResult KfcServerGenCircularQueue(KfcServerContext& ctx)
{
    HCCL_INFO("[KfcServerGenCircularQueue] KfcServerGenCircularQueue start");
    CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(2));

    ccu::variable repeatCond; // 存放《控制repeat循环执行的条件》的寄存器
    repeatCond = 0;
    ccu::variable turnStartSig; // 存放《轮次执行开始信号》的寄存器
    turnStartSig = 0;
    ccu::variable turnEndSig; // 存放《轮次执行完成信号》的寄存器，在循环中固定为1
    turnEndSig = 1;

    // 使用独立XN保存队列游标，避免Variable拷贝构造与context基址共享handle。
    ccu::variable waitAddr;
    ccu::variable recordAddr;
    ccu::variable paramAddr;
    waitAddr = ctx.waitAddr;
    recordAddr = ctx.recordAddr;
    paramAddr = ctx.xnAddr;

    ccu::variable ckeSize; // 其他寄存器
    ckeSize = CCU_ONE_PARAM_SIZE;
    ccu::variable paramSize;
    paramSize = CCU_PARAM_NUM_MAX * CCU_ONE_PARAM_SIZE;

    ccu::variable queueIdx;
    ccu::variable queueEnd;
    ccu::variable one;
    queueIdx = 0;
    one = 1;
    queueEnd = CCU_TASK_NUM_MAX;

    // 存放<每轮算子参数>的寄存器
    ccu::array<ccu::variable> param(CCU_PARAM_NUM_PER_DIE);
    CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(3));

    ccu::variable activeServer;

    CCU_WHILE(repeatCond == 0)
    {
        CCU_CHK_RET(WaitTurnStartSig(waitAddr, turnStartSig, ctx, queueIdx));
        // msprof can collapse repeated visits to a marker into its last visit.
        // Sample the load at queue slot zero separately from the Finalize turn.
        if (CcuKfcProbesEnabled()) {
            CCU_IF(queueIdx == 0) { CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(4)); }
        }
        CCU_CHK_RET(LoadFuncParamFromMemory(paramAddr, param, ctx, queueIdx));
        if (CcuKfcProbesEnabled()) {
            CCU_IF(queueIdx == 0) { CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(afterParamLoadCallProbe)); }
        }
        CCU_IF(param[HBM_PARAM_IDX_0] == INVALID_U64) { repeatCond = 1; }
        CCU_IF(param[HBM_PARAM_IDX_0] != INVALID_U64)
        {
            activeServer = 0;
            const auto* serverArg = ctx.arg;
            for (const auto& arg : serverArg->tilingArgs) {
                CCU_IF(param[HBM_PARAM_IDX_0] == arg->opId)
                {
                    activeServer = 1;
                    ctx.arg = arg.get();
                    CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(0));
                    CCU_CHK_RET(MissionPreSync(param[HBM_PARAM_IDX_0], ctx));
                    CCU_CHK_RET(DispatchKfcSubKernel(param, ctx, recordAddr, paramAddr));
                    CCU_CHK_RET(MissionPostSync(ctx));
                    CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(1));
                    // SoleNHR AG may emit turn-end inside its subkernel.
                    if (!KernelEmitsEarlyTurnEnd(ctx)) {
                        CCU_CHK_RET(SetTurnEndSig(recordAddr, turnEndSig, ctx));
                    }
                    ctx.arg = serverArg;
                }
            }
            CCU_IF(activeServer == 0) { CCU_CHK_RET(SetTurnEndSig(recordAddr, turnEndSig, ctx)); }
            CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(5));
        }
        waitAddr += ckeSize;
        recordAddr += ckeSize;
        paramAddr += paramSize;
        queueIdx += one;
        CCU_IF(queueIdx == static_cast<u64>(CCU_TASK_NUM_MAX))
        {
            waitAddr = ctx.waitAddr;
            recordAddr = ctx.recordAddr;
            paramAddr = ctx.xnAddr;
            queueIdx = 0;
        }
    }
    CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(6));
    return CCU_SUCCESS;
}

CcuResult SlaveKfcServerGenCircularQueue(KfcServerContext& ctx)
{
    CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(2));
    ccu::variable signature;  // 算子签名
    ccu::variable repeatCond; // 存放《控制repeat循环执行的条件》的寄存器
    repeatCond = 0;

    ccu::variable paramAddr;
    paramAddr = ctx.xnAddr;

    // 参数循环队列 wraparound 游标（声明即初始化见下方赋值，参数帧推进与回绕共用）。
    // 不可写为 "Variable x = imm"：Variable 无整型转换构造，须经 operator= 赋值。
    ccu::variable paramSize;
    paramSize = CCU_PARAM_NUM_MAX * CCU_ONE_PARAM_SIZE;
    ccu::variable queueIdx;
    queueIdx = 0;
    ccu::variable one;
    one = 1;

    ccu::array<ccu::variable> param(CCU_PARAM_NUM_PER_DIE); // 存放<每轮算子参数>的寄存器
    CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(3));

    CCU_WHILE(repeatCond == 0)
    {
        // 哨兵轮次不进 barrier，保持 slave 与 master 的 barrier 对称
        if (CcuKfcProbesEnabled()) {
            CCU_IF(queueIdx == 0) { CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(4)); }
        }
        CCU_CHK_RET(LoadFuncParamFromMemory(paramAddr, param, ctx, queueIdx));
        if (CcuKfcProbesEnabled()) {
            CCU_IF(queueIdx == 0) { CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(afterParamLoadCallProbe)); }
        }
        CCU_IF(param[HBM_PARAM_IDX_0] == INVALID_U64) { repeatCond = 1; }
        CCU_IF(param[HBM_PARAM_IDX_0] != INVALID_U64)
        {
            // Only valid communication turns emit start/end markers; Finalize is excluded.
            CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(0));
            CCU_CHK_RET(MissionPreSync(param[HBM_PARAM_IDX_0], ctx));
            // turnEndAddr 仅 SoleNHR AG 消费；slave 不会以该角色 dispatch（死代码路径，保持编译）。
            CCU_CHK_RET(DispatchKfcSubKernel(param, ctx, ctx.recordAddr, paramAddr));
            CCU_CHK_RET(MissionPostSync(ctx));
            // End includes mission synchronization, before the common turn-end signal.
            CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(1));
        }
        // 推进参数地址游标，wraparound at CCU_TASK_NUM_MAX
        paramAddr += paramSize;
        queueIdx += one;
        CCU_IF(queueIdx == static_cast<u64>(CCU_TASK_NUM_MAX))
        {
            paramAddr = ctx.xnAddr;
            queueIdx = 0;
        }
    }
    CCU_CHK_RET(CcuKfcAlgorithmBoundaryProbe(6));
    return CCU_SUCCESS;
}

// ============================================================================
// 主入口 Kernel 函数
// ============================================================================
CcuResult CcuKfcServerKernel(CcuKernelArg arg)
{
    auto* kernelArg = static_cast<CcuKernelArgKfcServer*>(arg);
    KfcServerContext ctx;
    HCCL_INFO("[CcuKernelKfcServer][asccomm] KfcServer run (dataplane primitives from libasccomm_ccu)");
    CCU_CHK_RET(ParseKernelArg(ctx, kernelArg));
    HCCL_INFO("[CcuKernelKfcServer] ParseKernelArg finish");
    CCU_CHK_RET(InitResource(ctx));
    HCCL_INFO("[CcuKernelKfcServer] InitResource finish");
    CCU_CHK_RET(LoadArgs(ctx));
    HCCL_INFO("[CcuKernelKfcServer] LoadArgs finish");
    CCU_CHK_RET(CompArgs(ctx));
    HCCL_INFO("[CcuKernelKfcServer] CompArgs finish");
    HCCL_INFO("[GenCircularQueue] KfcServer start");
    CCU_CHK_RET(KfcServerGenCircularQueue(ctx));
    HCCL_INFO("[CcuKernelKfcServer] KfcServer end");
    return CCU_SUCCESS;
}

} // namespace mc2_ops_hccl
