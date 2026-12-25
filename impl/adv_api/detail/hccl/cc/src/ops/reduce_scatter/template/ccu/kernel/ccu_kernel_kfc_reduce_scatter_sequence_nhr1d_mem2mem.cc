/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
// 框间 mission 薄包装 kernel（对齐 hccl InsV2ReduceScatterSequenceExecutorAicpu::GenInterTemplateParams）：
// 同位组在 transit 紧凑布局上做 NHR RS，起手轮询框内 done flag；chunk 循环用 NHR repeat 帧（full+尾段）
#include <map>
#include <vector>

#include "ccu_kernel_alg_base.h"
#include "ccu_kernel_kfc_reduce_scatter_nhr1d_multi_jetty_mem2mem.h"
#include "ccu_kernel_kfc_reduce_scatter_sequence_nhr1d_mem2mem.h"

namespace mc2_ops_hccl {

namespace {
// 与框内 NHR 链路一致的 jetty 数（hccl 母本 CcuTempReduceScatterNhrMultiJettyMem2Mem1D portNum=1）
constexpr uint32_t KFC_RS_SEQ_NHR_JETTY_NUM = 1U;
} // namespace

CcuResult CcuKfcReduceScatterSequenceNHR1DMem2MemKernel(
    ccu::variable transitAddr, ccu::variable outputAddr, ccu::variable tokenInfo, ccu::variable sliceSize,
    ccu::variable chunkSize, ccu::variable fullChunkLoopNum, ccu::variable tailOffset, ccu::variable tailSize,
    ccu::variable doneFlagAddr, ccu::variable fullGoSize0, ccu::variable fullGoSize1, ccu::variable fullGoSize2,
    ccu::variable fullGoSize3, ccu::variable tailGoSize0, ccu::variable tailGoSize1, ccu::variable tailGoSize2,
    ccu::variable tailGoSize3, const ChannelHandle channels[], uint32_t channelCount, uint32_t rankSizeLevel1,
    uint32_t rankIdxLevel1, const HcclDataType& dataType, const HcclDataType& outputType,
    const HcclReduceOp& reduceType, const std::vector<KfcNhrStepInfo>& stepInfoVector,
    const std::map<uint32_t, uint32_t>& rank2ChannelIdx)
{
    HCCL_INFO(
        "[KfcRsSeqInter] run, rankIdxLevel1[%u]/rankSizeLevel1[%u], channelCount[%u], dataType[%d], reduceOp[%d]",
        rankIdxLevel1, rankSizeLevel1, channelCount, static_cast<int>(dataType), static_cast<int>(reduceType));

    // 等待本 rank 框内 mission 完成（flag 由框内 kernel 末尾置 1）
    CCU_IF(doneFlagAddr != static_cast<uint64_t>(UINT64_MAX))
    {
        ccu::variable doneFlag;
        doneFlag = 0;
        CCU_WHILE(doneFlag != 1U) { CCU_CHK_RET(ccu::load(doneFlagAddr, doneFlag)); }
    }

    // full chunk 段：repeat 帧机制承载满块循环（repeatNum=fullChunkCount、stride=chunkSize）
    CCU_IF(fullChunkLoopNum != static_cast<uint64_t>(UINT64_MAX))
    {
        CCU_CHK_RET(CcuKfcReduceScatterNHR1DMultiJettyMem2MemKernel(
            transitAddr, outputAddr, tokenInfo, chunkSize, sliceSize, chunkSize, chunkSize, fullChunkLoopNum, chunkSize,
            chunkSize, fullGoSize0, fullGoSize1, fullGoSize2, fullGoSize3, channels, channelCount, rankSizeLevel1,
            rankIdxLevel1, KFC_RS_SEQ_NHR_JETTY_NUM, dataType, outputType, reduceType, stepInfoVector,
            rank2ChannelIdx));
    }

    // 尾 chunk 段（尺寸 != full 时存在）：transit 基址再推进 tailOffset
    CCU_IF(tailSize != 0)
    {
        ccu::variable tailTransitAddr;
        tailTransitAddr = transitAddr;
        tailTransitAddr += tailOffset;
        ccu::variable tailOutputAddr; // output 与 transit 的尾段偏移同值
        tailOutputAddr = outputAddr;
        tailOutputAddr += tailOffset;
        ccu::variable oneShotRepeat;
        oneShotRepeat = UINT64_MAX - 1U;
        ccu::variable zeroStride;
        zeroStride = 0;
        CCU_CHK_RET(CcuKfcReduceScatterNHR1DMultiJettyMem2MemKernel(
            tailTransitAddr, tailOutputAddr, tokenInfo, tailSize, sliceSize, tailSize, tailSize, oneShotRepeat,
            zeroStride, zeroStride, tailGoSize0, tailGoSize1, tailGoSize2, tailGoSize3, channels, channelCount,
            rankSizeLevel1, rankIdxLevel1, KFC_RS_SEQ_NHR_JETTY_NUM, dataType, outputType, reduceType, stepInfoVector,
            rank2ChannelIdx));
    }

    HCCL_INFO("[KfcRsSeqInter] end");
    return CCU_SUCCESS;
}

} // namespace mc2_ops_hccl
