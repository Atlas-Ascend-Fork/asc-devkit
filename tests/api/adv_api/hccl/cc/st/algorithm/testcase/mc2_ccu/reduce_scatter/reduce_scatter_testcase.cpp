/*
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_reduce_scatter.h"

#include "alg_param.h"
#include "sim_communicator.h"
#include "sim_world.h"

using namespace HcclSim::CcuSt;

namespace {

// count 为 per-rank 元素数（slice大小 = count * typeSize），与KFC路径 commParam->count 口径一致
CcuStScenario MakeScenario(
    const TopoMeta& topoMeta, HcclDataType dataType, uint64_t count, HcclReduceOp reduceType = HCCL_REDUCE_SUM)
{
    const uint32_t rankSize = CcuStFixture::CountRanks(topoMeta);
    const uint64_t typeSize = DATATYPE_SIZE_TABLE[dataType];
    const uint64_t sliceSize = count * typeSize;
    CcuStScenario scenario;
    scenario.topoMeta = topoMeta;
    scenario.dataType = dataType;
    scenario.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    scenario.expectedAlgName = "CcuSchedReduceScatterSoleMesh";
    scenario.algConfig = scenario.expectedAlgName;
    scenario.count = count;
    scenario.reduceType = reduceType;
    scenario.sizes.assign(rankSize, std::vector<uint64_t>(rankSize, sliceSize));
    return scenario;
}

} // namespace

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh_2Rank_Fp16_50Elem)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 50));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh_4Rank_Fp16_32Elem)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1, 2, 3}}}}, HCCL_DATA_TYPE_FP16, 32));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh_8Rank_Fp16_32Elem)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 32));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh_2Rank_Fp32_25Elem)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP32, 25));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh_2Rank_Bfp16_50Elem)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_BFP16, 50));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh_2Rank_Int32_25Elem)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT32, 25));
}

// slice=4096B=MemSlice：goSize 走 n=1,p=0 分支（LoopGroup1 单整块）
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh_GoSize_MemSlice)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 2048));
}

// slice=4098B=MemSlice+2：goSize 走 n=0,p!=0 分支（仅 residual）
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh_GoSize_MemSlicePlus2B)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 2049));
}

// slice=65536B=LoopSize(16*4096)：goSize 走 m=1,n=0,p=0 分支（LoopGroup0 整循环）
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh_GoSize_LoopSize)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 32768));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh_ZeroLength)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 0));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh_2Rank_Fp32_Max)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP32, 25, HCCL_REDUCE_MAX));
}

// slice=40MB > chunkSize(2rank,32MB)：chunk 循环走 1 个满 chunk + 8MB 尾 chunk
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh_2Rank_Fp16_MultiChunk)
{
    VerifyScenario(MakeScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 20ULL * 1024 * 1024));
}

// ============================================================================
// CcuSchedReduceScatterSequenceMeshNHR（两级 Mesh+NHR 双 mission，forced-only）
// ============================================================================

namespace {

CcuStScenario MakeSequenceScenario(
    const TopoMeta& topoMeta, HcclDataType dataType, uint64_t count, HcclReduceOp reduceType = HCCL_REDUCE_SUM)
{
    const uint32_t rankSize = CcuStFixture::CountRanks(topoMeta);
    const uint64_t typeSize = DATATYPE_SIZE_TABLE[dataType];
    const uint64_t sliceSize = count * typeSize;
    CcuStScenario scenario;
    scenario.topoMeta = topoMeta;
    scenario.dataType = dataType;
    scenario.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    scenario.expectedAlgName = "CcuSchedReduceScatterSequenceMeshNHR";
    scenario.algConfig = scenario.expectedAlgName; // ST 裸名走 PrepareCaseSpecifiedAlg 旧路径（含'['会被拒）
    scenario.count = count;
    scenario.reduceType = reduceType;
    scenario.sizes.assign(rankSize, std::vector<uint64_t>(rankSize, sliceSize));
    // 框间同位组跨 server，NHR 通道计算需要 CLOS 型链路（ubxTopo 建模，MultiLink ST 同款）
    scenario.ubxTopo = true;
    return scenario;
}

// 多 chunk：强制小 chunk（64B）切 100B slice 为 full+tail 两段，覆盖 chunk 循环与 transit 逐段写出
CcuStScenario MakeSequenceMultiChunkScenario(
    const TopoMeta& topoMeta, HcclDataType dataType, uint64_t count, HcclReduceOp reduceType = HCCL_REDUCE_SUM)
{
    CcuStScenario scenario = MakeSequenceScenario(topoMeta, dataType, count, reduceType);
    scenario.chunkBytes = 64U;
    return scenario;
}

} // namespace

// 两级 2server×2P：L0=2、L1=2，框内 mesh 直连 + 框间同位 NHR
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSequenceMeshNHR_2Server2RankPer_Fp16_50Elem)
{
    VerifyScenario(MakeSequenceScenario(TopoMeta{{{{0, 1}}, {{2, 3}}}}, HCCL_DATA_TYPE_FP16, 50));
}

// 两级 2server×4P：L0=4、L1=2
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSequenceMeshNHR_2Server4RankPer_Fp16_32Elem)
{
    VerifyScenario(MakeSequenceScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 32));
}

// 多 chunk：128B 强制 chunk 切 400B slice（3 full + 16B tail），锁定 chunk 循环与 transit 逐段写出
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSequenceMeshNHR_2Server2RankPer_Fp16_200Elem_MultiChunk)
{
    VerifyScenario(MakeSequenceMultiChunkScenario(TopoMeta{{{{0, 1}}, {{2, 3}}}}, HCCL_DATA_TYPE_FP16, 200));
}

// 输入带步长：strideCount=64 元素（128B）大于 count=50 元素（100B），块 q 偏移 q×128B、块间 28B 间隔
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSequenceMeshNHR_2Server2RankPer_Fp16_50Elem_StridedInput)
{
    CcuStScenario scenario = MakeSequenceScenario(TopoMeta{{{{0, 1}}, {{2, 3}}}}, HCCL_DATA_TYPE_FP16, 50);
    scenario.strideCount = 64U;
    VerifyScenario(scenario);
}
// selector 自动选算用例不在 ST 层：sequence 场景依赖 ubxTopo 建模（level0=CLOS），而 selector
// 的 meshmesh 槽位在 MESH_1D 分支——sim 建模与分支条件错位；真板 level0=MESH_1D 无此问题。
// 自动选算覆盖落在差分层（test_pattern_differential 的 SequenceMeshNhrSlotSelection）。

// FP32 + Max
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSequenceMeshNHR_2Server2RankPer_Fp32_25Elem_Max)
{
    VerifyScenario(MakeSequenceScenario(TopoMeta{{{{0, 1}}, {{2, 3}}}}, HCCL_DATA_TYPE_FP32, 25, HCCL_REDUCE_MAX));
}

// ============================================================================
// CcuSchedReduceScatterSoleNHRMultiLink（KFC NHR MultiJetty，portNum=1）
// ============================================================================

namespace {

CcuStScenario MakeNhrMultiLinkScenario(
    const TopoMeta& topoMeta, HcclDataType dataType, uint64_t count, HcclReduceOp reduceType = HCCL_REDUCE_SUM)
{
    const uint32_t rankSize = CcuStFixture::CountRanks(topoMeta);
    const uint64_t typeSize = DATATYPE_SIZE_TABLE[dataType];
    const uint64_t sliceSize = count * typeSize;
    CcuStScenario scenario;
    scenario.topoMeta = topoMeta;
    scenario.dataType = dataType;
    scenario.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    scenario.expectedAlgName = "CcuSchedReduceScatterSoleNHRMultiLink";
    scenario.algConfig = scenario.expectedAlgName;
    scenario.count = count;
    scenario.reduceType = reduceType;
    scenario.sizes.assign(rankSize, std::vector<uint64_t>(rankSize, sliceSize));
    scenario.ubxTopo = true; // NHR MultiJetty 通道计算需要 CLOS 型 L0 实例
    return scenario;
}

} // namespace

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_2Rank_Fp16_50Elem)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 50));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_4Rank_Fp16_32Elem)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1, 2, 3}}}}, HCCL_DATA_TYPE_FP16, 32));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_8Rank_Fp16_32Elem)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 32));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_2Rank_Fp32_25Elem)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP32, 25));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_2Rank_Bfp16_50Elem)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_BFP16, 50));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_2Rank_Int32_25Elem)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_INT32, 25));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_2Rank_Fp16_512Elem)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 512));
}

// 大尺寸：NHR 无 chunk 循环，单 turn 全量搬运（WriteReduce 直接远端规约）
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_8Rank_Fp16_512KElem)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 512 * 1024));
}

// 收尾 GroupCopy 的 goSize 三分支逐个过（(8,32K) 口径）：MemSlice / MemSlice+2B / LoopSize
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_2Rank_Fp16_GoSize_MemSlice)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 16384));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_2Rank_Fp16_GoSize_MemSlicePlus2B)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 16385));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_2Rank_Fp16_GoSize_LoopSize)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 131072));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_ZeroLength)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 0));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_2Rank_Fp32_Max)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP32, 25, HCCL_REDUCE_MAX));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHRMultiLink_2Rank_Fp16_Min)
{
    VerifyScenario(MakeNhrMultiLinkScenario(TopoMeta{{{{0, 1}}}}, HCCL_DATA_TYPE_FP16, 50, HCCL_REDUCE_MIN));
}

// ============================================================================
// CcuSchedReduceScatterSoleNHR（两级拓扑 L1 NHR 中继，forced-only，双 die 自适应）
// ============================================================================

namespace {

CcuStScenario MakeSoleNhr2DieScenario(
    const TopoMeta& topoMeta, HcclDataType dataType, uint64_t count, HcclReduceOp reduceType = HCCL_REDUCE_SUM)
{
    const uint32_t rankSize = CcuStFixture::CountRanks(topoMeta);
    const uint64_t typeSize = DATATYPE_SIZE_TABLE[dataType];
    const uint64_t sliceSize = count * typeSize;
    CcuStScenario scenario;
    scenario.topoMeta = topoMeta;
    scenario.dataType = dataType;
    scenario.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    scenario.expectedAlgName = "CcuSchedReduceScatterSoleNHR";
    scenario.algConfig = scenario.expectedAlgName;
    scenario.count = count;
    scenario.reduceType = reduceType;
    scenario.sizes.assign(rankSize, std::vector<uint64_t>(rankSize, sliceSize));
    return scenario;
}

} // namespace

// 单 die 两级拓扑（2 server × 4 卡，L0=server 内 mesh，L1=跨 server NHR 中继）：
// 每 rank 对端仅 1 条 L1 链路 → dieNum=1 → 单 mission
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHR_2Server8Rank_Fp16_50Elem)
{
    VerifyScenario(MakeSoleNhr2DieScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 50));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHR_2Server8Rank_Int32_25Elem)
{
    VerifyScenario(MakeSoleNhr2DieScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_INT32, 25));
}

// goSize 三分支逐个过（(8,32K) 口径）：MemSlice / MemSlice+2B / LoopSize
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHR_2Server8Rank_GoSize_MemSlice)
{
    VerifyScenario(MakeSoleNhr2DieScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 16384));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHR_2Server8Rank_GoSize_MemSlicePlus2B)
{
    VerifyScenario(MakeSoleNhr2DieScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 16385));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHR_2Server8Rank_GoSize_LoopSize)
{
    VerifyScenario(MakeSoleNhr2DieScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 131072));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHR_2Server8Rank_ZeroLength)
{
    VerifyScenario(MakeSoleNhr2DieScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 0));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHR_2Server8Rank_Fp32_Max)
{
    VerifyScenario(
        MakeSoleNhr2DieScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP32, 25, HCCL_REDUCE_MAX));
}

// 大数据触发 die 切分（> rankSize*4 元素 → die0/die1 对半）：
// 每 rank 对端仅 1 条链路时 dieNum 仍为 1（die1 参数不被消费），数据切分路径由 AIV prepare 公式覆盖
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHR_2Server8Rank_Fp16_512KElem)
{
    VerifyScenario(
        MakeSoleNhr2DieScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 512 * 1024));
}

// —— 双 die（L1 双链路 → dieNum=2 → 双 mission）：die1 数据为 0（链路待接期）空转，
// 验证双 mission 调度/channelsPerDie 分组/axisId 机制的正确性 ——
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHR_2DieLink_2Server8Rank_Fp16_50Elem)
{
    CcuStScenario scenario =
        MakeSoleNhr2DieScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 50);
    scenario.twoDieLink = true;
    VerifyScenario(scenario);
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHR_2DieLink_2Server8Rank_GoSize_LoopSize)
{
    CcuStScenario scenario =
        MakeSoleNhr2DieScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 131072);
    scenario.twoDieLink = true;
    VerifyScenario(scenario);
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleNHR_2DieLink_2Server8Rank_Fp32_Max)
{
    CcuStScenario scenario =
        MakeSoleNhr2DieScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP32, 25, HCCL_REDUCE_MAX);
    scenario.twoDieLink = true;
    VerifyScenario(scenario);
}

// ============================================================================
// 默认 selector（algConfig 为空，走 selector 而非 forced；注册期无 count → 小数据口径）
// ============================================================================

namespace {

CcuStScenario MakeSelectorScenario(
    const TopoMeta& topoMeta, HcclDataType dataType, uint64_t count, HcclReduceOp reduceType = HCCL_REDUCE_SUM)
{
    const uint32_t rankSize = CcuStFixture::CountRanks(topoMeta);
    const uint64_t typeSize = DATATYPE_SIZE_TABLE[dataType];
    const uint64_t sliceSize = count * typeSize;
    CcuStScenario scenario;
    scenario.topoMeta = topoMeta;
    scenario.dataType = dataType;
    scenario.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    scenario.expectedAlgName = "CcuSchedReduceScatterSoleMesh";
    scenario.count = count;
    scenario.reduceType = reduceType;
    scenario.sizes.assign(rankSize, std::vector<uint64_t>(rankSize, sliceSize));
    return scenario;
}

} // namespace

// 单层单 die mesh：selector 选 SoleMesh
TEST_F(CcuStReduceScatter, Selector_1LevelMesh_8Rank_Fp16)
{
    VerifyScenario(MakeSelectorScenario(TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 32));
}

// 两级 2server×4P（GCD=4 → Level1Nhr=false，level0 双 mesh 实例）：总数据量 <512K 走多实例小数据分支，
// 与 hccl 对齐选 SoleMesh（跨 server 对端链路由通道请求按 rank 图解析）
TEST_F(CcuStReduceScatter, Selector_2LevelMesh_2Server8Rank_Fp16)
{
    VerifyScenario(MakeSelectorScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 50));
}

// ============================================================================
// CcuSchedReduceScatterSoleMesh2Die（KFC Mesh1D 2Die，成员划分双 mission）
// ============================================================================

namespace {

CcuStScenario MakeSoleMesh2DieScenario(
    const TopoMeta& topoMeta, HcclDataType dataType, uint64_t count, HcclReduceOp reduceType = HCCL_REDUCE_SUM)
{
    const uint32_t rankSize = CcuStFixture::CountRanks(topoMeta);
    const uint64_t typeSize = DATATYPE_SIZE_TABLE[dataType];
    const uint64_t sliceSize = count * typeSize;
    CcuStScenario scenario;
    scenario.topoMeta = topoMeta;
    scenario.dataType = dataType;
    scenario.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
    scenario.expectedAlgName = "CcuSchedReduceScatterSoleMesh2Die";
    scenario.algConfig = scenario.expectedAlgName;
    scenario.count = count;
    scenario.reduceType = reduceType;
    scenario.sizes.assign(rankSize, std::vector<uint64_t>(rankSize, sliceSize));
    scenario.twoDieLink = true; // L1 双 die 链路：跨 server 对端各两条（die0/die1）
    return scenario;
}

} // namespace

// 两级 2框16卡（selector 2*8p 门形态）：总量 4MB 恰落 [4M,16M] 下沿；rank0-7 中段槽成员（8）
// 在 clos 组、rank8-15 在 mesh 组——双侧职责翻转全覆盖
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh2Die_2Frame16Rank_Fp16_256KB)
{
    VerifyScenario(MakeSoleMesh2DieScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 128U * 1024U));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh2Die_2Frame16Rank_Fp16_512KB)
{
    VerifyScenario(MakeSoleMesh2DieScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 256U * 1024U));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh2Die_2Frame16Rank_Fp32_Max)
{
    VerifyScenario(MakeSoleMesh2DieScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP32, 64U * 1024U,
        HCCL_REDUCE_MAX));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh2Die_2Frame16Rank_Int32_Min)
{
    VerifyScenario(MakeSoleMesh2DieScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_INT32, 64U * 1024U,
        HCCL_REDUCE_MIN));
}

// 非对称中段槽归属组网（2框8卡）：mid-slot rank（4）为 server1 首卡，rank4 自身 mesh 组含该成员
// （自身分量零拷贝不占槽）、rank5-7 的 mesh 组以组员身份含该成员——中段槽写侧按组归属翻转
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh2Die_2Frame8Rank_Fp16_32KB)
{
    VerifyScenario(
        MakeSoleMesh2DieScenario(TopoMeta{{{{0, 1, 2, 3}}, {{0, 1, 2, 3}}}}, HCCL_DATA_TYPE_FP16, 16U * 1024U));
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh2Die_2Frame8Rank_Fp32_Sum)
{
    VerifyScenario(
        MakeSoleMesh2DieScenario(TopoMeta{{{{0, 1, 2, 3}}, {{0, 1, 2, 3}}}}, HCCL_DATA_TYPE_FP32, 8U * 1024U));
}

// 带间距输入布局（strideCount > count，元素口径）：钉 AIV prepare 段偏移修复
// （currentRankSliceInputOffset = sliceStride × rankId，原 sliceSize × rankId 在带间距下取错分片）。
// 每 rank 段 8 元素 + gap 4 元素（FP16 即 16B 段 + 8B 间距），gap 填 0x5a 垃圾——
// 偏移错即读到 gap 垃圾，gold 对拍出红；紧凑布局（strideCount=0）测不出该 bug。
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh2Die_2Frame16Rank_Fp16_StrideLayout_Recv8Stride12)
{
    CcuStScenario scenario = MakeSoleMesh2DieScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 8U);
    scenario.strideCount = 12U;
    VerifyScenario(scenario);
}

// 单级 TWO_DIE_REGULAR（8 卡单 server，每对端单链，本卡两 die 链路数 3/4）：模板走 PartitionByTwoDieRegular，
// 中段槽 rank4 恒在上半区组，下半区 rank 由 mesh 组合并、上半区 rank 由 mesh 组中转——职责相对桶序翻转
TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh2Die_1Level8Rank_Fp16_32KB)
{
    CcuStScenario scenario =
        MakeSoleMesh2DieScenario(TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 16U * 1024U);
    scenario.twoDieLink = false; // 单级无跨框链路，不启用 L1 双 die
    scenario.twoDieRegularL0Link = true;
    VerifyScenario(scenario);
}

TEST_F(CcuStReduceScatter, CcuSchedReduceScatterSoleMesh2Die_1Level8Rank_Fp32_Max)
{
    CcuStScenario scenario = MakeSoleMesh2DieScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP32, 8U * 1024U, HCCL_REDUCE_MAX);
    scenario.twoDieLink = false;
    scenario.twoDieRegularL0Link = true;
    VerifyScenario(scenario);
}

// ============================================================================
// 外部名 sole[mesh] 强制定名 true-path（SRS2 §19.1 #1 留档）：COND_PEER_ONLY 与模板
// 资源期守卫同口径（TP2 且 CalcChannelRequestMesh1D 恰建 1 条对端通道）→ PeerOnly。
// 走生产强制路径 TryForcedAlgAndPrepareEngine（解析→真 topo→候选定名→模板守卫 CalcRes），
// 定名即断言面；kernel 执行行为由 peer_only_local_copy_testcase 单独覆盖
// （本目标尚无 PeerOnly 的场景捕获适配器）。
// ============================================================================

namespace {

HcclResult ResolveForcedSoleMeshOn950(const TopoMeta& topoMeta, bool& accepted, std::string& algName)
{
    HcclSim::SimWorld::Global()->Init(topoMeta, DevType::DEV_TYPE_950);
    HcclComm comm = nullptr;
    HcclResult ret = HcclSim::Sim_HcclCommInitClusterInfo(topoMeta, 0U, &comm);
    if (ret == HCCL_SUCCESS) {
        EXPECT_EQ(aclrtSetDevice(0), ACL_SUCCESS); // topo 初始化经 hrtGetDeviceType 读当前设备（同 fixture）
        const Mc2CcTilingInner tiling =
            CcuStFixture::BuildTiling(HcclCMDType::HCCL_CMD_REDUCE_SCATTER, HCCL_DATA_TYPE_FP16, "sole[mesh]");
        mc2_ops_hccl::OpParam opParam{};
        opParam.opType = HcclCMDType::HCCL_CMD_REDUCE_SCATTER;
        opParam.DataDes.dataType = HCCL_DATA_TYPE_FP16;
        opParam.DataDes.count = 50U;
        opParam.reduceType = HCCL_REDUCE_SUM;
        opParam.engine = CommEngine::COMM_ENGINE_CCU;
        opParam.opExecuteConfig = mc2_ops_hccl::OpExecuteConfig::CCU_SCHED;
        opParam.commOpExpansionMode = HCCL_OP_EXPANSION_CCU_SCHED;
        auto topoInfo = std::make_unique<mc2_ops_hccl::TopoInfoWithNetLayerDetails>();
        ret = TryForcedAlgAndPrepareEngine(comm, &tiling, opParam, algName, topoInfo, accepted);
        delete static_cast<HcclSim::SimCommunicator*>(comm);
    }
    HcclSim::SimWorld::Global()->Deinit();
    return ret;
}

} // namespace

TEST_F(CcuStReduceScatter, ForcedExternalSoleMeshTP2ResolvesPeerOnly)
{
    // TP2 单 server（950 MESH_1D）：L0 0↔1 恰 1 条 UBC_CTP → 同口径命中 → PeerOnly
    bool accepted = false;
    std::string algName;
    ASSERT_EQ(ResolveForcedSoleMeshOn950(TopoMeta{{{{0, 1}}}}, accepted, algName), HCCL_SUCCESS);
    EXPECT_TRUE(accepted);
    EXPECT_EQ(algName, "CcuSchedReduceScatterSoleMeshPeerOnly");
}

TEST_F(CcuStReduceScatter, ForcedExternalSoleMeshTP2CrossServerResolvesPeerOnly)
{
    // D2 跨层窗口：同 pod 跨 server（2 server × 1 rank）→ L0 无链、L1 恰 1 条 UBC_CTP，
    // 建链逐层+协议过滤后仍恰 1 通道 → PeerOnly；旧量纲（layer[0] raw 链数==1）
    // 在此漏检 → 静默回落裸名 CcuSchedReduceScatterSoleMesh
    bool accepted = false;
    std::string algName;
    ASSERT_EQ(ResolveForcedSoleMeshOn950(TopoMeta{{{{0}}, {{1}}}}, accepted, algName), HCCL_SUCCESS);
    EXPECT_TRUE(accepted);
    EXPECT_EQ(algName, "CcuSchedReduceScatterSoleMeshPeerOnly");
}
