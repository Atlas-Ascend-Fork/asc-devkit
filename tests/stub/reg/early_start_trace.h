/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef ASC_LLT_EARLY_START_TRACE_H
#define ASC_LLT_EARLY_START_TRACE_H
#include <vector>
#include "reg_runtime.h"

inline int32_t g_coreType = 0;

enum class SyncKind { SET, WAIT, INTRA_SET, INTRA_WAIT };

struct SyncCall {
    SyncKind kind;
    pipe_t pipe;
    uint64_t flag;

    bool operator==(const SyncCall& other) const
    {
        return kind == other.kind && pipe == other.pipe && flag == other.flag;
    }
};

inline std::vector<SyncCall> syncCalls;

// Only the hardware primitives are replaced; the V3 implementations under test are production code.
inline void ffts_cross_core_sync(pipe_t pipe, uint64_t flag) { syncCalls.push_back({SyncKind::SET, pipe, flag}); }
inline void wait_flag_dev(int64_t flag) { syncCalls.push_back({SyncKind::WAIT, PIPE_S, static_cast<uint64_t>(flag)}); }
inline void wait_flag_dev(pipe_t pipe, uint16_t flag) { syncCalls.push_back({SyncKind::WAIT, pipe, flag}); }
inline void set_intra_block(pipe_t pipe, uint64_t flag) { syncCalls.push_back({SyncKind::INTRA_SET, pipe, flag}); }
inline void wait_intra_block(pipe_t pipe, uint64_t flag) { syncCalls.push_back({SyncKind::INTRA_WAIT, pipe, flag}); }

#endif
