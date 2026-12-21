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

// Sequential host semantics for SIMT intrinsic tests.
template <typename T>
T AtomicAddCPU(__gm__ T* address, T val)
{
    T ret = *address;
    *address = *address + val;
    return ret;
}

template <typename T>
T AtomicSubCPU(__gm__ T* address, T val)
{
    T ret = *address;
    *address = *address - val;
    return ret;
}

template <typename T>
T AtomicExchCPU(__gm__ T* address, T val)
{
    T ret = *address;
    *address = val;
    return ret;
}

template <typename T>
T AtomicMaxCPU(__gm__ T* address, T val)
{
    T ret = *address;
    *address = (*address > val) ? *address : val;
    return ret;
}

template <typename T>
T AtomicMinCPU(__gm__ T* address, T val)
{
    T ret = *address;
    *address = (*address < val) ? *address : val;
    return ret;
}

template <typename T>
T AtomicIncCPU(__gm__ T* address, T val)
{
    T ret = *address;
    *address = (*address >= val) ? 0 : *address + 1;
    return ret;
}

template <typename T>
T AtomicDecCPU(__gm__ T* address, T val)
{
    T ret = *address;
    *address = (*address == 0 || *address > val) ? val : *address - 1;
    return ret;
}

template <typename T>
T AtomicCasCPU(__gm__ T* address, T compare, T val)
{
    T ret = *address;
    *address = (*address == compare) ? val : *address;
    return ret;
}

template <typename T>
T AtomicAndCPU(__gm__ T* address, T val)
{
    T ret = *address;
    *address = *address & val;
    return ret;
}

template <typename T>
T AtomicOrCPU(__gm__ T* address, T val)
{
    T ret = *address;
    *address = *address | val;
    return ret;
}

template <typename T>
T AtomicXorCPU(__gm__ T* address, T val)
{
    T ret = *address;
    *address = *address ^ val;
    return ret;
}
