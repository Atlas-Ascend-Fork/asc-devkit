/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef HCCL_CCU_KERNEL_KFC_REDUCE_SCATTER_SEQUENCE_NHR_1D_MEM2MEM_H
#define HCCL_CCU_KERNEL_KFC_REDUCE_SCATTER_SEQUENCE_NHR_1D_MEM2MEM_H

#include <ios>
#include <map>
#include <vector>
#include "utils.h"
#include "ccu_kernel_utils.h"
#include "ccu_kernel_alg_base.h"
#include "kfc_server_protocol.h"

namespace mc2_ops_hccl {

// 框间 mission 薄包装：轮询框内 done flag 后按 full/tail 两段复用 NHR kernel；transit 槽 w = 窗口 w
// 的本框 partial（间距 sliceSize），收尾拷出的槽 idx1 即全局 slice myRank 的完整和
CcuResult CcuKfcReduceScatterSequenceNHR1DMem2MemKernel(
    ccu::variable transitAddr, ccu::variable outputAddr, ccu::variable tokenInfo, ccu::variable sliceSize,
    ccu::variable chunkSize, ccu::variable fullChunkLoopNum, ccu::variable tailOffset, ccu::variable tailSize,
    ccu::variable doneFlagAddr, ccu::variable fullGoSize0, ccu::variable fullGoSize1, ccu::variable fullGoSize2,
    ccu::variable fullGoSize3, ccu::variable tailGoSize0, ccu::variable tailGoSize1, ccu::variable tailGoSize2,
    ccu::variable tailGoSize3, const ChannelHandle channels[], uint32_t channelCount, uint32_t rankSizeLevel1,
    uint32_t rankIdxLevel1, const HcclDataType& dataType, const HcclDataType& outputType,
    const HcclReduceOp& reduceType, const std::vector<KfcNhrStepInfo>& stepInfoVector,
    const std::map<uint32_t, uint32_t>& rank2ChannelIdx);

} // namespace mc2_ops_hccl

#endif // HCCL_CCU_KERNEL_KFC_REDUCE_SCATTER_SEQUENCE_NHR_1D_MEM2MEM_H
