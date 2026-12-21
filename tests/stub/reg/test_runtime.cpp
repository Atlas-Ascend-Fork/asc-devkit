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
#include "kernel_operator.h"

#if __NPU_ARCH__ == 9201
TEST(RegRuntime, IpcRegisterBanks)
{
    EXPECT_EQ(get_arch_ver() >> 32, 9201U);
    EXPECT_EQ(get_ipc_reg_7(), 0U);
    EXPECT_EQ(get_ipc_scb_15(), 0U);
    set_ipc_reg_7(UINT64_MAX);
    set_ipc_scb_15(37);
    EXPECT_EQ(get_ipc_reg_7(), UINT64_MAX);
    EXPECT_EQ(get_ipc_scb_15(), 37U);
    EXPECT_EQ(get_ipc_scb_7(), 0U);
    __wait_ast_scb(15, 37, PIPE_V);
}
#endif

TEST(RegRuntime, PitchedTransfer)
{
    uint8_t src[] = {1, 2, 3, 4, 5, 6, 7, 8};
    uint8_t ub[10]{};
    uint8_t dst[6]{};
    copy_gm_to_ubuf_align_v2(ub, src, 0, 2, 3, 0, 0, false, 0, 4, 5);
    EXPECT_EQ(ub[3], 0);
    EXPECT_EQ(ub[5], 5);
    copy_ubuf_to_gm_align_v2(dst, ub, 0, 2, 3, 0, 3, 5);
    EXPECT_EQ(dst[2], 3);
    EXPECT_EQ(dst[3], 5);
    EXPECT_EQ(dst[5], 7);
}

TEST(RegRuntime, EventSlot)
{
    EXPECT_EQ(sff0(uint64_t{7}), 3);
    EXPECT_EQ(sff1(uint64_t{8}), 3);
    EXPECT_EQ(sff0(UINT64_MAX), -1);
    EXPECT_EQ(sff1(uint64_t{0}), -1);
}
