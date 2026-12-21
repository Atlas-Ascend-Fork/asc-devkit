/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#pragma once
#include "ProcessLock.h"
#define __KERNEL_PROCESS_LOCK_H__
#define __simt_vf__
#define LAUNCH_BOUND(...)
#include "simt_api/cpp/kernel_simt_atomic_intf.h"
#include "simt_api/cpp/kernel_simt_cast_intf.h"
#include "simt_api/cpp/kernel_simt_warp_level_intf.h"

inline const auto& block_idx = blockIdx.x;
inline const auto& block_num = gridDim.x;
namespace AscendC {
using GM_ADDR = uint8_t*;
enum class QuePosition { VECIN };
template <class T>
struct LocalTensor {
    T* ptr;
    T& operator()(size_t i) const { return ptr[i]; }
};
template <class T>
struct GlobalTensor : LocalTensor<T> {
    void SetGlobalBuffer(T* ptr, size_t) { this->ptr = ptr; }
    T* GetPhyAddr(size_t i) { return this->ptr + i; }
};
template <QuePosition, int>
struct TQue {
    std::vector<uint8_t> bytes;
    template <class T>
    LocalTensor<T> AllocTensor()
    {
        return {reinterpret_cast<T*>(bytes.data())};
    }
};
struct TPipe {
    template <class Q>
    void InitBuffer(Q& queue, int count, size_t size)
    {
        queue.bytes.resize(count * size);
    }
};
template <class T>
void GetUintDivMagicAndShift(T& magic, T& shift, T divisor)
{
    if (divisor == 0)
        throw std::invalid_argument("zero divisor");
    shift = 0;
    using Wide = unsigned __int128;
    while ((Wide{1} << shift) < divisor)
        ++shift;
    magic = (((Wide{1} << shift) - divisor) << (8 * sizeof(T))) / divisor + 1;
}
} // namespace AscendC
