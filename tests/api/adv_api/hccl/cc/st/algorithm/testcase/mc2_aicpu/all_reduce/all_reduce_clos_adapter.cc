/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "all_reduce_clos_adapter.h"
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <numeric>
#include <vector>
#include <acl/acl.h>
#include "hccl_rank_graph.h"
#include "hccl/hccl_comm.h"

namespace {
constexpr uint32_t closInst = 16;
constexpr uint32_t sparseLayer = 3;
constexpr size_t portByte = 15;
constexpr int symmetricHcommVersion = 90100000;
constexpr int64_t dayuMainboardId = 0x48;
std::atomic<bool> g_active{false};
uint32_t g_planes = 1;
uint32_t g_ubChannels = 1;
bool g_symmetric = false;
std::vector<uint32_t> g_layers;
std::vector<uint32_t> g_ranks;
std::vector<uint32_t> g_instSizes;
std::vector<uint32_t> g_insts;
std::atomic<uint32_t> g_peerQueries{0};
} // namespace

namespace HcclSim {
namespace AicpuSt {
AllReduceClosAdapter::AllReduceClosAdapter(
    uint32_t ranks, uint32_t planes, uint32_t ubChannels, bool symmetric, bool sparseLayers)
{
    const char* old = std::getenv("ENABLE_PURE_CLOS_TOPO_FOR_LLT");
    hadPureClos_ = old != nullptr;
    oldPureClos_ = old == nullptr ? "" : old;
    (void)setenv("ENABLE_PURE_CLOS_TOPO_FOR_LLT", "1", 1);
    g_planes = planes;
    g_ubChannels = ubChannels;
    g_symmetric = symmetric;
    g_peerQueries.store(0);
    g_layers = sparseLayers ? std::vector<uint32_t>{0, sparseLayer} : std::vector<uint32_t>{0};
    g_ranks.resize(ranks);
    std::iota(g_ranks.begin(), g_ranks.end(), 0U);
    g_instSizes = {ranks};
    g_insts.resize(planes);
    std::iota(g_insts.begin(), g_insts.end(), closInst);
    g_active.store(true);
}
uint32_t NhrSymmetricPeerQueries() { return g_peerQueries.load(); }

void AllReduceClosAdapter::SetSymmetricMemoryAvailable(bool available) { g_symmetric = available; }

AllReduceClosAdapter::~AllReduceClosAdapter()
{
    g_active.store(false);
    if (hadPureClos_) {
        (void)setenv("ENABLE_PURE_CLOS_TOPO_FOR_LLT", oldPureClos_.c_str(), 1);
    } else {
        (void)unsetenv("ENABLE_PURE_CLOS_TOPO_FOR_LLT");
    }
}
} // namespace AicpuSt
} // namespace HcclSim

extern "C" {
HcclResult __real_HcclRankGraphGetLayers(HcclComm, uint32_t**, uint32_t*);
HcclResult __wrap_HcclRankGraphGetLayers(HcclComm comm, uint32_t** layers, uint32_t* num)
{
    if (!g_active.load()) {
        return __real_HcclRankGraphGetLayers(comm, layers, num);
    }
    *layers = g_layers.data();
    *num = static_cast<uint32_t>(g_layers.size());
    return HCCL_SUCCESS;
}
HcclResult __real_HcclRankGraphGetTopoInstsByLayer(HcclComm, uint32_t, uint32_t**, uint32_t*);
HcclResult __wrap_HcclRankGraphGetTopoInstsByLayer(HcclComm comm, uint32_t layer, uint32_t** insts, uint32_t* num)
{
    if (!g_active.load()) {
        return __real_HcclRankGraphGetTopoInstsByLayer(comm, layer, insts, num);
    }
    *insts = g_insts.data();
    *num = static_cast<uint32_t>(g_insts.size());
    return HCCL_SUCCESS;
}
HcclResult __real_HcclRankGraphGetInstSizeListByLayer(HcclComm, uint32_t, uint32_t**, uint32_t*);
HcclResult __wrap_HcclRankGraphGetInstSizeListByLayer(HcclComm comm, uint32_t layer, uint32_t** sizes, uint32_t* num)
{
    if (!g_active.load()) {
        return __real_HcclRankGraphGetInstSizeListByLayer(comm, layer, sizes, num);
    }
    *sizes = g_instSizes.data();
    *num = 1;
    return HCCL_SUCCESS;
}
HcclResult __real_HcclRankGraphGetRanksByLayer(HcclComm, uint32_t, uint32_t**, uint32_t*);
HcclResult __wrap_HcclRankGraphGetRanksByLayer(HcclComm comm, uint32_t layer, uint32_t** ranks, uint32_t* num)
{
    if (!g_active.load()) {
        return __real_HcclRankGraphGetRanksByLayer(comm, layer, ranks, num);
    }
    *ranks = g_ranks.data();
    *num = static_cast<uint32_t>(g_ranks.size());
    return HCCL_SUCCESS;
}
HcclResult __real_HcclRankGraphGetRanksByTopoInst(HcclComm, uint32_t, uint32_t, uint32_t**, uint32_t*);
HcclResult __wrap_HcclRankGraphGetRanksByTopoInst(
    HcclComm comm, uint32_t layer, uint32_t inst, uint32_t** ranks, uint32_t* num)
{
    if (!g_active.load()) {
        return __real_HcclRankGraphGetRanksByTopoInst(comm, layer, inst, ranks, num);
    }
    *ranks = g_ranks.data();
    *num = static_cast<uint32_t>(g_ranks.size());
    return HCCL_SUCCESS;
}
HcclResult __real_HcclRankGraphGetTopoType(HcclComm, uint32_t, uint32_t, CommTopo*);
HcclResult __wrap_HcclRankGraphGetTopoType(HcclComm comm, uint32_t layer, uint32_t inst, CommTopo* topo)
{
    if (!g_active.load()) {
        return __real_HcclRankGraphGetTopoType(comm, layer, inst, topo);
    }
    *topo = CommTopo::COMM_TOPO_CLOS;
    return HCCL_SUCCESS;
}
HcclResult __real_HcclRankGraphGetEndpointNum(HcclComm, uint32_t, uint32_t, uint32_t*);
HcclResult __wrap_HcclRankGraphGetEndpointNum(HcclComm comm, uint32_t layer, uint32_t inst, uint32_t* num)
{
    if (!g_active.load()) {
        return __real_HcclRankGraphGetEndpointNum(comm, layer, inst, num);
    }
    return __real_HcclRankGraphGetEndpointNum(comm, 0, closInst, num);
}
HcclResult __real_HcclRankGraphGetEndpointDesc(HcclComm, uint32_t, uint32_t, uint32_t*, EndpointDesc*);
HcclResult __wrap_HcclRankGraphGetEndpointDesc(
    HcclComm comm, uint32_t layer, uint32_t inst, uint32_t* num, EndpointDesc* desc)
{
    if (!g_active.load()) {
        return __real_HcclRankGraphGetEndpointDesc(comm, layer, inst, num, desc);
    }
    HcclResult ret = __real_HcclRankGraphGetEndpointDesc(comm, 0, closInst, num, desc);
    if (ret == HCCL_SUCCESS) {
        for (uint32_t i = 0; i < *num; ++i) {
            desc[i].commAddr.eid[portByte] = static_cast<uint8_t>(inst - closInst);
        }
    }
    return ret;
}
HcclResult __real_HcclRankGraphGetLinks(HcclComm, uint32_t, uint32_t, uint32_t, CommLink**, uint32_t*);
HcclResult __wrap_HcclRankGraphGetLinks(
    HcclComm comm, uint32_t layer, uint32_t src, uint32_t dst, CommLink** links, uint32_t* num)
{
    if (!g_active.load()) {
        return __real_HcclRankGraphGetLinks(comm, layer, src, dst, links, num);
    }
    HcclResult ret = __real_HcclRankGraphGetLinks(comm, 0, src, dst, links, num);
    if (ret != HCCL_SUCCESS || *num == 0) {
        return ret;
    }
    const CommLink first = (*links)[0];
    thread_local std::vector<CommLink> rawLinks;
    rawLinks.assign(g_planes, first);
    for (uint32_t i = 0; i < g_planes; ++i) {
        rawLinks[i].srcEndpointDesc.commAddr.eid[portByte] = static_cast<uint8_t>(i);
        rawLinks[i].dstEndpointDesc.commAddr.eid[portByte] = static_cast<uint8_t>(i);
    }
    *links = rawLinks.data();
    *num = static_cast<uint32_t>(rawLinks.size());
    return HCCL_SUCCESS;
}
HcclResult __real_HcclRankGraphGetEndpointInfo(HcclComm, uint32_t, const EndpointDesc*, EndpointAttr, uint32_t, void*);
HcclResult __wrap_HcclRankGraphGetEndpointInfo(
    HcclComm comm, uint32_t rank, const EndpointDesc* desc, EndpointAttr attr, uint32_t len, void* info)
{
    if (g_active.load() && attr == ENDPOINT_ATTR_BW_COEFF && len == sizeof(uint32_t)) {
        *static_cast<uint32_t*>(info) = desc->commAddr.eid[portByte] + 1U;
        return HCCL_SUCCESS;
    }
    return __real_HcclRankGraphGetEndpointInfo(comm, rank, desc, attr, len, info);
}
HcclResult __real_HcclConfigGetInfo(HcclComm, HcclConfigType, uint32_t, void*);
HcclResult __wrap_HcclConfigGetInfo(HcclComm comm, HcclConfigType type, uint32_t len, void* info)
{
    constexpr auto ubConfig = static_cast<HcclConfigType>(2);
    if (g_active.load() && type == ubConfig && len == sizeof(uint32_t)) {
        *static_cast<uint32_t*>(info) = g_ubChannels;
        return HCCL_SUCCESS;
    }
    return __real_HcclConfigGetInfo(comm, type, len, info);
}
int __real_Mc2GetHcommVersion(void);
int __wrap_Mc2GetHcommVersion(void)
{
    if (g_active.load() && g_symmetric) {
        return symmetricHcommVersion;
    }
    return __real_Mc2GetHcommVersion();
}
aclError __real_aclrtGetDeviceInfo(uint32_t, aclrtDevAttr, int64_t*);
aclError __wrap_aclrtGetDeviceInfo(uint32_t device, aclrtDevAttr attr, int64_t* value)
{
    if (g_active.load() && attr == ACL_DEV_ATTR_MAINBOARD_ID) {
        *value = g_symmetric ? dayuMainboardId : 0;
        return ACL_SUCCESS;
    }
    return __real_aclrtGetDeviceInfo(device, attr, value);
}
HcclResult __real_HcclSymWinGetPeerPointer(HcclCommSymWindow, size_t, uint32_t, void**);
HcclResult __wrap_HcclSymWinGetPeerPointer(HcclCommSymWindow window, size_t offset, uint32_t peer, void** ptr)
{
    if (g_active.load()) {
        g_peerQueries.fetch_add(1);
    }
    return __real_HcclSymWinGetPeerPointer(window, offset, peer, ptr);
}
} // extern "C"
