/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "../utils/test_compat_datamove_utils.h"

namespace CompatTest {
using TestCompatVectorDatamove = TestCompatDatamoveUtils;

TEST_F(TestCompatVectorDatamove, VectorPublishesPeerMetadataAndRestoresControl)
{
    g_coreType = C_API_AIV_TYPE;
    blockId = oddBlock;
    auto* l1 = reinterpret_cast<void*>(l1Addr);
    asc_copy_ub2l1(l1, src, 2, 3, 1, 2);
    ASSERT_EQ(stores.size(), 1U);
    EXPECT_EQ(stores[0].dst, l1);
    EXPECT_EQ(stores[0].src, src);
    EXPECT_EQ(ctrl, 123U);
    EXPECT_EQ(syncs, (std::vector<Sync>{{PIPE_S, PIPE_MTE3}, {PIPE_MTE3, PIPE_S}}));
    syncs.clear();
    const auto& gm = g_copy_ubuf_to_gm_align_v2_stub_state;
    EXPECT_EQ(gm.call_count, 1U);
    EXPECT_EQ(gm.dst_stride, 160U);
    EXPECT_EQ(gm.src_stride, 128U);
    EXPECT_EQ(indices[1], 1U);
    const auto& msg = messages[0];
    EXPECT_EQ(msg.srcGmAddr, reinterpret_cast<uint64_t>(workspace + l1Offset + l1Addr));
    EXPECT_EQ(msg.dstL1Addr, l1Addr);
    EXPECT_EQ(msg.srcBlockId, oddBlock);
    EXPECT_EQ(msg.dstBlockId, evenBlock);
    EXPECT_EQ(msg.blockCount, 2U);
    EXPECT_EQ(msg.blockLen, 3U);
    EXPECT_EQ(msg.srcGap, 1U);
    EXPECT_EQ(msg.dstGap, 2U);

    g_coreType = C_API_AIC_TYPE;
    asc_copy_l12fb(dst, src, 64);
    ASSERT_EQ(replayed.size(), 1U);
    EXPECT_EQ(replayed[0], l1);
    EXPECT_EQ(indices[0], 1U);
}

TEST_F(TestCompatVectorDatamove, NativeL1CopiesBypassPeerWorkspace)
{
    mixVectorCount = 1;
    g_coreType = C_API_AIV_TYPE;
    asc_copy_ub2l1(dst, src, 96);
    EXPECT_EQ(g_copy_ubuf_to_gm_align_v2_stub_state.call_count, 0U);
    g_coreType = C_API_AIC_TYPE;
    asc_copy_l12fb(dst, src, 64);
    asc_copy_l12ub(dst, src, 1, 2, 3, 0, 0);
    ASSERT_EQ(stores.size(), 2U);
    EXPECT_EQ(stores[0].n, 1);
    EXPECT_EQ(stores[0].m, 3);
    EXPECT_EQ(stores[1].n, 2);
    EXPECT_TRUE(syncs.empty());
}
} // namespace CompatTest
