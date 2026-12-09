/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef VERIFY_SINGLE_HEADER
#include "include/tensor_api/tensor.h"
#else
#include "include/tensor_api/arch/atomic/dma_atomic.h"
#include "include/tensor_api/arch/atomic/scalar_atomic_op.h"
#include "include/tensor_api/arch/cube/mmad_compute_config/mmad_compute_config.h"
#include "include/tensor_api/arch/scalar_compute/scalar_compute_bit.h"
#include "include/tensor_api/arch/scalar_compute/scalar_load_store.h"
#include "include/tensor_api/arch/sync/block_sync.h"
#include "include/tensor_api/arch/sync/data_barrier.h"
#include "include/tensor_api/arch/sync/mutex.h"
#include "include/tensor_api/arch/sync/sync_pipe.h"
#include "include/tensor_api/arch/vector/set_copy_pad_val.h"
#endif

// 融合编译场景下 host 侧不定义 __NPU_ARCH__，本用例保证对外声明在 host 侧可见。
// cache_control.h、data_fill.h 与 utils.h 依赖聚合入口先引入基础定义，仅在普通模式下覆盖。
static void test_host_tensor_api_atomic()
{
    using asc::te::atomic_add;
    using asc::te::atomic_and;
    using asc::te::atomic_cas;
    using asc::te::atomic_dec;
    using asc::te::atomic_exch;
    using asc::te::atomic_inc;
    using asc::te::atomic_max;
    using asc::te::atomic_min;
    using asc::te::atomic_or;
    using asc::te::atomic_sub;
    using asc::te::atomic_xor;
    using asc::te::disable_dma_atomic;
    using asc::te::set_atomic_add;
    using asc::te::set_atomic_max;
    using asc::te::set_atomic_min;
}

#ifndef VERIFY_SINGLE_HEADER
static void test_host_tensor_api_cache_control()
{
    using asc::te::clean_target;
    using asc::te::datacache_clean;
    using asc::te::datacache_clean_and_invalid;
    using asc::te::datacache_clean_and_invalid_line;
    using asc::te::datacache_preload;
    using asc::te::disable_scalar_ub_dcache;
    using asc::te::enable_scalar_ub_dcache;
    using asc::te::get_icache_preload_status;
    using asc::te::get_scalar_load_cache_mode;
    using asc::te::get_scalar_store_cache_mode;
    using asc::te::icache_preload;
    using asc::te::load_l2_cache_mode;
    using asc::te::set_scalar_cache_mode;
    using asc::te::store_l2_cache_mode;
}
#endif

static void test_host_tensor_api_cube()
{
#ifndef VERIFY_SINGLE_HEADER
    using asc::te::fill;
    using asc::te::fill_params;
#endif
    using asc::te::disable_hf32;
    using asc::te::enable_hf32;
    using asc::te::hf32_round_mode;
    using asc::te::mmad_direction;
    using asc::te::set_hf32_round_mode;
    using asc::te::set_mmad_direction;
}

static void test_host_tensor_api_scalar_compute()
{
    using asc::te::clear_nthbit;
    using asc::te::clz;
    using asc::te::ffs;
    using asc::te::ffz;
    using asc::te::load_dev;
    using asc::te::popc;
    using asc::te::set_nthbit;
    using asc::te::sflbits;
    using asc::te::store_dev;
    using asc::te::zero_bits_cnt;
}

static void test_host_tensor_api_sync()
{
    using asc::te::lock_guard;
    using asc::te::mutex;
    using asc::te::mutex_id;
    using asc::te::sync_block_arrive;
    using asc::te::sync_block_wait;
    using asc::te::sync_data_barrier;
    using asc::te::sync_inter_arrive;
    using asc::te::sync_inter_wait;
    using asc::te::sync_intra_arrive;
    using asc::te::sync_intra_wait;
    using asc::te::sync_pipe;
    using asc::te::sync_subblock_arrive;
    using asc::te::sync_subblock_wait;
}

static void test_host_tensor_api_vector() { using asc::te::set_copy_pad_val; }

#ifndef VERIFY_SINGLE_HEADER
static void test_host_tensor_api_utils()
{
    using asc::te::get_arch_version;
    using asc::te::get_core_id;
    using asc::te::get_phy_buf_addr;
    using asc::te::get_phy_stack_base;
    using asc::te::get_program_counter;
    using asc::te::get_saturation_flag;
    using asc::te::get_saturation_strategy;
    using asc::te::get_smmu_tag_version;
    using asc::te::get_squeeze_status;
    using asc::te::get_sub_block_id;
    using asc::te::get_sub_block_num;
    using asc::te::get_sys_virtual_base;
    using asc::te::get_system_cycle;
    using asc::te::get_vf_len;
    using asc::te::init_soc_state;
    using asc::te::nop;
    using asc::te::override_strategy;
    using asc::te::saturation_mode;
    using asc::te::set_saturation_flag;
    using asc::te::set_saturation_strategy;
}
#endif
