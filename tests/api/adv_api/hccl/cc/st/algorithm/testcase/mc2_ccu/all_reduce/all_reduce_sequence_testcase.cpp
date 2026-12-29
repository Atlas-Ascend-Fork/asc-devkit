/*
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ccu_all_reduce.h"

#include <vector>

using namespace HcclSim::CcuSt;

namespace {

CcuStScenario MakeSequenceScenario(const TopoMeta& topoMeta, HcclDataType dataType, uint64_t count)
{
    const uint32_t rankSize = CcuStFixture::CountRanks(topoMeta);
    const uint64_t dataSize = count * DATATYPE_SIZE_TABLE[dataType];
    CcuStScenario scenario;
    scenario.topoMeta = topoMeta;
    scenario.dataType = dataType;
    scenario.opType = HcclCMDType::HCCL_CMD_ALLREDUCE;
    scenario.count = count;
    scenario.reduceType = HCCL_REDUCE_SUM;
    scenario.expectedAlgName = "CcuSchedAllReduceSequenceMeshNHR";
    // 裸名强制（selector 档位按数据量分流，小数据不会自动选中 sequence；强制走旧强制路径）
    scenario.algConfig = scenario.expectedAlgName;
    scenario.sizes.assign(rankSize, std::vector<uint64_t>(rankSize, dataSize));
    return scenario;
}

} // namespace

// ===== CcuSchedAllReduceSequenceMeshNHR（two-shot 四段：RS intra → RS inter → AG inter → AG intra）=====
// 两层拓扑：2 框 × 8 卡（L0=8 server 内 mesh，L1=2 跨框 NHR）

TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod8RankPerServer_Fp16_16Elem)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{8, 9, 10, 11, 12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP16, 16));
}

TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod8RankPerServer_Fp16_1024Elem)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{8, 9, 10, 11, 12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP16, 1024));
}

TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod8RankPerServer_Fp16_4096Elem)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{8, 9, 10, 11, 12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP16, 4096));
}

TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod8RankPerServer_Fp32_64Elem)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{8, 9, 10, 11, 12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP32, 64));
}

TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod8RankPerServer_Int32_64Elem)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{8, 9, 10, 11, 12, 13, 14, 15}}}}, HCCL_DATA_TYPE_INT32, 64));
}

// 不同 L0/L1 组合：2 框 × 4 卡（L0=4，L1=2）
TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod4RankPerServer_Fp16_8Elem)
{
    VerifyScenario(MakeSequenceScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 8));
}

// ===== 尾块：向下取整，余数归最后一个 rank（与 hccl AR Sequence、SoleNHR AllReduce 一致）=====

// count % L0 = 0 且 count % (L0×L1) ≠ 0：仅 inter 级有尾（125 → 62 / 63）
TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod8RankPerServer_Fp16_1000Elem_InterTail)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{8, 9, 10, 11, 12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP16, 1000));
}

// 两级都有尾：tail1 = 126；尾块组 slice2 / tail2 = 63 / 63，其余组 62 / 63
TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod8RankPerServer_Fp16_1001Elem_TwoLevelTail)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{8, 9, 10, 11, 12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP16, 1001));
}

// 接近下限：slice1 = 2、tail1 = 3；尾块组 1 / 2
TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod8RankPerServer_Fp16_17Elem_SmallCount)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{8, 9, 10, 11, 12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP16, 17));
}

// 最大余数：slice1 = 3、tail1 = 10；普通组 1 / 2，尾块组 5 / 5
TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod8RankPerServer_Fp16_31Elem_MaxRemainder)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{8, 9, 10, 11, 12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP16, 31));
}

// 大尺寸且不整除：本块 65538 字节，超过 RS chunk goSize 的一个 loopSize（64KB）
TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod8RankPerServer_Fp16_262145Elem_LargeTail)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{8, 9, 10, 11, 12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP16, 262145));
}

// 另一 L0：slice1 = 2、tail1 = 3
TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod4RankPerServer_Fp16_9Elem_Tail)
{
    VerifyScenario(MakeSequenceScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 9));
}

// ===== 零尺寸块/片：count < L0（slice1 = 0，仅末块组持有数据），或普通块 < L1 使 slice2 = 0 =====

TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod8RankPerServer_Fp16_1Elem_ZeroBlock)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{8, 9, 10, 11, 12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP16, 1));
}

TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod8RankPerServer_Fp16_7Elem_ZeroBlock)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{8, 9, 10, 11, 12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP16, 7));
}

// count = L0 × L1 − 1：slice1 = 1、tail1 = 8；普通组 slice2 = 0、tail2 = 1
TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod8RankPerServer_Fp16_15Elem_ZeroInterSlice)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3, 4, 5, 6, 7}}, {{8, 9, 10, 11, 12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP16, 15));
}

TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_2Pod4RankPerServer_Fp16_3Elem_ZeroBlock)
{
    VerifyScenario(MakeSequenceScenario(TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}}}, HCCL_DATA_TYPE_FP16, 3));
}

// ===== L1 = 4（4 框）：NHR 环有 2 步，第 2 步转发别人的片，末片由非持有者按末片大小发出 =====
// 4 框 × 4 卡：count = 37 → slice1 = 9、tail1 = 10；普通块 9 → slice2 = 2、tail2 = 3；尾块 10 → 2 / 4
TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_4Pod4RankPerServer_Fp16_37Elem_InterTail)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}, {{8, 9, 10, 11}}, {{12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP16, 37));
}

// 4 框 × 4 卡：count = 61 → slice1 = 15、tail1 = 16；普通块 15 → 3 / 6；尾块 16 → 4 / 4
TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_4Pod4RankPerServer_Fp16_61Elem_InterTail)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{{{{0, 1, 2, 3}}, {{4, 5, 6, 7}}, {{8, 9, 10, 11}}, {{12, 13, 14, 15}}}}, HCCL_DATA_TYPE_FP16, 61));
}

// 4 框 × 8 卡：count = 1001 → slice1 = 125、tail1 = 126；普通块 125 → 31 / 32；尾块 126 → 32 / 32
TEST_F(CcuStAllReduce, CcuSchedAllReduceSequenceMeshNHR_4Pod8RankPerServer_Fp16_1001Elem_InterTail)
{
    VerifyScenario(MakeSequenceScenario(
        TopoMeta{
            {{{0, 1, 2, 3, 4, 5, 6, 7}},
             {{8, 9, 10, 11, 12, 13, 14, 15}},
             {{16, 17, 18, 19, 20, 21, 22, 23}},
             {{24, 25, 26, 27, 28, 29, 30, 31}}}},
        HCCL_DATA_TYPE_FP16, 1001));
}
