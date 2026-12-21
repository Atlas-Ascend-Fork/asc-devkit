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
#include "cache_intrinsics.h"
#include "c_api/defs/enum.h"

#define ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS
#if __NPU_ARCH__ == 2201
#include "impl/c_api/memory_base_impl/cache_ctrl_intf_impl.h"
#elif __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 9201
#include "impl/c_api/reg_base_impl/cache_ctrl_intf_impl.h"
#else
#error Unsupported cache architecture
#endif
#undef ASCENDC_C_API_INCLUDE_COMPILER_INTERNAL_HEADERS

namespace {
class CacheCtrl : public testing::Test {
protected:
    void SetUp() override { cacheState = {}; }
    uint64_t buffer = 0;
};

TEST_F(CacheCtrl, Preload)
{
    asc_icache_preload(&buffer, 7);
    EXPECT_EQ(cacheState.address, &buffer);
    EXPECT_EQ(cacheState.offset, 7);
    EXPECT_EQ(cacheState.instructionPreloads, 1U);
    cacheState.status = 3;
    EXPECT_EQ(asc_get_icache_preload_status(), 3);
    asc_datacache_preload(&buffer, 64);
    EXPECT_EQ(cacheState.address, &buffer);
    EXPECT_EQ(cacheState.offset, 64);
    EXPECT_EQ(cacheState.dataPreloads, 1U);
}

TEST_F(CacheCtrl, SingleLine)
{
    __asc_aicore::asc_dcci_single(&buffer);
    EXPECT_EQ(cacheState.line, cache_line_t::SINGLE_CACHE_LINE);
    EXPECT_EQ(cacheState.address, &buffer);
    EXPECT_EQ(cacheState.flushes, 1U);
    cacheState = {};
    asc_ub_dcci_single(&buffer);
    EXPECT_EQ(cacheState.line, cache_line_t::SINGLE_CACHE_LINE);
    EXPECT_EQ(cacheState.address, &buffer);
    EXPECT_EQ(cacheState.flushes, 1U);
}

TEST_F(CacheCtrl, EntireCache)
{
    auto check = [this](void (*flush)(), dcci_dst_t destination) {
        cacheState = {};
        cacheState.line = cache_line_t::SINGLE_CACHE_LINE;
        cacheState.address = &buffer;
        flush();
        EXPECT_EQ(cacheState.flushes, 1U);
        EXPECT_EQ(cacheState.address, nullptr);
        EXPECT_EQ(cacheState.line, cache_line_t::ENTIRE_DATA_CACHE);
        EXPECT_EQ(cacheState.destination, destination);
    };
    check(asc_dcci_entire_all, dcci_dst_t::CACHELINE_ALL);
    check(asc_dcci_entire_ub, dcci_dst_t::CACHELINE_UB);
    check(asc_dcci_entire_out, dcci_dst_t::CACHELINE_OUT);
    check(asc_dcci_entire_atomic, dcci_dst_t::CACHELINE_ATOMIC);
}

#if __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 9201
TEST_F(CacheCtrl, CacheModesPreserveOtherBits)
{
    asc_dci();
    EXPECT_EQ(cacheState.invalidations, 1U);
    cacheState.control = 0x12345678;
    asc_set_scalar_cache_mode(asc_load_l2_cache_mode::NOTALLOC_DROP);
    EXPECT_EQ(cacheState.control, 0x12365678);
    asc_set_scalar_cache_mode(asc_store_l2_cache_mode::WT_SHARE_FIRST_VICTIM);
    EXPECT_EQ(cacheState.control, 0x12c65678);
    EXPECT_EQ(asc_get_scalar_load_cache_mode(), asc_load_l2_cache_mode::NOTALLOC_DROP);
    EXPECT_EQ(asc_get_scalar_store_cache_mode(), asc_store_l2_cache_mode::WT_SHARE_FIRST_VICTIM);
}
#endif

#if __NPU_ARCH__ == 9201
TEST_F(CacheCtrl, MultipleCacheLines)
{
    for (uint32_t count : {1U, 4U, 65536U}) {
        cacheState = {};
        asc_multi_datacache_preload(&buffer, 64, count);
        EXPECT_EQ(cacheState.dataPreloads, 1U);
        EXPECT_EQ(cacheState.address, &buffer);
        EXPECT_EQ(cacheState.offset, 64);
        EXPECT_EQ(cacheState.sizeMinusOne, count - 1);
    }
}
#endif
} // namespace
