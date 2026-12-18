/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "all_reduce_nhr_multilink_utils.h"
#include <algorithm>
#include <mutex>
#include <dlfcn.h>
#include <set>
#include "channel.h"
#include "channel_request.h"
#include "hcomm_primitives_dl.h"
#include "log.h"
#if !defined(AICPU_COMPILE) || defined(UT_TEST)
#include <acl/acl.h>
#include "hcomm_dlsym.h"
#include "hccl/hccl_comm.h"
#include "hccl_rank_graph_dl.h"
#include "hccl_res_dl.h"
#endif

namespace mc2_ops_hccl {
namespace {
using NhrPeerPointerFn = HcclResult (*)(HcclCommSymWindow, size_t, uint32_t, void**);
using NhrGetWindowFn = HcclResult (*)(HcclComm, void*, size_t, HcclCommSymWindow*, size_t*);
#ifndef UT_TEST
// Resolve only this target's APIs. The common weak wrappers are not dispatch trampolines.
// Handles own the function pointers for the lifetime of this module; failed loads are retried.
struct NhrSymApi {
    std::mutex mutex;
    void* hostHandle = nullptr;
    void* deviceHandle = nullptr;
    NhrPeerPointerFn peerPointer = nullptr;
    NhrGetWindowFn getWindow = nullptr;
    NhrSymApi() = default;
    NhrSymApi(const NhrSymApi&) = delete;
    NhrSymApi& operator=(const NhrSymApi&) = delete;
    ~NhrSymApi()
    {
        if (hostHandle != nullptr) {
            (void)dlclose(hostHandle);
        }
        if (deviceHandle != nullptr) {
            (void)dlclose(deviceHandle);
        }
    }
};
NhrSymApi& GetNhrSymApi()
{
    static NhrSymApi api;
    return api;
}
#endif

HcclResult GetNhrPeerPointer(HcclCommSymWindow window, size_t offset, uint32_t peer, void** ptr)
{
#ifdef UT_TEST
    CHK_PRT_RET(HcclSymWinGetPeerPointer == nullptr, HCCL_ERROR("[NHRMultiLink] peer API absent"), HCCL_E_NOT_SUPPORT);
    return HcclSymWinGetPeerPointer(window, offset, peer, ptr);
#else
    auto& api = GetNhrSymApi();
    NhrPeerPointerFn fn = nullptr;
    {
        std::lock_guard<std::mutex> lock(api.mutex);
        if (api.deviceHandle == nullptr) {
            api.deviceHandle = dlopen("libccl_kernel.so", RTLD_NOW | RTLD_LOCAL);
        }
        if (api.deviceHandle != nullptr && api.peerPointer == nullptr) {
            // POSIX dlsym ABI, signatures match the HCCL window APIs. Prefer the new remote-address API.
            api.peerPointer = reinterpret_cast<NhrPeerPointerFn>(dlsym(api.deviceHandle, "HcclSymWinGetRemoteAddr"));
            if (api.peerPointer == nullptr) {
                api.peerPointer =
                    reinterpret_cast<NhrPeerPointerFn>(dlsym(api.deviceHandle, "HcclSymWinGetPeerPointer"));
            }
        }
        fn = api.peerPointer;
    }
    CHK_PRT_RET(fn == nullptr, HCCL_ERROR("[NHRMultiLink] device symmetric peer API unavailable"), HCCL_E_NOT_SUPPORT);
    return fn(window, offset, peer, ptr);
#endif
}

#if !defined(AICPU_COMPILE) || defined(UT_TEST)
HcclResult GetNhrSymmetricWindow(HcclComm comm, void* ptr, size_t size, HcclCommSymWindow* window, size_t* offset)
{
#ifdef UT_TEST
    CHK_PRT_RET(HcclCommSymWinGet == nullptr, HCCL_ERROR("[NHRMultiLink] window API absent"), HCCL_E_NOT_SUPPORT);
    return HcclCommSymWinGet(comm, ptr, size, window, offset);
#else
    auto& api = GetNhrSymApi();
    NhrGetWindowFn fn = nullptr;
    {
        std::lock_guard<std::mutex> lock(api.mutex);
        if (api.hostHandle == nullptr) {
            api.hostHandle = dlopen("libhcomm.so", RTLD_NOW | RTLD_LOCAL);
        }
        if (api.hostHandle != nullptr && api.getWindow == nullptr) {
            api.getWindow = reinterpret_cast<NhrGetWindowFn>(dlsym(api.hostHandle, "HcclCommSymWinGet"));
        }
        fn = api.getWindow;
    }
    CHK_PRT_RET(fn == nullptr, HCCL_ERROR("[NHRMultiLink] host symmetric window API unavailable"), HCCL_E_NOT_SUPPORT);
    return fn(comm, ptr, size, window, offset);
#endif
}
#endif
} // namespace

bool IsAllReduceNHRMultiLinkTopoSupported(const TopoInfoWithNetLayerDetails& topoInfo)
{
    return topoInfo.level0Topo == Level0Shape::CLOS && !topoInfo.level0PcieMix && topoInfo.topoLevelNums >= 1 &&
           topoInfo.topoLevelNums <= nhrMultiLinkMaxTopoLevels && !topoInfo.hostDpuOnly;
}

bool IsAllReduceNHRMultiLinkSupported(const OpParam& param, const TopoInfoWithNetLayerDetails& topoInfo)
{
    return IsAllReduceNHRMultiLinkTopoSupported(topoInfo) && param.opType == HcclCMDType::HCCL_CMD_ALLREDUCE &&
           static_cast<u32>(param.DataDes.dataType) < HCCL_DATA_TYPE_RESERVED &&
           param.DataDes.dataType != HCCL_DATA_TYPE_INT64 && param.DataDes.dataType != HCCL_DATA_TYPE_UINT64 &&
           param.DataDes.dataType != HCCL_DATA_TYPE_FP64 && param.reduceType != HCCL_REDUCE_PROD;
}

#if !defined(AICPU_COMPILE) || defined(UT_TEST)
namespace {
// Keep endpoint/notify construction identical to upstream ProcessLinkForProtocolNhr.
HcclResult AppendNhrLinks(
    const std::vector<CommProtocol>& protocols, const std::vector<CommLink>& links, u32 remoteRank,
    std::vector<HcclChannelDesc>& channels)
{
    for (auto protocol : protocols) {
        bool found = false;
        for (const auto& link : links) {
            if (link.linkAttr.linkProtocol != protocol) {
                continue;
            }
            HcclChannelDesc desc;
            CHK_RET(HcclChannelDescInit(&desc, 1));
            desc.remoteRank = remoteRank;
            desc.localEndpoint.protocol = link.srcEndpointDesc.protocol;
            desc.localEndpoint.commAddr = link.srcEndpointDesc.commAddr;
            desc.localEndpoint.loc = link.srcEndpointDesc.loc;
            desc.remoteEndpoint.protocol = link.dstEndpointDesc.protocol;
            desc.remoteEndpoint.commAddr = link.dstEndpointDesc.commAddr;
            desc.remoteEndpoint.loc = link.dstEndpointDesc.loc;
            desc.channelProtocol = link.linkAttr.linkProtocol;
            desc.notifyNum = NORMAL_NOTIFY_NUM;
            channels.push_back(desc);
            found = true;
        }
        if (found) {
            break;
        }
    }
    return HCCL_SUCCESS;
}

HcclResult DuplicateNhrUbChannels(std::vector<HcclChannelDesc>& channels, size_t first, u32 channelNum)
{
    if (channelNum <= 1) {
        return HCCL_SUCCESS;
    }
    const std::vector<HcclChannelDesc> newChannels(channels.begin() + first, channels.end());
    CHK_PRT_RET(
        newChannels.size() > (channels.max_size() - channels.size()) / (channelNum - 1),
        HCCL_ERROR(
            "[NHRMultiLink] channel duplication exceeds max_size[%zu]: existing[%zu], newChannels[%zu], "
            "channelNum[%u].",
            channels.max_size(), channels.size(), newChannels.size(), channelNum),
        HCCL_E_PARA);
    for (const auto& desc : newChannels) {
        if (desc.channelProtocol != CommProtocol::COMM_PROTOCOL_UBC_CTP) {
            continue;
        }
        for (u32 i = 1; i < channelNum; ++i) {
            channels.push_back(desc);
        }
    }
    return HCCL_SUCCESS;
}

bool IsNhrDayuMainboard()
{
    constexpr int64_t dayuMainboardId = 0x48;
    int32_t deviceId = 0;
    if (aclrtGetDevice(&deviceId) != ACL_SUCCESS || deviceId < 0) {
        HCCL_WARNING("[NHRMultiLink] cannot query device; symmetric memory disabled");
        return false;
    }
    int64_t mainboardId = 0;
    if (aclrtGetDeviceInfo(static_cast<uint32_t>(deviceId), ACL_DEV_ATTR_MAINBOARD_ID, &mainboardId) != ACL_SUCCESS) {
        HCCL_WARNING("[NHRMultiLink] cannot query mainboard; symmetric memory disabled");
        return false;
    }
    return mainboardId == dayuMainboardId;
}
} // namespace
#endif

HcclResult CalcAllReduceNHRMultiLinkChannels(
    HcclComm comm, const OpParam& param, const TopoInfoWithNetLayerDetails* topoInfo,
    const std::vector<std::vector<u32>>& subcommInfo, std::vector<HcclChannelDesc>& channels)
{
#if !defined(AICPU_COMPILE) || defined(UT_TEST)
    CHK_PTR_NULL(topoInfo);
    channels.clear();
    CHK_PRT_RET(
        subcommInfo.size() != 1 || subcommInfo[0].empty(),
        HCCL_ERROR(
            "[NHRMultiLink] expected one nonempty rank group, got groups[%zu], firstGroupRanks[%zu].",
            subcommInfo.size(), subcommInfo.empty() ? 0 : subcommInfo[0].size()),
        HCCL_E_PARA);
    const auto& ranks = subcommInfo[0];
    CHK_PRT_RET(
        ranks.size() > nhrMultiLinkMaxRankSize,
        HCCL_ERROR("[NHRMultiLink] rank count[%zu] exceeds maximum[%u].", ranks.size(), nhrMultiLinkMaxRankSize),
        HCCL_E_PARA);
    auto it = std::find(ranks.begin(), ranks.end(), topoInfo->userRank);
    CHK_PRT_RET(it == ranks.end(), HCCL_ERROR("[NHRMultiLink] local rank missing"), HCCL_E_PARA);
    std::set<u32> connectRanks;
    CHK_RET(CalcNHRChannelConnect(
        static_cast<u32>(it - ranks.begin()), static_cast<u32>(ranks.size()), INVALID_VALUE_RANKID, connectRanks));
    constexpr HcclConfigType ubMultiChannelConfig = static_cast<HcclConfigType>(2);
    u32 channelNum = 1;
    u32 configuredChannelNum = 0;
    if (HcclConfigGetInfo(comm, ubMultiChannelConfig, sizeof(configuredChannelNum), &configuredChannelNum) ==
        HCCL_SUCCESS) {
        channelNum = std::max(1U, configuredChannelNum);
    }
    std::vector<CommProtocol> protocols;
    CHK_RET(GetProtocolByEngine(param, protocols));
    for (u32 rankIdx : connectRanks) {
        const size_t first = channels.size();
        uint32_t* netLayers = nullptr;
        uint32_t layerNum = 0;
        CHK_RET(HcclRankGraphGetLayers(comm, &netLayers, &layerNum));
        CHK_PRT_RET(
            layerNum == 0 || netLayers == nullptr, HCCL_ERROR("[NHRMultiLink] no network layers"), HCCL_E_NOT_SUPPORT);
        const std::vector<uint32_t> layers(netLayers, netLayers + layerNum);
        const bool hasLayerOne = std::find(layers.begin(), layers.end(), 1U) != layers.end();
        const bool needLevelZero = topoInfo->serverNum == 1 && !hasLayerOne;
        for (auto layer : layers) {
            if (layerNum > 1 && layer == 0 && !needLevelZero) {
                continue;
            }
            CommLink* linkList = nullptr;
            u32 linkNum = 0;
            CHK_RET(HcclRankGraphGetLinks(comm, layer, topoInfo->userRank, ranks[rankIdx], &linkList, &linkNum));
            if (linkNum == 0) {
                continue;
            }
            CHK_PTR_NULL(linkList);
            const std::vector<CommLink> links(linkList, linkList + linkNum);
            CHK_RET(AppendNhrLinks(protocols, links, ranks[rankIdx], channels));
            if (channels.size() > first) {
                break;
            }
        }
        CHK_PRT_RET(
            channels.size() == first, HCCL_ERROR("[NHRMultiLink] peer[%u] has no link", ranks[rankIdx]),
            HCCL_E_NOT_SUPPORT);
        CHK_RET(DuplicateNhrUbChannels(channels, first, channelNum));
    }
    return HCCL_SUCCESS;
#else
    (void)comm;
    (void)param;
    (void)topoInfo;
    (void)subcommInfo;
    (void)channels;
    return HCCL_E_NOT_SUPPORT; // Device consumes Host-calculated resources only.
#endif
}

HcclResult RestoreAllReduceNHRMultiLinkPeerAddrs(const OpParam& param, ChannelInfo& channel)
{
    if (!param.supportSymmetricMemory) {
        return HCCL_SUCCESS;
    }
    CHK_PTR_NULL(param.inputSymWindow);
    CHK_PTR_NULL(param.outputSymWindow);
    CHK_RET(GetNhrPeerPointer(
        param.inputSymWindow, param.inputOffset, channel.remoteRank, &channel.remoteInputGraphMode.addr));
    CHK_PTR_NULL(channel.remoteInputGraphMode.addr);
    CHK_RET(GetNhrPeerPointer(
        param.outputSymWindow, param.outputOffset, channel.remoteRank, &channel.remoteOutputGraphMode.addr));
    CHK_PTR_NULL(channel.remoteOutputGraphMode.addr);
    return HCCL_SUCCESS;
}

#if !defined(AICPU_COMPILE) || defined(UT_TEST)
HcclResult RefreshAllReduceNHRMultiLinkSymmetricMemory(OpParam& param, const TopoInfoWithNetLayerDetails& topoInfo)
{
    constexpr int minSymmetricHcommVersion = 90100000;
    param.supportSymmetricMemory = false;
    param.symMemChecked = false;
    param.inputSymWindow = nullptr;
    param.outputSymWindow = nullptr;
    param.inputOffset = 0;
    param.outputOffset = 0;
    if (!IsAllReduceNHRMultiLinkSupported(param, topoInfo) || param.engine != CommEngine::COMM_ENGINE_AICPU_TS ||
        param.opMode != OpMode::OPBASE || topoInfo.topoLevelNums != 1 ||
        Mc2GetHcommVersion() < minSymmetricHcommVersion) {
        return HCCL_SUCCESS;
    }
    if (!IsNhrDayuMainboard()) {
        return HCCL_SUCCESS;
    }
    // Refresh against this call's real buffers, also when communication resources are reused.
    // Tiling's count=0/null addresses cannot manufacture a runtime symmetric window.
    if (param.inputPtr == nullptr || param.outputPtr == nullptr || param.inputSize == 0 || param.outputSize == 0) {
        return HCCL_SUCCESS;
    }
    param.symMemChecked = true;
    size_t inputOffset = 0;
    size_t outputOffset = 0;
    if (GetNhrSymmetricWindow(param.hcclComm, param.inputPtr, param.inputSize, &param.inputSymWindow, &inputOffset) !=
            HCCL_SUCCESS ||
        param.inputSymWindow == nullptr) {
        param.inputSymWindow = nullptr;
        return HCCL_SUCCESS;
    }
    const HcclResult outputWindowResult =
        GetNhrSymmetricWindow(param.hcclComm, param.outputPtr, param.outputSize, &param.outputSymWindow, &outputOffset);
    if (outputWindowResult != HCCL_SUCCESS || param.outputSymWindow == nullptr) {
        param.inputSymWindow = nullptr;
        param.outputSymWindow = nullptr;
        return HCCL_SUCCESS;
    }
    param.inputOffset = inputOffset;
    param.outputOffset = outputOffset;
    param.supportSymmetricMemory = true;
    return HCCL_SUCCESS;
}
#endif
} // namespace mc2_ops_hccl
