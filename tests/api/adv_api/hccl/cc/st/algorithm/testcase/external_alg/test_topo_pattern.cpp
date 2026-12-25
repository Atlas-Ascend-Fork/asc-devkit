/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <cstdint>
#include <string>
#include <vector>

#include "alg_param.h"
#include "all_reduce_alg_patterns.h"
#include "all_to_all_v_alg_patterns.h"
#include "gtest/gtest.h"
#include "reduce_scatter_alg_patterns.h"
#include "topo_pattern.h"

using namespace mc2_ops_hccl;

namespace {
// 差分/单测复用的最小两层拓扑：MESH_1D 层 0 八实例 + 层 1 单实例
TopoInfoWithNetLayerDetails MakeTwoLevelMeshTopo(u32 rankSize)
{
    TopoInfoWithNetLayerDetails topo{};
    topo.topoLevelNums = 2;
    topo.level0Topo = Level0Shape::MESH_1D;
    topo.userRankSize = rankSize;
    topo.netLayerDetails.localNetInsSizeOfLayer = {8, 1};
    return topo;
}
} // namespace

TEST(TopoPatternTest, TriAndRangeBasics)
{
    auto topo = MakeTwoLevelMeshTopo(8);
    TopoPattern p{};
    p.level = {2, 2};
    p.level0 = Level0Shape::MESH_1D;
    p.level0Nhr = Tri::No;
    p.rankSize = {2, 8};
    EXPECT_TRUE(MatchOne(p, topo, 0, 0));
    p.level0Nhr = Tri::Yes;
    EXPECT_FALSE(MatchOne(p, topo, 0, 0));
}

TEST(TopoPatternTest, InstNumConstraintFourStates)
{
    auto topo = MakeTwoLevelMeshTopo(8); // localNetInsSizeOfLayer = {8, 1}
    TopoPattern p{};
    p.level0Inst = {0, InstCmp::GT, 1};
    EXPECT_TRUE(MatchOne(p, topo, 0, 0));
    p.level0Inst = {0, InstCmp::EQ, 1};
    EXPECT_FALSE(MatchOne(p, topo, 0, 0));
    p.level0Inst = {1, InstCmp::EQ, 1};
    EXPECT_TRUE(MatchOne(p, topo, 0, 0));
    p.level0Inst = {3, InstCmp::GT, 0}; // layer 越界
    EXPECT_FALSE(MatchOne(p, topo, 0, 0));
    p.level0Inst = {};
    EXPECT_TRUE(MatchOne(p, topo, 0, 0));
    topo.netLayerDetails.localNetInsSizeOfLayer.clear(); // 空向量：受约束不命中
    p.level0Inst = {0, InstCmp::NE, 1};
    EXPECT_FALSE(MatchOne(p, topo, 0, 0));
}

TEST(TopoPatternTest, FormulaClauseExactBoundary)
{
    auto topo = MakeTwoLevelMeshTopo(8); // r=8，r·1MB = 8388608
    TopoPattern p{};
    p.rankSize = {1, UINT32_MAX};
    p.lenClauses = {{LenMetric::PER_RANK, LenCmp::LT, LenScale::RANK, 1024ULL * 1024}};
    EXPECT_TRUE(MatchOne(p, topo, 8388607, 8388607));
    EXPECT_FALSE(MatchOne(p, topo, 8388608, 8388608));
    EXPECT_TRUE(MatchOne(p, topo, 0, 0)); // 哨兵 (0,0) 跳过长度子句
}

TEST(TopoPatternTest, RankSqAndElementAndSaturation)
{
    auto topo = MakeTwoLevelMeshTopo(8); // r²·512KB = 64·512KB = 32MB
    TopoPattern p{};
    p.rankSize = {1, UINT32_MAX};
    p.lenClauses = {{LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, 512ULL * 1024}};
    EXPECT_TRUE(MatchOne(p, topo, 32ULL * 1024 * 1024, 32ULL * 1024 * 1024));
    EXPECT_FALSE(MatchOne(p, topo, 32ULL * 1024 * 1024 + 1, 32ULL * 1024 * 1024 + 1));

    TopoPattern e{};
    e.lenClauses = {{LenMetric::ELEMENT, LenCmp::GT, LenScale::NONE, 512}};
    EXPECT_FALSE(MatchOne(e, topo, 800, 800, HcclDataType::HCCL_DATA_TYPE_FP16)); // 800B/2B=400 元素 ≤512 → 不命中
    EXPECT_FALSE(
        MatchOne(e, topo, 1025, 1025, HcclDataType::HCCL_DATA_TYPE_FP16)); // 1025B/2B=512（整型除法截断）→ 不命中
    EXPECT_TRUE(MatchOne(e, topo, 1027, 1027, HcclDataType::HCCL_DATA_TYPE_FP16)); // 1027B/2B=513 > 512 → 命中

    TopoPattern t{};
    t.lenClauses = {{LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, 100}};
    EXPECT_TRUE(MatchOne(t, topo, UINT64_MAX / 2, UINT64_MAX / 2)); // 饱和：不 UB、不崩溃
}

TEST(TopoPatternTest, MatchCheckedRejectsOnCheckFailure)
{
    TopoInfoWithNetLayerDetails topo{}; // 空拓扑：Check* 返回失败
    topo.level0Topo = Level0Shape::MESH_1D_CLOS;
    TopoPattern p{};
    p.meshEqClos = Tri::Yes;
    EXPECT_FALSE(MatchOne(p, topo, 0, 0)); // MatchChecked 对 status!=SUCCESS 直接否决
}

TEST(TopoPatternTest, FrameNumConstraintWithValidInstSizeList)
{
    auto topo = MakeTwoLevelMeshTopo(8);              // topoLevelNums=2、userRankSize=8
    topo.netLayerDetails.instSizeListOfLayer = {{8}}; // 层0单实例8卡：GCD=8 → frameNum=8/8=1（8卡一框）
    TopoPattern p{};
    p.frameNum = {1, 1};
    EXPECT_TRUE(MatchOne(p, topo, 0, 0));
    p.frameNum = {2, UINT32_MAX};
    EXPECT_FALSE(MatchOne(p, topo, 0, 0));
}

TEST(TopoPatternTest, FrameNumConstraintRejectsOnEmptyInstSizeList)
{
    auto topo = MakeTwoLevelMeshTopo(8); // topoLevelNums>1 且 instSizeListOfLayer 外层为空
    TopoPattern p{};
    p.frameNum = {1, 1};
    EXPECT_FALSE(MatchOne(p, topo, 0, 0)); // 无法计算 frameNum：保守否决，不崩溃
}

// D17 端点法：探针方向 = LT/LE 看 lenMin、GT/GE 看 lenMax——窗与子句解集（半区间）相交
// 即命中；窗内极值在端点（单调 metric 前提，见 topo_pattern.h 契约），探针构造性命中
// 宽窗 × 条件掏空档：r=32 时 GT r²·4MB(=4GB) ∧ LE 4GB 合取矛盾——传播法须判空，
// 端点法在此假阳性（逐条判交各自成立，无公共解）。回归自 GitCode 检视（ChunkTwoShot r>=3 档）
TEST(TopoPatternTest, MatchOneWideWindowEmptyConjunction)
{
    TopoInfoWithNetLayerDetails topo{};
    topo.userRankSize = 32U;
    topo.topoLevelNums = 1U; // 拓扑面放行（level={1,1}），逼长度面执行
    topo.level0Topo = Level0Shape::MESH_1D;
    constexpr uint64_t k1G = 1024ULL * 1024 * 1024;
    TopoPattern p = TopoPattern()
                        .SetLevel({1, 1})
                        .SetLevel0(Level0Shape::MESH_1D)
                        .SetRankSize({3, kMaxU32})
                        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
                        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k4MB})
                        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4GB});
    EXPECT_FALSE(MatchOne(p, topo, 1U, 8ULL * k1G));       // 宽窗 [1,8GB]：合取空，不命中
    EXPECT_FALSE(MatchOne(p, topo, k4GB, k4GB));           // 单值 4GB（GT 不含）
    EXPECT_FALSE(MatchOne(p, topo, k4GB + 1U, k4GB + 1U)); // 单值 4GB+1（LE 不含）
    // 对照：r=31 时 r²·4MB≈3.8GB < 4GB，合取非空——宽窗与单点一致命中
    TopoInfoWithNetLayerDetails topo31 = topo;
    topo31.userRankSize = 31U;
    EXPECT_TRUE(MatchOne(p, topo31, 1U, 8ULL * k1G));
    EXPECT_TRUE(MatchOne(p, topo31, 3900ULL * 1024 * 1024, 3900ULL * 1024 * 1024));
    EXPECT_FALSE(MatchOne(p, topo31, 3ULL * k1G, 3ULL * k1G)); // < 3.8GB 不命中
}

// 混合 metric 子句的宽窗传播：PER_RANK 下界 ∧ TOTAL 上界 ∧ ELEMENT 下界同时收窄
TEST(TopoPatternTest, MatchOneMixedMetricWideWindow)
{
    TopoInfoWithNetLayerDetails topo{};
    topo.userRankSize = 8U; // TOTAL 阈值 = len×8
    topo.topoLevelNums = 1U;
    topo.level0Topo = Level0Shape::MESH_1D;
    TopoPattern p = TopoPattern()
                        .SetLevel({1, 1})
                        .SetLevel0(Level0Shape::MESH_1D)
                        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, 64}) // len > 64B
                        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, 1024}) // len×8 ≤ 1024 → len ≤ 128
                        .AddLenClause({LenMetric::ELEMENT, LenCmp::GE, LenScale::NONE, 10}); // len/4 ≥ 10 → len ≥ 40
    // 公共解 [65,128]（∩ [40,∞)=[65,128]）；ELEMENT 除数取 FP32 字节宽 4
    EXPECT_TRUE(MatchOne(p, topo, 1U, 4096U, HcclDataType::HCCL_DATA_TYPE_FP32));  // 宽窗覆盖 [65,128]
    EXPECT_TRUE(MatchOne(p, topo, 100U, 100U, HcclDataType::HCCL_DATA_TYPE_FP32)); // 单点 100 ∈ [65,128]
    EXPECT_TRUE(MatchOne(p, topo, 65U, 65U, HcclDataType::HCCL_DATA_TYPE_FP32)); // 公共解下界含（GT 严格 >64）
    EXPECT_FALSE(MatchOne(p, topo, 64U, 64U, HcclDataType::HCCL_DATA_TYPE_FP32));   // 64 不过 GT 64
    EXPECT_FALSE(MatchOne(p, topo, 129U, 129U, HcclDataType::HCCL_DATA_TYPE_FP32)); // 129×8=1032 > 1024 不过 TOTAL
    EXPECT_FALSE(MatchOne(p, topo, 1U, 39U, HcclDataType::HCCL_DATA_TYPE_FP32));    // 全窗 < 公共解下界
}

TEST(TopoPatternTest, MatchOneWindowEndpointDirection)
{
    auto topo = MakeTwoLevelMeshTopo(8); // r=8，既有夹具
    TopoPattern p1 =
        TopoPattern().SetRankSize({0, kMaxU32}).AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k16MB});
    EXPECT_TRUE(MatchOne(p1, topo, 0, 32 * k1MB)); // lenMin=0 < 16MB：窗与解集相交
    TopoPattern p2 =
        TopoPattern().SetRankSize({0, kMaxU32}).AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k16MB});
    EXPECT_TRUE(MatchOne(p2, topo, 0, 32 * k1MB));          // lenMax=32MB > 16MB：窗与解集相交
    EXPECT_FALSE(MatchOne(p1, topo, 24 * k1MB, 32 * k1MB)); // lenMin=24MB 不小于 16MB
    EXPECT_FALSE(MatchOne(p2, topo, 0, 8 * k1MB));          // lenMax=8MB 不大于 16MB
}

// [x,x] 单值窗逐位等于点匹配语义：双子句（GT k4MB + LT r·1MB=8MB）在边界点两侧扫描
TEST(TopoPatternTest, MatchOneSingleValueEqualsPointSemantics)
{
    auto topo = MakeTwoLevelMeshTopo(8); // r=8 → LT RANK k1MB 阈值 = 8MB
    TopoPattern p = TopoPattern()
                        .SetRankSize({0, kMaxU32})
                        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
                        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::RANK, k1MB}); // < 8MB（r=8）
    for (uint64_t x : {k4MB, k4MB + 1, k8MB - 1, k8MB, k8MB + 1, k4MB - 1}) {
        EXPECT_EQ(MatchOne(p, topo, x, x), (x > k4MB && x < k8MB));
    }
}

// 哨兵 (0,0)：外部名定名（恒传 (0,0)）与查询不校验长度共用，长度面整体跳过
TEST(TopoPatternTest, MatchOneSentinelSkipsLen)
{
    auto topo = MakeTwoLevelMeshTopo(8);
    TopoPattern p =
        TopoPattern().SetRankSize({0, kMaxU32}).AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB});
    EXPECT_TRUE(MatchOne(p, topo, 0, 0)); // 哨兵：跳过长度子句（点语义 0 > 4MB 本应不命中）
}

// D17：病态合取（解集交为空）被校验器拒绝；合法 pattern 给出幸存窗
TEST(TopoPatternTest, ValidatePatternRejectsEmptyDomain)
{
    auto topo = MakeTwoLevelMeshTopo(8); // 沿用本文件既有夹具（r=8），下同
    // 合法：len > 4MB 且 < 16MB
    TopoPattern ok = TopoPattern()
                         .SetRankSize({0, kMaxU32})
                         .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
                         .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k16MB});
    uint64_t lo = 0;
    uint64_t hi = UINT64_MAX;
    EXPECT_TRUE(ValidatePattern(ok, topo, lo, hi));
    EXPECT_EQ(lo, k4MB + 1);  // 幸存窗下端
    EXPECT_EQ(hi, k16MB - 1); // 幸存窗上端
    // 病态：> 16MB 且 < 4MB
    TopoPattern bad = TopoPattern()
                          .SetRankSize({0, kMaxU32})
                          .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k16MB})
                          .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k4MB});
    EXPECT_FALSE(ValidatePattern(bad, topo, lo, hi));
}

// 40 万穷举（12 格 × 边界值域）：NarrowByClause 逐格反解与"小域逐点真值"对照（python 已验
// 401,280 组零分叉的 C++ 版；C++ 侧 scale 另作独立轴，实际跑 3×36 格）。r 域按 userRankSize
// 的 u32 字宽取 1<<16 与 0xFFFFFFFF（r²=2^32 / SatMul(r,r) 饱和），承接原设 1<<32/1<<40 的
// 饱和压测意图；真值侧阈值按 scale 同步饱和换算，与 MatchLenClause 同源
TEST(TopoPatternTest, NarrowByClauseExhaustiveAgainstGroundTruth)
{
    const uint64_t MAXv = UINT64_MAX;
    const uint32_t rs[] = {0, 1, 2, 3, 5, 8, 1U << 16, 0xFFFFFFFFu};
    const uint64_t ts[] = {0, 1, 2, 3, 7, 8, 15, 16, 1ull << 32, MAXv - 1, MAXv};
    const uint64_t ds[] = {1, 2, 3, 7, 16};
    std::vector<uint64_t> lens;
    for (uint64_t x = 0; x < 70; x++) {
        lens.push_back(x);
    }
    const uint64_t kBigLens[] = {1ull << 32, 1ull << 40, 1ull << 63, (1ull << 63) + 1, MAXv - 1, MAXv};
    for (const uint64_t x : kBigLens) {
        lens.push_back(x);
    }
    // 非负饱和参考：与产品 SatMul 同式（先判后乘）——直接 (a*b <= MAX) 判别对 uint64 恒真，
    // 退化为回绕乘，对照就不是同一道题
    const auto satMulRef = [](uint64_t a, uint64_t b) { return (a == 0U || b <= MAXv / a) ? a * b : MAXv; };
    for (int mi = 0; mi <= 2; mi++) {
        for (int ci = 0; ci <= 3; ci++) {
            for (int si = 0; si <= 2; si++) {
                for (const uint32_t r : rs) {
                    for (const uint64_t t0 : ts) {
                        for (const uint64_t d : ds) {
                            auto topo = MakeTwoLevelMeshTopo(r); // userRankSize=r（既有夹具）
                            const LenMetric metric = static_cast<LenMetric>(mi);
                            const LenCmp cmp = static_cast<LenCmp>(ci);
                            const LenScale scale = static_cast<LenScale>(si);
                            // 真值构造：先算 threshold（bound 经 scale 饱和换算）再比值；
                            // LenClause 里 bound 传 t0
                            uint64_t threshold = t0;
                            if (scale == LenScale::RANK) {
                                threshold = satMulRef(t0, r);
                            } else if (scale == LenScale::RANK_SQ) {
                                threshold = satMulRef(t0, satMulRef(r, r));
                            }
                            for (const uint64_t x : lens) {
                                const LenClause c{metric, cmp, scale, t0}; // C++14：成员按声明序
                                uint64_t value = 0;
                                if (metric == LenMetric::PER_RANK) {
                                    value = x;
                                } else if (metric == LenMetric::TOTAL) {
                                    value = satMulRef(x, r);
                                } else {
                                    if (d == 0) {
                                        continue; // d 恒非 0，防御
                                    }
                                    value = x / d;
                                }
                                const bool truth = (cmp == LenCmp::LT) ? (value < threshold) :
                                                   (cmp == LenCmp::LE) ? (value <= threshold) :
                                                   (cmp == LenCmp::GT) ? (value > threshold) :
                                                                         (value >= threshold);
                                uint64_t lo = x;
                                uint64_t hi = x; // 单值窗 [x,x]
                                EXPECT_EQ(NarrowByClause(c, lo, hi, topo, static_cast<uint32_t>(d)), truth)
                                    << "m=" << mi << " c=" << ci << " s=" << si << " r=" << r << " t=" << t0
                                    << " d=" << d << " x=" << x;
                            }
                        }
                    }
                }
            }
        }
    }
}

// ===== dtype/op 位集掩码（spec D20）=====
TEST(TopoPatternMask, DefaultMaskZeroMeansAny)
{
    TopoPattern p{};
    EXPECT_EQ(p.dtypeMask, 0ULL);
    EXPECT_EQ(p.opMask, 0ULL);
}

TEST(TopoPatternMask, ConstantsCoverExpectedBits)
{
    EXPECT_EQ(
        kDtypeMask64Bit, kDtypeBit(HcclDataType::HCCL_DATA_TYPE_INT64) |
                             kDtypeBit(HcclDataType::HCCL_DATA_TYPE_UINT64) |
                             kDtypeBit(HcclDataType::HCCL_DATA_TYPE_FP64));
    EXPECT_NE(kDtypeMaskAll & kDtypeBit(HcclDataType::HCCL_DATA_TYPE_FP16), 0ULL);
    // 闭世界（spec §16.2）：All = 全实际枚举位，64bit 组计入；剔除语义由 Except 掩码承载
    EXPECT_NE(kDtypeMaskAll & kDtypeBit(HcclDataType::HCCL_DATA_TYPE_INT64), 0ULL);
    EXPECT_EQ(kDtypeMaskExcept64Bit & kDtypeBit(HcclDataType::HCCL_DATA_TYPE_INT64), 0ULL);
    EXPECT_EQ(kDtypeMaskAll, kDtypeMask64Bit | (kDtypeMaskAll & ~kDtypeMask64Bit));
    EXPECT_EQ(kDtypeMaskExcept64Bit, kDtypeMaskAll & ~kDtypeMask64Bit);
    EXPECT_EQ(kDtypeMaskExceptInt8, kDtypeMaskAll & ~kDtypeBit(HcclDataType::HCCL_DATA_TYPE_INT8));
    EXPECT_EQ(
        kOpMaskAll, kOpBit(HcclReduceOp::HCCL_REDUCE_SUM) | kOpBit(HcclReduceOp::HCCL_REDUCE_PROD) |
                        kOpBit(HcclReduceOp::HCCL_REDUCE_MAX) | kOpBit(HcclReduceOp::HCCL_REDUCE_MIN));
    EXPECT_EQ(kOpMaskExceptProd, kOpMaskAll & ~kOpBit(HcclReduceOp::HCCL_REDUCE_PROD));
    // 位计数硬锚定：All 恰为 18 dtype 位 / 4 op 位（新枚举漏补这里即失败）
    EXPECT_EQ(__builtin_popcountll(kDtypeMaskAll), 18ULL);
    EXPECT_EQ(__builtin_popcountll(kOpMaskAll), 4ULL);
}

// 掩码成员测试合取接入 MatchOne（spec D20/D21）：0 = 任意；非 0 = 枚举位须在集合内
TEST(TopoPatternMask, MatchOneMaskMembership)
{
    TopoInfoWithNetLayerDetails topo{};
    topo.topoLevelNums = 1U;
    topo.level0Topo = Level0Shape::MESH_1D;
    TopoPattern p = TopoPattern().SetLevel({1, 1}).SetLevel0(Level0Shape::MESH_1D);
    const uint64_t len = 16 * 1024 * 1024;

    // 0 = 任意：普通与特殊组合都命中
    EXPECT_TRUE(MatchOne(p, topo, len, len, HcclDataType::HCCL_DATA_TYPE_FP16, HcclReduceOp::HCCL_REDUCE_SUM));
    EXPECT_TRUE(MatchOne(p, topo, len, len, HcclDataType::HCCL_DATA_TYPE_INT64, HcclReduceOp::HCCL_REDUCE_PROD));

    // dtypeMask = 64bit 类：FP64 命中、FP16 不命中
    TopoPattern p64 = p;
    p64.SetDtypeMask(kDtypeMask64Bit);
    EXPECT_TRUE(MatchOne(p64, topo, len, len, HcclDataType::HCCL_DATA_TYPE_FP64, HcclReduceOp::HCCL_REDUCE_SUM));
    EXPECT_FALSE(MatchOne(p64, topo, len, len, HcclDataType::HCCL_DATA_TYPE_FP16, HcclReduceOp::HCCL_REDUCE_SUM));

    // opMask = PROD：PROD 命中、SUM 不命中
    TopoPattern pProd = p;
    pProd.SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD));
    EXPECT_TRUE(MatchOne(pProd, topo, len, len, HcclDataType::HCCL_DATA_TYPE_FP16, HcclReduceOp::HCCL_REDUCE_PROD));
    EXPECT_FALSE(MatchOne(pProd, topo, len, len, HcclDataType::HCCL_DATA_TYPE_FP16, HcclReduceOp::HCCL_REDUCE_SUM));

    // 两掩码合取：仅普通组合命中
    TopoPattern pNormal = p;
    pNormal.SetDtypeMask(kDtypeMaskExcept64Bit).SetOpMask(kOpMaskExceptProd);
    EXPECT_TRUE(MatchOne(pNormal, topo, len, len, HcclDataType::HCCL_DATA_TYPE_FP16, HcclReduceOp::HCCL_REDUCE_SUM));
    EXPECT_FALSE(MatchOne(pNormal, topo, len, len, HcclDataType::HCCL_DATA_TYPE_FP64, HcclReduceOp::HCCL_REDUCE_SUM));
    EXPECT_FALSE(MatchOne(pNormal, topo, len, len, HcclDataType::HCCL_DATA_TYPE_FP16, HcclReduceOp::HCCL_REDUCE_PROD));

    // 非法枚举值安全拒绝（运行期移位守卫，锚定合法值上界而非 RESERVED；守卫先于 dtypeSize 派生）
    EXPECT_FALSE(MatchOne(
        p, topo, len, len, static_cast<HcclDataType>(HcclDataType::HCCL_DATA_TYPE_RESERVED),
        HcclReduceOp::HCCL_REDUCE_SUM));
    // dtype 非法枚举 fail-closed（[19,63] fail-open 侧 + [64,254] UB 窗口侧 + 枚举空洞）
    EXPECT_FALSE(
        MatchOne(p, topo, len, len, static_cast<HcclDataType>(100), HcclReduceOp::HCCL_REDUCE_SUM)); // UB 窗口 [64,254]
    EXPECT_FALSE(MatchOne(
        p, topo, len, len, static_cast<HcclDataType>(25), HcclReduceOp::HCCL_REDUCE_SUM)); // [19,63] fail-open 侧
    EXPECT_FALSE(MatchOne(
        p, topo, len, len, static_cast<HcclDataType>(13),
        HcclReduceOp::HCCL_REDUCE_SUM)); // 枚举空洞（INT128 与 HIF8 之间）
    // 非归约 RESERVED 已由调用层归一，此处非法 op 必为归约垃圾值
    EXPECT_FALSE(MatchOne(
        p, topo, len, len, HcclDataType::HCCL_DATA_TYPE_FP16,
        static_cast<HcclReduceOp>(HcclReduceOp::HCCL_REDUCE_RESERVED)));
    EXPECT_FALSE(MatchOne(
        pProd, topo, len, len, HcclDataType::HCCL_DATA_TYPE_FP16,
        static_cast<HcclReduceOp>(HcclReduceOp::HCCL_REDUCE_RESERVED)));

    // MatchAnyPattern 透传（条目间 OR 承载析取）
    const TopoPattern arr[] = {p64, pProd};
    EXPECT_TRUE(
        MatchAnyPattern(arr, 2U, topo, len, len, HcclDataType::HCCL_DATA_TYPE_FP16, HcclReduceOp::HCCL_REDUCE_PROD));
    EXPECT_FALSE(
        MatchAnyPattern(arr, 2U, topo, len, len, HcclDataType::HCCL_DATA_TYPE_INT32, HcclReduceOp::HCCL_REDUCE_MAX));
}

// ===== 拆条配对不变量（spec D20 掩码拆条，AR/RS 族）=====
// 拆出的 64bit 支/PROD 支是"同拓扑同长度复制 + 单 setter"关系：兄弟支拓扑面漂移（人工改一支
// 漏改另一支）差分矩阵只能靠向量恰好路过才暴露，本测试静态全量可检。结构约定：头支
// （dtypeMask=kDtypeMask64Bit 且 opMask=0）紧随孪生支（dtypeMask=0 且 opMask=PROD 位），
// 两支除两个掩码字段外全字段相等；对数与 PATTERN_NUM static_assert 同源计数钉死
// （另钉"无散落单支"——头支/孪生支配对错位即红）。
namespace {
bool SameNonMaskFace(const TopoPattern& a, const TopoPattern& b)
{
    if (a.level.min != b.level.min || a.level.max != b.level.max) {
        return false;
    }
    if (a.level0.any != b.level0.any || (!a.level0.any && a.level0.value != b.level0.value)) {
        return false;
    }
    if (a.meshType.any != b.meshType.any || (!a.meshType.any && a.meshType.value != b.meshType.value)) {
        return false;
    }
    const Tri aTri[] = {a.level0Nhr,          a.level1Nhr,           a.twoDieFullMesh,     a.level0PcieMix,
                        a.level0BigClosRange, a.topLevelUboe,        a.level2UbRtp,        a.level0Symmetric,
                        a.level1Symmetric,    a.meshEqClos,          a.closMultipleOfMesh, a.meshFullConnect,
                        a.twoLevelNet,        a.level0SingleClosInst};
    const Tri bTri[] = {b.level0Nhr,          b.level1Nhr,           b.twoDieFullMesh,     b.level0PcieMix,
                        b.level0BigClosRange, b.topLevelUboe,        b.level2UbRtp,        b.level0Symmetric,
                        b.level1Symmetric,    b.meshEqClos,          b.closMultipleOfMesh, b.meshFullConnect,
                        b.twoLevelNet,        b.level0SingleClosInst};
    for (size_t k = 0; k < sizeof(aTri) / sizeof(aTri[0]); ++k) {
        if (aTri[k] != bTri[k]) {
            return false;
        }
    }
    if (a.level0Inst.layer != b.level0Inst.layer || a.level0Inst.cmp != b.level0Inst.cmp ||
        a.level0Inst.bound != b.level0Inst.bound) {
        return false;
    }
    if (a.deviceNumPerModule.min != b.deviceNumPerModule.min || a.deviceNumPerModule.max != b.deviceNumPerModule.max) {
        return false;
    }
    if (a.rankSize.min != b.rankSize.min || a.rankSize.max != b.rankSize.max) {
        return false;
    }
    if (a.frameNum.min != b.frameNum.min || a.frameNum.max != b.frameNum.max) {
        return false;
    }
    if (a.lenClauses.size() != b.lenClauses.size()) {
        return false;
    }
    for (size_t k = 0; k < a.lenClauses.size(); ++k) {
        if (a.lenClauses[k].metric != b.lenClauses[k].metric || a.lenClauses[k].cmp != b.lenClauses[k].cmp ||
            a.lenClauses[k].scale != b.lenClauses[k].scale || a.lenClauses[k].bound != b.lenClauses[k].bound) {
            return false;
        }
    }
    return true;
}

bool IsSplitHead(const TopoPattern& p) { return p.dtypeMask == kDtypeMask64Bit && p.opMask == 0ULL; }

bool IsSplitTwin(const TopoPattern& p)
{
    return p.dtypeMask == 0ULL && p.opMask == kOpBit(HcclReduceOp::HCCL_REDUCE_PROD);
}

void ExpectSplitPairs(const TopoPattern* pats, size_t count, size_t expectedPairs, const char* what)
{
    size_t heads = 0;
    size_t twins = 0;
    for (size_t i = 0; i < count; ++i) {
        if (IsSplitHead(pats[i])) {
            ++heads;
            ASSERT_LT(i + 1U, count) << what << " 头支 entry[" << i << "] 缺孪生支";
            EXPECT_TRUE(IsSplitTwin(pats[i + 1])) << what << " entry[" << i + 1 << "] 须为 PROD 孪生支";
            EXPECT_TRUE(SameNonMaskFace(pats[i], pats[i + 1]))
                << what << " 配对 entry[" << i << "]/entry[" << i + 1 << "] 拓扑/长度面漂移";
        } else if (IsSplitTwin(pats[i])) {
            ++twins;
            EXPECT_GT(i, 0U) << what << " 孪生支 entry[" << i << "] 前无头支";
            if (i > 0U) {
                EXPECT_TRUE(IsSplitHead(pats[i - 1])) << what << " entry[" << i - 1 << "] 须为 64bit 头支";
            }
        }
    }
    EXPECT_EQ(heads, expectedPairs) << what << " 头支计数漂移";
    EXPECT_EQ(twins, expectedPairs) << what << " 孪生支计数漂移（无散落单支）";
}
} // namespace

TEST(TopoPatternMask, ArSplitPairBranchesShareTopoFace)
{
    ExpectSplitPairs(
        kAicpuAllReduceSoleMeshTwoShotPatterns, sizeof(kAicpuAllReduceSoleMeshTwoShotPatterns) / sizeof(TopoPattern),
        4U, "kAicpuAllReduceSoleMeshTwoShotPatterns");
    ExpectSplitPairs(
        kAicpuAllReduceSoleNHRAicpuReducePatterns,
        sizeof(kAicpuAllReduceSoleNHRAicpuReducePatterns) / sizeof(TopoPattern), 5U,
        "kAicpuAllReduceSoleNHRAicpuReducePatterns");
    // OneShot 的 r==2 两层网条目单点化拆支（普通 LT 8MB + 64bit/PROD LE 8MB 拆对）：1 对
    ExpectSplitPairs(
        kAicpuAllReduceSoleMeshOneShotPatterns, sizeof(kAicpuAllReduceSoleMeshOneShotPatterns) / sizeof(TopoPattern),
        1U, "kAicpuAllReduceSoleMeshOneShotPatterns");
}

// RS 族同款（spec D23 R1/R3）：Mesh1D special 段 5 对 + AicpuReduceNHR 4 对
TEST(TopoPatternMask, RsSplitPairBranchesShareTopoFace)
{
    ExpectSplitPairs(
        kAicpuReduceScatterSoleMeshPatterns, sizeof(kAicpuReduceScatterSoleMeshPatterns) / sizeof(TopoPattern), 5U,
        "kAicpuReduceScatterSoleMeshPatterns");
    ExpectSplitPairs(
        kAicpuReduceScatterSoleNHRAicpuReducePatterns,
        sizeof(kAicpuReduceScatterSoleNHRAicpuReducePatterns) / sizeof(TopoPattern), 4U,
        "kAicpuReduceScatterSoleNHRAicpuReducePatterns");
}

// ===== 裸名/特化互补面级不变量（Task 12，Task 10 审查建议）=====
// 两对同外部键（"sole[nhr]"）的裸名/特化注册行：裸名全条目 Except64Bit+ExceptProd、特化
// 行 64bit/PROD 拆支，按 (dtype,op) 互补——"每 (dtype,op) 恰一行（注册行）命中"（两数组头
// 注释的既约命题，name 级：特化行 64bit 支与 PROD 支在 (64bit,PROD) 同时命中属同名拆支
// 去重，非破坏）。本测试把该命题从"矩阵向量恰好路过才暴露"升级为面级机械钉：对每个裸名
// 条目合成其拓扑面的代表 topo（含 len 子句幸存窗内一点），遍历 18 个合法 dtype（kDtypeMaskAll
// 位集——bit 13 空洞与 RESERVED 不入扫，位计数锚见 ConstantsCoverExpectedBits）× 4 op，
// 断言恰预期一侧命中：普通组合（非 64bit 且非 PROD）→ 裸名行且仅裸名行；特殊组合（64bit
// 或 PROD）→ 特化行且仅特化行（selector 的 isSpecial 分流镜像，all_reduce :88 / reduce_
// scatter :441/:574 先于普通支）。
namespace {
// 合法 dtype 全枚举（kDtypeMaskAll 的 18 位）
const HcclDataType kAllValidDtypes[] = {
    HCCL_DATA_TYPE_INT8,    HCCL_DATA_TYPE_INT16,  HCCL_DATA_TYPE_INT32,   HCCL_DATA_TYPE_INT64,
    HCCL_DATA_TYPE_FP16,    HCCL_DATA_TYPE_FP32,   HCCL_DATA_TYPE_UINT64,  HCCL_DATA_TYPE_UINT8,
    HCCL_DATA_TYPE_UINT16,  HCCL_DATA_TYPE_UINT32, HCCL_DATA_TYPE_FP64,    HCCL_DATA_TYPE_BFP16,
    HCCL_DATA_TYPE_INT128,  HCCL_DATA_TYPE_HIF8,   HCCL_DATA_TYPE_FP8E4M3, HCCL_DATA_TYPE_FP8E5M2,
    HCCL_DATA_TYPE_FP8E8M0, HCCL_DATA_TYPE_MXFP8,
};
const HcclReduceOp kAllValidOps[] = {
    HCCL_REDUCE_SUM,
    HCCL_REDUCE_PROD,
    HCCL_REDUCE_MAX,
    HCCL_REDUCE_MIN,
};

bool Is64BitDtype(HcclDataType dt) { return (kDtypeBit(dt) & kDtypeMask64Bit) != 0ULL; }

// 失败消息枚举名（Task 12 审查 Minor）：裸 int 改打枚举名，覆盖 kAllValidDtypes/kAllValidOps 全集
const char* DtypeName(HcclDataType dt)
{
    switch (dt) {
        case HCCL_DATA_TYPE_INT8:
            return "INT8";
        case HCCL_DATA_TYPE_INT16:
            return "INT16";
        case HCCL_DATA_TYPE_INT32:
            return "INT32";
        case HCCL_DATA_TYPE_INT64:
            return "INT64";
        case HCCL_DATA_TYPE_FP16:
            return "FP16";
        case HCCL_DATA_TYPE_FP32:
            return "FP32";
        case HCCL_DATA_TYPE_UINT64:
            return "UINT64";
        case HCCL_DATA_TYPE_UINT8:
            return "UINT8";
        case HCCL_DATA_TYPE_UINT16:
            return "UINT16";
        case HCCL_DATA_TYPE_UINT32:
            return "UINT32";
        case HCCL_DATA_TYPE_FP64:
            return "FP64";
        case HCCL_DATA_TYPE_BFP16:
            return "BFP16";
        case HCCL_DATA_TYPE_INT128:
            return "INT128";
        case HCCL_DATA_TYPE_HIF8:
            return "HIF8";
        case HCCL_DATA_TYPE_FP8E4M3:
            return "FP8E4M3";
        case HCCL_DATA_TYPE_FP8E5M2:
            return "FP8E5M2";
        case HCCL_DATA_TYPE_FP8E8M0:
            return "FP8E8M0";
        case HCCL_DATA_TYPE_MXFP8:
            return "MXFP8";
        default:
            return "UNKNOWN_DTYPE";
    }
}

const char* OpName(HcclReduceOp op)
{
    switch (op) {
        case HCCL_REDUCE_SUM:
            return "SUM";
        case HCCL_REDUCE_PROD:
            return "PROD";
        case HCCL_REDUCE_MAX:
            return "MAX";
        case HCCL_REDUCE_MIN:
            return "MIN";
        default:
            return "UNKNOWN_OP";
    }
}

// U32Range 内取代表值：8 优先（与镜面"8 卡"惯例一致），不可行取 min
u32 PickInRange(const U32Range& range)
{
    if (range.min <= 8U && range.max >= 8U) {
        return 8U;
    }
    return range.min;
}

// 从裸名条目的约束面反解代表 topo + len 单点：逐字段按约束取值（Any 取缺省 false/不填，
// Check* 依赖的 topoInstDetailsOfLayer 仅在条目约束 meshEq/closMultiple/fullConnect 时填充）；
// len 子句经 ValidatePattern 幸存窗取点（lo>0 取 lo，否则取 hi；无子句取 k1MB）。合成失败
// （说明条目约束与代表取值矛盾）返回 false 由调用方报错定位条目下标。
bool SynthesizeRepresentativePoint(const TopoPattern& p, TopoInfoWithNetLayerDetails& topo, uint64_t& len)
{
    topo = TopoInfoWithNetLayerDetails{};
    topo.topoLevelNums = (p.level.min > 0U) ? p.level.min : 1U;
    if (!p.level0.any) {
        topo.level0Topo = p.level0.value;
    }
    topo.Level0Nhr = (p.level0Nhr == Tri::Yes);
    topo.Level1Nhr = (p.level1Nhr == Tri::Yes);
    topo.topLevelUboe = (p.topLevelUboe == Tri::Yes);
    topo.level0Symmetric = (p.level0Symmetric == Tri::Yes);
    topo.level1Symmetric = (p.level1Symmetric == Tri::Yes);
    topo.level0PcieMix = (p.level0PcieMix == Tri::Yes);
    topo.deviceNumPerModule = PickInRange(p.deviceNumPerModule);
    topo.userRankSize = PickInRange(p.rankSize);

    // 实例数子句：EQ 取 bound，NE/GT 取 bound+1（本两对数组只出现 EQ 1 / NE 1 / GT 1）
    u32 inst = 8U;
    if (p.level0Inst.cmp != InstCmp::ANY) {
        inst = (p.level0Inst.cmp == InstCmp::EQ) ? p.level0Inst.bound : p.level0Inst.bound + 1U;
    }
    topo.netLayerDetails.localNetInsSizeOfLayer = {inst};

    // meshEq/closMultiple/fullConnect 三态合成：meshEq → mesh==clos；closMultiple=Yes →
    // mesh=2/clos=4（>1、整除、不等）；双 No → mesh=3/clos=8；fullConnect 与 local 卡数联动
    const bool needInstDetails =
        p.meshEqClos != Tri::Any || p.closMultipleOfMesh != Tri::Any || p.meshFullConnect != Tri::Any;
    if (needInstDetails) {
        u32 mesh = 3U;
        u32 clos = 8U;
        if (p.meshEqClos == Tri::Yes) {
            mesh = 4U;
            clos = 4U;
        } else if (p.closMultipleOfMesh == Tri::Yes) {
            mesh = 2U;
            clos = 4U;
        }
        if (p.meshFullConnect == Tri::Yes) {
            mesh = inst; // mesh 数含 local 卡数 → 全互联
        }
        topo.topoInstDetailsOfLayer.resize(1U);
        topo.topoInstDetailsOfLayer[0].rankNumForTopoType[COMM_TOPO_1DMESH] = {mesh};
        topo.topoInstDetailsOfLayer[0].rankNumForTopoType[COMM_TOPO_CLOS] = {clos};
    }

    uint64_t lo = 0;
    uint64_t hi = 0;
    if (!ValidatePattern(p, topo, lo, hi, HCCL_DATA_TYPE_FP32)) {
        return false;
    }
    len = p.lenClauses.empty() ? k1MB : (lo > 0U ? lo : hi);
    return len > 0U;
}

// 互补断言主体：bare/special 两数组在裸名条目 i 的代表点上按 (dtype,op) 分侧
void ExpectComplementaryAt(
    const TopoPattern* bare, size_t bareCount, const TopoPattern* special, size_t specialCount, size_t entryIdx,
    const TopoInfoWithNetLayerDetails& topo, uint64_t len, const char* what)
{
    for (const HcclDataType dt : kAllValidDtypes) {
        for (const HcclReduceOp op : kAllValidOps) {
            const bool expectBare = !Is64BitDtype(dt) && op != HcclReduceOp::HCCL_REDUCE_PROD;
            const bool bareHit = MatchAnyPattern(bare, bareCount, topo, len, len, dt, op);
            const bool specialHit = MatchAnyPattern(special, specialCount, topo, len, len, dt, op);
            EXPECT_EQ(bareHit, expectBare) << what << " entry[" << entryIdx << "] (dtype=" << DtypeName(dt)
                                           << ", op=" << OpName(op) << ") 裸名行命中须为 " << expectBare;
            EXPECT_EQ(specialHit, !expectBare) << what << " entry[" << entryIdx << "] (dtype=" << DtypeName(dt)
                                               << ", op=" << OpName(op) << ") 特化行命中须为 " << !expectBare;
        }
    }
}

void ExpectMaskComplementarity(
    const TopoPattern* bare, size_t bareCount, const TopoPattern* special, size_t specialCount, const char* what)
{
    for (size_t i = 0; i < bareCount; ++i) {
        TopoInfoWithNetLayerDetails topo;
        uint64_t len = 0;
        ASSERT_TRUE(SynthesizeRepresentativePoint(bare[i], topo, len))
            << what << " entry[" << i << "] 代表拓扑/len 合成失败（约束矛盾或幸存窗为空）";
        ExpectComplementaryAt(bare, bareCount, special, specialCount, i, topo, len, what);
    }
}
} // namespace

TEST(TopoPatternMask, MaskComplementarity)
{
    ExpectMaskComplementarity(
        kAicpuAllReduceSoleNHRPatterns, sizeof(kAicpuAllReduceSoleNHRPatterns) / sizeof(TopoPattern),
        kAicpuAllReduceSoleNHRAicpuReducePatterns,
        sizeof(kAicpuAllReduceSoleNHRAicpuReducePatterns) / sizeof(TopoPattern), "AR SoleNHR/AicpuReduce");
    ExpectMaskComplementarity(
        kAicpuReduceScatterSoleNHRPatterns, sizeof(kAicpuReduceScatterSoleNHRPatterns) / sizeof(TopoPattern),
        kAicpuReduceScatterSoleNHRAicpuReducePatterns,
        sizeof(kAicpuReduceScatterSoleNHRAicpuReducePatterns) / sizeof(TopoPattern), "RS NHR/AicpuReduce");
}

// #4 良性共域（spec §16 排除项）：A2A 的 sole[mesh]（无长度子句）与
// sole[mesh.single_channel]（TOTAL ≤ 150MB）在 ≤150MB 段共域且执行等价——
// 本 feature 不治理，掩码全 0 保持。断言两者 pattern 的 dtypeMask/opMask 均为 0（未误标）。
TEST(TopoPatternMask, A2aEquivalentOverlapNotDisturbed)
{
    for (const TopoPattern& p : kAicpuAllToAllSoleMeshPatterns) {
        EXPECT_EQ(p.dtypeMask, 0ULL);
        EXPECT_EQ(p.opMask, 0ULL);
    }
    for (const TopoPattern& p : kAicpuAllToAllSoleMeshSingleChannelPatterns) {
        EXPECT_EQ(p.dtypeMask, 0ULL);
        EXPECT_EQ(p.opMask, 0ULL);
    }
}
