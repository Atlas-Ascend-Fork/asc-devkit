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
#include "c_api/stub/cce_stub.h"
#include "c_api/asc_simd.h"

class TestTransto5HDCAPI : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

namespace {
void scatter_vnchwconv_b8_stub_repeat(
    ub_addr8_t dst, ub_addr8_t src, uint8_t repeat, uint16_t dst_stride, uint16_t src_stride, bool dst_high_half,
    bool src_high_half)
{
    EXPECT_EQ(ub_addr8_t::VA0, dst);
    EXPECT_EQ(ub_addr8_t::VA2, src);
    EXPECT_EQ(repeat, static_cast<uint8_t>(2));
    EXPECT_EQ(dst_stride, static_cast<uint16_t>(3));
    EXPECT_EQ(src_stride, static_cast<uint16_t>(4));
    EXPECT_EQ(dst_high_half, true);
    EXPECT_EQ(src_high_half, false);
}

void scatter_vnchwconv_b16_stub_repeat(
    ub_addr8_t dst, ub_addr8_t src, uint8_t repeat, uint16_t dst_stride, uint16_t src_stride)
{
    EXPECT_EQ(ub_addr8_t::VA2, dst);
    EXPECT_EQ(ub_addr8_t::VA4, src);
    EXPECT_EQ(repeat, static_cast<uint8_t>(5));
    EXPECT_EQ(dst_stride, static_cast<uint16_t>(6));
    EXPECT_EQ(src_stride, static_cast<uint16_t>(7));
}

void scatter_vnchwconv_b32_stub_repeat(
    ub_addr8_t dst, ub_addr8_t src, uint8_t repeat, uint16_t dst_stride, uint16_t src_stride)
{
    EXPECT_EQ(ub_addr8_t::VA4, dst);
    EXPECT_EQ(ub_addr8_t::VA6, src);
    EXPECT_EQ(repeat, static_cast<uint8_t>(8));
    EXPECT_EQ(dst_stride, static_cast<uint16_t>(9));
    EXPECT_EQ(src_stride, static_cast<uint16_t>(10));
}
} // namespace

TEST_F(TestTransto5HDCAPI, asc_transto5hd_b8_repeat_Succ)
{
    uint8_t repeat = 2;
    uint16_t dst_stride = 3;
    uint16_t src_stride = 4;
    bool dst_high_half = true;
    bool src_high_half = false;

    MOCKER_CPP(scatter_vnchwconv_b8, void(ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t, bool, bool))
        .times(1)
        .will(invoke(scatter_vnchwconv_b8_stub_repeat));

    asc_transto5hd_b8(ub_addr8_t::VA0, ub_addr8_t::VA2, repeat, dst_stride, src_stride, dst_high_half, src_high_half);
    GlobalMockObject::verify();
}

TEST_F(TestTransto5HDCAPI, asc_transto5hd_b8_repeat_sync_Succ)
{
    uint8_t repeat = 2;
    uint16_t dst_stride = 3;
    uint16_t src_stride = 4;
    bool dst_high_half = true;
    bool src_high_half = false;

    MOCKER_CPP(scatter_vnchwconv_b8, void(ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t, bool, bool))
        .times(1)
        .will(invoke(scatter_vnchwconv_b8_stub_repeat));

    asc_transto5hd_b8_sync(
        ub_addr8_t::VA0, ub_addr8_t::VA2, repeat, dst_stride, src_stride, dst_high_half, src_high_half);
    GlobalMockObject::verify();
}

TEST_F(TestTransto5HDCAPI, asc_transto5hd_b16_repeat_Succ)
{
    uint8_t repeat = 5;
    uint16_t dst_stride = 6;
    uint16_t src_stride = 7;

    MOCKER_CPP(scatter_vnchwconv_b16, void(ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t))
        .times(1)
        .will(invoke(scatter_vnchwconv_b16_stub_repeat));

    asc_transto5hd_b16(ub_addr8_t::VA2, ub_addr8_t::VA4, repeat, dst_stride, src_stride);
    GlobalMockObject::verify();
}

TEST_F(TestTransto5HDCAPI, asc_transto5hd_b16_repeat_sync_Succ)
{
    uint8_t repeat = 5;
    uint16_t dst_stride = 6;
    uint16_t src_stride = 7;

    MOCKER_CPP(scatter_vnchwconv_b16, void(ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t))
        .times(1)
        .will(invoke(scatter_vnchwconv_b16_stub_repeat));

    asc_transto5hd_b16_sync(ub_addr8_t::VA2, ub_addr8_t::VA4, repeat, dst_stride, src_stride);
    GlobalMockObject::verify();
}

TEST_F(TestTransto5HDCAPI, asc_transto5hd_b32_repeat_Succ)
{
    uint8_t repeat = 8;
    uint16_t dst_stride = 9;
    uint16_t src_stride = 10;

    MOCKER_CPP(scatter_vnchwconv_b32, void(ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t))
        .times(1)
        .will(invoke(scatter_vnchwconv_b32_stub_repeat));

    asc_transto5hd_b32(ub_addr8_t::VA4, ub_addr8_t::VA6, repeat, dst_stride, src_stride);
    GlobalMockObject::verify();
}

TEST_F(TestTransto5HDCAPI, asc_transto5hd_b32_repeat_sync_Succ)
{
    uint8_t repeat = 8;
    uint16_t dst_stride = 9;
    uint16_t src_stride = 10;

    MOCKER_CPP(scatter_vnchwconv_b32, void(ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t))
        .times(1)
        .will(invoke(scatter_vnchwconv_b32_stub_repeat));

    asc_transto5hd_b32_sync(ub_addr8_t::VA4, ub_addr8_t::VA6, repeat, dst_stride, src_stride);
    GlobalMockObject::verify();
}

// Every (dst, src) pair with dst != src must reach the matching scatter_vnchwconv
// instruction with the address, repeat and stride arguments forwarded unchanged.
namespace {
struct Transto5hdExpectation {
    ub_addr8_t dst;
    ub_addr8_t src;
    bool dstHighHalf;
    bool srcHighHalf;
} pairExpectation;

constexpr uint8_t pairRepeat = 2;
constexpr uint16_t pairDstStride = 3;
constexpr uint16_t pairSrcStride = 4;

void checkPairCall(ub_addr8_t dst, ub_addr8_t src, uint8_t repeat, uint16_t dstStride, uint16_t srcStride)
{
    EXPECT_EQ(pairExpectation.dst, dst);
    EXPECT_EQ(pairExpectation.src, src);
    EXPECT_EQ(pairRepeat, repeat);
    EXPECT_EQ(pairDstStride, dstStride);
    EXPECT_EQ(pairSrcStride, srcStride);
}

void scatter_vnchwconv_b16_stub_pair(
    ub_addr8_t dst, ub_addr8_t src, uint8_t repeat, uint16_t dstStride, uint16_t srcStride)
{
    checkPairCall(dst, src, repeat, dstStride, srcStride);
}

void scatter_vnchwconv_b32_stub_pair(
    ub_addr8_t dst, ub_addr8_t src, uint8_t repeat, uint16_t dstStride, uint16_t srcStride)
{
    checkPairCall(dst, src, repeat, dstStride, srcStride);
}

void scatter_vnchwconv_b8_stub_pair(
    ub_addr8_t dst, ub_addr8_t src, uint8_t repeat, uint16_t dstStride, uint16_t srcStride, bool dstHighHalf,
    bool srcHighHalf)
{
    checkPairCall(dst, src, repeat, dstStride, srcStride);
    EXPECT_EQ(pairExpectation.dstHighHalf, dstHighHalf);
    EXPECT_EQ(pairExpectation.srcHighHalf, srcHighHalf);
}

void expectPair(ub_addr8_t dst, ub_addr8_t src, bool dstHighHalf, bool srcHighHalf)
{
    pairExpectation = {dst, src, dstHighHalf, srcHighHalf};
}
} // namespace

#define TEST_ASC_TRANSTO5HD_PAIR(dstName, srcName)                                                              \
    TEST_F(TestTransto5HDCAPI, asc_transto5hd_b16_##dstName##_##srcName##_Succ)                                 \
    {                                                                                                           \
        expectPair(ub_addr8_t::dstName, ub_addr8_t::srcName, false, false);                                     \
        MOCKER_CPP(scatter_vnchwconv_b16, void(ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t))            \
            .times(1)                                                                                           \
            .will(invoke(scatter_vnchwconv_b16_stub_pair));                                                     \
        asc_transto5hd_b16(ub_addr8_t::dstName, ub_addr8_t::srcName, pairRepeat, pairDstStride, pairSrcStride); \
        GlobalMockObject::verify();                                                                             \
    }                                                                                                           \
                                                                                                                \
    TEST_F(TestTransto5HDCAPI, asc_transto5hd_b32_##dstName##_##srcName##_Succ)                                 \
    {                                                                                                           \
        expectPair(ub_addr8_t::dstName, ub_addr8_t::srcName, false, false);                                     \
        MOCKER_CPP(scatter_vnchwconv_b32, void(ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t))            \
            .times(1)                                                                                           \
            .will(invoke(scatter_vnchwconv_b32_stub_pair));                                                     \
        asc_transto5hd_b32(ub_addr8_t::dstName, ub_addr8_t::srcName, pairRepeat, pairDstStride, pairSrcStride); \
        GlobalMockObject::verify();                                                                             \
    }                                                                                                           \
                                                                                                                \
    TEST_F(TestTransto5HDCAPI, asc_transto5hd_b8_##dstName##_##srcName##_low_low_Succ)                          \
    {                                                                                                           \
        expectPair(ub_addr8_t::dstName, ub_addr8_t::srcName, false, false);                                     \
        MOCKER_CPP(scatter_vnchwconv_b8, void(ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t, bool, bool)) \
            .times(1)                                                                                           \
            .will(invoke(scatter_vnchwconv_b8_stub_pair));                                                      \
        asc_transto5hd_b8(                                                                                      \
            ub_addr8_t::dstName, ub_addr8_t::srcName, pairRepeat, pairDstStride, pairSrcStride, false, false);  \
        GlobalMockObject::verify();                                                                             \
    }                                                                                                           \
                                                                                                                \
    TEST_F(TestTransto5HDCAPI, asc_transto5hd_b8_##dstName##_##srcName##_low_high_Succ)                         \
    {                                                                                                           \
        expectPair(ub_addr8_t::dstName, ub_addr8_t::srcName, false, true);                                      \
        MOCKER_CPP(scatter_vnchwconv_b8, void(ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t, bool, bool)) \
            .times(1)                                                                                           \
            .will(invoke(scatter_vnchwconv_b8_stub_pair));                                                      \
        asc_transto5hd_b8(                                                                                      \
            ub_addr8_t::dstName, ub_addr8_t::srcName, pairRepeat, pairDstStride, pairSrcStride, false, true);   \
        GlobalMockObject::verify();                                                                             \
    }                                                                                                           \
                                                                                                                \
    TEST_F(TestTransto5HDCAPI, asc_transto5hd_b8_##dstName##_##srcName##_high_low_Succ)                         \
    {                                                                                                           \
        expectPair(ub_addr8_t::dstName, ub_addr8_t::srcName, true, false);                                      \
        MOCKER_CPP(scatter_vnchwconv_b8, void(ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t, bool, bool)) \
            .times(1)                                                                                           \
            .will(invoke(scatter_vnchwconv_b8_stub_pair));                                                      \
        asc_transto5hd_b8(                                                                                      \
            ub_addr8_t::dstName, ub_addr8_t::srcName, pairRepeat, pairDstStride, pairSrcStride, true, false);   \
        GlobalMockObject::verify();                                                                             \
    }                                                                                                           \
                                                                                                                \
    TEST_F(TestTransto5HDCAPI, asc_transto5hd_b8_##dstName##_##srcName##_high_high_Succ)                        \
    {                                                                                                           \
        expectPair(ub_addr8_t::dstName, ub_addr8_t::srcName, true, true);                                       \
        MOCKER_CPP(scatter_vnchwconv_b8, void(ub_addr8_t, ub_addr8_t, uint8_t, uint16_t, uint16_t, bool, bool)) \
            .times(1)                                                                                           \
            .will(invoke(scatter_vnchwconv_b8_stub_pair));                                                      \
        asc_transto5hd_b8(                                                                                      \
            ub_addr8_t::dstName, ub_addr8_t::srcName, pairRepeat, pairDstStride, pairSrcStride, true, true);    \
        GlobalMockObject::verify();                                                                             \
    }

TEST_ASC_TRANSTO5HD_PAIR(VA0, VA2);
TEST_ASC_TRANSTO5HD_PAIR(VA0, VA4);
TEST_ASC_TRANSTO5HD_PAIR(VA0, VA6);
TEST_ASC_TRANSTO5HD_PAIR(VA2, VA0);
TEST_ASC_TRANSTO5HD_PAIR(VA2, VA4);
TEST_ASC_TRANSTO5HD_PAIR(VA2, VA6);
TEST_ASC_TRANSTO5HD_PAIR(VA4, VA0);
TEST_ASC_TRANSTO5HD_PAIR(VA4, VA2);
TEST_ASC_TRANSTO5HD_PAIR(VA4, VA6);
TEST_ASC_TRANSTO5HD_PAIR(VA6, VA0);
TEST_ASC_TRANSTO5HD_PAIR(VA6, VA2);
TEST_ASC_TRANSTO5HD_PAIR(VA6, VA4);
