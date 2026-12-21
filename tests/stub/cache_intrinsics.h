/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef TESTS_STUB_CACHE_INTRINSICS_H
#define TESTS_STUB_CACHE_INTRINSICS_H

#include <cstdint>

#define __aicore__
#define __gm__
#define __ubuf__

enum class QuantMode_t;
enum class cache_line_t { SINGLE_CACHE_LINE, ENTIRE_DATA_CACHE };
enum class dcci_dst_t { CACHELINE_ALL, CACHELINE_UB, CACHELINE_OUT, CACHELINE_ATOMIC };

struct CacheState {
    const void* address = nullptr;
    int64_t offset = 0;
    int64_t status = 0;
    int64_t control = 0;
    uint16_t sizeMinusOne = 0;
    unsigned int instructionPreloads = 0;
    unsigned int dataPreloads = 0;
    unsigned int invalidations = 0;
    unsigned int flushes = 0;
    cache_line_t line = cache_line_t::ENTIRE_DATA_CACHE;
    dcci_dst_t destination = dcci_dst_t::CACHELINE_ALL;
};

inline thread_local CacheState cacheState;

inline void dcci(void* address, cache_line_t line, dcci_dst_t destination = dcci_dst_t::CACHELINE_ALL)
{
    ++cacheState.flushes;
    cacheState.address = address;
    cacheState.line = line;
    cacheState.destination = destination;
}

inline void preload(const void* address, int64_t length)
{
    ++cacheState.instructionPreloads;
    cacheState.address = address;
    cacheState.offset = length;
}

inline void dc_preload(uint64_t* address, int64_t offset)
{
    ++cacheState.dataPreloads;
    cacheState.address = address;
    cacheState.offset = offset;
}

#if __NPU_ARCH__ == 9201
inline void dc_preload(uint64_t* address, int64_t offset, uint16_t sizeMinusOne)
{
    dc_preload(address, offset);
    cacheState.sizeMinusOne = sizeMinusOne;
}
#endif

inline int64_t get_icache_prl_st() { return cacheState.status; }

inline void dci() { ++cacheState.invalidations; }

inline int64_t get_ctrl() { return cacheState.control; }

inline void set_ctrl(int64_t value) { cacheState.control = value; }

#endif
