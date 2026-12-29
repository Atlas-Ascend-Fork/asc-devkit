/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCL_CCU_KERNEL_ALL_TO_ALL_V_MESH1D_2DIE_H_
#define HCCL_CCU_KERNEL_ALL_TO_ALL_V_MESH1D_2DIE_H_

#include <vector>
#include "utils.h"
#include "template_utils.h"
#include "ccu_kernel_utils.h"
#include "ccu_kernel_alg_base.h"

namespace mc2_ops_hccl {

using RankId = u32;

// 单批同时通信的对端数阈值：pod环境为32，server等其他环境为16
// （A2A 版 kernel 头已定义同名常量，此件独立持有同值定义避免头依赖）
constexpr uint32_t PEER_BATCH_SIZE_A2AV_POD = 32;
constexpr uint32_t PEER_BATCH_SIZE_A2AV_SERVER = 16;

// KFC server 形态的 kernelArg（资源期由模板 CalcRes 构造、CcuTempKfcServer 继承改写；
// rankGroup/withMyRank/peerBatchSize 为 die 分桶产物，随 kernelArg 常驻 server kernel 实例）
struct CcuKernelArgAllToAllVMesh1D2Die : CcuKernelArgBase {
    uint32_t rankId;
    OpParam opParam;
    std::vector<std::vector<RankId>> subCommRanks;
    bool withMyRank;
    bool splitByDie{false};
    uint32_t dieId{0};
    uint32_t rankSize{0};
    uint64_t dieSplitRatioPermille{1000U}; // 1000=不切分；(0,1000)=die0 千分比（ST adapter 消费）
    std::vector<RankId> rankGroup;
    uint32_t peerBatchSize{PEER_BATCH_SIZE_A2AV_POD};
};

struct A2AVSingleSendRecvInfoCtx1D2Die {
    ccu::array<ccu::variable> fields{4U};
};

struct AllToAllVMesh1D2DieContext : CcuKernelCtxBase {
    bool withMyRank = false;
    bool splitByDie = false;
    uint32_t dieId = 0;
    uint32_t rankSize = 0;
    uint32_t peerBatchSize = PEER_BATCH_SIZE_A2AV_POD;
    const std::vector<RankId>* rankGroup = nullptr;

    const uint64_t MAX_TRANSPORT_SIZE = UB_MAX_TRANS_SIZE;

    uint32_t localId{0};
    uint32_t peerSize{0};

    ccu::variable input;
    std::vector<ccu::variable> output;
    std::vector<ccu::variable> token;

    ccu::local_addr localSrc;
    ccu::local_addr localDst;

    std::vector<ccu::local_addr> src;
    std::vector<ccu::remote_addr> dst;

    ccu::variable xnConst1;
    ccu::variable completedRankCount;
    ccu::variable xnMaxTransportSize;
    std::vector<A2AVSingleSendRecvInfoCtx1D2Die> sendRecvInfo;
    // asc 数据面（asc::ccu）无 CcuEventGroup：按 16 rank 一组拆 event（uint16 mask 上限）
    std::vector<ccu::event> events;
    GroupOpSizeVars tailGoSize;
};

// KFC dispatch 调用形态：per-peer 变长信息走 msgExt 设备内存间接寻址（AIV prepare 的
// AssembleHcclMsgExtForCCU 写全 rank 表，kernel 按 rankGroup 子集直址取数：
// extAddr + rankGroup[peerIdx]*sizeof(CCUMsgExt)）。rankGroup 与 peerSize 逐槽对应
// （FULLMESH 组末位为 myRank，亦按其 rank 号取 msgExt 条目；CLOS 组不含本 rank），
// 越界即 kernelArg 契约破坏，硬失败。
CcuResult CcuAlltoAllVMesh1D2DieKernel(
    ccu::variable inputAddr, ccu::variable outputAddr, ccu::variable tokenInfo, ccu::variable extAddr,
    ccu::variable goSize1, ccu::variable goSize2, ccu::variable goSize3, ccu::variable goSize4,
    const ChannelHandle channels[], uint32_t channelCount, uint32_t rankId, bool withMyRank, bool splitByDie,
    uint32_t dieId, uint32_t rankSize, uint32_t peerBatchSize, const std::vector<RankId>& rankGroup);

} // namespace mc2_ops_hccl

#endif // HCCLV2_CCU_KERNEL_ALL_TO_ALL_V_MESH1D_2DIE_H_
