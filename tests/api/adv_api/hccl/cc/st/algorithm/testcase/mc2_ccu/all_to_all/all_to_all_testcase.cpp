/*
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_all_to_all.h"

#include <vector>

using namespace HcclSim::CcuSt;

namespace {

CcuStScenario MakeScenario(const TopoMeta& topoMeta, HcclDataType dataType, uint64_t sliceSize)
{
    const uint32_t rankSize = CcuStFixture::CountRanks(topoMeta);
    CcuStScenario scenario;
    scenario.topoMeta = topoMeta;
    scenario.dataType = dataType;
    scenario.opType = HcclCMDType::HCCL_CMD_ALLTOALL;
    scenario.sizes.assign(rankSize, std::vector<uint64_t>(rankSize, sliceSize));
    return scenario;
}

// 单server内全部 phyId 携带 MESH_1D_CLOS_PHYID_MARK 时，TopoModel 按 MESH_1D_CLOS 建模
// （单方向 1D Mesh 实例 + 覆盖 server 全部 rank 的 CLOS 实例，selector 判定 meshNum==closNum）
TopoMeta MakeMesh1dClosTopo(const std::vector<uint32_t>& phyIds)
{
    ServerMeta server;
    for (auto phyId : phyIds) {
        server.push_back(phyId | MESH_1D_CLOS_PHYID_MARK);
    }
    return TopoMeta{{server}};
}

} // namespace

// ===== 大禹纯 CLOS（双 die，12 口全部参与）=====
// scenario.pureClosTopo=true 时 TopoModel 把 L0 建模为单 CLOS 实例全互联，每对 rank 在 die0 / die1 各
// 一条 UBC_CTP 链路（stub：devPhyId>=4 → die1）。selector 纯 CLOS 分支选 CcuSchedAllToAllSoleMeshMultiLink：
// 模板对 DIE0 / DIE1 各建一次链（CalcChannelRequestMesh1DOnDie），按 die 分两个 kernel（双 mission），
// 两个 kernel 按带宽比例发送不同的 payload 分片。
// 仅用 DIE1 的 CcuSchedAllToAllSoleMesh 仍保留注册，可经 algConfig 强制指定（见下方 Forced 用例）。
// 注：960（CCU_V2）与 950（CCU_V1）共用同一 kernel 与统一 CcuKfcServerKernel 入口，
// 数据面差异（Self-copy 的 GroupCopy 位布局、AIV prepare 的 goSize 口径）由 kernel 内
// GetCcuVersion() 运行时分派（v2 alg_base 统一后不再有 _a6 kernel）。本文件用例为 950(V1)；
// 960 的 MultiLink dispatch/数据面覆盖见 all_to_all_v_testcase.cpp 的 _A6 用例（A2AV 2Die
// 自拷贝走 GroupCopy，并在完成后记录 event）。

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMeshMultiLink_2Rank_PureClos_Fp16_100B)
{
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 100);
    scenario.pureClosTopo = true;
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMeshMultiLink";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMeshMultiLink_8Rank_PureClos_Fp16_64B)
{
    TopoMeta topo{{{{0, 1, 2, 3, 4, 5, 6, 7}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 64);
    scenario.pureClosTopo = true;
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMeshMultiLink";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMeshMultiLink_8Rank_PureClos_Fp32_1KB)
{
    TopoMeta topo{{{{0, 1, 2, 3, 4, 5, 6, 7}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP32, 1024);
    scenario.pureClosTopo = true;
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMeshMultiLink";
    VerifyScenario(scenario);
}

// 强制指定仅 DIE1 的 CcuSchedAllToAllSoleMesh：注册与模板保持可用（12 口全开后的回退档）
TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_8Rank_PureClos_Forced_Fp16_64B)
{
    TopoMeta topo{{{{0, 1, 2, 3, 4, 5, 6, 7}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 64);
    scenario.pureClosTopo = true;
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    scenario.algConfig = scenario.expectedAlgName; // 跳过 selector，直接指定
    VerifyScenario(scenario);
}

// ===== 多 server 纯 CLOS（topoLevelNums=2，建链层由连通性探测取 L1）=====
// 2 台 server × 4 卡：L0 每台 server 一个 CLOS 实例（跨框对端在 L0 上无路径），
// L1 单实例覆盖全部 8 rank；模板侧 GetFullMeshNetLayer 探测出建链层为 L1，再 DIE1-only 过滤。
TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_2Server_4Rank_PureClos_Fp16_64B)
{
    TopoMeta topo{{{{0, 1, 2, 3}}, {{0, 1, 2, 3}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 64);
    scenario.pureClosTopo = true;
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_2Server_4Rank_PureClos_Fp32_1KB)
{
    TopoMeta topo{{{{0, 1, 2, 3}}, {{0, 1, 2, 3}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP32, 1024);
    scenario.pureClosTopo = true;
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

// ===== 拓扑泛化（FP16, CcuSchedAllToAllSoleMesh）=====
TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_2Rank_SingleDie_Fp16_100B)
{
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 100);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_4Rank_SingleDie_Fp16_64B)
{
    TopoMeta topo{{{{0, 1, 2, 3}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 64);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_8Rank_SingleDie_Fp16_64B)
{
    TopoMeta topo{{{{0, 1, 2, 3, 4, 5, 6, 7}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 64);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

// ===== 数据类型泛化（2Rank, SingleDie, 100B/rank）=====
TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_2Rank_SingleDie_Fp32_100B)
{
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP32, 100);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_2Rank_SingleDie_Int8_100B)
{
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_INT8, 100);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_2Rank_SingleDie_Int32_100B)
{
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_INT32, 100);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_2Rank_SingleDie_Bfp16_100B)
{
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_BFP16, 100);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

// ===== 数据量泛化（2Rank, SingleDie, FP16）=====
TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_2Rank_SingleDie_Fp16_1KB)
{
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 1024);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

// ===== GroupCopy CalGoSize 分块边界 =====
// CalGoSize config: loopCount=8, memSlice=32768, loopSize=262144
// 以下用例覆盖 CalGoSize 的 m/n/p 分块边界和 GroupCopy 两个 LoopGroup 的执行路径

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_GroupCopy_Boundary_1B)
{
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 1);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_GroupCopy_Boundary_MemSliceMinus1)
{
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_INT8, 32767);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_GroupCopy_Boundary_MemSlice)
{
    // memSlice=32768: n=1, p=0, 第二个 LoopGroup 走 n!=0 && p==0 分支
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_INT8, 32768);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_GroupCopy_Boundary_MemSlicePlus1)
{
    // memSlice+1=32769: n=1, p=1, 第二个 LoopGroup 走 n!=0 && p!=0 分支
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_INT8, 32769);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_GroupCopy_Boundary_LoopSizeMinus1)
{
    // loopSize-1=262143: n=7, p=32767, 第二个 LoopGroup 两个 loop 都执行
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_INT8, 262143);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_GroupCopy_Boundary_LoopSize)
{
    // loopSize=262144: m=1, n=0, p=0, 只有第一个 LoopGroup 执行
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_INT8, 262144);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_GroupCopy_Boundary_LoopSizePlus1)
{
    // loopSize+1=262145: m=1, n=0, p=1, 两个 LoopGroup 都执行
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_INT8, 262145);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_GroupCopy_Boundary_2xLoopSize)
{
    // 2*loopSize=524288: m=2, n=0, p=0, 第一个 LoopGroup 内层迭代 3 次
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_INT8, 524288);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_GroupCopy_Boundary_2xLoopSizePlus1)
{
    // 2*loopSize+1=524289: m=2, n=0, p=1, 两个 LoopGroup 都执行
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_INT8, 524289);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_GroupCopy_Boundary_LoopSizePlusMemSlice)
{
    // loopSize+memSlice=294912: m=1, n=1, p=0, 第一个+第二个 LoopGroup 都执行
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_INT8, 294912);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_2Rank_SingleDie_Fp16_1MB)
{
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 1024 * 1024);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_2Rank_SingleDie_Fp16_10MB)
{
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 10 * 1024 * 1024);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

// ===== 边界条件 =====
TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_2Rank_SingleDie_Fp16_0B)
{
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 0);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

// ===== 强制算法配置 =====
TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_ForcedAlg_2Rank_SingleDie_Fp16_100B)
{
    TopoMeta topo{{{{0, 1}}}};
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 100);
    scenario.algConfig = "CcuSchedAllToAllSoleMesh";
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
    VerifyScenario(scenario);
}

// ===== 日志级别动态控制验证 =====
TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMesh_LogLevel_Control_2Rank_SingleDie_Fp16_100B)
{
    TopoMeta topo{{{{0, 1}}}};

    // EnableLog(0) 开 DEBUG，验证 INFO 日志能输出
    testing::internal::CaptureStdout();
    EnableLog(0);
    {
        CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 100);
        scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
        VerifyScenario(scenario);
    }
    DisableLog();
    std::string debugOutput = testing::internal::GetCapturedStdout();
    EXPECT_FALSE(debugOutput.empty());
    EXPECT_NE(debugOutput.find("INFO"), std::string::npos);

    // DisableLog() 关到 ERROR，验证 INFO 日志不输出
    testing::internal::CaptureStdout();
    DisableLog();
    {
        CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 100);
        scenario.expectedAlgName = "CcuSchedAllToAllSoleMesh";
        VerifyScenario(scenario);
    }
    std::string errorOnlyOutput = testing::internal::GetCapturedStdout();
    EXPECT_EQ(errorOnlyOutput.find("INFO"), std::string::npos);
}

// ===== MultiJetty（MESH_1D_CLOS 双实例：单方向 Mesh + CLOS）=====
// selector 语义（alltoall_auto_selector.cc SelectMesh1DClosAlgo）：
// meshNum==closNum 且 rankSize<=4 且 dataSize>512B → CcuSchedAllToAllSoleMeshConcurrent，否则 MultiJetty

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMeshMultiJetty_4Rank_Mesh1DClos_Fp16_100B)
{
    // 100B <= BIG_DATA_SIZE_LIMIT(512B)，Concurrent 让位条件不满足 → MultiJetty
    TopoMeta topo = MakeMesh1dClosTopo({0, 1, 2, 3});
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 100);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMeshMultiJetty";
    VerifyScenario(scenario);
}

TEST_F(CcuStAllToAll, CcuSchedAllToAllSoleMeshMultiJetty_8Rank_Mesh1DClos_Fp16_64B)
{
    // rankSize=8 > CONCURRENT_RANK_LIMIT(4)，Concurrent 让位条件必然不满足 → MultiJetty
    TopoMeta topo = MakeMesh1dClosTopo({0, 1, 2, 3, 4, 5, 6, 7});
    CcuStScenario scenario = MakeScenario(topo, HCCL_DATA_TYPE_FP16, 64);
    scenario.expectedAlgName = "CcuSchedAllToAllSoleMeshMultiJetty";
    VerifyScenario(scenario);
}
