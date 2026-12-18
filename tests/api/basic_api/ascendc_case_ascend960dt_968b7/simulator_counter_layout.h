/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef ASCENDC_UT_960_SIMULATOR_COUNTER_LAYOUT_H
#define ASCENDC_UT_960_SIMULATOR_COUNTER_LAYOUT_H
#include "stub_def.h"

namespace AscendC::Test {
#if defined(ASCENDC_UT_A5_SIMULATOR)
// Match the linked A5 simulator's counter ABI, not the SDK's generic 9201 defaults.
constexpr int32_t simulatorMaxCoreNum = AscendC::MAX_CORE_NUM_V310;
constexpr int32_t simulatorFlagNum = 32;
#else
constexpr int32_t simulatorMaxCoreNum = AscendC::GetMaxCoreNum();
constexpr int32_t simulatorFlagNum = AscendC::FLAG_NUM;
#endif
using SimulatorCounters = uint8_t (*)[simulatorFlagNum];
inline SimulatorCounters FftsCounters() { return reinterpret_cast<SimulatorCounters>(AscendC::g_syncCounterFfts); }
inline SimulatorCounters EachcoreCounters()
{
    return reinterpret_cast<SimulatorCounters>(AscendC::g_syncCounterEachcore);
}
} // namespace AscendC::Test

#endif
