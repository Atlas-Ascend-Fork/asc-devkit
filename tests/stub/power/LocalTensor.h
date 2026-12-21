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
#include <cstdint>
#include <cstring>
#include <stdexcept>

namespace AscendC {
template <class T>
class LocalTensor {
public:
    LocalTensor(uint8_t* p = nullptr, size_t bytes = 0) : ptr(p), length(bytes) {}
    size_t GetSize() const { return length / sizeof(T); }
    uint8_t* GetPhyAddr() const { return ptr; }
    void SetSize(size_t count)
    {
        if (count > GetSize())
            throw std::out_of_range("tensor size");
        length = count * sizeof(T);
    }
    LocalTensor operator[](size_t offset) const
    {
        if (offset > GetSize())
            throw std::out_of_range("tensor offset");
        return {ptr + offset * sizeof(T), length - offset * sizeof(T)};
    }
    template <class U>
    LocalTensor<U> ReinterpretCast() const
    {
        return {ptr, length};
    }
    T GetValue(size_t index) const
    {
        if (index >= GetSize())
            throw std::out_of_range("tensor read");
        T value;
        std::memcpy(&value, ptr + index * sizeof(T), sizeof(T));
        return value;
    }
    void SetValue(size_t index, T value) const
    {
        if (index >= GetSize())
            throw std::out_of_range("tensor write");
        std::memcpy(ptr + index * sizeof(T), &value, sizeof(T));
    }

private:
    uint8_t* ptr;
    size_t length;
};
} // namespace AscendC
