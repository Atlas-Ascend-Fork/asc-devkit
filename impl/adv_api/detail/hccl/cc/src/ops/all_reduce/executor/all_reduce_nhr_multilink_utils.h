/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef MC2_ALL_REDUCE_NHR_MULTILINK_UTILS_H
#define MC2_ALL_REDUCE_NHR_MULTILINK_UTILS_H

#include <limits>
#include "alg_param.h"

namespace mc2_ops_hccl {
constexpr u32 nhrMultiLinkMaxTopoLevels = 3;
constexpr u32 nhrMultiLinkMaxRankSize = std::numeric_limits<u32>::max() / 2;
bool IsAllReduceNHRMultiLinkTopoSupported(const TopoInfoWithNetLayerDetails& topoInfo);
bool IsAllReduceNHRMultiLinkSupported(const OpParam& param, const TopoInfoWithNetLayerDetails& topoInfo);
HcclResult CalcAllReduceNHRMultiLinkChannels(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const std::vector<std::vector<u32>>& subcommInfo, std::vector<HcclChannelDesc>& channels);
HcclResult RestoreAllReduceNHRMultiLinkPeerAddrs(const OpParam& param, ChannelInfo& channel);
#if !defined(AICPU_COMPILE) || defined(UT_TEST)
HcclResult RefreshAllReduceNHRMultiLinkSymmetricMemory(OpParam& param, const TopoInfoWithNetLayerDetails& topoInfo);
#endif
} // namespace mc2_ops_hccl
#endif // MC2_ALL_REDUCE_NHR_MULTILINK_UTILS_H
