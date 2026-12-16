/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "tests/api/c_api/npu_arch_3510/utils/test_binary_instr_utils.h"

// ==========asc_fma (9201 vfma 实现)==========
TEST_VECTOR_COMPUTE_TERNARY_RET_INSTR(AscFma, asc_fma, vfma, vector_half);
TEST_VECTOR_COMPUTE_TERNARY_RET_INSTR(AscFma, asc_fma, vfma, vector_bfloat16_t);
TEST_VECTOR_COMPUTE_TERNARY_RET_INSTR(AscFma, asc_fma, vfma, vector_float);

// ==========asc_fms==========
TEST_VECTOR_COMPUTE_TERNARY_RET_INSTR(AscFms, asc_fms, vfnms, vector_half);
TEST_VECTOR_COMPUTE_TERNARY_RET_INSTR(AscFms, asc_fms, vfnms, vector_bfloat16_t);
TEST_VECTOR_COMPUTE_TERNARY_RET_INSTR(AscFms, asc_fms, vfnms, vector_float);

// ==========asc_fnma==========
TEST_VECTOR_COMPUTE_TERNARY_RET_INSTR(AscFnma, asc_fnma, vfms, vector_half);
TEST_VECTOR_COMPUTE_TERNARY_RET_INSTR(AscFnma, asc_fnma, vfms, vector_bfloat16_t);
TEST_VECTOR_COMPUTE_TERNARY_RET_INSTR(AscFnma, asc_fnma, vfms, vector_float);

// ==========asc_fnms==========
TEST_VECTOR_COMPUTE_TERNARY_RET_INSTR(AscFnms, asc_fnms, vfnma, vector_half);
TEST_VECTOR_COMPUTE_TERNARY_RET_INSTR(AscFnms, asc_fnms, vfnma, vector_bfloat16_t);
TEST_VECTOR_COMPUTE_TERNARY_RET_INSTR(AscFnms, asc_fnms, vfnma, vector_float);

namespace {
void vexpdif_half_Stub(vector_half& dst, vector_half src0, vector_half src1, vector_bool mask, int32_t part)
{
    EXPECT_FLOAT_EQ(static_cast<float>(src0[0]), 11.0F);
    EXPECT_FLOAT_EQ(static_cast<float>(src1[0]), 7.0F);
    EXPECT_EQ(mask, 3);
    EXPECT_EQ(part, PART_EVEN);
    dst.fill(4);
}
} // namespace

TEST(AscExpSub9201, RefAivCallsVexpdifWithPartEvenAndWritesDestination)
{
    vector_half dst{};
    vector_half src0{};
    vector_half src1{};
    vector_bool mask{};
    dst.fill(0);
    src0.fill(11);
    src1.fill(7);
    mask = 3;

    MOCKER_CPP(vexpdif, void(vector_half&, vector_half, vector_half, vector_bool, int32_t))
        .times(1)
        .will(invoke(vexpdif_half_Stub));

    const auto priorCoreType = g_coreType;
    g_coreType = C_API_AIV_TYPE;
    asc_exp_sub(dst, src0, src1, mask);
    g_coreType = priorCoreType;

    EXPECT_FLOAT_EQ(static_cast<float>(dst[0]), 4.0F);
    GlobalMockObject::verify();
}

TEST(AscExpSub9201, ReturnAivCallsVexpdifWithPartEvenAndReturnsDestination)
{
    vector_half src0{};
    vector_half src1{};
    vector_bool mask{};
    src0.fill(11);
    src1.fill(7);
    mask = 3;

    MOCKER_CPP(vexpdif, void(vector_half&, vector_half, vector_half, vector_bool, int32_t))
        .times(1)
        .will(invoke(vexpdif_half_Stub));

    const auto priorCoreType = g_coreType;
    g_coreType = C_API_AIV_TYPE;
    vector_half result = asc_exp_sub(src0, src1, mask);
    g_coreType = priorCoreType;

    EXPECT_FLOAT_EQ(static_cast<float>(result[0]), 4.0F);
    GlobalMockObject::verify();
}

TEST(AscExpSub9201, RefAicDoesNotCallVexpdif)
{
    vector_half dst{};
    vector_half src0{};
    vector_half src1{};
    vector_bool mask{};
    dst.fill(9);
    src0.fill(11);
    src1.fill(7);
    mask = 3;

    MOCKER_CPP(vexpdif, void(vector_half&, vector_half, vector_half, vector_bool, int32_t)).times(0);

    const auto priorCoreType = g_coreType;
    g_coreType = C_API_AIC_TYPE;
    asc_exp_sub(dst, src0, src1, mask);
    g_coreType = priorCoreType;

    EXPECT_FLOAT_EQ(static_cast<float>(dst[0]), 9.0F);
    GlobalMockObject::verify();
}

TEST(AscExpSub9201, ReturnAicDoesNotCallVexpdif)
{
    vector_half src0{};
    vector_half src1{};
    vector_bool mask{};
    src0.fill(11);
    src1.fill(7);
    mask = 3;

    MOCKER_CPP(vexpdif, void(vector_half&, vector_half, vector_half, vector_bool, int32_t)).times(0);

    const auto priorCoreType = g_coreType;
    g_coreType = C_API_AIC_TYPE;
    (void)asc_exp_sub(src0, src1, mask);
    g_coreType = priorCoreType;

    GlobalMockObject::verify();
}
