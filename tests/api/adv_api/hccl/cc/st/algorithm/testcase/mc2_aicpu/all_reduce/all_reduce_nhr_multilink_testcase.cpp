/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <gtest/gtest.h>
#include <numeric>
#include <acl/acl.h>
#include "aicpu_fixture.h"
#include "aicpu_float_convert.h"
#include "all_reduce_clos_adapter.h"
#include "all_reduce_nhr_multilink_utils.h"
#include "all_reduce_auto_selector.h"
#include "alg_meta_registry.h"
#include "coll_alg_v2_exec_registry.h"
#include "ins_temp_all_reduce_nhr_multilink.h"
#include "topo_match_all_reduce_nhr_multilink.h"
#include "sim_npu.h"
#include "sim_world.h"

namespace HcclSim {
namespace AicpuSt {
namespace {
constexpr char targetAlg[] = "AicpuAllReduceSoleNHRMultiLink";
constexpr char forcedAlg[] = "sole[nhr.multi_channel]";
constexpr uint32_t valuePeriod = 3;

AicpuStScenario MakeAllReduceScenario(uint32_t ranks, uint64_t count, HcclDataType type = HCCL_DATA_TYPE_FP32)
{
    AicpuStScenario scenario;
    scenario.topoMeta.resize(1);
    scenario.topoMeta[0].push_back(std::vector<uint32_t>(ranks));
    std::iota(scenario.topoMeta[0][0].begin(), scenario.topoMeta[0][0].end(), 0U);
    scenario.opType = HCCL_CMD_ALLREDUCE;
    scenario.dataType = type;
    scenario.count = count;
    scenario.expectedAlgName = targetAlg;
    return scenario;
}

mc2_ops_hccl::TopoInfoWithNetLayerDetails MakeClosTopo()
{
    mc2_ops_hccl::TopoInfoWithNetLayerDetails topo{};
    topo.userRank = 0;
    topo.userRankSize = 2;
    topo.topoLevelNums = 1;
    topo.level0Topo = mc2_ops_hccl::Level0Shape::CLOS;
    topo.serverNum = 1;
    return topo;
}

mc2_ops_hccl::OpParam MakeParam()
{
    mc2_ops_hccl::OpParam param{};
    param.opType = HCCL_CMD_ALLREDUCE;
    param.engine = COMM_ENGINE_AICPU_TS;
    param.DataDes.dataType = HCCL_DATA_TYPE_FP32;
    param.reduceType = HCCL_REDUCE_SUM;
    return param;
}
} // namespace

class AllReduceNHRMultiLinkTestcase : public AicpuStFixture {
protected:
    RankMemLayout BuildMemLayout(uint32_t, const AicpuStScenario& scenario) override
    {
        RankMemLayout layout;
        layout.inputBytes = scenario.count * DATATYPE_SIZE_TABLE[scenario.dataType];
        layout.outputBytes = layout.inputBytes;
        return layout;
    }
    void PrepareOpParam(OpParam& param, uint32_t, const AicpuStScenario& scenario, const RankMem& mem) override
    {
        param.DataDes.count = scenario.count;
        param.DataDes.dataType = scenario.dataType;
        param.reduceType = scenario.reduceType;
        param.inputPtr = mem.inputPtr;
        param.outputPtr = mem.outputPtr;
        param.inputSize = mem.inputBytes;
        param.outputSize = mem.outputBytes;
        param.opMode = mc2_ops_hccl::OpMode::OPBASE;
        int32_t rank = 0;
        ASSERT_EQ(aclrtGetDevice(&rank), ACL_SUCCESS);
        if (mem.inputBytes == 0) {
            return;
        }
        auto& npu = SimWorld::Global()->GetSimNpuByRankId(static_cast<uint32_t>(rank));
        auto* input = npu.GetBufferBase(BufferType::INPUT, mem.inputBytes);
        const uint32_t elemBytes = DATATYPE_SIZE_TABLE[scenario.dataType];
        // Small exact integers make SUM independent of NHR's reduction order, including FP16/BFP16.
        for (uint64_t i = 0; i < scenario.count; ++i) {
            StoreElem(input + i * elemBytes, scenario.dataType, static_cast<float>(rank + 1 + i % valuePeriod));
        }
    }
    bool IsReduceLikeOp() const override { return true; }
    std::vector<uint8_t> BuildExpectedOutput(
        uint32_t ranks, const AicpuStScenario& scenario, RankId, const std::string&) override
    {
        const uint32_t elemBytes = DATATYPE_SIZE_TABLE[scenario.dataType];
        std::vector<uint8_t> output(scenario.count * elemBytes);
        for (uint64_t i = 0; i < scenario.count; ++i) {
            float value = 0;
            if (scenario.reduceType == HCCL_REDUCE_SUM) {
                value = static_cast<float>(ranks * (ranks + 1) / 2 + ranks * (i % valuePeriod));
            } else if (scenario.reduceType == HCCL_REDUCE_MAX) {
                value = static_cast<float>(ranks + i % valuePeriod);
            } else if (scenario.reduceType == HCCL_REDUCE_MIN) {
                value = static_cast<float>(1 + i % valuePeriod);
            } else {
                ADD_FAILURE() << "unsupported golden reduce operation";
                return {};
            }
            StoreElem(output.data() + i * elemBytes, scenario.dataType, value);
        }
        return output;
    }
};

TEST_F(AllReduceNHRMultiLinkTestcase, NormalClosThreePortsUnevenFp32)
{
    AllReduceClosAdapter raw(4, 3);
    VerifyScenario(MakeAllReduceScenario(4, 2053));
    EXPECT_EQ(NhrSymmetricPeerQueries(), 0U);
}

TEST_F(AllReduceNHRMultiLinkTestcase, ForcedExternalNameSixChannelsTinyTail)
{
    AllReduceClosAdapter raw(4, 3, 2);
    auto scenario = MakeAllReduceScenario(4, 3, HCCL_DATA_TYPE_INT8);
    scenario.algConfig = forcedAlg;
    VerifyScenario(scenario);
}

TEST_F(AllReduceNHRMultiLinkTestcase, NonPowerOfTwoRanks)
{
    for (uint32_t ranks : {3U, 5U, 6U}) {
        AllReduceClosAdapter raw(ranks, 3);
        VerifyScenario(MakeAllReduceScenario(ranks, 1031, HCCL_DATA_TYPE_INT32));
    }
}

TEST_F(AllReduceNHRMultiLinkTestcase, SupportedDtypes)
{
    constexpr HcclDataType supportedTypes[] = {
        HCCL_DATA_TYPE_INT8, HCCL_DATA_TYPE_INT32, HCCL_DATA_TYPE_FP16, HCCL_DATA_TYPE_BFP16, HCCL_DATA_TYPE_FP32};
    for (auto type : supportedTypes) {
        AllReduceClosAdapter raw(4, 2);
        VerifyScenario(MakeAllReduceScenario(4, 67, type));
    }
}

TEST_F(AllReduceNHRMultiLinkTestcase, MaxAndMin)
{
    for (auto op : {HCCL_REDUCE_MAX, HCCL_REDUCE_MIN}) {
        AllReduceClosAdapter raw(4, 3);
        auto scenario = MakeAllReduceScenario(4, 29);
        scenario.reduceType = op;
        VerifyScenario(scenario);
    }
}

TEST_F(AllReduceNHRMultiLinkTestcase, SparseRawLayersZeroAndThree)
{
    AllReduceClosAdapter raw(4, 2, 1, false, true);
    VerifyScenario(MakeAllReduceScenario(4, 257));
}

TEST_F(AllReduceNHRMultiLinkTestcase, ZeroAndSingleElement)
{
    for (uint64_t count : {0ULL, 1ULL}) {
        AllReduceClosAdapter raw(4, 3);
        VerifyScenario(MakeAllReduceScenario(4, count));
    }
}

TEST_F(AllReduceNHRMultiLinkTestcase, SymmetricDayuWindowsTraversePeerLookup)
{
    AllReduceClosAdapter raw(4, 3, 2, true);
    auto scenario = MakeAllReduceScenario(4, 2053);
    scenario.algConfig = forcedAlg;
    VerifyScenario(scenario);
    EXPECT_GT(NhrSymmetricPeerQueries(), 0U);
}

TEST_F(AllReduceNHRMultiLinkTestcase, SymmetricAvailabilityChangeAndRepeatedCounts)
{
    AllReduceClosAdapter raw(4, 2, 1, true);
    VerifyScenario(MakeAllReduceScenario(4, 67));
    EXPECT_GT(NhrSymmetricPeerQueries(), 0U);
    const auto previousQueries = NhrSymmetricPeerQueries();
    // Keep both runs in OPBASE; shared ST stubs do not model OFFLOAD buffer registration.
    // IneligibleRefreshClearsStaleWindows covers the OFFLOAD refresh boundary separately.
    raw.SetSymmetricMemoryAvailable(false);
    VerifyScenario(MakeAllReduceScenario(4, 2053));
    EXPECT_EQ(NhrSymmetricPeerQueries(), previousQueries);
}

TEST_F(AllReduceNHRMultiLinkTestcase, ExistingMeshAndSoleNhrRegression)
{
    auto scenario = MakeAllReduceScenario(4, 67);
    scenario.expectedAlgName = "AicpuAllReduceSoleMeshOneShot";
    VerifyScenario(scenario);
    scenario.topoMeta[0] = {{0, 1}, {0, 1}};
    scenario.expectedAlgName = "AicpuAllReduceSoleNHR";
    VerifyScenario(scenario);
}

TEST_F(AllReduceNHRMultiLinkTestcase, UnsupportedForcedTopologyKeepsMeshFallback)
{
    auto scenario = MakeAllReduceScenario(4, 67);
    scenario.algConfig = forcedAlg;
    scenario.expectedAlgName = "AicpuAllReduceSoleMeshOneShot";
    VerifyScenario(scenario);
}

TEST(AllReduceNHRMultiLinkBoundary, RegistryAndUnsupportedParams)
{
    auto& registry = mc2_ops_hccl::CollAlgExecRegistryV2::Instance();
    auto executor = registry.GetAlgExec(HCCL_CMD_ALLREDUCE, targetAlg);
    ASSERT_NE(executor, nullptr);
    ASSERT_NE(mc2_ops_hccl::AlgMetaRegistry::Instance().Get(HCCL_CMD_ALLREDUCE, targetAlg), nullptr);
    auto topo = MakeClosTopo();
    auto param = MakeParam();
    for (auto type : {HCCL_DATA_TYPE_INT64, HCCL_DATA_TYPE_UINT64, HCCL_DATA_TYPE_FP64}) {
        param.DataDes.dataType = type;
        EXPECT_FALSE(mc2_ops_hccl::IsAllReduceNHRMultiLinkSupported(param, topo));
        mc2_ops_hccl::AlgHierarchyInfoForAllLevel hierarchy;
        mc2_ops_hccl::AlgResourceRequest request;
        EXPECT_NE(executor->CalcRes(nullptr, param, &topo, hierarchy, request), HCCL_SUCCESS);
    }
    param = MakeParam();
    param.reduceType = HCCL_REDUCE_PROD;
    EXPECT_FALSE(mc2_ops_hccl::IsAllReduceNHRMultiLinkSupported(param, topo));
    for (uint32_t levels : {0U, 4U}) {
        topo.topoLevelNums = levels;
        EXPECT_FALSE(mc2_ops_hccl::IsAllReduceNHRMultiLinkTopoSupported(topo));
    }
}

TEST(AllReduceNHRMultiLinkBoundary, ParallelPlanesAndUnchangedPairwiseAdapter)
{
    auto topo = MakeClosTopo();
    mc2_ops_hccl::PhysicalLevelInfo plane;
    plane.hasTopoInst = true;
    plane.localRanks = {0, 1};
    plane.topoType = CommTopo::COMM_TOPO_CLOS;
    plane.locType = EndpointLocType::ENDPOINT_LOC_TYPE_DEVICE;
    plane.protocols = {CommProtocol::COMM_PROTOCOL_UBC_CTP};
    plane.ref.netLayer = 0;
    plane.ref.topoInstId = 16;
    topo.physicalLevels.push_back(plane);
    plane.ref.topoInstId = 17;
    topo.physicalLevels.push_back(plane);
    mc2_ops_hccl::AlgHierarchyInfoForAllLevel hierarchy;
    mc2_ops_hccl::TopoMatchAllReduceNHRMultiLink nhr;
    ASSERT_EQ(nhr.MatchTopo(nullptr, &topo, hierarchy), HCCL_SUCCESS);
    ASSERT_EQ(hierarchy.physicalIdxForAlgoLevels.size(), 1U);
    EXPECT_EQ(hierarchy.physicalIdxForAlgoLevels[0].size(), 2U);
    mc2_ops_hccl::TopoMatchOneLevel pairwise;
    ASSERT_EQ(pairwise.MatchTopo(nullptr, &topo, hierarchy), HCCL_SUCCESS);
    EXPECT_EQ(hierarchy.physicalIdxForAlgoLevels[0].size(), 1U);
    topo.physicalLevels[1].ref.netLayer = 3;
    ASSERT_EQ(nhr.MatchTopo(nullptr, &topo, hierarchy), HCCL_SUCCESS);
    EXPECT_EQ(hierarchy.physicalIdxForAlgoLevels[0].size(), 1U);
    topo.physicalLevels.clear();
    EXPECT_NE(nhr.MatchTopo(nullptr, &topo, hierarchy), HCCL_SUCCESS);
}

TEST(AllReduceNHRMultiLinkBoundary, IneligibleRefreshClearsStaleWindows)
{
    auto param = MakeParam();
    auto topo = MakeClosTopo();
    int window = 0;
    param.supportSymmetricMemory = true;
    param.symMemChecked = true;
    param.inputSymWindow = &window;
    param.outputSymWindow = &window;
    param.inputOffset = 7;
    param.outputOffset = 11;
    param.opMode = mc2_ops_hccl::OpMode::OFFLOAD;
    ASSERT_EQ(mc2_ops_hccl::RefreshAllReduceNHRMultiLinkSymmetricMemory(param, topo), HCCL_SUCCESS);
    EXPECT_FALSE(param.supportSymmetricMemory);
    EXPECT_FALSE(param.symMemChecked);
    EXPECT_EQ(param.inputSymWindow, nullptr);
    EXPECT_EQ(param.outputSymWindow, nullptr);
    EXPECT_EQ(param.inputOffset, 0U);
    EXPECT_EQ(param.outputOffset, 0U);
}

TEST(AllReduceNHRMultiLinkBoundary, InvalidChannelsReturnError)
{
    auto param = MakeParam();
    const std::vector<std::vector<uint32_t>> ranks{{0, 1}};
    mc2_ops_hccl::InsTempAllReduceNHRMultiLink algorithm(param, 0, ranks);
    mc2_ops_hccl::TemplateDataParams data{};
    data.count = 1;
    data.sliceSize = sizeof(float);
    data.tailSize = data.sliceSize;
    mc2_ops_hccl::TemplateResource resources;
    EXPECT_NE(algorithm.KernelRun(param, data, resources), HCCL_SUCCESS);
}
} // namespace AicpuSt
} // namespace HcclSim
