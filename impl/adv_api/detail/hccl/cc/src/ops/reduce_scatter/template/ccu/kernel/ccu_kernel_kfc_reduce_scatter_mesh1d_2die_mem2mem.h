/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCL_CCU_KERNEL_KFC_REDUCE_SCATTER_MESH_1D_2DIE_MEM2MEM_H
#define HCCL_CCU_KERNEL_KFC_REDUCE_SCATTER_MESH_1D_2DIE_MEM2MEM_H

#include <vector>
#include "ccu_kernel_alg_base.h"

namespace mc2_ops_hccl {

// GroupLocalReduce 单次归约路数上限：片上 buf 按两个归约 loop 分区使用，超过 8 路两区重叠。
// 模板 CalcRes 分桶后按此校验组成员数（host 侧提前拒绝）
constexpr uint32_t RS_MESH_2DIE_MAX_REDUCE_PIECE_NUM = 8U;
// 每卡 die 数：部分和槽槽号 = rankSize / RS_MESH_2DIE_DIE_NUM
constexpr uint32_t RS_MESH_2DIE_DIE_NUM = 2U;

// 跨 mission 相位标签由 asc-comm 按名配对，同一轮注册里每个标签只能有一个等待方
constexpr char RS_2DIE_SET_DONE_TAG[] = "Rs2DieSetDone";
constexpr char RS_2DIE_MERGE_DONE_TAG[] = "Rs2DieMergeDone";

// KFC 版 RS SoleMesh2Die kernel（CcuSchedReduceScatterSoleMesh2Die）：成员划分双 mission。
// isReduceToOutput 只决定部分和落点：true 写 output，false（组内含 rankSize/2 成员）写 scratch 中段槽。
// isMerger 决定收尾职责：true（meshDie 一侧）等到置位侧的事件后把中段槽部分和并入 output；false
// 的一侧在产物落盘后 record 事件，随后在 server 的 MissionPostSync 等合并完成。数据放置与 hccl
// CcuReduceScatterMesh1D2DieMem2MemKernel 一致（组内遍历 Read / m/n/p 调度 / 中段槽），合并方同样在 meshDie
// 一侧，差别仅在 hccl 由 host 于两个 kernel 结束后执行合并。 参数改为 dispatch 显式传参。rankSize
// 为全通信域规模（中段槽 = rankSize/2）。
CcuResult CcuKfcReduceScatterMesh1D2DieMem2MemKernel(
    ccu::variable inputAddr, ccu::variable outputAddr, ccu::variable tokenInfo, ccu::variable scratchAddr,
    ccu::variable currentRankSliceInputOffset, ccu::variable inputSliceStride, ccu::variable sliceSize,
    ccu::variable inputRepeatStride, ccu::variable outputRepeatStride, ccu::variable repeatNumVar,
    ccu::variable isInputOutputEqual, const ccu::variable (&goSizeNormal)[4], const ccu::variable (&goSizeLast)[4],
    const ChannelHandle channels[], uint32_t channelCount, uint32_t rankSize, uint32_t rankId,
    const HcclDataType& dataType, const HcclDataType& outputType, const HcclReduceOp& reduceType,
    const uint32_t* subRankGroup, uint32_t subRankGroupSize, bool isReduceToOutput, bool isMerger);
} // namespace mc2_ops_hccl

#endif
