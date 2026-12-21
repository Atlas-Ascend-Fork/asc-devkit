/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef TESTS_API_C_API_STUB_COPY_UBUF_TO_GM_ALIGN_V2_H
#define TESTS_API_C_API_STUB_COPY_UBUF_TO_GM_ALIGN_V2_H

#include "stub_fun.h"

struct CopyUbufToGmAlignV2StubState {
    uint32_t call_count = 0;
    bool rsw_ctrl = false;
    bool rsw_packet_ctrl = false;
    uint8_t rsw_buffset_size = 0;
    uint8_t l2_cache_mode = 0;
    uint64_t dst_stride = 0;
    uint32_t src_stride = 0;
    bool non_eod_ctrl = false;
};

inline CopyUbufToGmAlignV2StubState g_copy_ubuf_to_gm_align_v2_stub_state;

inline void reset_copy_ubuf_to_gm_align_v2_stub_state() { g_copy_ubuf_to_gm_align_v2_stub_state = {}; }

// npu_arch_9201 asc_copy_ub2gm_align uses void* with rsw/non_eod ctrl params.
inline void copy_ubuf_to_gm_align_v2(
    __gm__ void* dst_addr, __ubuf__ void* src_addr, uint8_t sid, uint32_t burst_num, uint32_t burst_len, bool rsw_ctrl,
    bool rsw_packet_ctrl, uint8_t rsw_buffset_size, uint8_t l2_cache_mode, uint64_t burst_dst_stride,
    uint32_t burst_src_stride, bool non_eod_ctrl)
{
    ++g_copy_ubuf_to_gm_align_v2_stub_state.call_count;
    g_copy_ubuf_to_gm_align_v2_stub_state.rsw_ctrl = rsw_ctrl;
    g_copy_ubuf_to_gm_align_v2_stub_state.rsw_packet_ctrl = rsw_packet_ctrl;
    g_copy_ubuf_to_gm_align_v2_stub_state.rsw_buffset_size = rsw_buffset_size;
    g_copy_ubuf_to_gm_align_v2_stub_state.l2_cache_mode = l2_cache_mode;
    g_copy_ubuf_to_gm_align_v2_stub_state.dst_stride = burst_dst_stride;
    g_copy_ubuf_to_gm_align_v2_stub_state.src_stride = burst_src_stride;
    g_copy_ubuf_to_gm_align_v2_stub_state.non_eod_ctrl = non_eod_ctrl;
}

#endif // TESTS_API_C_API_STUB_COPY_UBUF_TO_GM_ALIGN_V2_H
