/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef ASCENDC_UT_960_NORMAL_DMA_STUB_H
#define ASCENDC_UT_960_NORMAL_DMA_STUB_H

#include <gtest/gtest.h>
#include "mockcpp/mockcpp.hpp"
#include "stub_fun.h"

namespace AscendC::Test {
#if defined(ASCENDC_UT_A5_SIMULATOR)
// Adapt only normal transfers to the A5 backend. Remote/retry semantics require A6 support.
inline void CopyUbufToGmForA5Simulator(
    void* dst, void* src, uint8_t sid, uint32_t burstNum, uint32_t burstLen, bool rswCtrl, bool rswPacketCtrl,
    uint8_t rswBuffsetSize, uint8_t l2CacheCtl, uint64_t burstDstStride, uint32_t burstSrcStride, bool nonEodCtrl)
{
    ASSERT_FALSE(rswCtrl || rswPacketCtrl || rswBuffsetSize != 0 || nonEodCtrl)
        << "A5 UT adapter only supports normal UB-to-GM transfers";
    ::copy_ubuf_to_gm_align_v2(dst, src, sid, burstNum, burstLen, l2CacheCtl, burstDstStride, burstSrcStride);
}
#endif

inline void InstallNormalDmaStub()
{
#if defined(ASCENDC_UT_A5_SIMULATOR)
    MOCKER(
        ::copy_ubuf_to_gm_align_v2,
        void (*)(void*, void*, uint8_t, uint32_t, uint32_t, bool, bool, uint8_t, uint8_t, uint64_t, uint32_t, bool))
        .stubs()
        .will(invoke(CopyUbufToGmForA5Simulator));
#endif
}

inline void ResetNormalDmaStub()
{
#if defined(ASCENDC_UT_A5_SIMULATOR)
    GlobalMockObject::verify();
#endif
}
} // namespace AscendC::Test

#endif
