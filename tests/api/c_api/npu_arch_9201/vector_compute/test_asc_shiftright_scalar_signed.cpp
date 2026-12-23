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
#include <mockcpp/mockcpp.hpp>
#include "tests/api/c_api/stub/cce_stub.h"
#include "c_api/asc_simd.h"

#define TEST_SIGNED_SHIFTRIGHT_BRANCHES(test_name, data_type, api_scalar_type, instr_scalar_type)         \
    TEST(TestScalarShiftRightSignedCApi, test_name##_Positive)                                            \
    {                                                                                                     \
        data_type dst;                                                                                    \
        data_type src;                                                                                    \
        vector_bool mask;                                                                                 \
        api_scalar_type shift = 1;                                                                        \
                                                                                                          \
        MOCKER_CPP(vshrs, void(data_type&, data_type, instr_scalar_type, vector_bool, Literal)).times(2); \
                                                                                                          \
        asc_shiftright_scalar(dst, src, shift, mask);                                                     \
        data_type result = asc_shiftright_scalar(src, shift, mask);                                       \
        (void)result;                                                                                     \
        GlobalMockObject::verify();                                                                       \
    }                                                                                                     \
                                                                                                          \
    TEST(TestScalarShiftRightSignedCApi, test_name##_Zero)                                                \
    {                                                                                                     \
        data_type dst;                                                                                    \
        data_type src;                                                                                    \
        vector_bool mask;                                                                                 \
        api_scalar_type shift = 0;                                                                        \
                                                                                                          \
        MOCKER_CPP(vshrs, void(data_type&, data_type, instr_scalar_type, vector_bool, Literal)).times(2); \
                                                                                                          \
        asc_shiftright_scalar(dst, src, shift, mask);                                                     \
        data_type result = asc_shiftright_scalar(src, shift, mask);                                       \
        (void)result;                                                                                     \
        GlobalMockObject::verify();                                                                       \
    }                                                                                                     \
                                                                                                          \
    TEST(TestScalarShiftRightSignedCApi, test_name##_Negative)                                            \
    {                                                                                                     \
        data_type dst;                                                                                    \
        data_type src;                                                                                    \
        vector_bool mask;                                                                                 \
        api_scalar_type shift = -1;                                                                       \
                                                                                                          \
        MOCKER_CPP(vshls, void(data_type&, data_type, instr_scalar_type, vector_bool, Literal)).times(2); \
                                                                                                          \
        asc_shiftright_scalar(dst, src, shift, mask);                                                     \
        data_type result = asc_shiftright_scalar(src, shift, mask);                                       \
        (void)result;                                                                                     \
        GlobalMockObject::verify();                                                                       \
    }

TEST_SIGNED_SHIFTRIGHT_BRANCHES(ShiftRightUInt8Int16, vector_uint8_t, int16_t, uint16_t)
TEST_SIGNED_SHIFTRIGHT_BRANCHES(ShiftRightInt8Int16, vector_int8_t, int16_t, uint16_t)
TEST_SIGNED_SHIFTRIGHT_BRANCHES(ShiftRightUInt16Int16, vector_uint16_t, int16_t, uint16_t)
TEST_SIGNED_SHIFTRIGHT_BRANCHES(ShiftRightInt16Int16, vector_int16_t, int16_t, uint16_t)
TEST_SIGNED_SHIFTRIGHT_BRANCHES(ShiftRightUInt32Int16, vector_uint32_t, int16_t, uint32_t)
TEST_SIGNED_SHIFTRIGHT_BRANCHES(ShiftRightInt32Int16, vector_int32_t, int16_t, uint32_t)

TEST_SIGNED_SHIFTRIGHT_BRANCHES(ShiftRightUInt8Int32, vector_uint8_t, int32_t, uint16_t)
TEST_SIGNED_SHIFTRIGHT_BRANCHES(ShiftRightInt8Int32, vector_int8_t, int32_t, uint16_t)
TEST_SIGNED_SHIFTRIGHT_BRANCHES(ShiftRightUInt16Int32, vector_uint16_t, int32_t, uint16_t)
TEST_SIGNED_SHIFTRIGHT_BRANCHES(ShiftRightInt16Int32, vector_int16_t, int32_t, uint16_t)
TEST_SIGNED_SHIFTRIGHT_BRANCHES(ShiftRightUInt32Int32, vector_uint32_t, int32_t, uint32_t)
TEST_SIGNED_SHIFTRIGHT_BRANCHES(ShiftRightInt32Int32, vector_int32_t, int32_t, uint32_t)

TEST(TestScalarShiftRightSignedCApi, ShiftRightUInt16LiteralInt32)
{
    vector_uint16_t dst;
    vector_uint16_t src;
    vector_bool mask;

    MOCKER_CPP(vshrs, void(vector_uint16_t&, vector_uint16_t, uint16_t, vector_bool, Literal)).times(4);

    asc_shiftright_scalar(dst, src, 0, mask);
    vector_uint16_t result = asc_shiftright_scalar(src, 0, mask);
    asc_shiftright_scalar(dst, src, 1, mask);
    result = asc_shiftright_scalar(src, 1, mask);
    asc_shiftright_scalar(dst, src, -1, mask);
    result = asc_shiftright_scalar(src, -1, mask);
    (void)result;
    GlobalMockObject::verify();
}

#undef TEST_SIGNED_SHIFTRIGHT_BRANCHES
