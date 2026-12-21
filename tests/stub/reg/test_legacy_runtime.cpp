/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "kernel_operator.h"
#include <gtest/gtest.h>

namespace {
using namespace AscendC;

TEST(LegacyDiagnostics, PositionSuffixes)
{
    struct Entry {
        TPosition position;
        const char* suffix;
    };
    const Entry cases[] = {
        {TPosition::GM, ""},
        {TPosition::A1, "(A1)"},
        {TPosition::B1, "(B1)"},
        {TPosition::C1, "(C1)"},
        {TPosition::A2, "(A2)"},
        {TPosition::B2, "(B2)"},
        {TPosition::C2, "(C2)"},
        {TPosition::CO1, "(CO1)"},
        {TPosition::CO2, "(CO2)"},
        {TPosition::VECIN, "(VECIN)"},
        {TPosition::VECOUT, "(VECOUT)"},
        {TPosition::VECCALC, "(VECCALC/LCM)"},
        {TPosition::SPM, "(SPM/SHM)"},
        {TPosition::TSCM, "(TSCM)"},
        {TPosition::C2PIPE2GM, "(C2PIPE2GM)"},
        {TPosition::C2PIPE2LOCAL, "(C2PIPE2LOCAL)"},
        {TPosition::MAX, "(MAX)"},
        {static_cast<TPosition>(255), "(UNKNOWN)"}};
    for (const auto& item : cases) {
        EXPECT_STREQ(GetTPositionSuffix(item.position), item.suffix);
    }
}

TEST(LegacyDiagnostics, HardwareLabels)
{
    struct Entry {
        Hardware memory;
        const char* name;
    };
    const Entry cases[] = {
        {Hardware::GM, "GM"},
        {Hardware::UB, "UB"},
        {Hardware::L1, "L1 Buffer"},
        {Hardware::L0A, "L0A Buffer"},
        {Hardware::L0B, "L0B Buffer"},
        {Hardware::L0C, "L0C Buffer"},
        {Hardware::BIAS, "BiasTable Buffer"},
        {Hardware::FIXBUF, "Fixpipe Buffer"},
        {static_cast<Hardware>(255), "UNKNOWN"}};
    for (const auto& item : cases) {
        EXPECT_STREQ(GetHardwareName(item.memory), item.name);
        EXPECT_EQ(GetPositionDisplay(item.memory, "slot"), std::string(item.name) + "(slot)");
    }
    EXPECT_EQ(GetPositionDisplay(TPosition::GM), "GM");
    EXPECT_EQ(GetPositionDisplay(TPosition::A1), "L1 Buffer(A1)");
}

TEST(LegacyEvents, WaitConsumesOnlySelectedPipeAndId)
{
    struct Route {
        HardEvent event;
        pipe_t source;
        pipe_t destination;
    };
    const Route routes[] = {
        {HardEvent::MTE2_MTE1, PIPE_MTE2, PIPE_MTE1},
        {HardEvent::MTE1_MTE2, PIPE_MTE1, PIPE_MTE2},
        {HardEvent::MTE1_M, PIPE_MTE1, PIPE_M},
        {HardEvent::M_MTE1, PIPE_M, PIPE_MTE1},
        {HardEvent::MTE3_MTE1, PIPE_MTE3, PIPE_MTE1},
        {HardEvent::MTE1_MTE3, PIPE_MTE1, PIPE_MTE3},
        {HardEvent::MTE2_M, PIPE_MTE2, PIPE_M},
        {HardEvent::M_MTE2, PIPE_M, PIPE_MTE2},
        {HardEvent::MTE2_V, PIPE_MTE2, PIPE_V},
        {HardEvent::V_MTE2, PIPE_V, PIPE_MTE2},
        {HardEvent::MTE3_V, PIPE_MTE3, PIPE_V},
        {HardEvent::V_MTE3, PIPE_V, PIPE_MTE3},
        {HardEvent::M_V, PIPE_M, PIPE_V},
        {HardEvent::V_M, PIPE_V, PIPE_M},
        {HardEvent::MTE1_V, PIPE_MTE1, PIPE_V},
        {HardEvent::V_MTE1, PIPE_V, PIPE_MTE1},
        {HardEvent::MTE3_MTE2, PIPE_MTE3, PIPE_MTE2},
        {HardEvent::MTE2_MTE3, PIPE_MTE2, PIPE_MTE3},
        {HardEvent::S_MTE2, PIPE_S, PIPE_MTE2},
        {HardEvent::MTE2_S, PIPE_MTE2, PIPE_S},
        {HardEvent::S_MTE3, PIPE_S, PIPE_MTE3},
        {HardEvent::MTE3_S, PIPE_MTE3, PIPE_S},
        {HardEvent::M_S, PIPE_M, PIPE_S},
        {HardEvent::S_V, PIPE_S, PIPE_V},
        {HardEvent::V_S, PIPE_V, PIPE_S},
#if __NPU_ARCH__ == 3002 || __NPU_ARCH__ == 3102
        {HardEvent::FIX_M, PIPE_FIX, PIPE_M},
        {HardEvent::M_FIX, PIPE_M, PIPE_FIX},
        {HardEvent::MTE2_FIX, PIPE_MTE2, PIPE_FIX},
        {HardEvent::FIX_MTE2, PIPE_FIX, PIPE_MTE2},
        {HardEvent::FIX_S, PIPE_FIX, PIPE_S},
        {HardEvent::FIX_MTE3, PIPE_FIX, PIPE_MTE3},
        {HardEvent::MTE1_FIX, PIPE_MTE1, PIPE_FIX},
        {HardEvent::FIX_MTE1, PIPE_FIX, PIPE_MTE1},
#endif
    };
    for (const auto& route : routes) {
        SCOPED_TRACE(static_cast<int>(route.event));
        auto& events = pendingEvents.at(route.source).at(route.destination);
        set_flag(route.source, route.destination, EVENT_ID0);
        set_flag(route.source, route.destination, EVENT_ID1);
        WaitFlagImpl(route.event, 1);
        EXPECT_EQ(events[0], 1U);
        EXPECT_EQ(events[1], 0U);
        WaitFlagImpl(route.event, 0);
        EXPECT_EQ(events[0], 0U);
    }
}
} // namespace
