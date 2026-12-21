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
#include "tensor_api/stub/cce_stub.h"
#include "tensor_api/tensor.h"

namespace {
using namespace asc::te;

class tensor_copy_from_ub_9201 : public testing::Test {
protected:
    alignas(32) uint8_t src[4 * 64]{};
    alignas(32) uint8_t dst[4 * 96]{};

    template <typename DstLocation>
    void CopyRegion()
    {
        auto src_layout = make_frame_layout<nd_ext_layout_ptn, layout_trait_default<uint8_t>>(4, 64);
        auto dst_layout = make_frame_layout<nd_ext_layout_ptn, layout_trait_default<uint8_t>>(4, 96);
        auto input = make_tensor(make_mem_ptr<location::ub>(src), src_layout);
        auto output = make_tensor(make_mem_ptr<DstLocation>(dst), dst_layout);
        copy(output, input, make_coord(1, 32), make_coord(0, 32), make_shape(2, 32));
    }
};

TEST_F(tensor_copy_from_ub_9201, UbToGmForwardsByteStrides)
{
    reset_copy_ubuf_to_gm_align_v2_stub_state();
    CopyRegion<location::gm>();
    const auto& state = g_copy_ubuf_to_gm_align_v2_stub_state;
    EXPECT_EQ(state.call_count, 1U);
    EXPECT_EQ(state.src_stride, 64U);
    EXPECT_EQ(state.dst_stride, 96U);
    reset_copy_ubuf_to_gm_align_v2_stub_state();
}

TEST_F(tensor_copy_from_ub_9201, UbToL1ForwardsBlockGaps)
{
    lastTransfer = {};
    CopyRegion<location::l1>();
    EXPECT_EQ(lastTransfer.calls, 1U);
    EXPECT_STREQ(lastTransfer.instruction, "copy_ubuf_to_cbuf");
    EXPECT_EQ(lastTransfer.destination, dst + 128);
    EXPECT_EQ(lastTransfer.source, src + 32);
    EXPECT_EQ(lastTransfer.arguments, (std::array<uint64_t, 32>{0, 2, 1, 1, 2}));
}

TEST_F(tensor_copy_from_ub_9201, UbToUbForwardsBlockGaps)
{
    lastTransfer = {};
    CopyRegion<location::ub>();
    EXPECT_EQ(lastTransfer.calls, 1U);
    EXPECT_STREQ(lastTransfer.instruction, "copy_ubuf_to_ubuf");
    EXPECT_EQ(lastTransfer.destination, dst + 128);
    EXPECT_EQ(lastTransfer.source, src + 32);
    EXPECT_EQ(lastTransfer.arguments, (std::array<uint64_t, 32>{0, 2, 1, 1, 2}));
}
} // namespace
