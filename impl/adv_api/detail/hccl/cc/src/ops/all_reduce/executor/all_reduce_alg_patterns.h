/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef ALL_REDUCE_ALG_PATTERNS_H
#define ALL_REDUCE_ALG_PATTERNS_H

#include "topo_pattern.h"

namespace mc2_ops_hccl {

// Executable eligibility for explicit sole[nhr.multi_channel]. Default selector priority is separate.
constexpr u32 nhrMultiLinkPatternMaxLevels = 3;
static const TopoPattern kAicpuAllReduceSoleNHRMultiLinkPatterns[] = {
    TopoPattern()
        .SetLevel({1, nhrMultiLinkPatternMaxLevels})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};

static_assert(
    sizeof(kAicpuAllReduceSoleNHRMultiLinkPatterns) / sizeof(TopoPattern) == 1,
    "AR NHR multi-link eligibility count drift");

static const TopoPattern kAicpuAllReduceSoleNHRPatterns[] = {
    // Level1Nhr，层数 2
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel1Nhr(Tri::Yes)
        .SetLevel0Symmetric(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel1Nhr(Tri::Yes)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel1Nhr(Tri::Yes)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({0, 7})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel1Nhr(Tri::Yes)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel1Nhr(Tri::Yes)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({8, 8})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // Level1Nhr，层数 >= 4
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel1Nhr(Tri::Yes)
        .SetLevel0Symmetric(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel1Nhr(Tri::Yes)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel1Nhr(Tri::Yes)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({0, 7})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel1Nhr(Tri::Yes)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel1Nhr(Tri::Yes)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({8, 8})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // Level1Nhr，层数 3
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel1Nhr(Tri::Yes)
        .SetLevel0Symmetric(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel1Nhr(Tri::Yes)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel1Nhr(Tri::Yes)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 单实例，层数 2
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 单实例，层数 >= 4
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 单实例，层数 3
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 两层 Mesh，单卡 <= 32MB
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({0, 7})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({8, 8})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 四层及以上 Mesh，不读长度
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 三层 Mesh，不对称两份拆分（对称在前面 NOT_MATCH，E/F 被不对称条件盖住）
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 一层 UBX，mesh == clos，rank >= 5（rank <= 4 走 OneShot/TwoShot/特殊类型）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetRankSize({5, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 一层 UBX，clos 是 mesh 的倍数，单卡 < 1MB（>= 1MB 的 Parallel/PipeLine 未迁移）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k1MB - 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 一层 UBX，两种数量关系都不成立
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_REDUCE_SOLE_NHR = 41;
static_assert(
    sizeof(kAicpuAllReduceSoleNHRPatterns) / sizeof(TopoPattern) == PATTERN_NUM_AICPU_ALL_REDUCE_SOLE_NHR,
    "AR SoleNHR count drift");

static const TopoPattern kAicpuAllReduceParallelMeshNHRPatterns[] = {
    // 三层，两层都对称，topLevelUboe，每模块卡数不是 8（卡数 8 走未迁移 pipeline）
    TopoPattern()
        .SetLevel({3, 3})
        .SetTopLevelUboe(Tri::Yes)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({0, 7})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({3, 3})
        .SetTopLevelUboe(Tri::Yes)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 两层 Mesh，Level1Nhr 与单实例已离开，单卡 > 32MB 且 <= 4GB
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k32MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k32MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({0, 7})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k32MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k32MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({8, 8})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k32MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_REDUCE_PARALLEL_MESH_NHR = 7;
static_assert(
    sizeof(kAicpuAllReduceParallelMeshNHRPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_ALL_REDUCE_PARALLEL_MESH_NHR,
    "AR Parallel count drift");

static const TopoPattern kAicpuAllReduceSoleMeshOneShotPatterns[] = {
    // 一层 Mesh，rank 不是 2（{0,1} 与 {3,MAX} 两段，rank==2 单列）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetRankSize({0, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k8MB}),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetRankSize({3, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k8MB}),
    // 一层 Mesh，rank == 2，不是两层网络
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({2, 2})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k8MB}),
    // 普通支恰 8MB 起 selector 2P 绕行拒故 LT，特殊类型含点（LE）走下方拆支
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({2, 2})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 特殊类型并入（64bit 支）：rank == 2 两层网，单卡 <= 8MB（LE 含点）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({2, 2})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMask64Bit),
    // 特殊类型并入（PROD 支）：同拓扑同长度，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({2, 2})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k8MB})
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 一层 UBX，PCIe 全互联，closMultiple 两态（Check* 已调用，失败则两条都不命中）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k8MB}),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k8MB}),
    // 一层 UBX，mesh == clos，rank <= 4
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetRankSize({0, 4})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k8MB}),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_REDUCE_SOLE_MESH_ONE_SHOT = 9;
static_assert(
    sizeof(kAicpuAllReduceSoleMeshOneShotPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_ALL_REDUCE_SOLE_MESH_ONE_SHOT,
    "AR OneShot count drift");

// 勘误：蓝本 :37 公式 64/r² 有误，代码为 8/r²，T_ar = r²·k4MB
static const TopoPattern kAicpuAllReduceSoleMeshTwoShotPatterns[] = {
    // r=0 静态条目：ratio=1 → T_ar=32MB（8MB, 32MB]（普通类型支：非 64bit、非 PROD）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // r>=1 非两层网（勘误：r=2 不掏空须拆 twoLevelNet；r=1 由 4MB·1 < 8MB+1 自然掏空）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // r>=3 两层网（r=2 且 >= 8MB 被 SoleMeshConcur 绕行 NOT_MATCH，整段排除）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({3, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // PCIe 全互联，closMultiple 两态，r=0 / r>=1 各一条（PCIe 无绕行，twoLevelNet 不读）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 特殊类型并入（64bit 支）：单卡 > 8MB 不再看 ratio，直接 TwoShot，无上界
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMask64Bit),
    // 特殊类型并入（PROD 支）：同拓扑同长度，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 特殊类型并入（64bit 支）：PCIe 全互联 closMultiple=Yes，无上界
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMask64Bit),
    // 特殊类型并入（PROD 支）：同拓扑同长度，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 特殊类型并入（64bit 支）：PCIe 全互联 closMultiple=No，无上界
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMask64Bit),
    // 特殊类型并入（PROD 支）：同拓扑同长度，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 特殊类型并入（64bit 支）：UBX mesh==clos 且 rank <= 4，无上界
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetRankSize({0, 4})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMask64Bit),
    // 特殊类型并入（PROD 支）：同拓扑同长度，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetRankSize({0, 4})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_REDUCE_SOLE_MESH_TWO_SHOT = 15;
static_assert(
    sizeof(kAicpuAllReduceSoleMeshTwoShotPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_ALL_REDUCE_SOLE_MESH_TWO_SHOT,
    "AR TwoShot count drift");

// 勘误：蓝本 :37 公式 64/r² 有误，代码为 8/r²，下界 r²·k4MB
static const TopoPattern kAicpuAllReduceSoleMeshChunkTwoShotPatterns[] = {
    // twoLevel = No：单卡 > max(8MB, r²·4MB)，无上界。r=0 静态（ratio=1 → 32MB）+ r>=1 公式
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // twoLevel = Yes：上界 4GB（总量超 4GB 走未迁移 SoleMeshConcur）。r=0 静态 + r=1 + r>=3
    // （勘误：r>=32 由 4MB·r² >= 4GB 子句自然掏空，蓝本写 r>=91；r=2 被 >= 8MB 绕行排除）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k32MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k4MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({3, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k4MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // PCIe 全互联：不看 twoLevelNet，无 4GB 上界。closMultiple 两态 × r=0/r>=1
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k8MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_REDUCE_SOLE_MESH_CHUNK_TWO_SHOT = 9;
static_assert(
    sizeof(kAicpuAllReduceSoleMeshChunkTwoShotPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_ALL_REDUCE_SOLE_MESH_CHUNK_TWO_SHOT,
    "AR ChunkTwoShot count drift");

static const TopoPattern kAicpuAllReduceParallelMeshNHRPciePatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::No)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::No)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_REDUCE_PARALLEL_MESH_NHR_PCIE = 2;
static_assert(
    sizeof(kAicpuAllReduceParallelMeshNHRPciePatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_ALL_REDUCE_PARALLEL_MESH_NHR_PCIE,
    "AR ParallelPcie count drift");

static const TopoPattern kAicpuAllReducePipeLinePciePatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::No)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GE, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::No)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GE, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_REDUCE_PIPE_LINE_PCIE = 2;
static_assert(
    sizeof(kAicpuAllReducePipeLinePciePatterns) / sizeof(TopoPattern) == PATTERN_NUM_AICPU_ALL_REDUCE_PIPE_LINE_PCIE,
    "AR PipeLinePcie count drift");

static const TopoPattern kAicpuAllReduceSoleNHRAicpuReducePatterns[] = {
    // 多层（64bit 支）：进入 Mesh/CLOS 细分之前
    TopoPattern().SetLevel({2, kMaxU32}).SetDtypeMask(kDtypeMask64Bit),
    // 多层（PROD 支）：同拓扑，按规约切
    TopoPattern().SetLevel({2, kMaxU32}).SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 一层 CLOS（64bit 支）
    TopoPattern().SetLevel({1, 1}).SetLevel0(Level0Shape::CLOS).SetDtypeMask(kDtypeMask64Bit),
    // 一层 CLOS（PROD 支）
    TopoPattern().SetLevel({1, 1}).SetLevel0(Level0Shape::CLOS).SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 一层 UBX，不是「mesh 相等且 rank <= 4」（PCIe 未全互联特殊类型 NOT_MATCH，不含 pcieMix=Yes）
    // 64bit 支
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetRankSize({5, kMaxU32})
        .SetDtypeMask(kDtypeMask64Bit),
    // PROD 支：同拓扑，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetRankSize({5, kMaxU32})
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 一层 UBX，clos 是 mesh 的倍数：64bit 支
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetDtypeMask(kDtypeMask64Bit),
    // PROD 支：同拓扑，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 一层 UBX，两种数量关系都不成立：64bit 支
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetDtypeMask(kDtypeMask64Bit),
    // PROD 支：同拓扑，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetMeshEqClos(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
};
constexpr size_t PATTERN_NUM_AICPU_ALL_REDUCE_SOLE_NHR_AICPU_REDUCE = 10;
static_assert(
    sizeof(kAicpuAllReduceSoleNHRAicpuReducePatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_ALL_REDUCE_SOLE_NHR_AICPU_REDUCE,
    "AR AicpuReduce count drift");

// 勘误：蓝本 :39 的 T_ccu_ar = r²·128KB 有误，代码为 8/r² > 8MB，即 r²·k1MB
static const TopoPattern kCcuSchedAllReduceSoleMeshPatterns[] = {
    // 两层 Mesh，rank <= 63（卡数 >= 64 的请求先被 Sequence 命中，见 kCcuSchedAllReduceSequenceMeshNHRPatterns），
    // 单卡 <= 512KB
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetRankSize({0, 63})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // 一层 UBX，4 卡相等，单卡 < 512KB（UBX ms-reduce 支拒 INT8：selector :458 的 INT8 门）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetRankSize({0, 4})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // 一层 Mesh：r=0 静态（ratio=1 → 8MB）与 r>=1 公式（T_ccu_ar = r²·k1MB），各 × meshType
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::SINGLE_DIE)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::NOT_MESH)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::SINGLE_DIE)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k1MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::NOT_MESH)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k1MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // 一层 UBX PCIe 全互联复用同一函数（SelectCcuScheduleLevel0AlgoMesh1D）：r=0 / r>=1 × meshType
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetMeshType(Level0MeshType::SINGLE_DIE)
        .SetLevel0PcieMix(Tri::Yes)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetMeshType(Level0MeshType::NOT_MESH)
        .SetLevel0PcieMix(Tri::Yes)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetMeshType(Level0MeshType::SINGLE_DIE)
        .SetLevel0PcieMix(Tri::Yes)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k1MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetMeshType(Level0MeshType::NOT_MESH)
        .SetLevel0PcieMix(Tri::Yes)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k1MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_ALL_REDUCE_SOLE_MESH = 10;
static_assert(
    sizeof(kCcuSchedAllReduceSoleMeshPatterns) / sizeof(TopoPattern) == PATTERN_NUM_CCU_SCHED_ALL_REDUCE_SOLE_MESH,
    "AR CcuSoleMesh count drift");

// CcuSchedAllReduceSoleNHR：两层 Mesh Level1Nhr/单实例 + 两层/单层 CLOS（<8MB）；全条目拒 PROD/64bit
static const TopoPattern kCcuSchedAllReduceSoleNHRPatterns[] = {
    // 两层 Mesh，Level1Nhr
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::Yes)
        .SetLevel2UbRtp(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 两层 Mesh，layer0 单实例（Level1Nhr 已离开；层信息缺失时 selector 跳过本支，pattern 同拒）
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 两层 CLOS，单卡 < 8MB
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel2UbRtp(Tri::No)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 单层 CLOS，单卡 < 8MB（pcieMix 已在进入赋值前返回）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_ALL_REDUCE_SOLE_NHR = 4;
static_assert(
    sizeof(kCcuSchedAllReduceSoleNHRPatterns) / sizeof(TopoPattern) == PATTERN_NUM_CCU_SCHED_ALL_REDUCE_SOLE_NHR,
    "AR CcuSoleNHR count drift");

// CcuSchedAllReduceSequenceMeshNHR（sequence[mesh,nhr]）：PER_RANK len 值照抄 selector 档位总量常量。
static const TopoPattern kCcuSchedAllReduceSequenceMeshNHRPatterns[] = {
    // 卡数 < 64 且 512KB < 单卡 <= 64MB（<= 512KB 被上面的 SoleMesh 先命中）
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetRankSize({0, 63})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k512KB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k64MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // 卡数 > 64 且单卡 <= 32MB
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetRankSize({65, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // 卡数 = 64 且单卡 <= 16MB（选择器条件为 >= 64，> 64 已被上一条命中）
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetRankSize({64, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_ALL_REDUCE_SEQUENCE_MESHMESH = 3;
static_assert(
    sizeof(kCcuSchedAllReduceSequenceMeshNHRPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_ALL_REDUCE_SEQUENCE_MESHMESH,
    "AR Sequence pattern count drift");

// CcuSchedAllReduceSoleNHRMultiLink：镜像 selector SelectCcuScheduleLevel0UBXAlgo 的兜底分支
// （单层 MESH_1D_CLOS 非 pcieMix）：(1) mesh==clos 且 rank>=5——同组 4P（rank<=4）小/大数据已分流
// SoleMesh/Concur，矩形倍数支因 strict multiple（clos > mesh）在 meshEq 下恒 false，任意长度均
// 落本算法；(2) clos 严格倍数且单卡 < 512KB（矩形大数据走未迁移 Parallel/PipeLine → NOT_MATCH）；
// (3) 两种数量关系都不成立的其余场景。全条目拒 PROD/64bit（selector 前置门）与 INT8
// （selector UBX 入口 INT8 门），rank 上限 64 与 selector 的 AR_CCU_MAX_RANK_SIZE 容量门一致。
static const TopoPattern kCcuSchedAllReduceSoleNHRMultiLinkPatterns[] = {
    // mesh == clos 且 rank >= 5（rank <= 4 已走 SoleMesh/Concur）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetRankSize({5, 64})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // clos 严格倍数且单卡 < 512KB（>= 512KB 矩形大数据走未迁移 Parallel/PipeLine）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetRankSize({0, 64})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // 两种数量关系都不成立（如 mesh=3/clos=8 不整除）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetRankSize({0, 64})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_ALL_REDUCE_SOLE_NHR_MULTI_LINK = 3;
static_assert(
    sizeof(kCcuSchedAllReduceSoleNHRMultiLinkPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_ALL_REDUCE_SOLE_NHR_MULTI_LINK,
    "AR CcuSoleMultiLink count drift");

} // namespace mc2_ops_hccl
#endif // ALL_REDUCE_ALG_PATTERNS_H
