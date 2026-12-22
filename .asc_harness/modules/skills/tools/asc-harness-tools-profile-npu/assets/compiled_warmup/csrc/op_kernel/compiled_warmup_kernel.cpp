/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <algorithm>
#include <tuple>

#include "c_api/asc_simd.h"
#include "platform/platform_ascendc.h"

#include "compiled_warmup_launch.h"

namespace {
constexpr int64_t kWarmupElements = 128LL * 1024 * 1024;
constexpr uint32_t kTileBytes = 32 * 1024;
constexpr uint64_t kRequiredUbBytes = 2 * kTileBytes + 8 * 1024;
constexpr int64_t kRegisterElements = 256 / sizeof(half);

#if defined(__NPU_ARCH__) && __NPU_ARCH__ != 3510
#error "Compiled warmup supports NPU architecture 3510 only"
#endif

__simd_vf__ inline void AddOneHalfVf(__ubuf__ half* dst, __ubuf__ half* src, uint32_t count)
{
    uint32_t remaining = count;
    for (uint32_t offset = 0; offset < count; offset += kRegisterElements) {
        vector_half input;
        vector_half output;
        vector_bool mask = asc_update_mask_b16(remaining);
        asc_loadalign(input, src + offset);
        asc_add_scalar(output, input, static_cast<half>(1.0f), mask);
        asc_storealign(dst + offset, output, mask);
    }
}

__simd_vf__ inline void WriteZeroHalfVf(__ubuf__ half* dst)
{
    uint32_t remaining = 1;
    vector_bool mask = asc_update_mask_b16(remaining);
    vector_half output;
    asc_duplicate_scalar(output, static_cast<half>(0.0f), mask);
    asc_storealign(dst, output, mask);
}
} // namespace

extern "C" __global__ __vector__ void OpsProfilingWarmup(
    GM_ADDR x, GM_ADDR out, int64_t totalLength, int64_t blockLength, uint32_t tileBytes)
{
    asc_init();
    __ubuf__ half inputLocal[kTileBytes / sizeof(half)];
    __ubuf__ half outputLocal[kTileBytes / sizeof(half)];
    const int64_t blockOffset = blockLength * block_idx;

    int64_t currentBlockLength = totalLength - blockOffset;
    currentBlockLength = currentBlockLength > blockLength ? blockLength : currentBlockLength;
    if (currentBlockLength <= 0) {
        return;
    }

    auto xGm = reinterpret_cast<__gm__ half*>(x) + blockOffset;
    auto outGm = reinterpret_cast<__gm__ half*>(out);
    const int64_t elementsPerTile = tileBytes / sizeof(half);
    for (int64_t offset = 0; offset < currentBlockLength; offset += elementsPerTile) {
        const int64_t remaining = currentBlockLength - offset;
        const int64_t tileElements = remaining > elementsPerTile ? elementsPerTile : remaining;
        const uint32_t copyBytes = static_cast<uint32_t>(tileElements * sizeof(half));
        asc_copy_gm2ub_align(inputLocal, xGm + offset, copyBytes);
        asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
        asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
        asc_vf_call<AddOneHalfVf>(outputLocal, inputLocal, static_cast<uint32_t>(tileElements));
        asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
        asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
        asc_copy_ub2gm_align(xGm + offset, outputLocal, copyBytes);
        asc_sync();
    }

    if (block_idx == 0) {
        asc_vf_call<WriteZeroHalfVf>(outputLocal);
        asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
        asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
        asc_copy_ub2gm_align(outGm, outputLocal, sizeof(half));
        asc_sync();
    }
}

std::tuple<int64_t, int64_t, uint32_t> CalcCompiledWarmupTiling()
{
    auto platform = platform_ascendc::PlatformAscendCManager::GetInstance();
    if (platform == nullptr) {
        return std::make_tuple(0, 0, 0);
    }
    uint64_t ubBytes = 0;
    platform->GetCoreMemSize(platform_ascendc::CoreMemType::UB, ubBytes);
    int64_t blockDim = platform->GetCoreNumAiv();
    if (blockDim <= 0 || ubBytes < kRequiredUbBytes) {
        return std::make_tuple(0, 0, 0);
    }
    const int64_t registerCount = (kWarmupElements + kRegisterElements - 1) / kRegisterElements;
    blockDim = std::min(blockDim, registerCount);
    const int64_t blockLength = ((registerCount + blockDim - 1) / blockDim) * kRegisterElements;
    return std::make_tuple(blockDim, blockLength, kTileBytes);
}

extern "C" void LaunchCompiledWarmupHalf(
    GM_ADDR x, GM_ADDR out, int64_t totalLength, int64_t blockLength, uint32_t tileBytes, uint32_t blockDim,
    void* stream)
{
    OpsProfilingWarmup<<<blockDim, nullptr, stream>>>(x, out, totalLength, blockLength, tileBytes);
}
