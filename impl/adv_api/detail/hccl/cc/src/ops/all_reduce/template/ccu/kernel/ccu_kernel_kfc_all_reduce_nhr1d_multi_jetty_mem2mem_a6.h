/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCL_CCU_KERNEL_KFC_ALL_REDUCE_NHR1D_MULTI_JETTY_MEM2MEM_A6_H
#define HCCL_CCU_KERNEL_KFC_ALL_REDUCE_NHR1D_MULTI_JETTY_MEM2MEM_A6_H

#ifndef CCU_DATAPLANE_HCOMM
#define CCU_DATAPLANE_HCOMM
#endif

#include <map>
#include <vector>
#include "ccu_kernel_alg_base.h"
#include "kfc_server_protocol.h"

namespace mc2_ops_hccl {

// Ascend960（hcomm PascalCase）版 AllReduce NHR 1D MultiJetty(MultiLink) kernel
// （CcuSchedAllReduceSoleNHRMultiLink），与 V1 版同构。参数帧布局（8 槽）与 A6 dispatch 一致。
// outputType 缺省（RESERVED）时归一化为 dataType；NHR 远端 reduce 仅携带单一类型，故要求两者一致。
CcuResult CcuKernelKfcAllReduceNHR1DMultiJettyMem2MemKernel(
    ccu::Variable inputAddr, ccu::Variable outputAddr, ccu::Variable tokenInfo, ccu::Variable isInputOutputEqual,
    ccu::Variable dataSizePerRank, ccu::Variable dataSizePerPort, ccu::Variable lastRankSliceSize,
    ccu::Variable lastPortSliceSize, const ChannelHandle channels[], uint32_t channelCount, uint32_t rankSize,
    uint32_t rankId, uint32_t jettyNum, const HcclDataType& dataType, const HcclDataType& outputType,
    const HcclReduceOp& reduceType, const std::vector<KfcNhrStepInfo>& stepInfoVector,
    const std::map<uint32_t, uint32_t>& rank2ChannelIdx);

} // namespace mc2_ops_hccl

#endif // HCCL_CCU_KERNEL_KFC_ALL_REDUCE_NHR1D_MULTI_JETTY_MEM2MEM_A6_H
