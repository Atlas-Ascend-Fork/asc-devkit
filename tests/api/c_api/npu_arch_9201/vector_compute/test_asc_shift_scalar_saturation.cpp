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
#include <gtest/gtest.h>
#include <mockcpp/mockcpp.hpp>
#include "tests/api/c_api/stub/cce_stub.h"
#include "c_api/reg_compute/compute/reg_logic.h"

namespace {
template <typename Data>
class TestAscShiftScalarSaturation : public testing::Test {
protected:
    static constexpr bool BYTE = sizeof(typename Data::value_type) == 1;
    static constexpr uint16_t LIMIT = BYTE ? UINT8_MAX : UINT16_MAX;

    inline static uint16_t expectedAmount;

    static void CheckOperand(Data& dst, Data src, uint16_t amount, vector_bool mask, Literal mode)
    {
        EXPECT_EQ(amount, expectedAmount);
        EXPECT_EQ(mask, 3);
        EXPECT_EQ(mode, MODE_ZEROING);
        dst = src;
    }

    template <typename Count>
    static void Check(Count shift, uint16_t expected)
    {
        SCOPED_TRACE(static_cast<int32_t>(shift));
        expectedAmount = expected;
        Data src{};
        Data dst{};
        const vector_bool mask = 3;
        using Instr = void(Data&, Data, uint16_t, vector_bool, Literal);
        MOCKER_CPP(vshls, Instr).times(shift < 0 ? 0 : 2).will(invoke(CheckOperand));
        MOCKER_CPP(vshrs, Instr).times(shift < 0 ? 2 : 0).will(invoke(CheckOperand));
        asc_shiftleft_scalar(dst, src, shift, mask);
        (void)asc_shiftleft_scalar(src, shift, mask);
        GlobalMockObject::verify();

        MOCKER_CPP(vshrs, Instr).times(shift < 0 ? 0 : 2).will(invoke(CheckOperand));
        MOCKER_CPP(vshls, Instr).times(shift < 0 ? 2 : 0).will(invoke(CheckOperand));
        asc_shiftright_scalar(dst, src, shift, mask);
        (void)asc_shiftright_scalar(src, shift, mask);
        GlobalMockObject::verify();
    }
};

using NarrowData = testing::Types<vector_int8_t, vector_uint8_t, vector_int16_t, vector_uint16_t>;
TYPED_TEST_SUITE(TestAscShiftScalarSaturation, NarrowData);

TYPED_TEST(TestAscShiftScalarSaturation, Int16Compatibility)
{
    for (int16_t shift : {254, 255, 256, 257, 512, 513, 32767, -32768}) {
        const auto amount = shift < 0 ? -static_cast<int32_t>(shift) : shift;
        const uint16_t expected = this->BYTE && amount > 255 ? 255 : amount;
        this->Check(shift, expected);
        if (shift > 0) {
            this->Check(static_cast<int16_t>(-shift), expected);
        }
    }
}

TYPED_TEST(TestAscShiftScalarSaturation, Int32Boundaries)
{
    this->Check(254, 254);
    this->Check(-257, this->BYTE ? 255 : 257);
    this->Check(65534, this->BYTE ? 255 : 65534);
    for (int32_t shift : {65535, -65535, 65536, -65536, 65537, -65537, INT32_MIN, INT32_MAX}) {
        this->Check(shift, this->LIMIT);
    }
}
} // namespace
