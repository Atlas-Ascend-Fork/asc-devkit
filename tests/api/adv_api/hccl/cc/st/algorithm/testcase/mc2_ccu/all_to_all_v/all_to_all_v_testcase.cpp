/*
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_all_to_all_v.h"
#include "ccu_all_to_all_v_multilink_adapter.h"

#include "alg_param.h"

using namespace HcclSim::CcuSt;

namespace {

CcuStScenario MakeScenario(const TopoMeta& topoMeta, HcclDataType dataType, uint64_t baseSize)
{
    const uint32_t rankSize = CcuStFixture::CountRanks(topoMeta);
    const uint64_t typeSize = DATATYPE_SIZE_TABLE[dataType];
    CcuStScenario scenario;
    scenario.topoMeta = topoMeta;
    scenario.dataType = dataType;
    scenario.opType = HcclCMDType::HCCL_CMD_ALLTOALLV;
    scenario.expectedAlgName = "CcuSchedAllToAllVSoleMesh";
    scenario.algConfig = scenario.expectedAlgName;
    scenario.sizes.resize(rankSize, std::vector<uint64_t>(rankSize));
    for (uint32_t source = 0; source < rankSize; ++source) {
        for (uint32_t destination = 0; destination < rankSize; ++destination) {
            scenario.sizes[source][destination] =
                baseSize == 0 ? 0 : baseSize + ((source * rankSize + destination) % 3U) * typeSize;
        }
    }
    return scenario;
}

// 单server内全部 phyId 携带 MESH_1D_CLOS_PHYID_MARK 时，TopoModel 按 MESH_1D_CLOS 建模
// （单方向 1D Mesh 实例 + 覆盖 server 全部 rank 的 CLOS 实例）
TopoMeta MakeMesh1dClosTopo(const std::vector<uint32_t>& phyIds)
{
    ServerMeta server;
    for (auto phyId : phyIds) {
        server.push_back(phyId | MESH_1D_CLOS_PHYID_MARK);
    }
    return TopoMeta{{server}};
}

// MultiJetty 与 SoleMesh 共用模板与内核（CcuTempAlltoAllVMesh1D→CcuKernelAlltoAllVMesh1D，hccl 同构），
// scenario 数据构造同款，复用 SoleMesh 构造器。
const bool g_multiJettyVariantRegistered = []() {
    CcuStAllToAllV::RegisterVariant("CcuSchedAllToAllVSoleMeshMultiJetty", BuildAllToAllVMesh1DScenario);
    return true;
}();

} // namespace

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_2Rank_Fp16_100B)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 100));
}

// ===== 大禹纯 CLOS（双 die，12 口全部参与）=====
// scenario.pureClosTopo=true 时 TopoModel 把 L0 建模为单 CLOS 实例全互联，每对 rank 在 die0 / die1 各
// 一条 UBC_CTP 链路（stub：devPhyId>=4 → die1）。selector 纯 CLOS 分支选 CcuSchedAllToAllVSoleMeshMultiLink：
// 模板对 DIE0 / DIE1 各建一次链，按 die 分两个 kernel（双 mission），每个 kernel 发送不同的 payload
// 分片；per-peer 变长信息走对应 DIE 的 msgExt 表。
// 仅用 DIE1 的 CcuSchedAllToAllVSoleMesh 仍保留注册（下方三个用例按 algConfig 强制指定）。

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMeshMultiLink_2Rank_PureClos_Fp16_100B)
{
    CcuStScenario scenario = MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 100);
    scenario.pureClosTopo = true;
    scenario.expectedAlgName = "CcuSchedAllToAllVSoleMeshMultiLink";
    scenario.algConfig = "default"; // 走 selector
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMeshMultiLink_8Rank_PureClos_Fp16_64B)
{
    CcuStScenario scenario = MakeScenario(TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 64);
    scenario.pureClosTopo = true;
    scenario.expectedAlgName = "CcuSchedAllToAllVSoleMeshMultiLink";
    scenario.algConfig = "default"; // 走 selector
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMeshMultiLink_8Rank_PureClos_Fp32_1KB)
{
    CcuStScenario scenario = MakeScenario(TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP32, 1024);
    scenario.pureClosTopo = true;
    scenario.expectedAlgName = "CcuSchedAllToAllVSoleMeshMultiLink";
    scenario.algConfig = "default"; // 走 selector
    VerifyScenario(scenario);
}

// Ascend960（CCU_V2）：同一套 MultiLink 模板/selector/统一 CcuKfcServerKernel 入口，数据面走
// CcuAlltoAllVMesh1D2DieKernel（per-peer 变长信息经 msgExt 直址读取；V1/V2 的差异在 AIV prepare
// 的 goSize 位布局，本 kernel 自拷贝走 GroupCopy 并在完成后记录 event，故与 V1 同构）。
TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMeshMultiLink_8Rank_PureClos_Fp16_64B_A6)
{
    CcuStScenario scenario = MakeScenario(TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 64);
    scenario.pureClosTopo = true;
    scenario.devType = DevType::DEV_TYPE_960;
    scenario.expectedAlgName = "CcuSchedAllToAllVSoleMeshMultiLink";
    scenario.algConfig = "default"; // 走 selector
    VerifyScenario(scenario);
}

TEST(CcuStAllToAllVMultiLink, DieSplitRatioUsesElementGranularity)
{
    EXPECT_EQ(CalcA2avMultiLinkDie0SliceSize(100U, 500U, DATATYPE_SIZE_TABLE[HCCL_DATA_TYPE_FP16]), 50U);
    EXPECT_EQ(CalcA2avMultiLinkDie0SliceSize(100U, 0U, DATATYPE_SIZE_TABLE[HCCL_DATA_TYPE_FP16]), 2U);
    EXPECT_EQ(CalcA2avMultiLinkDie0SliceSize(1U, 500U, DATATYPE_SIZE_TABLE[HCCL_DATA_TYPE_FP16]), 1U);
}

// 强制指定仅 DIE1 的 CcuSchedAllToAllVSoleMesh：注册与模板保持可用（12 口全开后的回退档）
TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_8Rank_PureClos_Forced_Fp16_64B)
{
    CcuStScenario scenario = MakeScenario(TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 64);
    scenario.pureClosTopo = true;
    VerifyScenario(scenario); // MakeScenario 已按 algConfig 强制 SoleMesh
}

// ===== 多 server 纯 CLOS（topoLevelNums=2，建链层由连通性探测取 L1）=====
// 2 台 server × 4 卡：L0 每台 server 一个 CLOS 实例（跨框对端在 L0 上无路径），
// L1 单实例覆盖全部 8 rank。模板侧 GetFullMeshNetLayer 探测出建链层为 L1，
// 再按 DIE1-only 过滤，每对端各一条通道（共 7 条），避开 L0 上 there is no link 报错。
TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_2Server_4Rank_PureClos_Fp16_64B)
{
    CcuStScenario scenario = MakeScenario(TopoMeta{{{{0, 1, 2, 3}}, {{0, 1, 2, 3}}}}, HCCL_DATA_TYPE_FP16, 64);
    scenario.pureClosTopo = true;
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_2Server_4Rank_PureClos_Fp32_1KB)
{
    CcuStScenario scenario = MakeScenario(TopoMeta{{{{0, 1, 2, 3}}, {{0, 1, 2, 3}}}}, HCCL_DATA_TYPE_FP32, 1024);
    scenario.pureClosTopo = true;
    VerifyScenario(scenario);
}

// 大禹两级纯 CLOS + int8：走真实 selector，验证 int8 选路放行与字节搬运
TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_2Server_4Rank_PureClos_Int8_Selector_64B)
{
    CcuStScenario scenario = MakeScenario(TopoMeta{{{{0, 1, 2, 3}}, {{0, 1, 2, 3}}}}, HCCL_DATA_TYPE_INT8, 64);
    scenario.pureClosTopo = true;
    scenario.algConfig.clear();
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_4Rank_Fp16_64B)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1, 2, 3}}}}, HCCL_DATA_TYPE_FP16, 64));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_8Rank_Fp16_64B)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 64));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_2Rank_Fp32_100B)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP32, 100));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_2Rank_Int8_100B)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT8, 100));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_2Rank_Int32_100B)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT32, 100));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_2Rank_Bfp16_100B)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_BFP16, 100));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_2Rank_Fp16_1KB)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 1024));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_GroupCopy_Boundary_1B)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT8, 1));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_GroupCopy_Boundary_MemSliceMinus1)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT8, 32767));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_GroupCopy_Boundary_MemSlice)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT8, 32768));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_GroupCopy_Boundary_MemSlicePlus1)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT8, 32769));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_GroupCopy_Boundary_LoopSizeMinus1)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT8, 262143));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_GroupCopy_Boundary_LoopSize)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT8, 262144));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_GroupCopy_Boundary_LoopSizePlus1)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT8, 262145));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_GroupCopy_Boundary_2xLoopSize)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT8, 524288));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_GroupCopy_Boundary_2xLoopSizePlus1)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT8, 524289));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_GroupCopy_Boundary_LoopSizePlusMemSlice)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT8, 294912));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_2Rank_Fp16_1MB)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 1024 * 1024));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_2Rank_Fp16_10MB)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 10 * 1024 * 1024));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_ZeroLength)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 0));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_2Rank_Fp16_256MB)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 256ULL * 1024 * 1024));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_ForcedAlg)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 100));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMesh_LogLevel_Control)
{
    const TopoMeta topo{{{{0, 1}}}};

    testing::internal::CaptureStdout();
    EnableLog(0);
    VerifyScenario(MakeScenario(topo, HCCL_DATA_TYPE_FP16, 100));
    DisableLog();
    const std::string debugOutput = testing::internal::GetCapturedStdout();
    EXPECT_FALSE(debugOutput.empty());
    EXPECT_NE(debugOutput.find("INFO"), std::string::npos);

    testing::internal::CaptureStdout();
    DisableLog();
    VerifyScenario(MakeScenario(topo, HCCL_DATA_TYPE_FP16, 100));
    const std::string errorOnlyOutput = testing::internal::GetCapturedStdout();
    EXPECT_EQ(errorOnlyOutput.find("INFO"), std::string::npos);
}

// ===== MultiJetty（MESH_1D_CLOS 双实例：单方向 Mesh + CLOS）=====
// selector 语义（alltoallv_auto_selector.cc SelectCcuScheduleAlgo）：
// mesh==clos 且 rankSize<=4 → Concurrent（已注册，见下方并发用例），否则 MultiJetty——
// 与 alltoall 不同（无 dataSize 让位条件），4P 同组形态走 Concurrent，故 V 版 MultiJetty E2E 仅用 8P

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMeshMultiJetty_8Rank_Mesh1DClos_Fp16_64B)
{
    // rankSize=8 > CONCURRENT_RANK_LIMIT(4) → MultiJetty；sizes 为变长矩阵（V 语义）
    TopoMeta topo = MakeMesh1dClosTopo({0, 1, 2, 3, 4, 5, 6, 7});
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 64);
    scenario.expectedAlgName = "CcuSchedAllToAllVSoleMeshMultiJetty";
    // 强制被测算法：直测 TopoMatchUBX1d 双实例 hierarchy + MultiJetty 建链分支
    // （默认残留 SoleMesh 会强制必败的扁平 hierarchy 后回退 selector，间接且误导）
    scenario.algConfig = scenario.expectedAlgName;
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMeshMultiJetty_8Rank_Mesh1DClos_Fp32_1KB)
{
    TopoMeta topo = MakeMesh1dClosTopo({0, 1, 2, 3, 4, 5, 6, 7});
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP32, 1024);
    scenario.expectedAlgName = "CcuSchedAllToAllVSoleMeshMultiJetty";
    scenario.algConfig = scenario.expectedAlgName;
    VerifyScenario(scenario);
}

// ===== 并发 A2AV（MESH_1D_CLOS 双实例：mesh 优先链路 + CLOS MultiJetty 链路，双 mission）=====
// 单 server 内全部 phyId 携带 MESH_1D_CLOS_PHYID_MARK 时按 MESH_1D_CLOS 建模，
// selector 判定 meshNum==closNum 且 rankSize<=4 → CcuSchedAllToAllVSoleMeshConcurrent

namespace {

CcuStScenario MakeConcurrentScenario(const TopoMeta& topoMeta, HcclDataType dataType, uint64_t baseSize)
{
    CcuStScenario scenario = MakeScenario(topoMeta, dataType, baseSize);
    scenario.expectedAlgName = "CcuSchedAllToAllVSoleMeshConcurrent";
    scenario.algConfig = scenario.expectedAlgName;
    // mesh/clos 双链路：mission0 mesh 优先建链、mission1 CLOS-only 建链同时产出通道
    scenario.meshClosDualLink = true;
    return scenario;
}

} // namespace

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMeshConcurrent_4Rank_Mesh1DClos_Fp16_100B)
{
    VerifyScenario(MakeConcurrentScenario(MakeMesh1dClosTopo({0, 1, 2, 3}), HCCL_DATA_TYPE_FP16, 100));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMeshConcurrent_4Rank_Mesh1DClos_Fp32_1KB)
{
    VerifyScenario(MakeConcurrentScenario(MakeMesh1dClosTopo({0, 1, 2, 3}), HCCL_DATA_TYPE_FP32, 1024));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMeshConcurrent_2Rank_Mesh1DClos_Bfp16_64B)
{
    VerifyScenario(MakeConcurrentScenario(MakeMesh1dClosTopo({0, 1}), HCCL_DATA_TYPE_BFP16, 64));
}

TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMeshConcurrent_4Rank_Mesh1DClos_Int32_128B)
{
    VerifyScenario(MakeConcurrentScenario(MakeMesh1dClosTopo({0, 1, 2, 3}), HCCL_DATA_TYPE_INT32, 128));
}

// 零长度：全部对端 sendSize=0，双 mission 各自空转（尾块为 0，仅 EventRecord）
TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMeshConcurrent_4Rank_Mesh1DClos_Fp16_ZeroLength)
{
    VerifyScenario(MakeConcurrentScenario(MakeMesh1dClosTopo({0, 1, 2, 3}), HCCL_DATA_TYPE_FP16, 0));
}

// selector 自动选算（非 forced）：mesh 实例数==clos 实例数且 4P → Concurrent
TEST_F(CcuStAllToAllV, CcuSchedAllToAllVSoleMeshConcurrent_4Rank_Mesh1DClos_Selector_Fp16_100B)
{
    CcuStScenario scenario = MakeConcurrentScenario(MakeMesh1dClosTopo({0, 1, 2, 3}), HCCL_DATA_TYPE_FP16, 100);
    scenario.algConfig.clear();
    VerifyScenario(scenario);
}
