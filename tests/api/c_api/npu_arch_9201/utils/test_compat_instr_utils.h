/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef TESTS_C_API_9201_COMPAT_INSTR_UTILS_H
#define TESTS_C_API_9201_COMPAT_INSTR_UTILS_H

#include <utility>
#include <vector>
#include <gtest/gtest.h>
#include <mockcpp/mockcpp.hpp>
#include <mockcpp/ApiHook.h>
#include "c_api/stub/copy_ubuf_to_gm_align_v2.h"

inline int mixVectorCount = 1;
inline int __get_mix_vector_num() { return mixVectorCount; }

// Bind sync calls to the uint64_t intra-block stubs before cce_stub.h adds narrower overloads.
#include "c_api/sync/sync.h"
#include "c_api/stub/cce_stub.h"

namespace CompatTest {
// Use distinct block and physical core IDs within one SQ's core map.
constexpr uint16_t evenBlock = 6;
constexpr uint16_t oddBlock = evenBlock + 1;
static_assert(oddBlock < C_API_COMPATIBLE_MAX_PHY_CORE_NUM);

// Sync mocks only compare addresses. DataMove initializes its own writable slots per fixture.
alignas(64) inline uint8_t workspace[AscendC::COMPATIBLE_WORKSPACE_SIZE]{};

// MOCKER_CPP supports at most 12 arguments. Keep the full stub signature for longer instructions.
template <auto Recorder>
mockcpp::ApiHook HookInstruction(decltype(Recorder) instruction)
{
    return mockcpp::ApiHook(reinterpret_cast<const void*>(instruction), reinterpret_cast<const void*>(Recorder));
}

using Sync = std::pair<pipe_t, pipe_t>;
inline std::vector<Sync> syncs;

class TestCompatInstrUtils : public testing::Test {
protected:
    void SetUp() override
    {
        g_coreType = C_API_AIC_TYPE;
        mixVectorCount = 2;
        syncs.clear();
        MOCKER_CPP(set_flag, void(pipe_t, pipe_t, event_t)).stubs().will(invoke(SetFlag));
        MOCKER_CPP(wait_flag, void(pipe_t, pipe_t, event_t)).stubs().will(invoke(WaitFlag));
    }

    void TearDown() override
    {
        EXPECT_FALSE(pending);
        pending = false;
        g_coreType = savedCore;
        mixVectorCount = 1;
        GlobalMockObject::verify();
    }

    static void SetFlag(pipe_t from, pipe_t to, event_t id)
    {
        EXPECT_EQ(id, EVENT_ID5);
        EXPECT_FALSE(pending);
        pending = true;
        syncs.emplace_back(from, to);
    }

    static void WaitFlag(pipe_t from, pipe_t to, event_t id)
    {
        EXPECT_EQ(id, EVENT_ID5);
        ASSERT_TRUE(pending);
        ASSERT_FALSE(syncs.empty());
        EXPECT_EQ(syncs.back(), Sync(from, to));
        pending = false;
    }

    void ExpectSync(pipe_t from, pipe_t to, size_t count = 1)
    {
        EXPECT_FALSE(pending);
        EXPECT_EQ(syncs, std::vector<Sync>(count, {from, to}));
        syncs.clear();
    }

    inline static bool pending = false;
    decltype(g_coreType) savedCore = g_coreType;
};
} // namespace CompatTest
#endif
