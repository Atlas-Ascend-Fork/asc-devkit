/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCL_CCU_KERNEL_ALL_TO_ALL_MESH_2DIE_H_
#define HCCL_CCU_KERNEL_ALL_TO_ALL_MESH_2DIE_H_

#include <vector>
#include "utils.h"
#include "ccu_kernel_utils.h"
#include "ccu_kernel_alg_base.h"

namespace mc2_ops_hccl {

using RankId = u32;

// 单批同时通信的对端数阈值：pod环境为32，server等其他环境为16
constexpr uint32_t PEER_BATCH_SIZE_POD = 32;
constexpr uint32_t PEER_BATCH_SIZE_SERVER = 16;

// KFC server 形态的 kernelArg（资源期由模板 CalcRes 构造、CcuTempKfcServer 继承改写；
// rankGroup/withMyRank/peerBatchSize 为 die 分桶产物，随 kernelArg 常驻 server kernel 实例）
struct CcuKernelArgAllToAllMesh2Die : CcuKernelArgBase {
    uint32_t rankId;
    OpParam opParam;
    std::vector<std::vector<RankId>> subCommRanks;
    bool withMyRank;
    bool splitByDie{false};
    uint32_t dieId{0};
    uint64_t dieSplitRatioPermille{1000U}; // 1000=不切分；(0,1000)=die0 千分比（ST adapter 消费）
    std::vector<RankId> rankGroup;
    uint32_t peerBatchSize{PEER_BATCH_SIZE_POD};
};

struct AllToAllMesh2DieContext : CcuKernelCtxBase {
    bool withMyRank = false;
    bool splitByDie = false;
    uint32_t dieId = 0;
    uint32_t peerBatchSize = PEER_BATCH_SIZE_POD;
    const std::vector<RankId>* rankGroup = nullptr;

    uint16_t virRankSize{0};
    uint64_t logicRankSize{0};
    ccu::variable input;
    std::vector<ccu::variable> output;
    std::vector<ccu::variable> token;
    ccu::variable sliceSize;
    ccu::variable inputSliceStride;
    ccu::variable srcOffset;
    ccu::variable outputOffset;
    GroupOpSizeVars groupOpSize;
};

// KFC dispatch 调用形态：每帧参数以 variable 参数列表传入，形参顺序与 plain A2A
// CcuAlltoAllMesh1DKernel 的 11 槽帧布局逐槽一致（帧由 CcuPrepareForAllToAll 写入：
// [1]input [2]output [3]sliceSize [4]srcStride [5]srcOffset [6]dstOffset [7..10]goSize；
// srcOffset 在 A2A 场景下 prepare 恒写 0）；
// rankGroup/withMyRank/peerBatchSize 经 CcuKernelArgAllToAllMesh2Die 常驻（dispatch 从
// CcuKernelArgKfcServer 继承字段转发）
CcuResult CcuAllToAllMesh2DieKernel(
    ccu::variable inputAddr, ccu::variable outputAddr, ccu::variable tokenInfo, ccu::variable sliceSize,
    ccu::variable sliceStride, ccu::variable srcOffset, ccu::variable outputOffset, ccu::variable goSize1,
    ccu::variable goSize2, ccu::variable goSize3, ccu::variable goSize4, const ChannelHandle channels[],
    ccu::variable die0SliceSize, ccu::variable die1SliceSize, ccu::variable die0SrcOffset, ccu::variable die1SrcOffset,
    ccu::variable die0DstOffset, ccu::variable die1DstOffset, ccu::variable die0GoSize1, ccu::variable die0GoSize2,
    ccu::variable die0GoSize3, ccu::variable die0GoSize4, ccu::variable die1GoSize1, ccu::variable die1GoSize2,
    ccu::variable die1GoSize3, ccu::variable die1GoSize4, uint32_t channelCount, uint32_t rankId, bool withMyRank,
    bool splitByDie, uint32_t dieId, uint32_t peerBatchSize, const std::vector<RankId>& rankGroup);

} // namespace mc2_ops_hccl

#endif // HCCLV2_CCU_KERNEL_ALL_TO_ALL_MESH_2DIE_H_
