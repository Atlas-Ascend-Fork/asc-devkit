/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#if !defined(ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS)
#warning \
    "impl/c_api/reg_base_impl/npu_arch_3510/sync_intf_impl.h is an internal header file and must not be used directly. Functions or variables defined in this file maybe removed in the future. Please use "#include "c_api/asc_simd.h"" and use public functions or variables defined in interface headers files."
#define ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#define UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC
#endif

#ifndef IMPL_C_API_REG_BASE_IMPL_NPU_ARCH_3510_SYNC_INTF_IMPL_H
#define IMPL_C_API_REG_BASE_IMPL_NPU_ARCH_3510_SYNC_INTF_IMPL_H

#include "impl/c_api/reg_base_impl/utils_impl.h"

ASC_DEPRECATED(9.2.0, "2027/09/07", asc_sync)
__aicore__ inline void asc_sync_vec() { pipe_barrier(pipe_t::PIPE_ALL); }

__aicore__ inline void asc_sync_block_arrive(pipe_t pipe, int64_t flag_id)
{
    constexpr uint16_t SYNC_MODE_SHIFT_VALUE = 4;
    constexpr uint16_t SYNC_FLAG_SHIFT_VALUE = 8;
    uint16_t mode = 0x02;
    uint64_t config = (0x1 + ((mode & 0x3) << SYNC_MODE_SHIFT_VALUE) + ((flag_id & 0xf) << SYNC_FLAG_SHIFT_VALUE));

    if ASC_IS_AIC {
        if (pipe == pipe_t::PIPE_M) {
            ffts_cross_core_sync(pipe_t::PIPE_M, config);
        } else if (pipe == pipe_t::PIPE_MTE1) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE1, config);
        } else if (pipe == pipe_t::PIPE_MTE2) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE2, config);
        } else if (pipe == pipe_t::PIPE_FIX) {
            ffts_cross_core_sync(pipe_t::PIPE_FIX, config);
        }
    } else if ASC_IS_AIV {
        if (pipe == pipe_t::PIPE_MTE2) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE2, config);
        } else if (pipe == pipe_t::PIPE_MTE3) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE3, config);
        } else if (pipe == pipe_t::PIPE_V) {
            ffts_cross_core_sync(pipe_t::PIPE_V, config);
        }
    }
}

__aicore__ inline void asc_sync_subblock_arrive(pipe_t pipe, int64_t flag_id)
{
    constexpr uint16_t SYNC_MODE_SHIFT_VALUE = 4;
    constexpr uint16_t SYNC_FLAG_SHIFT_VALUE = 8;
    uint16_t mode = 0x01;
    uint64_t config = (0x1 + ((mode & 0x3) << SYNC_MODE_SHIFT_VALUE) + ((flag_id & 0xf) << SYNC_FLAG_SHIFT_VALUE));

    if ASC_IS_AIC {
        if (pipe == pipe_t::PIPE_M) {
            ffts_cross_core_sync(pipe_t::PIPE_M, config);
        } else if (pipe == pipe_t::PIPE_MTE1) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE1, config);
        } else if (pipe == pipe_t::PIPE_MTE2) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE2, config);
        } else if (pipe == pipe_t::PIPE_FIX) {
            ffts_cross_core_sync(pipe_t::PIPE_FIX, config);
        }
    } else if ASC_IS_AIV {
        if (pipe == pipe_t::PIPE_MTE2) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE2, config);
        } else if (pipe == pipe_t::PIPE_MTE3) {
            ffts_cross_core_sync(pipe_t::PIPE_MTE3, config);
        } else if (pipe == pipe_t::PIPE_V) {
            ffts_cross_core_sync(pipe_t::PIPE_V, config);
        }
    }
}

__aicore__ inline void asc_sync_intra_arrive(pipe_t pipe, uint64_t sync_id)
{
    if ASC_IS_AIC {
        if (pipe == pipe_t::PIPE_S) {
            set_intra_block(pipe_t::PIPE_S, sync_id);
        } else if (pipe == pipe_t::PIPE_M) {
            set_intra_block(pipe_t::PIPE_M, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE1) {
            set_intra_block(pipe_t::PIPE_MTE1, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE2) {
            set_intra_block(pipe_t::PIPE_MTE2, sync_id);
        } else if (pipe == pipe_t::PIPE_FIX) {
            set_intra_block(pipe_t::PIPE_FIX, sync_id);
        }
    } else if ASC_IS_AIV {
        if (pipe == pipe_t::PIPE_S) {
            set_intra_block(pipe_t::PIPE_S, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE2) {
            set_intra_block(pipe_t::PIPE_MTE2, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE3) {
            set_intra_block(pipe_t::PIPE_MTE3, sync_id);
        } else if (pipe == pipe_t::PIPE_V) {
            set_intra_block(pipe_t::PIPE_V, sync_id);
        }
    }
}

__aicore__ inline void asc_sync_intra_wait(pipe_t pipe, uint64_t sync_id)
{
    if ASC_IS_AIC {
        if (pipe == pipe_t::PIPE_S) {
            wait_intra_block(pipe_t::PIPE_S, sync_id);
        } else if (pipe == pipe_t::PIPE_M) {
            wait_intra_block(pipe_t::PIPE_M, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE1) {
            wait_intra_block(pipe_t::PIPE_MTE1, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE2) {
            wait_intra_block(pipe_t::PIPE_MTE2, sync_id);
        } else if (pipe == pipe_t::PIPE_FIX) {
            wait_intra_block(pipe_t::PIPE_FIX, sync_id);
        }
    } else if ASC_IS_AIV {
        if (pipe == pipe_t::PIPE_S) {
            wait_intra_block(pipe_t::PIPE_S, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE2) {
            wait_intra_block(pipe_t::PIPE_MTE2, sync_id);
        } else if (pipe == pipe_t::PIPE_MTE3) {
            wait_intra_block(pipe_t::PIPE_MTE3, sync_id);
        } else if (pipe == pipe_t::PIPE_V) {
            wait_intra_block(pipe_t::PIPE_V, sync_id);
        }
    }
}

__aicore__ inline void asc_sync_subblock_wait(pipe_t pipe, int64_t flag_id)
{
    asc_sync_wait_flag_dev_impl(pipe, flag_id);
}

__aicore__ inline void asc_sync_block_wait(pipe_t pipe, int64_t flag_id) { asc_sync_wait_flag_dev_impl(pipe, flag_id); }

#endif

#if defined(UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC)
#undef ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#undef UNDEF_ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS_ASCENDC
#endif
