/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCL_KFC_SERVER_MESSAGE_H
#define HCCL_KFC_SERVER_MESSAGE_H

#include <cstdint>

namespace HcclKfcProtocol {

constexpr uint32_t KFC_MAX_TILING_NUM = 2U;
constexpr uint32_t KFC_MAX_MISSION_NUM = 2U;
constexpr uint32_t KFC_MAXIMUM_MISSION_NUM = 16U;
// Each tiling has at most 16 logical missions; two tilings can require 32 servers.
constexpr uint32_t KFC_MAX_SERVER_NUM = KFC_MAX_TILING_NUM * KFC_MAXIMUM_MISSION_NUM;
constexpr uint32_t KFC_SIGNAL_REGIONS_PER_MISSION = 2U;
constexpr uint32_t KFC_SIGNAL_REGION_NUM = KFC_MAX_SERVER_NUM * KFC_SIGNAL_REGIONS_PER_MISSION;
constexpr uint32_t KFC_COMMIT_REGION_INDEX = 0U;
constexpr uint32_t KFC_WAIT_REGION_INDEX = 1U;

enum KfcConcurrentAllGatherParamIndex : uint32_t {
    KFC_CONCURRENT_AG_OP_ID = 0,
    KFC_CONCURRENT_AG_MESH_INPUT = 1,
    KFC_CONCURRENT_AG_MESH_OUTPUT = 2,
    KFC_CONCURRENT_AG_MESH_OUTPUT_OFFSET = 3,
    KFC_CONCURRENT_AG_MESH_SLICE_SIZE = 4,
    KFC_CONCURRENT_AG_MESH_GO_SIZE_0 = 5,
    KFC_CONCURRENT_AG_MESH_GO_SIZE_1 = 6,
    KFC_CONCURRENT_AG_MESH_GO_SIZE_2 = 7,
    KFC_CONCURRENT_AG_MESH_GO_SIZE_3 = 8,
    KFC_CONCURRENT_AG_MESH_CURRENT_RANK_SLICE_INPUT_OFFSET = 9,
    KFC_CONCURRENT_AG_MESH_REPEAT_NUM_INV = 10,
    KFC_CONCURRENT_AG_MESH_INPUT_REPEAT_STRIDE = 11,
    KFC_CONCURRENT_AG_MESH_OUTPUT_REPEAT_STRIDE = 12,
    KFC_CONCURRENT_AG_MESH_LAST_SLICE_SIZE = 13,
    KFC_CONCURRENT_AG_MESH_INPUT_OUTPUT_EQUAL = 14,
    KFC_CONCURRENT_AG_MESH_PARAM_NUM = 15,
    KFC_CONCURRENT_AG_NHR_INPUT = KFC_CONCURRENT_AG_MESH_PARAM_NUM,
    KFC_CONCURRENT_AG_NHR_OUTPUT = 16,
    KFC_CONCURRENT_AG_NHR_SLICE_SIZE = 17,
    KFC_CONCURRENT_AG_NHR_SLICE_SIZE_PER_JETTY = 18,
    KFC_CONCURRENT_AG_NHR_LAST_SLICE_SIZE_PER_JETTY = 19,
    KFC_CONCURRENT_AG_NHR_REPEAT_NUM_INV = 20,
    KFC_CONCURRENT_AG_NHR_INPUT_SLICE_STRIDE = 21,
    KFC_CONCURRENT_AG_NHR_OUTPUT_SLICE_STRIDE = 22,
    KFC_CONCURRENT_AG_NHR_INPUT_REPEAT_STRIDE = 23,
    KFC_CONCURRENT_AG_NHR_OUTPUT_REPEAT_STRIDE = 24,
    KFC_CONCURRENT_AG_NHR_INPUT_OUTPUT_EQUAL = 25,
    KFC_CONCURRENT_AG_NHR_GO_SIZE_0 = 26,
    KFC_CONCURRENT_AG_NHR_GO_SIZE_1 = 27,
    KFC_CONCURRENT_AG_NHR_GO_SIZE_2 = 28,
    KFC_CONCURRENT_AG_NHR_GO_SIZE_3 = 29,
    KFC_CONCURRENT_AG_PARAM_NUM = 30,
};

// Parallel Mesh+NHR AllGather uses the same two persistent KFC missions as the
// concurrent variant, but each mission executes twice.  The payload therefore
// carries invariant addresses/sizes; the server reconstructs the four
// phase-specific TemplateDataParams from these values and its static topology.
enum KfcParallelAllGatherParamIndex : uint32_t {
    KFC_PARALLEL_AG_OP_ID = 0,
    KFC_PARALLEL_AG_INPUT = 1,
    KFC_PARALLEL_AG_OUTPUT = 2,
    KFC_PARALLEL_AG_TOTAL_SIZE = 3,
    KFC_PARALLEL_AG_OUTPUT_STRIDE = 4,
    KFC_PARALLEL_AG_PART0_SIZE = 5,
    KFC_PARALLEL_AG_PART1_SIZE = 6,
    KFC_PARALLEL_AG_PART1_OFFSET = 7,
    KFC_PARALLEL_AG_MESH_PHASE_DONE_ADDR = 8,
    KFC_PARALLEL_AG_NHR_PHASE_DONE_ADDR = 9,
    KFC_PARALLEL_AG_PART0_GO_SIZE_0 = 10,
    KFC_PARALLEL_AG_PART0_GO_SIZE_1 = 11,
    KFC_PARALLEL_AG_PART0_GO_SIZE_2 = 12,
    KFC_PARALLEL_AG_PART0_GO_SIZE_3 = 13,
    KFC_PARALLEL_AG_PART1_GO_SIZE_0 = 14,
    KFC_PARALLEL_AG_PART1_GO_SIZE_1 = 15,
    KFC_PARALLEL_AG_PART1_GO_SIZE_2 = 16,
    KFC_PARALLEL_AG_PART1_GO_SIZE_3 = 17,
    KFC_PARALLEL_AG_PART0_SLICE_PER_JETTY = 18,
    KFC_PARALLEL_AG_PART0_LAST_SLICE_PER_JETTY = 19,
    KFC_PARALLEL_AG_PART1_SLICE_PER_JETTY = 20,
    KFC_PARALLEL_AG_PART1_LAST_SLICE_PER_JETTY = 21,
    KFC_PARALLEL_AG_PARAM_NUM = 22,
    // These two words live in the same 32-XN queue record. They are GM
    // rendezvous flags shared by the Mesh and NHR CCU missions.
    KFC_PARALLEL_AG_MESH_PHASE_DONE_STORAGE = 30,
    KFC_PARALLEL_AG_NHR_PHASE_DONE_STORAGE = 31,
    KFC_PARALLEL_AG_STORAGE_NUM = 32,
};

// Sequence Mesh+NHR AllGather（CcuSchedAllGatherSequenceMeshNHR）双 mission 接力：
// mission 0 = inter（lane 组 NHR 聚合，含自身 turn-end D3）先跑，完成后置 nhr 相位完成旗标；
// mission 1 = intra（框内 Mesh 散布）轮询旗标后开跑——段序由该旗标保证（每轮帧内复位）。
// 帧内只携带不变量地址/尺寸；两级 rank 布局经 algArg（KfcSequenceAllGatherArg）下发。
enum KfcSequenceAllGatherParamIndex : uint32_t {
    KFC_SEQUENCE_AG_OP_ID = 0,
    KFC_SEQUENCE_AG_INPUT = 1,
    KFC_SEQUENCE_AG_OUTPUT = 2,
    KFC_SEQUENCE_AG_TOTAL_SIZE = 3,
    KFC_SEQUENCE_AG_OUTPUT_STRIDE = 4,
    KFC_SEQUENCE_AG_NHR_PHASE_DONE_ADDR = 5,
    KFC_SEQUENCE_AG_GO_SIZE_0 = 6,
    KFC_SEQUENCE_AG_GO_SIZE_1 = 7,
    KFC_SEQUENCE_AG_GO_SIZE_2 = 8,
    KFC_SEQUENCE_AG_GO_SIZE_3 = 9,
    KFC_SEQUENCE_AG_PARAM_NUM = 10,
    // 段序旗标存于本帧 xn 队列记录的第 30 槽（与 Parallel AG 的相位完成旗标同机制，
    // 供 Mesh/NHR 两个 CCU mission 做 GM 会合）。每轮由 AIV prepare 复位为 0。
    KFC_SEQUENCE_AG_NHR_PHASE_DONE_STORAGE = 30,
    KFC_SEQUENCE_AG_STORAGE_NUM = 32,
};

enum KfcConcurrentAllToAllParamIndex : uint32_t {
    KFC_CONCURRENT_A2A_OP_ID = 0,
    KFC_CONCURRENT_A2A_MESH_INPUT = 1,
    KFC_CONCURRENT_A2A_MESH_OUTPUT = 2,
    KFC_CONCURRENT_A2A_MESH_SLICE_SIZE = 3,
    KFC_CONCURRENT_A2A_MESH_SRC_STRIDE = 4,
    KFC_CONCURRENT_A2A_MESH_SRC_OFFSET = 5,
    KFC_CONCURRENT_A2A_MESH_DST_OFFSET = 6,
    KFC_CONCURRENT_A2A_MESH_GO_SIZE_0 = 7,
    KFC_CONCURRENT_A2A_MESH_GO_SIZE_1 = 8,
    KFC_CONCURRENT_A2A_MESH_GO_SIZE_2 = 9,
    KFC_CONCURRENT_A2A_MESH_GO_SIZE_3 = 10,
    KFC_CONCURRENT_A2A_MESH_SLICE_SIZE_PER_JETTY = 11,
    KFC_CONCURRENT_A2A_MESH_LAST_SLICE_SIZE_PER_JETTY = 12,
    KFC_CONCURRENT_A2A_MESH_PARAM_NUM = 13,
    KFC_CONCURRENT_A2A_CLOS_INPUT = KFC_CONCURRENT_A2A_MESH_PARAM_NUM,
    KFC_CONCURRENT_A2A_CLOS_OUTPUT = 14,
    KFC_CONCURRENT_A2A_CLOS_SLICE_SIZE = 15,
    KFC_CONCURRENT_A2A_CLOS_SRC_STRIDE = 16,
    KFC_CONCURRENT_A2A_CLOS_SRC_OFFSET = 17,
    KFC_CONCURRENT_A2A_CLOS_DST_OFFSET = 18,
    KFC_CONCURRENT_A2A_CLOS_GO_SIZE_0 = 19,
    KFC_CONCURRENT_A2A_CLOS_GO_SIZE_1 = 20,
    KFC_CONCURRENT_A2A_CLOS_GO_SIZE_2 = 21,
    KFC_CONCURRENT_A2A_CLOS_GO_SIZE_3 = 22,
    KFC_CONCURRENT_A2A_CLOS_SLICE_SIZE_PER_JETTY = 23,
    KFC_CONCURRENT_A2A_CLOS_LAST_SLICE_SIZE_PER_JETTY = 24,
    KFC_CONCURRENT_A2A_PARAM_NUM = 25,
};

// 并发 A2AV（CcuSchedAllToAllVSoleMeshConcurrent）单帧 xnData 布局：[0]=opId 哨兵，
// mission0（mesh 优先链路）与 mission1（CLOS MultiJetty 链路）各占 9 槽（input/output/
// srcOffset/dstOffset/goSize×4/ext 指针），两 mission 共帧各取各段。per-rank 切分参数
// （11 字段/rank）在 ext 区，不占 xnData 槽位。AIV prepare 写入、KFC dispatch 逐槽转发，
// 索引三处一致（hccl_ccu_v0_prepare.h / ccu_kernel_kfc_server.cc）。
enum KfcConcurrentAllToAllVParamIndex : uint32_t {
    KFC_CONCURRENT_A2AV_OP_ID = 0,
    KFC_CONCURRENT_A2AV_MESH_INPUT = 1,
    KFC_CONCURRENT_A2AV_MESH_OUTPUT = 2,
    KFC_CONCURRENT_A2AV_MESH_SRC_OFFSET = 3,
    KFC_CONCURRENT_A2AV_MESH_DST_OFFSET = 4,
    KFC_CONCURRENT_A2AV_MESH_GO_SIZE_0 = 5,
    KFC_CONCURRENT_A2AV_MESH_GO_SIZE_1 = 6,
    KFC_CONCURRENT_A2AV_MESH_GO_SIZE_2 = 7,
    KFC_CONCURRENT_A2AV_MESH_GO_SIZE_3 = 8,
    KFC_CONCURRENT_A2AV_MESH_EXT = 9,
    KFC_CONCURRENT_A2AV_MESH_PARAM_NUM = 10,
    KFC_CONCURRENT_A2AV_CLOS_INPUT = KFC_CONCURRENT_A2AV_MESH_PARAM_NUM,
    KFC_CONCURRENT_A2AV_CLOS_OUTPUT = 11,
    KFC_CONCURRENT_A2AV_CLOS_SRC_OFFSET = 12,
    KFC_CONCURRENT_A2AV_CLOS_DST_OFFSET = 13,
    KFC_CONCURRENT_A2AV_CLOS_GO_SIZE_0 = 14,
    KFC_CONCURRENT_A2AV_CLOS_GO_SIZE_1 = 15,
    KFC_CONCURRENT_A2AV_CLOS_GO_SIZE_2 = 16,
    KFC_CONCURRENT_A2AV_CLOS_GO_SIZE_3 = 17,
    KFC_CONCURRENT_A2AV_CLOS_EXT = 18,
    KFC_CONCURRENT_A2AV_PARAM_NUM = 19,
};

enum KfcAllToAllMultiJettyParamIndex : uint32_t {
    KFC_A2A_MJ_OP_ID = 0,
    KFC_A2A_MJ_INPUT = 1,
    KFC_A2A_MJ_OUTPUT = 2,
    KFC_A2A_MJ_SLICE_SIZE = 3,
    KFC_A2A_MJ_SRC_STRIDE = 4,
    KFC_A2A_MJ_SRC_OFFSET = 5,
    KFC_A2A_MJ_DST_OFFSET = 6,
    KFC_A2A_MJ_GO_SIZE_0 = 7,
    KFC_A2A_MJ_GO_SIZE_1 = 8,
    KFC_A2A_MJ_GO_SIZE_2 = 9,
    KFC_A2A_MJ_GO_SIZE_3 = 10,
    KFC_A2A_MJ_SLICE_SIZE_PER_JETTY = 11,
    KFC_A2A_MJ_LAST_SLICE_SIZE_PER_JETTY = 12,
    KFC_A2A_MJ_PARAM_NUM = 13,
};

// Sole NHR MultiLink（CcuSchedReduceScatterSoleNHRMultiLink）单帧 xnData 布局：
// [0]=opId 哨兵，NHR 参数从 1 顺排，[10..13] 为收尾本地拷贝 GroupCopy 的 goSize
// （loopCount=8, memSlice=4096*8=32K 口径，sliceSize 为 0 时全零）。
// AIV prepare（CcuPrepareForReduceScatterSoleNhrM2M）写入、
// KFC dispatch 逐槽转发、kernel 形参三处索引必须一致。
enum KfcReduceScatterSoleNhrParamIndex : uint32_t {
    KFC_RS_SOLE_NHR_OP_ID = 0,
    KFC_RS_SOLE_NHR_INPUT = 1,
    KFC_RS_SOLE_NHR_OUTPUT = 2,
    KFC_RS_SOLE_NHR_SLICE_SIZE = 3,
    KFC_RS_SOLE_NHR_INPUT_SLICE_STRIDE = 4,
    KFC_RS_SOLE_NHR_SLICE_ONE_JETTY_SIZE = 5,
    KFC_RS_SOLE_NHR_SLICE_LAST_JETTY_SIZE = 6,
    KFC_RS_SOLE_NHR_REPEAT_NUM_INV = 7,
    KFC_RS_SOLE_NHR_INPUT_REPEAT_STRIDE = 8,
    KFC_RS_SOLE_NHR_OUTPUT_REPEAT_STRIDE = 9,
    KFC_RS_SOLE_NHR_GO_SIZE_0 = 10,
    KFC_RS_SOLE_NHR_GO_SIZE_1 = 11,
    KFC_RS_SOLE_NHR_GO_SIZE_2 = 12,
    KFC_RS_SOLE_NHR_GO_SIZE_3 = 13,
    KFC_RS_SOLE_NHR_PARAM_NUM = 14,
};

// Sole NHR 2Die（CcuSchedReduceScatterSoleNHR，两级拓扑 L1 NHR 中继）单帧 xnData 布局：
// [0]=opId 哨兵，参数从 1 顺排（token 走 dispatch 的 ctx.token，不占槽；其余 20 参数与 hccl 模板
// taskArgs 布局一致）。双 die 时两个 mission 共享同一区间（参数相同，kernelArg.axisId 区分实例）。
// AIV prepare（CcuPrepareForReduceScatterSoleNhr2DieM2M）写入、KFC dispatch 逐槽转发、
// kernel 形参三处索引必须一致。
enum KfcReduceScatterSoleNhr2DieParamIndex : uint32_t {
    KFC_RS_SOLE_NHR_2DIE_OP_ID = 0,
    KFC_RS_SOLE_NHR_2DIE_INPUT = 1,
    KFC_RS_SOLE_NHR_2DIE_OUTPUT = 2,
    KFC_RS_SOLE_NHR_2DIE_DIE0_SIZE = 3,
    KFC_RS_SOLE_NHR_2DIE_DIE1_SIZE = 4,
    KFC_RS_SOLE_NHR_2DIE_DIE0_LAST_SLICE_SIZE = 5,
    KFC_RS_SOLE_NHR_2DIE_DIE1_LAST_SLICE_SIZE = 6,
    KFC_RS_SOLE_NHR_2DIE_INPUT_SLICE_STRIDE = 7,
    KFC_RS_SOLE_NHR_2DIE_CURRENT_RANK_SLICE_OUTPUT_OFFSET = 8,
    KFC_RS_SOLE_NHR_2DIE_INPUT_REPEAT_STRIDE = 9,
    KFC_RS_SOLE_NHR_2DIE_OUTPUT_REPEAT_STRIDE = 10,
    KFC_RS_SOLE_NHR_2DIE_REPEAT_NUM_VAR = 11,
    KFC_RS_SOLE_NHR_2DIE_IS_INPUT_OUTPUT_EQUAL = 12,
    KFC_RS_SOLE_NHR_2DIE_GO_SIZE_NORMAL_0 = 13,
    KFC_RS_SOLE_NHR_2DIE_GO_SIZE_NORMAL_1 = 14,
    KFC_RS_SOLE_NHR_2DIE_GO_SIZE_NORMAL_2 = 15,
    KFC_RS_SOLE_NHR_2DIE_GO_SIZE_NORMAL_3 = 16,
    KFC_RS_SOLE_NHR_2DIE_GO_SIZE_LAST_0 = 17,
    KFC_RS_SOLE_NHR_2DIE_GO_SIZE_LAST_1 = 18,
    KFC_RS_SOLE_NHR_2DIE_GO_SIZE_LAST_2 = 19,
    KFC_RS_SOLE_NHR_2DIE_GO_SIZE_LAST_3 = 20,
    // die1 专属 goSize 组（双 die 切分后各 die 收尾 GroupCopy 长度不同，按 axisId 选组）
    KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_NORMAL_0 = 21,
    KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_NORMAL_1 = 22,
    KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_NORMAL_2 = 23,
    KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_NORMAL_3 = 24,
    KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_LAST_0 = 25,
    KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_LAST_1 = 26,
    KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_LAST_2 = 27,
    KFC_RS_SOLE_NHR_2DIE_DIE1_GO_SIZE_LAST_3 = 28,
    KFC_RS_SOLE_NHR_2DIE_PARAM_NUM = 29,
};

// SoleMesh2Die（CcuSchedReduceScatterSoleMesh2Die，成员划分双 mission）单帧 xnData 布局：
//  [0]=opId 哨兵，[1..10] 标量参数（形参顺序），[11..14]=goSizeNormal，[15..18]=goSizeLast（共 19 个参数槽）。
//  token 走 dispatch 的 ctx.token，不占槽。双 mission 共帧、kernelArg 按 mission 身份区分实例。
//  单轮语义（repeatNumVar=UINT64_MAX-1）下 last 与 normal 同值；goSize 两组由 AIV prepare 各写一份，
//  保留槽位以兼容多轮扩展。AIV prepare（CcuPrepareForReduceScatterMesh1D2DieM2M）写入、
//  KFC dispatch 逐槽转发、kernel 形参三处索引必须一致。
enum KfcRsSoleMesh2DieParamIndex : uint32_t {
    KFC_RS_SOLE_MESH_2DIE_OP_ID = 0,
    KFC_RS_SOLE_MESH_2DIE_INPUT = 1,
    KFC_RS_SOLE_MESH_2DIE_OUTPUT = 2,
    KFC_RS_SOLE_MESH_2DIE_SCRATCH = 3,
    KFC_RS_SOLE_MESH_2DIE_CURRANK_SLICE_INPUT_OFFSET = 4,
    KFC_RS_SOLE_MESH_2DIE_INPUT_SLICE_STRIDE = 5,
    KFC_RS_SOLE_MESH_2DIE_SLICE_SIZE = 6,
    KFC_RS_SOLE_MESH_2DIE_INPUT_REPEAT_STRIDE = 7,
    KFC_RS_SOLE_MESH_2DIE_OUTPUT_REPEAT_STRIDE = 8,
    KFC_RS_SOLE_MESH_2DIE_REPEAT_NUM_VAR = 9,
    KFC_RS_SOLE_MESH_2DIE_IS_INPUT_OUTPUT_EQUAL = 10,
    KFC_RS_SOLE_MESH_2DIE_GO_SIZE_NORMAL_0 = 11,
    KFC_RS_SOLE_MESH_2DIE_GO_SIZE_NORMAL_1 = 12,
    KFC_RS_SOLE_MESH_2DIE_GO_SIZE_NORMAL_2 = 13,
    KFC_RS_SOLE_MESH_2DIE_GO_SIZE_NORMAL_3 = 14,
    KFC_RS_SOLE_MESH_2DIE_GO_SIZE_LAST_0 = 15,
    KFC_RS_SOLE_MESH_2DIE_GO_SIZE_LAST_1 = 16,
    KFC_RS_SOLE_MESH_2DIE_GO_SIZE_LAST_2 = 17,
    KFC_RS_SOLE_MESH_2DIE_GO_SIZE_LAST_3 = 18,
    KFC_RS_SOLE_MESH_2DIE_PARAM_NUM = 19,
};

// SoleNHR（CcuSchedAllGatherSoleNHR）单帧 xnData 布局（N2 常量内联 + D4 双 die，14 槽）：
//  [0]=opId 哨兵，参数从 1 顺排（RS SoleNHR 2Die 同口径）——server 仅检查 param[0] !=
//  INVALID_U64 判定轮次有效（opId 为类型位域值必不等于；终止帧由 AIV Finalize 直接写
//  INVALID_U64），kernel 不接收 opId，该槽纯哨兵用途。
//  常量参数不占槽、由 kernel LoadNhr1DArgs 内联（sole executor 恒定）：repeatNum=1、三 stride=0。
//  末片与普通片同尺寸：dispatch 以 DIE0_SIZE/DIE1_SIZE 重传为 die0LastSize/die1LastSize。
//  isInputOutputEqual 不占槽：in-place 时 AIV 将两 die 的 goSize 均按 0 字节计算
//  （CalcGoSize(0) → m=n=p=0 全零），GroupCopy 内部两个 CCU_IF 块均不触发，kernel 无需该参数。
//  D4 双 die：die1Size/GO_D1 为 die1 半区参数（dispatch 按 kernelArg.axisId 选 goSize 组）；
//  单 die 时 die1Size=0、GO_D1 全零（无 mission1 消费，安全）。
// AIV prepare（CcuPrepareForAllGatherSoleNhrM2M）写入、KFC dispatch 逐槽转发、
// kernel 形参三处索引必须一致。
enum KfcAllGatherSoleNhrParamIndex : uint32_t {
    KFC_AG_SOLE_NHR_OP_ID = 0,
    KFC_AG_SOLE_NHR_INPUT = 1,
    KFC_AG_SOLE_NHR_OUTPUT = 2,
    KFC_AG_SOLE_NHR_DIE0_SIZE = 3,
    KFC_AG_SOLE_NHR_DIE1_SIZE = 4,
    KFC_AG_SOLE_NHR_OUTPUT_SLICE_STRIDE = 5,
    KFC_AG_SOLE_NHR_GO_D0_SIZE_0 = 6,
    KFC_AG_SOLE_NHR_GO_D0_SIZE_1 = 7,
    KFC_AG_SOLE_NHR_GO_D0_SIZE_2 = 8,
    KFC_AG_SOLE_NHR_GO_D0_SIZE_3 = 9,
    KFC_AG_SOLE_NHR_GO_D1_SIZE_0 = 10,
    KFC_AG_SOLE_NHR_GO_D1_SIZE_1 = 11,
    KFC_AG_SOLE_NHR_GO_D1_SIZE_2 = 12,
    KFC_AG_SOLE_NHR_GO_D1_SIZE_3 = 13,
    KFC_AG_SOLE_NHR_PARAM_NUM = 14,
};

// SoleNHR（CcuSchedAllReduceSoleNHR）单帧 xnData 布局（die 切分 + reduce-scatter/all-gather 分片尺寸，10 槽）：
//  [0]=opId 哨兵，参数从 1 顺排（AG SoleNHR 同口径）——server 以 param[0] == opId 门控分发，
//  param[0] != INVALID_U64 判定轮次有效（终止帧由 AIV Finalize 直接写 INVALID_U64）。
//  die0/die1 尺寸、每 rank 分片尺寸与末片尺寸由 AIV prepare（CcuPrepareForAllReduceSoleNhrM2M）运行期计算，
//  isInputOutputEqual 显式占用一槽（hccl AllReduce NHR kernel 依赖该值决定是否做本地拷贝）。
//  双 die 时两个 mission 共享同一参数帧、kernelArg.axisId 区分实例；单 die 时 die1Size/末片均为 0。
// AIV prepare 写入、KFC dispatch 逐槽转发、kernel 形参三处索引必须一致。
enum KfcAllReduceSoleNhrParamIndex : uint32_t {
    KFC_AR_SOLE_NHR_OP_ID = 0,
    KFC_AR_SOLE_NHR_INPUT = 1,
    KFC_AR_SOLE_NHR_OUTPUT = 2,
    KFC_AR_SOLE_NHR_DIE0_SIZE = 3,
    KFC_AR_SOLE_NHR_DIE1_SIZE = 4,
    KFC_AR_SOLE_NHR_DIE0_SLICE_SIZE = 5,
    KFC_AR_SOLE_NHR_DIE1_SLICE_SIZE = 6,
    KFC_AR_SOLE_NHR_DIE0_LAST_SLICE_SIZE = 7,
    KFC_AR_SOLE_NHR_DIE1_LAST_SLICE_SIZE = 8,
    KFC_AR_SOLE_NHR_IS_INPUT_OUTPUT_EQUAL = 9,
    KFC_AR_SOLE_NHR_PARAM_NUM = 10,
};

// SoleNHRMultiLink（CcuSchedAllReduceSoleNHRMultiLink）单帧 xnData 布局：
//  [0]=opId 哨兵，NHR 参数从 1 顺排（token 走 dispatch 的 ctx.token，不占槽）。
//  分片参数为 128B 对齐的 per-rank/per-port 尺寸 + 末片尺寸；kernel 不消费的 goSize 组不占槽。
//  isInputOutputEqual 显式占一槽（LocalCopySlices 依赖该值决定是否本地补份）。
// AIV prepare（CcuPrepareForAllReduceSoleNhrMultiLinkM2M）写入、KFC dispatch 逐槽转发、
// kernel 形参三处索引必须一致。
enum KfcAllReduceSoleNhrMultiLinkParamIndex : uint32_t {
    KFC_AR_SOLE_NHR_ML_OP_ID = 0,
    KFC_AR_SOLE_NHR_ML_INPUT = 1,
    KFC_AR_SOLE_NHR_ML_OUTPUT = 2,
    KFC_AR_SOLE_NHR_ML_IS_INPUT_OUTPUT_EQUAL = 3,
    KFC_AR_SOLE_NHR_ML_DATA_SIZE_PER_RANK = 4,
    KFC_AR_SOLE_NHR_ML_DATA_SIZE_PER_PORT = 5,
    KFC_AR_SOLE_NHR_ML_LAST_RANK_SLICE_SIZE = 6,
    KFC_AR_SOLE_NHR_ML_LAST_PORT_SLICE_SIZE = 7,
    KFC_AR_SOLE_NHR_ML_PARAM_NUM = 8,
};

// ReduceScatter 并发(Mesh+NHR)单帧 xnData 布局：mission0 读 Mesh 区间 [1..15]，mission1 读 NHR 区间 [16..28]，
// 其中 [25..28] 为 NHR 收尾本地拷贝 GroupCopy 的 goSize（loopCount=8, memSlice=4096*8=32K 口径）。
enum KfcConcurrentReduceScatterParamIndex : uint32_t {
    KFC_CONCURRENT_RS_OP_ID = 0,
    KFC_CONCURRENT_RS_MESH_INPUT = 1,
    KFC_CONCURRENT_RS_MESH_OUTPUT = 2,
    KFC_CONCURRENT_RS_MESH_SCRATCH = 3,
    KFC_CONCURRENT_RS_MESH_RANK_SLICE_OFFSET = 4,
    KFC_CONCURRENT_RS_MESH_CHUNK_SIZE = 5,
    KFC_CONCURRENT_RS_MESH_CHUNK_LOOP_NUM = 6,
    KFC_CONCURRENT_RS_MESH_TAIL_SIZE = 7,
    KFC_CONCURRENT_RS_MESH_FULL_GO_ADDR_OFFSET = 8,
    KFC_CONCURRENT_RS_MESH_FULL_GO_LOOP_PARAM = 9,
    KFC_CONCURRENT_RS_MESH_FULL_GO_PARALLEL_PARAM = 10,
    KFC_CONCURRENT_RS_MESH_FULL_GO_RESIDUAL = 11,
    KFC_CONCURRENT_RS_MESH_TAIL_GO_ADDR_OFFSET = 12,
    KFC_CONCURRENT_RS_MESH_TAIL_GO_LOOP_PARAM = 13,
    KFC_CONCURRENT_RS_MESH_TAIL_GO_PARALLEL_PARAM = 14,
    KFC_CONCURRENT_RS_MESH_TAIL_GO_RESIDUAL = 15,
    KFC_CONCURRENT_RS_MESH_PARAM_NUM = 16,
    KFC_CONCURRENT_RS_NHR_INPUT = KFC_CONCURRENT_RS_MESH_PARAM_NUM,
    KFC_CONCURRENT_RS_NHR_OUTPUT = 17,
    KFC_CONCURRENT_RS_NHR_SLICE_SIZE = 18,
    KFC_CONCURRENT_RS_NHR_INPUT_SLICE_STRIDE = 19,
    KFC_CONCURRENT_RS_NHR_SLICE_ONE_JETTY_SIZE = 20,
    KFC_CONCURRENT_RS_NHR_SLICE_LAST_JETTY_SIZE = 21,
    KFC_CONCURRENT_RS_NHR_REPEAT_NUM_INV = 22,
    KFC_CONCURRENT_RS_NHR_INPUT_REPEAT_STRIDE = 23,
    KFC_CONCURRENT_RS_NHR_OUTPUT_REPEAT_STRIDE = 24,
    KFC_CONCURRENT_RS_NHR_GO_SIZE_0 = 25,
    KFC_CONCURRENT_RS_NHR_GO_SIZE_1 = 26,
    KFC_CONCURRENT_RS_NHR_GO_SIZE_2 = 27,
    KFC_CONCURRENT_RS_NHR_GO_SIZE_3 = 28,
    KFC_CONCURRENT_RS_PARAM_NUM = 29,
};

// Sequence Mesh+NHR 单帧 xnData 布局：[0]=opId 哨兵，框内 Mesh 读 [1..15]、框间 NHR 读 [16..29]；
// 两级维度（L0/idx0/L1/idx1）经 kernelArg algArg 传递
enum KfcReduceScatterSequenceParamIndex : uint32_t {
    KFC_RS_SEQ_OP_ID = 0,
    // mission0（框内）：窗口 repeat 与 stride 为 dispatch 派生，不占槽位
    KFC_RS_SEQ_INTRA_INPUT = 1,      // 用户 input 基址（AIV 已加 repeatIndex 偏移）
    KFC_RS_SEQ_INTRA_TRANSIT = 2,    // transit 基址（全量 slice 布局）
    KFC_RS_SEQ_INTRA_SCRATCH = 3,    // landing 区基址
    KFC_RS_SEQ_INTRA_SLICE_SIZE = 4, // 每 rank 输出份全量
    KFC_RS_SEQ_INTRA_CHUNK_SIZE = 5,
    KFC_RS_SEQ_INTRA_CHUNK_LOOP_NUM = 6,
    KFC_RS_SEQ_INTRA_TAIL_SIZE = 7,
    KFC_RS_SEQ_INTRA_FULL_GO_ADDR_OFFSET = 8,
    KFC_RS_SEQ_INTRA_FULL_GO_LOOP_PARAM = 9,
    KFC_RS_SEQ_INTRA_FULL_GO_PARALLEL_PARAM = 10,
    KFC_RS_SEQ_INTRA_FULL_GO_RESIDUAL = 11,
    KFC_RS_SEQ_INTRA_TAIL_GO_ADDR_OFFSET = 12,
    KFC_RS_SEQ_INTRA_TAIL_GO_LOOP_PARAM = 13,
    KFC_RS_SEQ_INTRA_TAIL_GO_PARALLEL_PARAM = 14,
    KFC_RS_SEQ_INTRA_TAIL_GO_RESIDUAL = 15,
    // mission1（框间 NHR）
    KFC_RS_SEQ_INTER_INPUT = 16,  // transit 基址（紧凑布局：槽 w = 窗口 w，间距 sliceSize）
    KFC_RS_SEQ_INTER_OUTPUT = 17, // 用户 output 基址
    KFC_RS_SEQ_INPUT_STRIDE = 18, // 输入 rank 分片步长（strideCount 为 0 时取 count；块 q 在 sendBuf 偏移 q×本值）
    KFC_RS_SEQ_INTER_FULL_CHUNK_LOOP_NUM = 19, // full 段 repeat（= UINT64_MAX - fullChunkCount，不含尾）
    KFC_RS_SEQ_INTER_TAIL_INPUT = 20, // 尾 chunk 段偏移（transit 与 output 同值，相对各自基址）
    KFC_RS_SEQ_INTER_TAIL_SIZE = 21,  // 尾 chunk 尺寸（0 = 无尾段）
    KFC_RS_SEQ_INTER_FULL_GO_0 = 22, // 满块段 NHR 收尾 GroupCopy 的 goSize（CalcGoSize(chunkSize, 8, 32K) 四元组）
    KFC_RS_SEQ_INTER_FULL_GO_1 = 23,
    KFC_RS_SEQ_INTER_FULL_GO_2 = 24,
    KFC_RS_SEQ_INTER_FULL_GO_3 = 25,
    KFC_RS_SEQ_INTER_TAIL_GO_0 = 26, // 尾段同上（CalcGoSize(tailSize, 8, 32K)）
    KFC_RS_SEQ_INTER_TAIL_GO_1 = 27,
    KFC_RS_SEQ_INTER_TAIL_GO_2 = 28,
    KFC_RS_SEQ_INTER_TAIL_GO_3 = 29,
    KFC_RS_SEQ_PARAM_NUM = 30,
};

// AR Sequence（CcuSchedAllReduceSequenceMeshNHR，two-shot 四段，按 die 双 mission）xnData 布局，两个
// mission 的帧相同。32 槽按段分组：全局地址（0-5）→ 段① RS intra（6-17）→ 段④ AG intra（18-19、21-24）→
// 段② RS inter + 段③ AG inter 共用（26-31）；旗标 f1 在槽 20、f2 在槽 25，是 AIV 每轮复位的运行期状态，
// 不转发给 kernel。四组 goSize 各 4 槽连续（prepare 的 CalcGoSize 从首槽连写 4 格，散布槽位会被跨覆写）。
// cclBuff 双区：前半=RS 规约区（段①输出/段② write-reduce 读写），后半=AG 接收区（段②写/段③收发/段④源）。
// 其余槽值为绝对地址或字节数，由 AIV prepare 写入、KFC dispatch 逐槽转发，AIV prepare（ST 中为 adapter）、
// KFC dispatch、kernel 形参三方索引必须一致。
//
// 命名：KFC_AR_SEQ_ + 阶段前缀（RS_INTRA_/AG_INTRA_/RS_AG_INTER_）+ 角色；全局组与旗标不带阶段前缀。
// 注释中的 slice1/tail1/slice2/tail2 为元素数，槽值为其乘 dataTypeSize 后的字节数。
enum KfcAllReduceSequenceParamIndex : uint32_t {
    // [全局] 帧头与共享地址
    KFC_AR_SEQ_OP_ID = 0,
    KFC_AR_SEQ_INPUT = 1,     // sendBuf + repeatOffset（裸基址，段① 份偏移走 RS_INTRA_RANK_SLICE_OFFSET）
    KFC_AR_SEQ_OUTPUT = 2,    // recvBuf + repeatOffset
    KFC_AR_SEQ_CCL_FRONT = 3, // cclBuff 前半绝对地址（res[3] 起）
    KFC_AR_SEQ_CCL_REAR = 4,  // cclBuff 后半绝对地址（res[3] + res[4]/2）
    KFC_AR_SEQ_SCRATCH = 5,   // 段① PULL 暂存绝对地址（res[0]；兼段③ turnEnd 死写）
    // [段① RS intra] 份偏移 + chunk 三参 + 两组 go
    KFC_AR_SEQ_RS_INTRA_RANK_SLICE_OFFSET = 6, // 段① PULL 份偏移 = rankIdxLevel0 × slice1（读方加在
    // 对端广播的裸 sendBuf 基址上；对端广播值不可烘焙本卡偏移——读方要的是自己的份）；段④输出偏移同值
    KFC_AR_SEQ_RS_INTRA_CHUNK_SIZE = 7,       // 段① chunk 尺寸（scratch 槽切分）
    KFC_AR_SEQ_RS_INTRA_CHUNK_LOOP_NUM = 8,   // 段① chunk 轮数（UINT64_MAX - chunkCount 补码）
    KFC_AR_SEQ_RS_INTRA_CHUNK_TAIL_SIZE = 9,  // 段① chunk 尾（末 chunk 大小）
    KFC_AR_SEQ_RS_INTRA_CHUNK_GO_FULL_0 = 10, // 段① full 轮 goSize ×4
    KFC_AR_SEQ_RS_INTRA_CHUNK_GO_FULL_1 = 11,
    KFC_AR_SEQ_RS_INTRA_CHUNK_GO_FULL_2 = 12,
    KFC_AR_SEQ_RS_INTRA_CHUNK_GO_FULL_3 = 13,
    KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_0 = 14, // 段① tail 轮 goSize ×4
    KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_1 = 15,
    KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_2 = 16,
    KFC_AR_SEQ_RS_INTRA_CHUNK_GO_TAIL_3 = 17,
    // [段④ AG intra] 块参数 + go
    KFC_AR_SEQ_AG_INTRA_SLICE_SIZE = 18, // 段④ 本 rank 块大小（AG Mesh kernel 的 normalSliceSize，末 rank 为尾块）
    KFC_AR_SEQ_AG_INTRA_LAST_SLICE_SIZE = 19, // 段④ level-0 域末块大小
    KFC_AR_SEQ_FLAG_MESH_DONE = 20, // f1：段①完成旗标；mission 0 段①后置 1，mission 1 段②前轮询到 1 才继续
    KFC_AR_SEQ_AG_INTRA_GO_0 = 21, // 段④ goSize ×4（本 rank 块口径，GroupCopy 本地拷贝总量）
    KFC_AR_SEQ_AG_INTRA_GO_1 = 22,
    KFC_AR_SEQ_AG_INTRA_GO_2 = 23,
    KFC_AR_SEQ_AG_INTRA_GO_3 = 24,
    KFC_AR_SEQ_FLAG_NHR_DONE = 25, // f2：段③完成旗标；mission 1 段③后置 1，mission 0 段④前轮询到 1 才继续
    // [段② RS inter + 段③ AG inter 共用]
    KFC_AR_SEQ_RS_AG_INTER_SLICE_SIZE = 26, // inter 普通片大小 slice2（向下取整）；段②输入切片间距同值
    KFC_AR_SEQ_RS_AG_INTER_LAST_SLICE_SIZE = 27, // inter 末片大小 tail2（slice2 + 余数）
    // goSize ×4（本 rank inter 片口径；段② goSizeNormal/goSizeLast 与段③ goSize 均取本组）
    KFC_AR_SEQ_RS_AG_INTER_GO_0 = 28,
    KFC_AR_SEQ_RS_AG_INTER_GO_1 = 29,
    KFC_AR_SEQ_RS_AG_INTER_GO_2 = 30,
    KFC_AR_SEQ_RS_AG_INTER_GO_3 = 31,
    KFC_AR_SEQ_PARAM_NUM = 32,
};
static_assert(KFC_AR_SEQ_PARAM_NUM <= 32, "AR Sequence frame must fit CCU_PARAM_NUM_PER_DIE");

} // namespace HcclKfcProtocol

#endif
