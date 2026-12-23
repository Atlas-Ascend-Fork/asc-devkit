/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <algorithm>
#include <array>
#include <limits>
#include <type_traits>
#include <gtest/gtest.h>
#include <mockcpp/mockcpp.hpp>
#include "tests/api/c_api/stub/cce_stub.h"
#include "c_api/reg_compute/compute/reg_logic.h"

namespace {
template <typename Data>
class TestAscShiftSigned : public testing::Test {
protected:
    using Signed = std::make_signed_t<typename Data::value_type>;
    using Unsigned = std::make_unsigned_t<Signed>;
    using Counts = std::array<Signed, std::tuple_size<Data>::value>;
    using Amounts = std::array<Unsigned, std::tuple_size<Data>::value>;
    static constexpr int WIDTH = std::numeric_limits<Unsigned>::digits;
    static constexpr vector_bool MASK = 3;

    static Counts CountsInput()
    {
        return {0,
                1,
                -1,
                WIDTH,
                -WIDTH,
                WIDTH + 1,
                -WIDTH - 1,
                std::numeric_limits<Signed>::min(),
                std::numeric_limits<Signed>::max()};
    }

    static Amounts Forward()
    {
        return {0, 1, 0, WIDTH, 0, WIDTH + 1, 0, 0, static_cast<Unsigned>(std::numeric_limits<Signed>::max())};
    }

    static Amounts Reverse()
    {
        return {0, 0, 1, 0, WIDTH, 0, WIDTH + 1, static_cast<Unsigned>(std::numeric_limits<Signed>::min()), 0};
    }

    static void MaxZero(Counts& dst, Counts src, Signed zero, vector_bool mask, Literal mode)
    {
        EXPECT_EQ(src, CountsInput());
        EXPECT_EQ(zero, 0);
        EXPECT_EQ(mask, MASK);
        EXPECT_EQ(mode, MODE_ZEROING);
        const auto forward = Forward();
        std::copy(forward.begin(), forward.end(), dst.begin());
    }

    static void Subtract(Amounts& dst, Amounts forward, Amounts original, vector_bool mask, Literal mode)
    {
        EXPECT_EQ(forward, Forward());
        const auto counts = CountsInput();
        for (size_t i = 0; i < counts.size(); ++i) {
            EXPECT_EQ(original[i], static_cast<Unsigned>(counts[i]));
        }
        EXPECT_EQ(mask, MASK);
        EXPECT_EQ(mode, MODE_ZEROING);
        dst = Reverse();
    }

    // Distinct marker values verify the data path through both shifts and the public result.
    static void FirstShift(Data& dst, Data src, Amounts amounts, vector_bool mask, Literal mode)
    {
        EXPECT_EQ(src, (Data{11}));
        EXPECT_EQ(amounts, Forward());
        EXPECT_EQ(mask, MASK);
        EXPECT_EQ(mode, MODE_ZEROING);
        dst = Data{22};
    }

    static void SecondShift(Data& dst, Data src, Amounts amounts, vector_bool mask, Literal mode)
    {
        EXPECT_EQ(src, (Data{22}));
        EXPECT_EQ(amounts, Reverse());
        EXPECT_EQ(mask, MASK);
        EXPECT_EQ(mode, MODE_ZEROING);
        dst = Data{33};
    }

    static void ExpectShifts(bool left)
    {
        using ShiftFn = void(Data&, Data, Amounts, vector_bool, Literal);
        MOCKER_CPP(vmaxs, void(Counts&, Counts, Signed, vector_bool, Literal)).times(1).will(invoke(MaxZero));
        MOCKER_CPP(vsub, void(Amounts&, Amounts, Amounts, vector_bool, Literal)).times(1).will(invoke(Subtract));
        MOCKER_CPP(vshl, ShiftFn).times(1).will(invoke(left ? FirstShift : SecondShift));
        MOCKER_CPP(vshr, ShiftFn).times(1).will(invoke(left ? SecondShift : FirstShift));
    }

    void TearDown() override { GlobalMockObject::verify(); }
};

using DataTypes =
    testing::Types<vector_int8_t, vector_uint8_t, vector_int16_t, vector_uint16_t, vector_int32_t, vector_uint32_t>;
TYPED_TEST_SUITE(TestAscShiftSigned, DataTypes);

TYPED_TEST(TestAscShiftSigned, LeftDst)
{
    this->ExpectShifts(true);
    TypeParam result{};
    asc_shiftleft(result, TypeParam{11}, this->CountsInput(), this->MASK);
    EXPECT_EQ(result, (TypeParam{33}));
}

TYPED_TEST(TestAscShiftSigned, LeftReturn)
{
    this->ExpectShifts(true);
    const TypeParam result = asc_shiftleft(TypeParam{11}, this->CountsInput(), this->MASK);
    EXPECT_EQ(result, (TypeParam{33}));
}

TYPED_TEST(TestAscShiftSigned, RightDst)
{
    this->ExpectShifts(false);
    TypeParam result{};
    asc_shiftright(result, TypeParam{11}, this->CountsInput(), this->MASK);
    EXPECT_EQ(result, (TypeParam{33}));
}

TYPED_TEST(TestAscShiftSigned, RightReturn)
{
    this->ExpectShifts(false);
    const TypeParam result = asc_shiftright(TypeParam{11}, this->CountsInput(), this->MASK);
    EXPECT_EQ(result, (TypeParam{33}));
}
} // namespace
