/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef REDUCE_SCATTER_ALG_PATTERNS_H
#define REDUCE_SCATTER_ALG_PATTERNS_H

#include "topo_pattern.h"

namespace mc2_ops_hccl {

static const TopoPattern kAicpuReduceScatterSoleNHRPatterns[] = {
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
    // Level0Nhr（Level1Nhr 已返回），层数 2
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0Nhr(Tri::Yes)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0Nhr(Tri::Yes)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0Nhr(Tri::Yes)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({0, 7})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0Nhr(Tri::Yes)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0Nhr(Tri::Yes)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({8, 8})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // Level0Nhr，层数 >= 4
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0Nhr(Tri::Yes)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0Nhr(Tri::Yes)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0Nhr(Tri::Yes)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({0, 7})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0Nhr(Tri::Yes)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0Nhr(Tri::Yes)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDeviceNumPerModule({8, 8})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // Level0Nhr，层数 3
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel0Nhr(Tri::Yes)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel0Nhr(Tri::Yes)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel0Nhr(Tri::Yes)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // layer0 单实例（EQ 1），层数 2
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0Nhr(Tri::No)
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
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0Nhr(Tri::No)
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
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 三层 Mesh，本实例卡数 > 1（GT 例外），不对称两份拆分
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 层数 2 Mesh，本实例卡数 > 1（GT），rank <= 255，单卡 <= 4MB
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 层数 >= 4 Mesh，rank <= 255，单卡 <= 4MB
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 层数 2 Mesh，rank >= 256，总量 <= 1GB-1（已推出单卡 < 4MB）
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1GB - 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1GB - 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1GB - 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1GB - 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1GB - 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 层数 >= 4 Mesh，rank >= 256，总量 <= 1GB-1
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1GB - 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1GB - 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1GB - 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1GB - 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1GB - 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 一层 UBX，非 PCIe，未全互联，clos 不是 mesh 的倍数（MESH_1D_CLOS 入口已调 Check）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 一层 UBX，非 PCIe，未全互联，clos 是倍数，单卡 < 1MB（>= 1MB 走 ParallelMeshNHRUBX）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::No)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k1MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_REDUCE_SCATTER_SOLE_NHR = 63;
static_assert(
    sizeof(kAicpuReduceScatterSoleNHRPatterns) / sizeof(TopoPattern) == PATTERN_NUM_AICPU_REDUCE_SCATTER_SOLE_NHR,
    "RS NHR count drift");

static const TopoPattern kAicpuReduceScatterParallelMeshNHRPatterns[] = {
    // 三层，两层都对称，topLevelUboe，每模块卡数不是 8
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
    // 层数 2 Mesh，本实例卡数 > 1（GT 例外），rank >= 256，总量 >= 1GB
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k1GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k1GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k1GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k1GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k1GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 层数 >= 4 Mesh，rank >= 256，总量 >= 1GB
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k1GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k1GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k1GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k1GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({256, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k1GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 层数 2 Mesh，rank <= 255，单卡 > 4MB 且总量 <= 4GB
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 层数 >= 4 Mesh，rank <= 255，单卡 > 4MB 且总量 <= 4GB
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_REDUCE_SCATTER_PARALLEL_MESH_NHR = 22;
static_assert(
    sizeof(kAicpuReduceScatterParallelMeshNHRPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_REDUCE_SCATTER_PARALLEL_MESH_NHR,
    "RS Parallel count drift");

// 只在 rank <= 255、单卡 > 4MB、总量 > 4GB；层数 2 与 >=4（三层对称 Mesh 的 Sequence 未迁移
// 层数 3 分支 :443-448 先行）。数组名保真注册名 Nhr 小写 hr
static const TopoPattern kAicpuReduceScatterSequenceMeshConcurNHRPatterns[] = {
    // 层数 2 Mesh，本实例卡数 > 1（GT 例外），rank <= 255，单卡 > 4MB 且总量 > 4GB
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 层数 >= 4 Mesh 同上
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetRankSize({0, 255})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k4GB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_REDUCE_SCATTER_SEQUENCE_MESH_CONCUR_NHR = 10;
static_assert(
    sizeof(kAicpuReduceScatterSequenceMeshConcurNHRPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_REDUCE_SCATTER_SEQUENCE_MESH_CONCUR_NHR,
    "RS Sequence count drift");

// 多层 CLOS 的 NE 1 判定依据：AICPU 链 :460 读 .at(0)==1 先选 NHR（该支不读 level0Topo）
// [0]==0 与 >1 都落到 :462 CLOS 分支选 MultiLink——两路合一即 != 1，NE 忠实（GT 例外不适用）
static const TopoPattern kAicpuReduceScatterSoleNHRMultiLinkPatterns[] = {
    // 一层 CLOS，普通类型
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::CLOS)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 层数 2 CLOS
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 层数 >= 4 CLOS
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({0, 7})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({9, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({4, kMaxU32})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDeviceNumPerModule({8, 8})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 层数 3 CLOS
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::No)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({3, 3})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0Nhr(Tri::No)
        .SetLevel1Nhr(Tri::No)
        .SetTopLevelUboe(Tri::No)
        .SetLevel0Symmetric(Tri::Yes)
        .SetLevel1Symmetric(Tri::Yes)
        .SetLevel0Inst({0, InstCmp::NE, 1})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_REDUCE_SCATTER_SOLE_NHR_MULTI_LINK = 14;
static_assert(
    sizeof(kAicpuReduceScatterSoleNHRMultiLinkPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_REDUCE_SCATTER_SOLE_NHR_MULTI_LINK,
    "RS MultiLink count drift");

// T_rs(r) = r²·k256KB。
// twoLevelNet 与 topoLevelNums 解耦：IsTwoLevelNetLayer 读 localNetInsSizeOfLayer[0]（本实例
// 卡数）不读 netInstNumOfLayer（实例数），单层拓扑可带两层网——SelectMeshAlgoAicpu 只在单层
// 路径被调，本组 twoLevelNet 条目定义在该形态上（golden 夹具同构，见 UT）
static const TopoPattern kAicpuReduceScatterSoleMeshPatterns[] = {
    // --- normal（普通类型，长度分档生效） ---
    // 纯 Mesh，twoLevel = No：r=0 静态（ratio=1 → 16MB）+ r>=1 公式（T_rs = r²·256KB）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k256KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 纯 Mesh，twoLevel = Yes：r=0 静态（总量恒 0，无总量子句）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // r>=1 非 2：单卡 <= T_rs 且总量 <= 1536MB 相与。r=2 单列（
    // 公式在 r=2 处与静态条目数值重合，T_rs(2)=1MB，拆分是路径结构而非语义需要）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k256KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({3, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k256KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // r == 2 两层：T_rs(2)=1MB（>= 4MB 绕行 NOT_MATCH，总量子句被 1MB 蕴含）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({2, 2})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k1MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // PCIe 全互联（复用 SelectMeshAlgoAicpuForMesh1D；Check* 已在 :498 调用，失败即 NOT_MATCH
    // → closMultipleOfMesh 两态），上面 6 形 × 2 态
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k256KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k256KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({3, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k256KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({2, 2})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k1MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k256KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k256KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({3, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::RANK_SQ, k256KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({2, 2})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k1MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 非 PCIe 全互联（dataSize >= 512KB 改选 Concur；twoLevelNet 在此函数不读留 Any）：
    // r=0 按 ratio=1（16MB > 512KB 松）取 512KB-1；r=1 取 T_rs(1)=256KB（更紧）；r>=2 的
    // T_rs >= 1MB 比 512KB 松，取 512KB-1。closMultipleOfMesh 两态（Check* 已调用）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k256KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({2, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LE, LenScale::NONE, k256KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({2, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // --- special dtype（INT64/UINT64/FP64/PROD 在三个拓扑上不看长度直接 Mesh1D；
    // PCIe 未全互联的特殊类型 NOT_MATCH 不在表里；每条拆 64bit 支/PROD 支成对） ---
    // 特殊类型并入（64bit 支）：纯 Mesh，不看长度
    TopoPattern().SetLevel({1, 1}).SetLevel0(Level0Shape::MESH_1D).SetDtypeMask(kDtypeMask64Bit),
    // 特殊类型并入（PROD 支）：同拓扑，按规约切
    TopoPattern().SetLevel({1, 1}).SetLevel0(Level0Shape::MESH_1D).SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 特殊类型并入（64bit 支）：PCIe 全互联，clos 是 mesh 的倍数
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetDtypeMask(kDtypeMask64Bit),
    // 特殊类型并入（PROD 支）：同拓扑，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 特殊类型并入（64bit 支）：PCIe 全互联，非倍数
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetDtypeMask(kDtypeMask64Bit),
    // 特殊类型并入（PROD 支）：同拓扑，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 特殊类型并入（64bit 支）：非 PCIe 全互联，clos 是 mesh 的倍数
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetDtypeMask(kDtypeMask64Bit),
    // 特殊类型并入（PROD 支）：同拓扑，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 特殊类型并入（64bit 支）：非 PCIe 全互联，非倍数
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetDtypeMask(kDtypeMask64Bit),
    // 特殊类型并入（PROD 支）：同拓扑，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
};
constexpr size_t PATTERN_NUM_AICPU_REDUCE_SCATTER_SOLE_MESH = 34;
static_assert(
    sizeof(kAicpuReduceScatterSoleMeshPatterns) / sizeof(TopoPattern) == PATTERN_NUM_AICPU_REDUCE_SCATTER_SOLE_MESH,
    "RS Mesh1D count drift");

// r=0 两层支无「总量 > 1536MB」条目（rank 0 总量恒 0）；rank==2 的 [4MB,∞) 被 2P 绕行 NOT_MATCH 掏空
static const TopoPattern kAicpuReduceScatterSoleMeshChunkPatterns[] = {
    // 纯 Mesh，twoLevel = No：单卡 > T_rs_mesh(rank)。r=0 静态 + r>=1 公式
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k256KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 纯 Mesh，twoLevel = Yes：r=0（单卡 > 16MB）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // r == 2：单卡 > 1MB 且 < 4MB（>= 4MB 绕行失败；rank 2 总量超 1536MB 必然 >= 4MB，到不了）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({2, 2})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k1MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // r>=1 非 2，总量支：总量 > 1536MB
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({3, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // r>=1 非 2，相交支：单卡 > T_rs(rank) 且总量 <= 1536MB
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k256KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({3, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k256KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // PCIe 全互联（复用同函数，closMultipleOfMesh 两态），上面 8 形 × 2 态
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k256KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({2, 2})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k1MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({3, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k256KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({3, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k256KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::No)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k256KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({2, 2})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k1MB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({3, kMaxU32})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GT, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k256KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({3, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::RANK_SQ, k256KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k1536MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 非 PCIe 全互联：只有 r==1 有区间（256KB+1 .. 512KB-1；r>=2 时 T_rs >= 1MB 掏空
    // r=0 的 16MB > 512KB 掏空），closMultipleOfMesh 两态
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k256KB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({1, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GT, LenScale::NONE, k256KB})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_REDUCE_SCATTER_SOLE_MESH_CHUNK = 26;
static_assert(
    sizeof(kAicpuReduceScatterSoleMeshChunkPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_REDUCE_SCATTER_SOLE_MESH_CHUNK,
    "RS Chunk count drift");

static const TopoPattern kAicpuReduceScatterConcurMeshNHRPatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GE, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GE, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_REDUCE_SCATTER_CONCUR_MESH_NHR = 2;
static_assert(
    sizeof(kAicpuReduceScatterConcurMeshNHRPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_REDUCE_SCATTER_CONCUR_MESH_NHR,
    "RS Concur count drift");

// 对称内存且 >= 16MB 那一截由执行前检查拿掉——非模式字段）
static const TopoPattern kAicpuReduceScatterParallelMeshNHRMultiJettyPatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::No)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GE, LenScale::NONE, k1MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_REDUCE_SCATTER_PARALLEL_MESH_NHR_MULTI_JETTY = 1;
static_assert(
    sizeof(kAicpuReduceScatterParallelMeshNHRMultiJettyPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_REDUCE_SCATTER_PARALLEL_MESH_NHR_MULTI_JETTY,
    "RS ParallelUBX count drift");

// 特殊类型在此 NOT_MATCH）
static const TopoPattern kInsReduceScatterParallelMesh1DNHRPciePatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::No)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::No)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_INS_REDUCE_SCATTER_PARALLEL_MESH1_DNHR_PCIE = 2;
static_assert(
    sizeof(kInsReduceScatterParallelMesh1DNHRPciePatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_INS_REDUCE_SCATTER_PARALLEL_MESH1_DNHR_PCIE,
    "RS ParallelPcie count drift");

static const TopoPattern kAicpuReduceScatterPipeLinePciePatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::No)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GE, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::No)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GE, LenScale::NONE, k4MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_REDUCE_SCATTER_PIPE_LINE_PCIE = 2;
static_assert(
    sizeof(kAicpuReduceScatterPipeLinePciePatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_REDUCE_SCATTER_PIPE_LINE_PCIE,
    "RS PipeLinePcie count drift");

static const TopoPattern kAicpuReduceScatterSoleNHRAicpuReducePatterns[] = {
    // 多层（64bit 支）：进入 Mesh/CLOS 细分之前
    TopoPattern().SetLevel({2, kMaxU32}).SetDtypeMask(kDtypeMask64Bit),
    // 多层（PROD 支）：同拓扑，按规约切
    TopoPattern().SetLevel({2, kMaxU32}).SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 一层 CLOS（64bit 支）
    TopoPattern().SetLevel({1, 1}).SetLevel0(Level0Shape::CLOS).SetDtypeMask(kDtypeMask64Bit),
    // 一层 CLOS（PROD 支）：同拓扑，按规约切
    TopoPattern().SetLevel({1, 1}).SetLevel0(Level0Shape::CLOS).SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 一层 UBX，clos 是 mesh 的倍数（64bit 支）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::No)
        .SetDtypeMask(kDtypeMask64Bit),
    // 一层 UBX，clos 是 mesh 的倍数（PROD 支）：同拓扑，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .SetMeshFullConnect(Tri::No)
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
    // 一层 UBX，两种数量关系都不成立（64bit 支）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::No)
        .SetDtypeMask(kDtypeMask64Bit),
    // 一层 UBX，两种数量关系都不成立（PROD 支）：同拓扑，按规约切
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetMeshFullConnect(Tri::No)
        .SetOpMask(kOpBit(HcclReduceOp::HCCL_REDUCE_PROD)),
};
constexpr size_t PATTERN_NUM_AICPU_REDUCE_SCATTER_SOLE_NHR_AICPU_REDUCE = 8;
static_assert(
    sizeof(kAicpuReduceScatterSoleNHRAicpuReducePatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_REDUCE_SCATTER_SOLE_NHR_AICPU_REDUCE,
    "RS AicpuReduce count drift");

static const TopoPattern kDpuReduceScatterSequenceMeshMeshPatterns[] = {
    TopoPattern().SetLevel({2, kMaxU32}),
};
constexpr size_t PATTERN_NUM_DPU_REDUCE_SCATTER_SEQUENCE_MESH_MESH = 1;
static_assert(
    sizeof(kDpuReduceScatterSequenceMeshMeshPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_DPU_REDUCE_SCATTER_SEQUENCE_MESH_MESH,
    "RS DPU count drift");

// 条目 3-4 的 No 按 GT 例外转写（:220 严格 >1 的三路链，[0]==0 走 else 不看框数但按 spec
// §7.1 规则 1/D12 不单列）；两层 CLOS与一层 CLOS分支不读本实例卡数 → Any
static const TopoPattern kCcuSchedReduceScatterSoleNHRPatterns[] = {
    // 两层 Mesh，Level1Nhr，单卡 < 32MB（2die、单实例尚未读取）
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::Yes)
        .SetLevel2UbRtp(Tri::No)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 两层 Mesh，单实例（EQ 1），Level1Nhr 与 2die 已离开
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::EQ, 1})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 两层 Mesh，本实例卡数 > 1（GT），rank >= 64，框数 >= 17
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({64, kMaxU32})
        .SetFrameNum({17, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k32MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // 两层 Mesh，本实例卡数 > 1（GT），rank <= 63，框数 >= 17，总量 >= 512KB（< 512KB 走 SoleMesh）
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 63})
        .SetFrameNum({17, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k32MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // 两层 CLOS，无 32MB 门槛
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel2UbRtp(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    // 一层 CLOS，PCIe 混插在进入赋值前返回
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_SOLE_NHR = 6;
static_assert(
    sizeof(kCcuSchedReduceScatterSoleNHRPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_SOLE_NHR,
    "RS CcuSoleNHR count drift");

// 一层 Mesh 上界 = r·k1MB（，dataSize·(8/r) >= 8MB 即 NOT_MATCH；
// r=0 时 ratio=1 → k8MB 静态）；meshType 排除两种 2die；
// PCIe 全互联复用 SelectMeshAlgoCcuScheduleMesh1D 且不调用 Check*→ closMultipleOfMesh Any
static const TopoPattern kCcuSchedReduceScatterSoleMeshPatterns[] = {
    // 两层 Mesh：Level1Nhr/2die 已离开，本实例卡数 > 1（GT），rank <= 63，单卡 < 32MB 且总量 < 512KB
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetRankSize({0, 63})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k32MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LT, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // 一层 UBX，4 卡相等（meshEqClos），单卡 < 512KB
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
    // 一层 Mesh：r=0 静态 + r>=1 公式（上界 r·1MB-1），各 × meshType{SINGLE_DIE, NOT_MESH}
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::SINGLE_DIE)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::NOT_MESH)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k8MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::SINGLE_DIE)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::RANK, k1MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetMeshType(Level0MeshType::NOT_MESH)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({1, kMaxU32})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::RANK, k1MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // PCIe 全互联（复用同函数，不调 Check* → closMultipleOfMesh Any）× meshType × r
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetMeshType(Level0MeshType::SINGLE_DIE)
        .SetLevel0PcieMix(Tri::Yes)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({0, 0})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k8MB})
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
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k8MB})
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
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::RANK, k1MB})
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
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::RANK, k1MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_SOLE_MESH = 10;
static_assert(
    sizeof(kCcuSchedReduceScatterSoleMeshPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_SOLE_MESH,
    "RS CcuSoleMesh count drift");

static const TopoPattern kCcuSchedReduceScatterConcurMeshNHRMultiLinkPatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetRankSize({0, 4})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GE, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_CONCUR_MESH_NHR_MULTI_LINK = 1;
static_assert(
    sizeof(kCcuSchedReduceScatterConcurMeshNHRMultiLinkPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_CONCUR_MESH_NHR_MULTI_LINK,
    "RS CcuConcurMultiLink count drift");

static const TopoPattern kCcuSchedReduceScatterSoleNHRMultiLinkPatterns[] = {
    // mesh == clos 且 rank >= 5（rank <= 4 已走 SoleMesh/Concur）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::Yes)
        .SetClosMultipleOfMesh(Tri::No)
        .SetRankSize({5, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // clos 倍数且单卡 < 512KB（>= 512KB 矩形大数据走未迁移 Parallel/PipeLine）
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::No)
        .SetClosMultipleOfMesh(Tri::Yes)
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k512KB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // 两种数量关系都不成立
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetMeshEqClos(Tri::No)
        .SetClosMultipleOfMesh(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_SOLE_NHR_MULTI_LINK = 3;
static_assert(
    sizeof(kCcuSchedReduceScatterSoleNHRMultiLinkPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_SOLE_NHR_MULTI_LINK,
    "RS CcuSoleMultiLink count drift");

// 手写变体（selector 无自动分支，仅强制可达）：rank==2 且单卡 >= k4MB（原 COND_Z_AXIS 判据迁入）。
// level={1,1}：twoLevelNet 读实例卡数，与 topoLevelNums 解耦
static const TopoPattern kInsReduceScatterMesh1DZAxisDetourPatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetRankSize({2, 2})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::GE, LenScale::NONE, k4MB}),
};
constexpr size_t PATTERN_NUM_INS_REDUCE_SCATTER_MESH1_DZ_AXIS_DETOUR = 1;
static_assert(
    sizeof(kInsReduceScatterMesh1DZAxisDetourPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_INS_REDUCE_SCATTER_MESH1_DZ_AXIS_DETOUR,
    "RS ZAxisDetour count drift");

// 迁移自 hccl AicpuReduceScatterSoleMeshConcur 的 REGISTER_ALG_ATTRS：selector 无自动分支，仅外部名
// "concur[mesh,mesh]" 强制可达。level0∈{MESH_1D, MESH_1D_CLOS}、单层、全 mesh 互联、不支持 PROD 与
// 64bit dtype；MESH_1D_CLOS 入口要求 level0PcieMix（源 topoPrecondCheck）。源 attrs 无数据量约束。
// 重构后 CLOS 轴在 netLayer1 上建链，因此要求两层网（twoLevelNet，与 AG 的 Z 轴绕行 pattern 一致）；
// 并发执行器要求两条轴各至少 1 条对端通道，rankSize 限定 >= 2（单 rank 交由自动选路承接）。
static const TopoPattern kAicpuReduceScatterSoleMeshZAxisDetourPatterns[] = {
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetTwoLevelNet(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({2, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D_CLOS)
        .SetLevel0PcieMix(Tri::Yes)
        .SetTwoLevelNet(Tri::Yes)
        .SetMeshFullConnect(Tri::Yes)
        .SetRankSize({2, kMaxU32})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_AICPU_REDUCE_SCATTER_SOLE_MESH_Z_AXIS_DETOUR = 2;
static_assert(
    sizeof(kAicpuReduceScatterSoleMeshZAxisDetourPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_AICPU_REDUCE_SCATTER_SOLE_MESH_Z_AXIS_DETOUR,
    "RS SoleMeshZAxisDetour count drift");

// 仅显式指定 sole[mesh] 时参与匹配，COND_PEER_ONLY 进一步检查对端通道数。
static const TopoPattern kCcuSchedReduceScatterSoleMeshPeerOnlyPatterns[] = {
    TopoPattern()
        .SetLevel({1, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetRankSize({2, 2})
        .SetDtypeMask(kDtypeMaskExcept64Bit)
        .SetOpMask(kOpMaskExceptProd),
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::CLOS)
        .SetLevel0PcieMix(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({2, 2})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_SOLE_MESH_PEER_ONLY = 2;
static_assert(
    sizeof(kCcuSchedReduceScatterSoleMeshPeerOnlyPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_SOLE_MESH_PEER_ONLY,
    "RS PeerOnly count drift");

static const TopoPattern kCcuSchedReduceScatterSoleMesh2DiePatterns[] = {
    // 两级 MESH_1D 2框16卡：selector 两级路径对 is2DieFullMesh=true 早退，触达 2*8p 门时该值恒为
    // false；INT8 在同支前置拒绝。PC16 两框机型真机验证通过
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetRankSize({16, 16})
        .SetFrameNum({2, 2})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k4MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k16MB})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
    // 单级 MESH_1D 两 die 规则布局：selector 按 level0MeshType==TWO_DIE_REGULAR 选中；
    // 该形态两 die 链路计数均非零故 is2DieFullMesh=true，Level1Nhr 单级恒 false；单级入口 INT8 前置拒绝。
    // 该形态只有仿真覆盖，未做真机验证
    TopoPattern()
        .SetLevel({1, 1})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetRankSize({2, 16})
        .SetMeshType(Level0MeshType::TWO_DIE_REGULAR)
        .SetTwoDieFullMesh(Tri::Yes)
        .SetLevel2UbRtp(Tri::No)
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_SOLE_MESH_2DIE = 2;
static_assert(
    sizeof(kCcuSchedReduceScatterSoleMesh2DiePatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_SOLE_MESH_2DIE,
    "RS SoleMesh2Die count drift");

// Sequence Mesh+NHR（承接 hccl meshmesh 的两个 selector 槽位，框间以 NHR 变体实现）：
// 槽位一（非满配 <64P）总量 [512KB,16M)；槽位二（满配 64P）总量 <=16M；
// frameNum∈[2,16] 对齐 selector 条件与模板 L1 域（L1=1 或 >16 由 selector 拒绝）。
// 槽位一按 2Die 占位支截走的格子（rank16/frame2/总量[4M,16M]）拆 4 路精确表达：
// rank!=16 全域、rank16 且 frame!=2、rank16 且 frame==2 但总量<4M
static const TopoPattern kCcuSchedReduceScatterSequenceMeshNHRPatterns[] = {
    // rank ∈ [4,15]：2Die 支（rank==16）不截
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd)
        .SetRankSize({4, 15})
        .SetFrameNum({2, 16})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k32MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k512KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LT, LenScale::NONE, k16MB}),
    // rank ∈ [17,63]：同上
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd)
        .SetRankSize({17, 63})
        .SetFrameNum({2, 16})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k32MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k512KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LT, LenScale::NONE, k16MB}),
    // rank == 16 且 frame != 2：2Die 支要求 frame==2
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd)
        .SetRankSize({16, 16})
        .SetFrameNum({3, 16})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k32MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k512KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LT, LenScale::NONE, k16MB}),
    // rank == 16 且 frame == 2 且总量 < 4M：2Die 支取走 [4M,16M]
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd)
        .SetRankSize({16, 16})
        .SetFrameNum({2, 2})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k32MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::GE, LenScale::NONE, k512KB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LT, LenScale::NONE, k4MB}),
    // 槽位二：满配 64P（SoleMesh 支的 rank<64 不拦截，小包亦由此位承接）
    TopoPattern()
        .SetLevel({2, 2})
        .SetLevel0(Level0Shape::MESH_1D)
        .SetLevel1Nhr(Tri::No)
        .SetTwoDieFullMesh(Tri::No)
        .SetLevel2UbRtp(Tri::No)
        .SetLevel0Inst({0, InstCmp::GT, 1})
        .SetDtypeMask(kDtypeMaskExcept64BitAndInt8)
        .SetOpMask(kOpMaskExceptProd)
        .SetRankSize({64, 64})
        .SetFrameNum({2, 16})
        .AddLenClause({LenMetric::PER_RANK, LenCmp::LT, LenScale::NONE, k32MB})
        .AddLenClause({LenMetric::TOTAL, LenCmp::LE, LenScale::NONE, k16MB}),
};
constexpr size_t PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_SEQUENCE_MESH_NHR = 5;
static_assert(
    sizeof(kCcuSchedReduceScatterSequenceMeshNHRPatterns) / sizeof(TopoPattern) ==
        PATTERN_NUM_CCU_SCHED_REDUCE_SCATTER_SEQUENCE_MESH_NHR,
    "RS SequenceMeshNHR count drift");

} // namespace mc2_ops_hccl
#endif // REDUCE_SCATTER_ALG_PATTERNS_H
