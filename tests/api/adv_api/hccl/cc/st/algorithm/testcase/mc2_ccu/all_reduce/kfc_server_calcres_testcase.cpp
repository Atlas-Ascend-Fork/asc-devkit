/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

// CcuTempKfcServer::CalcRes / BuildKfcServer 回归：AR Sequence 转换分支只处理本 tiling 尾部 4 条；
// BuildKfcServer 把每 4 段按链路所在 die 折成 2 条条目后交给通用单/多 tiling 分组。

#include "ccu_temp_kfc_server.h"
#include "kfc_server_protocol.h"
#include "op_common.h"
#include "ccu_temp_kfc_all_gather_nhr_1d_mem2mem.h"
#include "ccu_temp_kfc_reduce_scatter_mesh_1D_mem2mem.h"
#include "ccu_temp_kfc_reduce_scatter_nhr_1D_2die_mem2mem.h"
#include "kernel/ccu_kernel_kfc_server.h"
#include "sim_communicator.h"
#include "sim_world.h"

#include <memory>
#include <vector>

#include "gtest/gtest.h"

using namespace mc2_ops_hccl;

namespace HcclSim {
namespace CcuSt {
namespace {

CcuKernelInfo MakeKernelInfo(const char* kernelName)
{
    CcuKernelInfo kernel{};
    strcpy_s(kernel.kernelFuncName, sizeof(kernel.kernelFuncName), kernelName);
    return kernel;
}

const char* const AR_SEQ_SEGMENT_NAMES[4] = {
    "CcuKernelKfcReduceScatterMesh1DMem2Mem", "CcuKernelKfcReduceScatterNHR1D2DieMem2Mem",
    "CcuKernelKfcAllGatherNHR1DMem2Mem", "CcuKernelAllGatherMesh1DMem2Mem"};

// AR Sequence executor 产出的源 kernel：RS inter / AG inter 为 typed arg，转换时按类型解引用
CcuKernelInfo MakeArSeqSource(size_t segment)
{
    CcuKernelInfo info = MakeKernelInfo(AR_SEQ_SEGMENT_NAMES[segment]);
    if (segment == 0U) {
        info.setKernelArg(std::make_shared<CcuKernelArgKfcReduceScatterMesh1DMem2Mem>());
    } else if (segment == 1U) {
        info.setKernelArg(std::make_shared<CcuKernelArgKfcReduceScatterNHR1D2Die>());
    } else if (segment == 2U) {
        info.setKernelArg(std::make_shared<CcuKernelArgKfcAllGatherNHR1DMem2Mem>());
    }
    return info;
}

void AppendArSeqSources(AlgResourceRequest& request)
{
    for (size_t segment = 0; segment < 4U; ++segment) {
        request.ccuKernelInfos.push_back(MakeArSeqSource(segment));
    }
}

OpParam MakeArSeqParam()
{
    OpParam param{};
    param.opType = HcclCMDType::HCCL_CMD_ALLREDUCE;
    param.isMultiTiling = true;
    strcpy_s(param.algName, sizeof(param.algName), KFC_AR_SEQUENCE_ALG_NAME);
    return param;
}

// 段①④属 mission 0（Mesh die），段②③属 mission 1（NHR die）
bool IsArSeqMeshSegment(size_t segment) { return segment == 0U || segment == 3U; }

void ExpectArSeqRole(const CcuKernelInfo& info, size_t segment)
{
    const auto* arg = static_cast<const CcuKernelArgKfcServer*>(info.kernelArg);
    ASSERT_NE(arg, nullptr);
    EXPECT_EQ(arg->role, IsArSeqMeshSegment(segment) ? KfcServerRole::AR_SEQUENCE_MESH : KfcServerRole::AR_SEQUENCE_NHR)
        << "segment " << segment;
    EXPECT_EQ(arg->hostMissionIndex, IsArSeqMeshSegment(segment) ? 0U : 1U) << "segment " << segment;
    EXPECT_STREQ(info.kernelFuncName, AR_SEQ_SEGMENT_NAMES[segment]) << "segment " << segment;
}

constexpr uint32_t AR_SEQ_MESH_DIE = 0U;
constexpr uint32_t AR_SEQ_NHR_DIE = 1U;

// 转换后的段条目（CalcRes 输出形态）：角色、mission 序号、die 按段所属的链路
CcuKernelInfo MakeArSeqSegment(size_t segment, uint64_t opId, uint32_t dieId = UINT32_MAX)
{
    CcuKernelInfo info = MakeKernelInfo(AR_SEQ_SEGMENT_NAMES[segment]);
    auto arg = std::make_shared<CcuKernelArgKfcServer>();
    arg->role = IsArSeqMeshSegment(segment) ? KfcServerRole::AR_SEQUENCE_MESH : KfcServerRole::AR_SEQUENCE_NHR;
    arg->hostMissionIndex = IsArSeqMeshSegment(segment) ? 0U : 1U;
    arg->opId = opId;
    arg->channels[0] = 10U + segment;
    arg->channelCount = 1U;
    info.dieId = dieId == UINT32_MAX ? (IsArSeqMeshSegment(segment) ? AR_SEQ_MESH_DIE : AR_SEQ_NHR_DIE) : dieId;
    info.setKernelArg(arg);
    return info;
}

// 另一个 tiling 的条目（通用 per-mission 包装后的形态）
CcuKernelInfo MakeOtherTilingEntry(uint64_t opId, uint32_t missionIndex, uint32_t dieId)
{
    CcuKernelInfo info = MakeKernelInfo("CcuKernelKfcServer");
    auto arg = std::make_shared<CcuKernelArgKfcServer>();
    arg->hostMissionIndex = missionIndex;
    arg->opId = opId;
    info.dieId = dieId;
    info.setKernelArg(arg);
    return info;
}

std::unique_ptr<AlgResourceCtxSerializable> MakeKfcResources()
{
    auto resources = std::make_unique<AlgResourceCtxSerializable>();
    resources->kfcServerArgSize = KFC_SERVER_ARG_NUM;
    resources->kfcServerArgs = {0x1000, 0x2000, 1, 1, 0, 0x3000};
    return resources;
}

void AppendArSeqSegments(AlgResourceRequest& request, uint64_t opId)
{
    for (size_t segment = 0; segment < 4U; ++segment) {
        request.ccuKernelInfos.push_back(MakeArSeqSegment(segment, opId));
        request.ccuKernelNum.push_back(1U);
    }
}

struct SimGuard {
    SimGuard(DevType devType = DevType::DEV_TYPE_950)
    {
        SimWorld::Global()->Init(TopoMeta{SuperPodMeta{ServerMeta{0U}}}, devType);
        EXPECT_EQ(aclrtSetDevice(0U), ACL_SUCCESS);
    }
    ~SimGuard() { SimWorld::Global()->Deinit(); }
};

struct CalcResGuard {
    TopoMeta topoMeta{{{{0U, 1U}}}};
    HcclComm comm = nullptr;
    CalcResGuard()
    {
        SimWorld::Global()->Init(topoMeta, DevType::DEV_TYPE_950);
        EXPECT_EQ(Sim_HcclCommInitClusterInfo(topoMeta, 0U, &comm), HCCL_SUCCESS);
        EXPECT_EQ(aclrtSetDevice(0), ACL_SUCCESS);
    }
    ~CalcResGuard()
    {
        delete static_cast<SimCommunicator*>(comm);
        SimWorld::Global()->Deinit();
    }
};

} // namespace

TEST(CcuStKfcServerCalcRes, MultiTilingAccumulatedKernelsSkipsArSeqConvertBranch)
{
    const TopoMeta topoMeta{{{{0U, 1U}}}};
    SimWorld::Global()->Init(topoMeta, DevType::DEV_TYPE_950);
    HcclComm comm = nullptr;
    const HcclResult commRet = Sim_HcclCommInitClusterInfo(topoMeta, 0U, &comm);
    if (commRet == HCCL_SUCCESS) {
        EXPECT_EQ(aclrtSetDevice(0), ACL_SUCCESS); // CalcRes 的 GetCcuVersion 经 hrtGetDeviceType 读设备

        OpParam param{};
        param.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        strcpy_s(param.algName, sizeof(param.algName), KFC_RS_SOLE_NHR_ALG_NAME);
        const std::vector<std::vector<u32>> subCommRanks = {{0U, 1U}};
        CcuTempKfcServer server(param, 0U, subCommRanks);

        AlgResourceRequest request{};
        // 第 1 个 tiling 经 per-mission 包装后的 server 条目（multi-tiling 累积形态）
        CcuKernelInfo wrapped = MakeKernelInfo("CcuKernelKfcServer");
        wrapped.setKernelArg(std::make_shared<CcuKernelArgKfcServer>());
        request.ccuKernelInfos.push_back(wrapped);
        // 第 2 个 tiling 的 RS 源 kernel
        CcuKernelInfo source = MakeKernelInfo("CcuKernelKfcReduceScatterMesh1DMem2Mem");
        source.setKernelArg(std::make_shared<CcuKernelArgKfcServer>());
        request.ccuKernelInfos.push_back(source);

        EXPECT_EQ(server.CalcRes(comm, param, nullptr, request), HCCL_SUCCESS);
        EXPECT_EQ(request.ccuKernelInfos.size(), 2U);
        EXPECT_EQ(request.slaveThreadNum, 0U);

        delete static_cast<SimCommunicator*>(comm);
    } else {
        FAIL() << "Sim_HcclCommInitClusterInfo failed: " << commRet;
    }
    SimWorld::Global()->Deinit();
}

TEST(CcuStKfcServerCalcRes, ArSequenceConvertsOnlyTheTrailingFourSegments)
{
    CalcResGuard guard;

    const OpParam param = MakeArSeqParam();
    const std::vector<std::vector<u32>> subCommRanks = {{0U, 1U}};
    CcuTempKfcServer server(param, 0U, subCommRanks);
    AlgResourceRequest request{};
    // 另一个 tiling 经 per-mission 包装后的条目（multi-tiling 累积形态）
    CcuKernelInfo wrapped = MakeKernelInfo("CcuKernelKfcServer");
    wrapped.setKernelArg(std::make_shared<CcuKernelArgKfcServer>());
    request.ccuKernelInfos.push_back(wrapped);
    AppendArSeqSources(request);

    ASSERT_EQ(server.CalcRes(guard.comm, param, nullptr, request), HCCL_SUCCESS);
    ASSERT_EQ(request.ccuKernelInfos.size(), 5U);
    EXPECT_EQ(request.slaveThreadNum, 1U);
    EXPECT_STREQ(request.ccuKernelInfos[0].kernelFuncName, "CcuKernelKfcServer");
    EXPECT_EQ(
        static_cast<const CcuKernelArgKfcServer*>(request.ccuKernelInfos[0].kernelArg)->role, KfcServerRole::DEFAULT);
    for (size_t segment = 0; segment < 4U; ++segment) {
        ExpectArSeqRole(request.ccuKernelInfos[1U + segment], segment);
    }
}

TEST(CcuStKfcServerCalcRes, ArSequenceEntriesStayUntouchedByLaterTiling)
{
    CalcResGuard guard;

    const std::vector<std::vector<u32>> subCommRanks = {{0U, 1U}};
    const OpParam arParam = MakeArSeqParam();
    CcuTempKfcServer arServer(arParam, 0U, subCommRanks);
    AlgResourceRequest request{};
    AppendArSeqSources(request);
    ASSERT_EQ(arServer.CalcRes(guard.comm, arParam, nullptr, request), HCCL_SUCCESS);
    const void* arArgs[4] = {};
    for (size_t segment = 0; segment < 4U; ++segment) {
        arArgs[segment] = request.ccuKernelInfos[segment].kernelArg;
    }

    // 第 2 个 tiling：单 mission 的 AllGather，走通用 per-mission 包装
    OpParam agParam{};
    agParam.opType = HcclCMDType::HCCL_CMD_ALLGATHER;
    agParam.isMultiTiling = true;
    strcpy_s(agParam.algName, sizeof(agParam.algName), "CcuSchedAllGatherSoleMesh");
    CcuTempKfcServer agServer(agParam, 0U, subCommRanks);
    CcuKernelInfo agSource = MakeKernelInfo("CcuKernelAllGatherMesh1DMem2Mem");
    agSource.setKernelArg(std::make_shared<CcuKernelArgBase>());
    request.ccuKernelInfos.push_back(agSource);
    ASSERT_EQ(agServer.CalcRes(guard.comm, agParam, nullptr, request), HCCL_SUCCESS);

    ASSERT_EQ(request.ccuKernelInfos.size(), 5U);
    for (size_t segment = 0; segment < 4U; ++segment) {
        EXPECT_EQ(request.ccuKernelInfos[segment].kernelArg, arArgs[segment]) << "segment " << segment;
        ExpectArSeqRole(request.ccuKernelInfos[segment], segment);
    }
    EXPECT_STREQ(request.ccuKernelInfos[4].kernelFuncName, "CcuKernelKfcServer");
    EXPECT_EQ(
        static_cast<const CcuKernelArgKfcServer*>(request.ccuKernelInfos[4].kernelArg)->role, KfcServerRole::DEFAULT);
}

TEST(CcuStKfcServerCalcRes, ArSequenceWithThreeSourcesReturnsPara)
{
    CalcResGuard guard;

    const OpParam param = MakeArSeqParam();
    const std::vector<std::vector<u32>> subCommRanks = {{0U, 1U}};
    CcuTempKfcServer server(param, 0U, subCommRanks);
    AlgResourceRequest request{};
    for (size_t segment = 0; segment < 3U; ++segment) {
        request.ccuKernelInfos.push_back(MakeArSeqSource(segment));
    }
    EXPECT_EQ(server.CalcRes(guard.comm, param, nullptr, request), HCCL_E_PARA);
}

TEST(CcuStKfcServerCalcRes, ArSequenceWithWrongSegmentOrderLeavesEntriesUntouched)
{
    CalcResGuard guard;
    const OpParam param = MakeArSeqParam();
    const std::vector<std::vector<u32>> subCommRanks = {{0U, 1U}};
    CcuTempKfcServer server(param, 0U, subCommRanks);
    AlgResourceRequest request{};
    for (size_t segment : {0U, 2U, 1U, 3U}) {
        request.ccuKernelInfos.push_back(MakeArSeqSource(segment));
    }
    const void* sourceArgs[4] = {};
    for (size_t segment = 0; segment < 4U; ++segment) {
        sourceArgs[segment] = request.ccuKernelInfos[segment].kernelArg;
    }
    EXPECT_EQ(server.CalcRes(guard.comm, param, nullptr, request), HCCL_E_PARA);
    ASSERT_EQ(request.ccuKernelInfos.size(), 4U);
    for (size_t segment = 0; segment < 4U; ++segment) {
        EXPECT_EQ(request.ccuKernelInfos[segment].kernelArg, sourceArgs[segment]) << "segment " << segment;
    }
}

TEST(CcuStKfcServerCalcRes, ArSequenceIsDualMissionWithRolePerMission)
{
    EXPECT_EQ(GetKfcServerMissionNum(KFC_AR_SEQUENCE_ALG_NAME), KFC_MAX_MISSION_NUM);
    EXPECT_EQ(GetKfcServerRole(KFC_AR_SEQUENCE_ALG_NAME, 0U), KfcServerRole::AR_SEQUENCE_MESH);
    EXPECT_EQ(GetKfcServerRole(KFC_AR_SEQUENCE_ALG_NAME, 1U), KfcServerRole::AR_SEQUENCE_NHR);
}

// 折叠按算法名进入：直接调 BuildKfcServer 的用例须带算法名
OpParam MakeFoldParam()
{
    OpParam param{};
    param.opType = HcclCMDType::HCCL_CMD_ALLREDUCE;
    strcpy_s(param.algName, sizeof(param.algName), KFC_AR_SEQUENCE_ALG_NAME);
    return param;
}

TEST(CcuStKfcServerCalcRes, FoldByDieKeepsSingleTilingShape)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    AlgResourceRequest request;
    for (size_t segment = 0; segment < 4U; ++segment) {
        request.ccuKernelInfos.push_back(MakeArSeqSegment(segment, 0x55U + segment));
        request.ccuKernelNum.push_back(1U);
        auto* segmentArg = static_cast<CcuKernelArgKfcServer*>(request.ccuKernelInfos.back().kernelArg);
        segmentArg->opParam.opType = HcclCMDType::HCCL_CMD_ALLREDUCE;
        segmentArg->opParam.DataDes.count = 7U + segment;
    }
    auto resources = MakeKfcResources();
    ASSERT_EQ(BuildKfcServer(request, resources, param), HCCL_SUCCESS);
    ASSERT_EQ(request.ccuKernelInfos.size(), 2U);
    EXPECT_EQ(request.ccuKernelNum, std::vector<uint32_t>({1U, 1U}));
    EXPECT_EQ(resources->kfcServerArgs, std::vector<uint64_t>({0x1000, 0x2000, 1, 1, 0, 0x3000}));

    // 条目 0：段①④，Mesh die
    EXPECT_STREQ(request.ccuKernelInfos[0].kernelFuncName, "CcuKernelKfcServer");
    EXPECT_EQ(request.ccuKernelInfos[0].kernelFunc, reinterpret_cast<void*>(CcuKfcServerKernel));
    EXPECT_EQ(request.ccuKernelInfos[0].dieId, AR_SEQ_MESH_DIE);
    const auto* mesh = static_cast<const CcuKernelArgKfcServer*>(request.ccuKernelInfos[0].kernelArg);
    ASSERT_NE(mesh, nullptr);
    EXPECT_EQ(mesh->role, KfcServerRole::AR_SEQUENCE_MESH);
    EXPECT_EQ(mesh->hostMissionIndex, 0U);
    EXPECT_EQ(mesh->opId, 0x55U);
    EXPECT_EQ(mesh->opParam.opType, HcclCMDType::HCCL_CMD_ALLREDUCE);
    EXPECT_EQ(mesh->opParam.DataDes.count, 7U);
    // 通用逻辑为条目追加自身拷贝：[段①, 段④, 自拷贝]
    ASSERT_EQ(mesh->tilingArgs.size(), 3U);
    EXPECT_EQ(mesh->tilingArgs[0]->channels[0], 10U);
    EXPECT_EQ(mesh->tilingArgs[1]->channels[0], 13U);
    EXPECT_EQ(mesh->tilingArgs[0]->opId, 0U);
    EXPECT_EQ(mesh->tilingArgs[1]->opId, 0U);
    const auto* meshSelf = mesh->tilingArgs[2].get();
    EXPECT_EQ(meshSelf->opId, 0x55U);
    EXPECT_EQ(meshSelf->role, KfcServerRole::AR_SEQUENCE_MESH);
    ASSERT_EQ(meshSelf->tilingArgs.size(), 2U);
    EXPECT_EQ(meshSelf->opParam.DataDes.count, 7U);

    // 条目 1：段②③，NHR die
    EXPECT_EQ(request.ccuKernelInfos[1].dieId, AR_SEQ_NHR_DIE);
    const auto* nhr = static_cast<const CcuKernelArgKfcServer*>(request.ccuKernelInfos[1].kernelArg);
    ASSERT_NE(nhr, nullptr);
    EXPECT_EQ(nhr->role, KfcServerRole::AR_SEQUENCE_NHR);
    EXPECT_EQ(nhr->hostMissionIndex, 1U);
    EXPECT_EQ(nhr->opId, 0x56U);
    EXPECT_EQ(nhr->opParam.DataDes.count, 8U);
    ASSERT_EQ(nhr->tilingArgs.size(), 3U);
    EXPECT_EQ(nhr->tilingArgs[2]->opId, 0x56U);
    EXPECT_EQ(nhr->tilingArgs[0]->channels[0], 11U);
    EXPECT_EQ(nhr->tilingArgs[1]->channels[0], 12U);
    EXPECT_EQ(nhr->tilingArgs[2]->tilingArgs.size(), 2U);
}

TEST(CcuStKfcServerCalcRes, FoldKeepsTwoMissionsWhenLinksShareDie)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    AlgResourceRequest request;
    for (size_t segment = 0; segment < 4U; ++segment) {
        request.ccuKernelInfos.push_back(MakeArSeqSegment(segment, 0x55U, 1U));
        request.ccuKernelNum.push_back(1U);
    }
    auto resources = MakeKfcResources();
    ASSERT_EQ(BuildKfcServer(request, resources, param), HCCL_SUCCESS);
    ASSERT_EQ(request.ccuKernelInfos.size(), 2U);
    EXPECT_EQ(request.ccuKernelInfos[0].dieId, 1U);
    EXPECT_EQ(request.ccuKernelInfos[1].dieId, 1U);
}

TEST(CcuStKfcServerCalcRes, FoldRejectsMeshSegmentsOnDifferentDies)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    AlgResourceRequest request;
    AppendArSeqSegments(request, 0x55U);
    request.ccuKernelInfos[3].dieId = AR_SEQ_NHR_DIE;
    auto resources = MakeKfcResources();
    EXPECT_EQ(BuildKfcServer(request, resources, param), HCCL_E_NOT_SUPPORT);
    EXPECT_EQ(request.ccuKernelInfos.size(), 4U);
    EXPECT_EQ(request.ccuKernelNum, std::vector<uint32_t>({1U, 1U, 1U, 1U}));
    for (size_t segment = 0; segment < 4U; ++segment) {
        EXPECT_EQ(static_cast<CcuKernelArgKfcServer*>(request.ccuKernelInfos[segment].kernelArg)->opId, 0x55U)
            << segment;
    }
}

TEST(CcuStKfcServerCalcRes, FoldRejectsNhrSegmentsOnDifferentDies)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    AlgResourceRequest request;
    AppendArSeqSegments(request, 0x55U);
    request.ccuKernelInfos[2].dieId = AR_SEQ_MESH_DIE;
    auto resources = MakeKfcResources();
    EXPECT_EQ(BuildKfcServer(request, resources, param), HCCL_E_NOT_SUPPORT);
    EXPECT_EQ(request.ccuKernelInfos.size(), 4U);
}

TEST(CcuStKfcServerCalcRes, FoldRejectsSegmentWithWrongMissionRole)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    AlgResourceRequest request;
    AppendArSeqSegments(request, 0x55U);
    static_cast<CcuKernelArgKfcServer*>(request.ccuKernelInfos[1].kernelArg)->role = KfcServerRole::AR_SEQUENCE_MESH;
    auto resources = MakeKfcResources();
    EXPECT_EQ(BuildKfcServer(request, resources, param), HCCL_E_PARA);
    EXPECT_EQ(request.ccuKernelInfos.size(), 4U);
}

TEST(CcuStKfcServerCalcRes, FoldRejectsIncompleteArSequenceGroup)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    AlgResourceRequest request;
    for (size_t segment = 0; segment < 3U; ++segment) {
        request.ccuKernelInfos.push_back(MakeArSeqSegment(segment, 0x55U));
    }
    auto resources = MakeKfcResources();
    EXPECT_EQ(BuildKfcServer(request, resources, param), HCCL_E_PARA);
    EXPECT_EQ(request.ccuKernelInfos.size(), 3U);
}

TEST(CcuStKfcServerCalcRes, FoldRejectsWrongSegmentOrder)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    AlgResourceRequest request;
    for (size_t segment : {0U, 2U, 1U, 3U}) {
        request.ccuKernelInfos.push_back(MakeArSeqSegment(segment, 0x55U));
    }
    auto resources = MakeKfcResources();
    EXPECT_EQ(BuildKfcServer(request, resources, param), HCCL_E_PARA);
    EXPECT_EQ(request.ccuKernelInfos.size(), 4U);
}

TEST(CcuStKfcServerCalcRes, FoldRefusesArSequenceOnNonV1)
{
    SimGuard guard(DevType::DEV_TYPE_960);
    OpParam param = MakeFoldParam();
    AlgResourceRequest request;
    AppendArSeqSegments(request, 0x55U);
    auto resources = MakeKfcResources();
    EXPECT_EQ(BuildKfcServer(request, resources, param), HCCL_E_NOT_SUPPORT);
    EXPECT_EQ(request.ccuKernelInfos.size(), 4U);
}

TEST(CcuStKfcServerCalcRes, FoldLeavesUnalignedKernelNumUntouched)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    AlgResourceRequest request;
    for (size_t segment = 0; segment < 4U; ++segment) {
        request.ccuKernelInfos.push_back(MakeArSeqSegment(segment, 0x55U));
    }
    auto resources = MakeKfcResources();
    ASSERT_EQ(BuildKfcServer(request, resources, param), HCCL_SUCCESS);
    ASSERT_EQ(request.ccuKernelInfos.size(), 2U);
    EXPECT_TRUE(request.ccuKernelNum.empty());
}

TEST(CcuStKfcServerCalcRes, FoldWithOtherTilingOnMeshDieSharesServer)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    param.isMultiTiling = true;
    AlgResourceRequest request;
    AppendArSeqSegments(request, 0x55U);
    request.ccuKernelInfos.push_back(MakeOtherTilingEntry(0x66U, 0U, AR_SEQ_MESH_DIE));
    request.ccuKernelNum.push_back(1U);
    auto resources = MakeKfcResources();
    ASSERT_EQ(BuildKfcServer(request, resources, param), HCCL_SUCCESS);
    ASSERT_EQ(request.ccuKernelInfos.size(), 2U);
    EXPECT_EQ(request.ccuKernelNum, std::vector<uint32_t>({2U}));
    EXPECT_EQ(request.slaveThreadNum, 1U);
    EXPECT_EQ(
        resources->kfcServerArgs,
        std::vector<uint64_t>({0x1000, 0x2000, 1, 2, 0, 0x3000, 0x1000, 0x2000, 1, 2, 1, 0x3000}));
    // 键 (Mesh die, 0)：段①④的条目与另一个任务同组
    const auto* server0 = static_cast<const CcuKernelArgKfcServer*>(request.ccuKernelInfos[0].kernelArg);
    ASSERT_EQ(server0->tilingArgs.size(), 2U);
    EXPECT_EQ(server0->tilingArgs[0]->opId, 0x55U);
    EXPECT_EQ(server0->tilingArgs[0]->tilingArgs.size(), 2U);
    EXPECT_EQ(server0->tilingArgs[1]->opId, 0x66U);
    // 键 (NHR die, 1)：只有段②③的条目
    const auto* server1 = static_cast<const CcuKernelArgKfcServer*>(request.ccuKernelInfos[1].kernelArg);
    ASSERT_EQ(server1->tilingArgs.size(), 1U);
    EXPECT_EQ(server1->tilingArgs[0]->opId, 0x55U);
    EXPECT_EQ(server1->tilingArgs[0]->hostMissionIndex, 1U);
    EXPECT_EQ(server1->tilingArgs[0]->tilingArgs.size(), 2U);
}

TEST(CcuStKfcServerCalcRes, FoldWithOtherTilingOnNhrDieIsRejected)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    param.isMultiTiling = true;
    AlgResourceRequest request;
    AppendArSeqSegments(request, 0x55U);
    // 另一个任务在 NHR die 上且序号为 0，与 (NHR die, 1) 并不到一起，server 数达到 3
    request.ccuKernelInfos.push_back(MakeOtherTilingEntry(0x66U, 0U, AR_SEQ_NHR_DIE));
    request.ccuKernelNum.push_back(1U);
    auto resources = MakeKfcResources();
    EXPECT_EQ(BuildKfcServer(request, resources, param), HCCL_E_NOT_SUPPORT);
}

TEST(CcuStKfcServerCalcRes, FoldWithUnalignedOtherTilingKeepsGenericTailCounts)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    param.isMultiTiling = true;
    AlgResourceRequest request;
    // 另一 tiling 两条条目只压 1 个值（SoleNHR 2Die 模板的形态），与段②③的条目同在 (NHR die, 1)
    request.ccuKernelInfos.push_back(MakeOtherTilingEntry(0x66U, 1U, AR_SEQ_NHR_DIE));
    request.ccuKernelInfos.push_back(MakeOtherTilingEntry(0x66U, 1U, AR_SEQ_NHR_DIE));
    request.ccuKernelNum.push_back(2U);
    for (size_t segment = 0; segment < 4U; ++segment) {
        request.ccuKernelInfos.push_back(MakeArSeqSegment(segment, 0x55U));
    }
    auto resources = MakeKfcResources();
    ASSERT_EQ(BuildKfcServer(request, resources, param), HCCL_SUCCESS);
    ASSERT_EQ(request.ccuKernelInfos.size(), 2U);
    EXPECT_EQ(request.ccuKernelNum, std::vector<uint32_t>({2U}));
    EXPECT_EQ(request.slaveThreadNum, 1U);
    const auto* server1 = static_cast<const CcuKernelArgKfcServer*>(request.ccuKernelInfos[1].kernelArg);
    ASSERT_EQ(server1->tilingArgs.size(), 3U);
    EXPECT_EQ(server1->tilingArgs[2]->opId, 0x55U);
}

TEST(CcuStKfcServerCalcRes, FoldKeepsBothArSequenceGroupsLikeOtherAlgorithms)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    param.isMultiTiling = true;
    AlgResourceRequest request;
    AppendArSeqSegments(request, 0x55U);
    AppendArSeqSegments(request, 0x55U);
    auto resources = MakeKfcResources();
    ASSERT_EQ(BuildKfcServer(request, resources, param), HCCL_SUCCESS);
    // 两组各折成两条，键 (Mesh die, 0) 与 (NHR die, 1) 各收两条
    ASSERT_EQ(request.ccuKernelInfos.size(), 2U);
    for (size_t server = 0; server < 2U; ++server) {
        const auto* arg = static_cast<const CcuKernelArgKfcServer*>(request.ccuKernelInfos[server].kernelArg);
        ASSERT_EQ(arg->tilingArgs.size(), 2U);
        for (size_t group = 0; group < 2U; ++group) {
            EXPECT_EQ(arg->tilingArgs[group]->opId, 0x55U);
            EXPECT_EQ(arg->tilingArgs[group]->tilingArgs.size(), 2U);
        }
    }
}

TEST(CcuStKfcServerCalcRes, FoldKeepsTwoMissionsOnOneDieInMultiTiling)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    param.isMultiTiling = true;
    AlgResourceRequest request;
    for (size_t segment = 0; segment < 4U; ++segment) {
        request.ccuKernelInfos.push_back(MakeArSeqSegment(segment, 0x55U, 1U));
        request.ccuKernelNum.push_back(1U);
    }
    auto resources = MakeKfcResources();
    ASSERT_EQ(BuildKfcServer(request, resources, param), HCCL_SUCCESS);
    // 键 (1, 0) 与 (1, 1)：两条 mission 在同一个 die 上仍是两个 server
    ASSERT_EQ(request.ccuKernelInfos.size(), 2U);
    EXPECT_EQ(request.ccuKernelNum, std::vector<uint32_t>({2U}));
    EXPECT_EQ(request.slaveThreadNum, 1U);
    EXPECT_EQ(
        resources->kfcServerArgs,
        std::vector<uint64_t>({0x1000, 0x2000, 1, 2, 0, 0x3000, 0x1000, 0x2000, 1, 2, 1, 0x3000}));
    const auto* server0 = static_cast<const CcuKernelArgKfcServer*>(request.ccuKernelInfos[0].kernelArg);
    const auto* server1 = static_cast<const CcuKernelArgKfcServer*>(request.ccuKernelInfos[1].kernelArg);
    ASSERT_EQ(server0->tilingArgs.size(), 1U);
    ASSERT_EQ(server1->tilingArgs.size(), 1U);
    EXPECT_EQ(server0->tilingArgs[0]->role, KfcServerRole::AR_SEQUENCE_MESH);
    EXPECT_EQ(server1->tilingArgs[0]->role, KfcServerRole::AR_SEQUENCE_NHR);
}

TEST(CcuStKfcServerCalcRes, FoldOrdersMultiTilingServersByDieThenMission)
{
    SimGuard guard;
    OpParam param = MakeFoldParam();
    param.isMultiTiling = true;
    AlgResourceRequest request;
    for (size_t segment = 0; segment < 4U; ++segment) {
        request.ccuKernelInfos.push_back(MakeArSeqSegment(segment, 0x55U, IsArSeqMeshSegment(segment) ? 1U : 0U));
        request.ccuKernelNum.push_back(1U);
    }
    auto resources = MakeKfcResources();
    ASSERT_EQ(BuildKfcServer(request, resources, param), HCCL_SUCCESS);
    ASSERT_EQ(request.ccuKernelInfos.size(), 2U);
    // 键按 (dieId, mission 序号) 排序：NHR die 序号较小时 (0, 1) 排在 (1, 0) 之前，
    // 运行时 mission 序号随之与 hostMissionIndex 相反
    EXPECT_EQ(request.ccuKernelInfos[0].dieId, 0U);
    EXPECT_EQ(request.ccuKernelInfos[1].dieId, 1U);
    const auto* server0 = static_cast<const CcuKernelArgKfcServer*>(request.ccuKernelInfos[0].kernelArg);
    const auto* server1 = static_cast<const CcuKernelArgKfcServer*>(request.ccuKernelInfos[1].kernelArg);
    ASSERT_EQ(server0->tilingArgs.size(), 1U);
    ASSERT_EQ(server1->tilingArgs.size(), 1U);
    EXPECT_EQ(server0->tilingArgs[0]->role, KfcServerRole::AR_SEQUENCE_NHR);
    EXPECT_EQ(server0->tilingArgs[0]->hostMissionIndex, 1U);
    EXPECT_EQ(server1->tilingArgs[0]->role, KfcServerRole::AR_SEQUENCE_MESH);
    EXPECT_EQ(server1->tilingArgs[0]->hostMissionIndex, 0U);
}

} // namespace CcuSt
} // namespace HcclSim
