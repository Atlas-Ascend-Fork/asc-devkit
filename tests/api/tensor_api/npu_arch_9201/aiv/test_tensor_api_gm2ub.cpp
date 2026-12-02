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
#include "tensor_api/stub/cce_stub.h"
#include "tensor_api/tensor.h"

TEST(TensorCopyGmToUb9201, ForwardsPreLoadIgnoreSyncToInstruction)
{
    using namespace asc::te;
    alignas(32) uint8_t src[32]{};
    alignas(32) uint8_t dst[32]{};
    auto layout = make_layout(make_shape(32), make_stride(1));
    auto global = make_tensor(make_mem_ptr<location::gm>(src), layout);
    auto local = make_tensor(make_mem_ptr<location::ub>(dst), layout);

    reset_copy_gm_to_ubuf_align_v2_stub_state();
    copy(local, global);
    EXPECT_EQ(g_copy_gm_to_ubuf_align_v2_stub_state.call_count, 1U);
    EXPECT_FALSE(g_copy_gm_to_ubuf_align_v2_stub_state.pre_allocation);

    gm_to_ub_params params{};
    params.enable_pre_load_ignore_sync = true;
    reset_copy_gm_to_ubuf_align_v2_stub_state();
    copy(make_copy(copy_gm_to_ub{}).with(params), local, global);
    EXPECT_EQ(g_copy_gm_to_ubuf_align_v2_stub_state.call_count, 1U);
    EXPECT_TRUE(g_copy_gm_to_ubuf_align_v2_stub_state.pre_allocation);
    EXPECT_FALSE(g_copy_gm_to_ubuf_align_v2_stub_state.non_eod_ctrl);
    reset_copy_gm_to_ubuf_align_v2_stub_state();
}
