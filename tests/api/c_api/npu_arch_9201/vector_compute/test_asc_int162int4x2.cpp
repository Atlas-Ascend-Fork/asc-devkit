/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <type_traits>
#include <vector>
#include <gtest/gtest.h>
#include <mockcpp/mockcpp.hpp>
#include "tests/api/c_api/stub/cce_stub.h"
#include "include/c_api/reg_compute/reg_convert.h"

namespace {
using ConversionCall = void (*)(vector_int4x2_t&, vector_int16_t, vector_bool);

struct ConversionCase {
    const char* name;
    ConversionCall call;
    int32_t saturation;
    int32_t part;
    bool returnsValue;
    int32_t mode = MODE_ZEROING;
};

struct ExpectedInstruction {
    vector_int16_t source{};
    vector_bool mask{};
    int32_t saturation = RS_DISABLE;
    int32_t part = PART_P0;
    int32_t mode = MODE_ZEROING;
    vector_int4x2_t* destination = nullptr;
};

ExpectedInstruction g_expectedInstruction;

vector_int16_t MakeSource()
{
    constexpr int16_t BOUNDARY_VALUES[] = {std::numeric_limits<int16_t>::min(), -9, -8, -1, 0, 1, 7, 8, 9,
                                           std::numeric_limits<int16_t>::max()};
    constexpr size_t BOUNDARY_COUNT = sizeof(BOUNDARY_VALUES) / sizeof(BOUNDARY_VALUES[0]);
    vector_int16_t source{};
    for (size_t i = 0; i < source.size(); ++i) {
        source[i] = BOUNDARY_VALUES[i % BOUNDARY_COUNT];
    }
    return source;
}

vector_int4x2_t MakeInstructionResult()
{
    // Distinct bytes expose a discarded result or a copy to the wrong destination.
    constexpr uint8_t RESULT_PATTERN = 0xa5;
    vector_int4x2_t result{};
    for (size_t i = 0; i < result.size(); ++i) {
        result[i].data = static_cast<uint8_t>(RESULT_PATTERN ^ static_cast<uint8_t>(i));
    }
    return result;
}

void CheckInstruction(
    vector_int4x2_t& dst, vector_int16_t src, vector_bool mask, Literal sat, Literal part, Literal mode)
{
    EXPECT_EQ(src, g_expectedInstruction.source);
    EXPECT_EQ(mask, g_expectedInstruction.mask);
    EXPECT_EQ(sat, g_expectedInstruction.saturation);
    EXPECT_EQ(part, g_expectedInstruction.part);
    EXPECT_EQ(mode, g_expectedInstruction.mode);
    if (mode == MODE_MERGING) {
        EXPECT_EQ(dst[0].data, 0x5a);
    }
    if (g_expectedInstruction.destination != nullptr) {
        EXPECT_EQ(&dst, g_expectedInstruction.destination);
    }
    // Test the wrapper's output propagation, not a software emulation of vcvt s162s4.
    dst = MakeInstructionResult();
}

void ExpectResult(const vector_int4x2_t& actual, const vector_int4x2_t& expected)
{
    for (size_t i = 0; i < actual.size(); ++i) {
        EXPECT_EQ(actual[i].data, expected[i].data) << "packed storage-unit index " << i;
    }
}

template <asc_position_quarter_mode Position, bool Saturate>
void CallReference(vector_int4x2_t& dst, vector_int16_t src, vector_bool mask)
{
    constexpr std::integral_constant<asc_position_quarter_mode, Position> POSITION;
    if constexpr (Saturate) {
        asc_int162int4x2_sat(dst, src, mask, POSITION);
    } else {
        asc_int162int4x2(dst, src, mask, POSITION);
    }
}

template <asc_position_quarter_mode Position, bool Saturate>
void CallReturnValue(vector_int4x2_t& dst, vector_int16_t src, vector_bool mask)
{
    constexpr std::integral_constant<asc_position_quarter_mode, Position> POSITION;
    if constexpr (Saturate) {
        auto result = asc_int162int4x2_sat(src, mask, POSITION);
        static_assert(std::is_same<decltype(result), vector_int4x2_t>::value);
        dst = result;
    } else {
        auto result = asc_int162int4x2(src, mask, POSITION);
        static_assert(std::is_same<decltype(result), vector_int4x2_t>::value);
        dst = result;
    }
}

template <asc_position_quarter_mode Position, bool Saturate>
void CallCast(vector_int4x2_t& dst, vector_int16_t src, vector_bool mask)
{
    constexpr std::integral_constant<asc_position_quarter_mode, Position> POSITION;
    if constexpr (Saturate) {
        asc_cast(dst, src, mask, ASC_CAST_SAT, POSITION);
    } else {
        asc_cast(dst, src, mask, ASC_CAST_NO_SAT, POSITION);
    }
}

template <asc_position_quarter_mode Position, bool Saturate>
void CallMerge(vector_int4x2_t& dst, vector_int16_t src, vector_bool mask)
{
    constexpr std::integral_constant<asc_position_quarter_mode, Position> POSITION;
    if constexpr (Saturate) {
        asc_int162int4x2_sat_merge(dst, src, mask, POSITION);
    } else {
        asc_int162int4x2_merge(dst, src, mask, POSITION);
    }
}

template <asc_position_quarter_mode Position, bool Saturate>
void CallCastMerge(vector_int4x2_t& dst, vector_int16_t src, vector_bool mask)
{
    constexpr std::integral_constant<asc_position_quarter_mode, Position> POSITION;
    if constexpr (Saturate) {
        asc_cast_merge(dst, src, mask, ASC_CAST_SAT, POSITION);
    } else {
        asc_cast_merge(dst, src, mask, ASC_CAST_NO_SAT, POSITION);
    }
}

std::vector<ConversionCase> GetConversionCases()
{
    // Keep the complete overload matrix together for review.
    using Position = asc_position_quarter_mode;
    return {
        {"ReferenceNoSatFirst", CallReference<Position::DISPERSE_FIRST_QUARTER, false>, RS_DISABLE, PART_P0, false},
        {"ReferenceNoSatSecond", CallReference<Position::DISPERSE_SECOND_QUARTER, false>, RS_DISABLE, PART_P1, false},
        {"ReferenceNoSatThird", CallReference<Position::DISPERSE_THIRD_QUARTER, false>, RS_DISABLE, PART_P2, false},
        {"ReferenceNoSatFourth", CallReference<Position::DISPERSE_FOURTH_QUARTER, false>, RS_DISABLE, PART_P3, false},
        {"ReferenceSatFirst", CallReference<Position::DISPERSE_FIRST_QUARTER, true>, RS_ENABLE, PART_P0, false},
        {"ReferenceSatSecond", CallReference<Position::DISPERSE_SECOND_QUARTER, true>, RS_ENABLE, PART_P1, false},
        {"ReferenceSatThird", CallReference<Position::DISPERSE_THIRD_QUARTER, true>, RS_ENABLE, PART_P2, false},
        {"ReferenceSatFourth", CallReference<Position::DISPERSE_FOURTH_QUARTER, true>, RS_ENABLE, PART_P3, false},
        {"ReturnNoSatFirst", CallReturnValue<Position::DISPERSE_FIRST_QUARTER, false>, RS_DISABLE, PART_P0, true},
        {"ReturnNoSatSecond", CallReturnValue<Position::DISPERSE_SECOND_QUARTER, false>, RS_DISABLE, PART_P1, true},
        {"ReturnNoSatThird", CallReturnValue<Position::DISPERSE_THIRD_QUARTER, false>, RS_DISABLE, PART_P2, true},
        {"ReturnNoSatFourth", CallReturnValue<Position::DISPERSE_FOURTH_QUARTER, false>, RS_DISABLE, PART_P3, true},
        {"ReturnSatFirst", CallReturnValue<Position::DISPERSE_FIRST_QUARTER, true>, RS_ENABLE, PART_P0, true},
        {"ReturnSatSecond", CallReturnValue<Position::DISPERSE_SECOND_QUARTER, true>, RS_ENABLE, PART_P1, true},
        {"ReturnSatThird", CallReturnValue<Position::DISPERSE_THIRD_QUARTER, true>, RS_ENABLE, PART_P2, true},
        {"ReturnSatFourth", CallReturnValue<Position::DISPERSE_FOURTH_QUARTER, true>, RS_ENABLE, PART_P3, true},
        {"CastNoSatFirst", CallCast<Position::DISPERSE_FIRST_QUARTER, false>, RS_DISABLE, PART_P0, false},
        {"CastNoSatSecond", CallCast<Position::DISPERSE_SECOND_QUARTER, false>, RS_DISABLE, PART_P1, false},
        {"CastNoSatThird", CallCast<Position::DISPERSE_THIRD_QUARTER, false>, RS_DISABLE, PART_P2, false},
        {"CastNoSatFourth", CallCast<Position::DISPERSE_FOURTH_QUARTER, false>, RS_DISABLE, PART_P3, false},
        {"CastSatFirst", CallCast<Position::DISPERSE_FIRST_QUARTER, true>, RS_ENABLE, PART_P0, false},
        {"CastSatSecond", CallCast<Position::DISPERSE_SECOND_QUARTER, true>, RS_ENABLE, PART_P1, false},
        {"CastSatThird", CallCast<Position::DISPERSE_THIRD_QUARTER, true>, RS_ENABLE, PART_P2, false},
        {"CastSatFourth", CallCast<Position::DISPERSE_FOURTH_QUARTER, true>, RS_ENABLE, PART_P3, false},
        {"MergeNoSatFirst", CallMerge<Position::DISPERSE_FIRST_QUARTER, false>, RS_DISABLE, PART_P0, false,
         MODE_MERGING},
        {"MergeNoSatSecond", CallMerge<Position::DISPERSE_SECOND_QUARTER, false>, RS_DISABLE, PART_P1, false,
         MODE_MERGING},
        {"MergeNoSatThird", CallMerge<Position::DISPERSE_THIRD_QUARTER, false>, RS_DISABLE, PART_P2, false,
         MODE_MERGING},
        {"MergeNoSatFourth", CallMerge<Position::DISPERSE_FOURTH_QUARTER, false>, RS_DISABLE, PART_P3, false,
         MODE_MERGING},
        {"MergeSatFirst", CallMerge<Position::DISPERSE_FIRST_QUARTER, true>, RS_ENABLE, PART_P0, false, MODE_MERGING},
        {"MergeSatSecond", CallMerge<Position::DISPERSE_SECOND_QUARTER, true>, RS_ENABLE, PART_P1, false, MODE_MERGING},
        {"MergeSatThird", CallMerge<Position::DISPERSE_THIRD_QUARTER, true>, RS_ENABLE, PART_P2, false, MODE_MERGING},
        {"MergeSatFourth", CallMerge<Position::DISPERSE_FOURTH_QUARTER, true>, RS_ENABLE, PART_P3, false, MODE_MERGING},
        {"CastMergeNoSatFirst", CallCastMerge<Position::DISPERSE_FIRST_QUARTER, false>, RS_DISABLE, PART_P0, false,
         MODE_MERGING},
        {"CastMergeNoSatSecond", CallCastMerge<Position::DISPERSE_SECOND_QUARTER, false>, RS_DISABLE, PART_P1, false,
         MODE_MERGING},
        {"CastMergeNoSatThird", CallCastMerge<Position::DISPERSE_THIRD_QUARTER, false>, RS_DISABLE, PART_P2, false,
         MODE_MERGING},
        {"CastMergeNoSatFourth", CallCastMerge<Position::DISPERSE_FOURTH_QUARTER, false>, RS_DISABLE, PART_P3, false,
         MODE_MERGING},
        {"CastMergeSatFirst", CallCastMerge<Position::DISPERSE_FIRST_QUARTER, true>, RS_ENABLE, PART_P0, false,
         MODE_MERGING},
        {"CastMergeSatSecond", CallCastMerge<Position::DISPERSE_SECOND_QUARTER, true>, RS_ENABLE, PART_P1, false,
         MODE_MERGING},
        {"CastMergeSatThird", CallCastMerge<Position::DISPERSE_THIRD_QUARTER, true>, RS_ENABLE, PART_P2, false,
         MODE_MERGING},
        {"CastMergeSatFourth", CallCastMerge<Position::DISPERSE_FOURTH_QUARTER, true>, RS_ENABLE, PART_P3, false,
         MODE_MERGING},
    };
}

std::vector<ConversionCase> GetInPlaceCases()
{
    std::vector<ConversionCase> cases;
    for (const auto& testCase : GetConversionCases()) {
        // Returning wrappers have no defined result on AIC; only check in-place no-op calls there.
        if (!testCase.returnsValue) {
            cases.push_back(testCase);
        }
    }
    return cases;
}

class AscInt162Int4x2Test : public testing::TestWithParam<ConversionCase> {
protected:
    void SetUp() override
    {
        originalCoreType_ = g_coreType;
        g_coreType = C_API_AIV_TYPE;
        g_expectedInstruction = {};
        g_expectedInstruction.source = MakeSource();
    }

    void TearDown() override
    {
        g_coreType = originalCoreType_;
        GlobalMockObject::verify();
    }

private:
    int32_t originalCoreType_ = C_API_AIV_TYPE;
};

TEST_P(AscInt162Int4x2Test, ForwardsInstructionArgumentsAndResult)
{
    const auto& testCase = GetParam();
    // vector_bool is a predicate-register index in the host stub, not a lane bitmap.
    constexpr vector_bool MASK_REGISTERS[] = {3, 7};
    constexpr size_t MASK_COUNT = sizeof(MASK_REGISTERS) / sizeof(MASK_REGISTERS[0]);
    g_expectedInstruction.saturation = testCase.saturation;
    g_expectedInstruction.part = testCase.part;
    g_expectedInstruction.mode = testCase.mode;
    const auto expected = MakeInstructionResult();
    MOCKER_CPP(vcvt, void(vector_int4x2_t&, vector_int16_t, vector_bool, Literal, Literal, Literal))
        .expects(exactly(MASK_COUNT))
        .will(invoke(CheckInstruction));

    for (const auto mask : MASK_REGISTERS) {
        SCOPED_TRACE(mask);
        vector_int4x2_t dst{};
        dst[0].data = 0x5a;
        g_expectedInstruction.mask = mask;
        g_expectedInstruction.destination = testCase.returnsValue ? nullptr : &dst;
        testCase.call(dst, g_expectedInstruction.source, mask);
        ExpectResult(dst, expected);
    }
}

class AscInt162Int4x2AicTest : public AscInt162Int4x2Test {};

TEST_P(AscInt162Int4x2AicTest, SkipsInstructionAndPreservesDestination)
{
    const auto& testCase = GetParam();
    constexpr vector_bool MASK_REGISTER = 3;
    g_coreType = C_API_AIC_TYPE;
    const auto expected = MakeInstructionResult();
    auto dst = expected;
    MOCKER_CPP(vcvt, void(vector_int4x2_t&, vector_int16_t, vector_bool, Literal, Literal, Literal)).expects(never());

    testCase.call(dst, g_expectedInstruction.source, MASK_REGISTER);
    ExpectResult(dst, expected);
}

std::string ConversionCaseName(const testing::TestParamInfo<ConversionCase>& info) { return info.param.name; }

INSTANTIATE_TEST_SUITE_P(
    AllModesAndPositions, AscInt162Int4x2Test, testing::ValuesIn(GetConversionCases()), ConversionCaseName);
INSTANTIATE_TEST_SUITE_P(
    InPlaceModesAndPositions, AscInt162Int4x2AicTest, testing::ValuesIn(GetInPlaceCases()), ConversionCaseName);
} // namespace
