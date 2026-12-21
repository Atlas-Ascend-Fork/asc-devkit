/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef TESTS_STUB_TUPLE_TYPES_H
#define TESTS_STUB_TUPLE_TYPES_H

#include "intrinsics/stub_def.h"
#include "utils/std/tuple.h"

namespace AscendC {
struct int4b_t {
    int4b_t() = default;
    int4b_t(int value) : bits(value & 0xf) {}
    uint8_t bits;
};

template <typename T>
struct GlobalTensor {
    T* address = nullptr;
};

template <typename T>
struct LocalTensor {
    T* address = nullptr;
};
} // namespace AscendC
#endif
