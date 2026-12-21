/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef TESTS_STUB_KFC_CONTEXT_H
#define TESTS_STUB_KFC_CONTEXT_H

#include <cstdint>
#include <cstdio>

#if __NPU_ARCH__ != 9201
#error KFC workspace tests require architecture 9201
#endif

#define ASCENDC_KERNEL_COMMON_H
#define ASCENDC_MODULE_OPERATOR_COMMON_IMPL_H
#define __ASCENDC_INCLUDE_INTERNAL_HEADERS__
#define __aicore__
#define __ssbuf__
#define SSBUF_ADDR uint32_t*
#define ASCENDC_CPU_DEBUG 1
#define KERNEL_LOG(level, ...) std::printf(__VA_ARGS__)
#define ASCENDC_ASSERT(condition, action) \
    do {                                  \
        if (!(condition)) {               \
            ++assertionCount;             \
            action                        \
        }                                 \
    } while (false)

namespace AscendC {
inline thread_local unsigned int assertionCount = 0;

struct ConstDefiner {
    static ConstDefiner& Instance()
    {
        static thread_local ConstDefiner context;
        return context;
    }
    void* cpuSSbuf = nullptr;
};
} // namespace AscendC

#endif
