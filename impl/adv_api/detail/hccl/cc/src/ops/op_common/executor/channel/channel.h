/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef MC2_OPS_HCCL_SRC_OPS_CHANNEL
#define MC2_OPS_HCCL_SRC_OPS_CHANNEL

#include "hccl/base.h"
#include "alg_param.h"

namespace mc2_ops_hccl {

enum CommPlane { COMM_LEVEL0 = 0, COMM_LEVEL1, COMM_LEVEL2, COMM_LEVEL_RESERVED };
constexpr u32 NORMAL_NOTIFY_NUM = 3;

HcclResult CalcLevel0ChannelRequest(
    const OpParam& param, const TopoInfo* topoInfo, AlgHierarchyInfo& algHierarchyInfo, const AlgType& algType,
    std::vector<HcclChannelDesc>& channels);
HcclResult CalcLevel1ChannelRequest(
    const OpParam& param, const TopoInfo* topoInfo, AlgHierarchyInfo& algHierarchyInfo, const AlgType& algType,
    std::vector<HcclChannelDesc>& channels);
HcclResult CalcLevel2ChannelRequest(
    const OpParam& param, const TopoInfo* topoInfo, AlgHierarchyInfo& algHierarchyInfo, const AlgType& algType,
    std::vector<HcclChannelDesc>& channels);
HcclResult CalcChannelRequestMesh1D(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const std::vector<std::vector<u32>>& subcommInfo, std::vector<HcclChannelDesc>& channels);
HcclResult CalcChannelRequestMesh1DLevel0(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const std::vector<std::vector<u32>>& subcommInfo, std::vector<HcclChannelDesc>& channels);
HcclResult CalcChannelRequestMesh1DLevel1(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const std::vector<std::vector<u32>>& subcommInfo, std::vector<HcclChannelDesc>& channels);
HcclResult CalcChannelRequestNhr(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const std::vector<std::vector<u32>>& subcommInfo, std::vector<HcclChannelDesc>& channels);
HcclResult CalcChannelRequestNhrMultiJetty(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const std::vector<std::vector<u32>>& subcommInfo, std::vector<HcclChannelDesc>& channels, bool isIsolation = false);
HcclResult CalcChannelRequestMesh2D(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const std::vector<std::vector<u32>>& subcommInfo, std::vector<HcclChannelDesc>& channels);
HcclResult CreateChannelRequestByRankId(
    HcclComm comm, const OpParam& param, u32 myRank, u32 remoteRank, std::vector<HcclChannelDesc>& channels,
    u32 channelRepeatNum = 1);
// 大禹纯 CLOS 双 die：单 kernel 全 channel 须同 die（hcomm CheckChannelsDie），
// CalcChannelRequestMesh1D 的 per peer 首条协议匹配链是 die 盲选，双 die 会混出跨 die 通道集。
// 本变体在协议匹配的基础上追加 die 过滤：per peer 只取落在 expectedDieId 上的首条链路；
// 若某 peer 在该 die 上无可达链路，默认报错。纯 CLOS 双 die 可打开 allowMissingPeer，
// 让该 DIE 跳过不可达对端。
// targetNetLayer 指定建链层：纯 CLOS 单层取 0；多 server 时 level0 每框一个 net instance，
// 跨框对端只在 layer1 的单实例上可达，由 GetFullMeshNetLayer 探测得到。
HcclResult CalcChannelRequestMesh1DOnDie(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const std::vector<std::vector<u32>>& subcommInfo, std::vector<HcclChannelDesc>& channels, u32 expectedDieId,
    u32 targetNetLayer = 0U, bool allowMissingPeer = false);
// 探测「level0 全部对端均有链路」的首个网络层（升序），供纯 CLOS 选取建链层：
// 单层纯 CLOS 命中 0（与写死 layer0 的既有行为一致），多 server 分组拓扑命中覆盖全域的 layer1。
// 无任何层能连通全部对端时返回错误（不静默回退到 layer0）。
HcclResult GetFullMeshNetLayer(
    HcclComm comm, const std::vector<std::vector<u32>>& subcommInfo, u32 myRank, u32& fullMeshNetLayer);
// 对齐 hccl CalcChannelRequestMesh1DFullMesh：在 level0 每个对端均有链路的首个网络层上建链，
// 每对端每 die 取首条协议匹配链路。产出通道集可跨 die，
// 调用方须归一到单 die 后再注册（单 kernel 全 channel 须同 die）。
HcclResult CalcChannelRequestMesh1DFullMesh(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const std::vector<std::vector<u32>>& subcommInfo, std::vector<HcclChannelDesc>& channels);
HcclResult CalcChannelRequestMesh1DWithPriorityTopo(
    HcclComm comm, const OpParam& param, const TopoInfo* topoInfo, const std::vector<std::vector<u32>>& subcommInfo,
    std::vector<HcclChannelDesc>& channels, CommTopo priorityTopo);
HcclResult CalcChannelRequestNHRWithPriorityTopo(
    HcclComm comm, const OpParam& param, const TopoInfo* topoInfo, const std::vector<std::vector<u32>>& subcommInfo,
    std::vector<HcclChannelDesc>& channels, CommTopo priorityTopo);
HcclResult GetTopoTypeByLink(HcclComm comm, uint32_t netLayer, const CommLink& link, CommTopo& topoType);
HcclResult ProcessLinksForChannel(
    HcclComm comm, u32 myRank, u32 rank, std::vector<HcclChannelDesc>& channels, CommTopo priorityTopo);
HcclResult ProcessLinksForChannelMutiJetty(
    HcclComm comm, CommProtocol expectedProtocol, const std::vector<CommLink>& linkList, u32 myRank, u32 remoteRank,
    uint32_t netLayer, std::vector<HcclChannelDesc>& channels, bool expectMesh, bool isIsolation = false);
HcclResult CalcChannelRequestMeshClosMultiJetty(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const std::vector<std::vector<u32>>& subcommInfo, std::vector<HcclChannelDesc>& channels, bool isIsolation = false,
    bool expectMesh = true);
HcclResult GetProtocolByEngine(const OpParam& param, std::vector<CommProtocol>& protocols);
HcclResult GetUbMultiChannelNum(HcclComm comm, u32& multiChannelNum);
} // namespace mc2_ops_hccl

#endif
