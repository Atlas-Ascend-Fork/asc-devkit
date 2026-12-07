/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <cstdint>
#include <vector>
#include <gtest/gtest.h>
#include "adv_api/pad/broadcast_tiling.h"
#include "platform_stub.h"
#include "tiling/platform/platform_ascendc.h"

// The platform stub supplies a 256-byte vector register on these UT targets.
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102)
extern void platfrom_stub_set_npuarch(const char* num);
extern const char* platfrom_stub_get_npuarch();

namespace {
struct BroadcastScratchCase {
    std::vector<int64_t> src;
    std::vector<int64_t> dst;
    uint32_t typeSize;
    uint32_t expectedBytes;
};

class BroadcastScratchTilingTest : public testing::TestWithParam<BroadcastScratchCase> {
protected:
    void SetUp() override { originalNpuArch_ = platfrom_stub_get_npuarch(); }
    void TearDown() override { platfrom_stub_set_npuarch(originalNpuArch_); }

private:
    const char* originalNpuArch_ = nullptr;
};

TEST_P(BroadcastScratchTilingTest, ExactSizeOnRegbaseArchitectures)
{
    const auto& param = GetParam();
    // Exercise the host dispatch for every architecture sharing this implementation.
    const char* architectures[] = {"3510", "9201", "5102", "5162", "3003", "3113"};
    for (const char* arch : architectures) {
        SCOPED_TRACE(arch);
        platfrom_stub_set_npuarch(arch);
        fe::PlatFormInfos platformInfo;
        platform_ascendc::PlatformAscendC platform(&platformInfo);
        ASSERT_EQ(platform.GetVecRegLen(), 256U);
        for (bool reuseSource : {false, true}) {
            uint32_t maxBytes = UINT32_MAX;
            uint32_t minBytes = UINT32_MAX;
            AscendC::GetBroadCastMaxMinTmpSize(
                platform, AscendC::TensorShape(param.src), AscendC::TensorShape(param.dst), param.typeSize, reuseSource,
                maxBytes, minBytes);
            EXPECT_EQ(minBytes, param.expectedBytes);
            EXPECT_EQ(maxBytes, param.expectedBytes);
        }
    }
}

INSTANTIATE_TEST_CASE_P(
    Broadcast, BroadcastScratchTilingTest,
    testing::Values(
        BroadcastScratchCase{{1}, {17}, 1, 0}, BroadcastScratchCase{{17}, {17}, 1, 0},
        BroadcastScratchCase{{1, 1}, {2, 17}, 1, 0}, BroadcastScratchCase{{2, 3}, {2, 3}, 1, 0},
        BroadcastScratchCase{{2, 1}, {2, 3}, 1, 512}, BroadcastScratchCase{{2, 1}, {2, 32}, 1, 512},
        BroadcastScratchCase{{1, 32}, {2, 32}, 1, 512}, BroadcastScratchCase{{2, 1}, {2, 127}, 1, 512},
        BroadcastScratchCase{{2, 1}, {2, 128}, 1, 0}, BroadcastScratchCase{{2, 1}, {2, 129}, 1, 0},
        BroadcastScratchCase{{1, 128}, {2, 128}, 1, 0}, BroadcastScratchCase{{1, 160}, {2, 160}, 1, 0},
        BroadcastScratchCase{{1}, {17}, 2, 0}, BroadcastScratchCase{{17}, {17}, 2, 0},
        BroadcastScratchCase{{1, 1}, {2, 17}, 2, 0}, BroadcastScratchCase{{2, 3}, {2, 3}, 2, 0},
        BroadcastScratchCase{{2, 1}, {2, 3}, 2, 256}, BroadcastScratchCase{{2, 1}, {2, 16}, 2, 0},
        BroadcastScratchCase{{1, 16}, {2, 16}, 2, 256}, BroadcastScratchCase{{2, 1}, {2, 63}, 2, 256},
        BroadcastScratchCase{{2, 1}, {2, 64}, 2, 0}, BroadcastScratchCase{{2, 1}, {2, 65}, 2, 0},
        BroadcastScratchCase{{1, 64}, {2, 64}, 2, 0}, BroadcastScratchCase{{1, 80}, {2, 80}, 2, 0},
        BroadcastScratchCase{{1}, {17}, 4, 0}, BroadcastScratchCase{{17}, {17}, 4, 0},
        BroadcastScratchCase{{1, 1}, {2, 17}, 4, 0}, BroadcastScratchCase{{2, 3}, {2, 3}, 4, 0},
        BroadcastScratchCase{{2, 1}, {2, 3}, 4, 256}, BroadcastScratchCase{{2, 1}, {2, 8}, 4, 0},
        BroadcastScratchCase{{1, 8}, {2, 8}, 4, 256}, BroadcastScratchCase{{2, 1}, {2, 31}, 4, 256},
        BroadcastScratchCase{{2, 1}, {2, 32}, 4, 0}, BroadcastScratchCase{{2, 1}, {2, 33}, 4, 0},
        BroadcastScratchCase{{1, 32}, {2, 32}, 4, 0}, BroadcastScratchCase{{1, 40}, {2, 40}, 4, 0},
        BroadcastScratchCase{{2, 1}, {2, 3}, 8, 0}, BroadcastScratchCase{{2, 1, 3}, {2, 2, 3}, 4, 0}));
} // namespace
#endif
