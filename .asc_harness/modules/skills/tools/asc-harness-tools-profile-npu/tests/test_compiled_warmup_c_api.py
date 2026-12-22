# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

from __future__ import annotations

import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
KERNEL = ROOT / "assets/compiled_warmup/csrc/op_kernel/compiled_warmup_kernel.cpp"

HOST_MODEL = r"""
#include <cassert>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>
#define __global__
#define __vector__
#define __aicore__
#define __simd_vf__
#define __ubuf__
#define __gm__
using half = _Float16;
static_assert(sizeof(half) == 2);
int64_t block_idx = 0;
enum { PIPE_MTE2, PIPE_V, PIPE_MTE3, EVENT_ID0 = 0 };
enum Stage { Idle, Loaded, VectorReady, Computed, StoreReady, Stored };
Stage stage = Idle;
bool eventPending = false;
std::pair<int, int> eventPipes;
uint64_t loadBytes = 0;
uint64_t storeBytes = 0;
half *gmBegin = nullptr;
half *gmEnd = nullptr;
half *scalarOutput = nullptr;

void asc_init() { assert(stage == Idle && !eventPending); }
void asc_sync() { assert(stage == Stored && !eventPending); stage = Idle; }
void asc_sync_notify(int source, int destination, int event)
{
    assert(event == EVENT_ID0 && !eventPending);
    assert((source == PIPE_MTE2 && destination == PIPE_V && stage == Loaded) ||
           (source == PIPE_V && destination == PIPE_MTE3 && stage == Computed));
    eventPipes = {source, destination};
    eventPending = true;
}
void asc_sync_wait(int source, int destination, int event)
{
    assert(event == EVENT_ID0 && eventPending);
    assert(eventPipes == std::make_pair(source, destination));
    stage = destination == PIPE_V ? VectorReady : StoreReady;
    eventPending = false;
}
void asc_copy_gm2ub_align(half *destination, half *source, uint32_t bytes)
{
    assert(stage == Idle && bytes > 0 && bytes <= 32768 && bytes % sizeof(half) == 0);
    assert(source >= gmBegin && source + bytes / sizeof(half) <= gmEnd);
    std::memcpy(destination, source, bytes);
    loadBytes += bytes;
    stage = Loaded;
}
void asc_copy_ub2gm_align(half *destination, half *source, uint32_t bytes)
{
    assert(stage == StoreReady && bytes > 0 && bytes <= 32768 && bytes % sizeof(half) == 0);
    assert((destination == scalarOutput && bytes == sizeof(half)) ||
           (destination >= gmBegin && destination + bytes / sizeof(half) <= gmEnd));
    std::memcpy(destination, source, bytes);
    storeBytes += bytes;
    stage = Stored;
}
struct vector_half { half lanes[128]{}; };
struct vector_bool { uint32_t active; };
vector_bool asc_update_mask_b16(uint32_t &remaining)
{
    const uint32_t active = remaining > 128 ? 128 : remaining;
    remaining -= active;
    return {active};
}
void asc_loadalign(vector_half &destination, half *source)
{
    std::memcpy(destination.lanes, source, sizeof(destination.lanes));
}
void asc_add_scalar(vector_half &destination, vector_half source, half scalar, vector_bool mask)
{
    for (uint32_t index = 0; index < mask.active; ++index) destination.lanes[index] = source.lanes[index] + scalar;
}
void asc_duplicate_scalar(vector_half &destination, half scalar, vector_bool mask)
{
    for (uint32_t index = 0; index < mask.active; ++index) destination.lanes[index] = scalar;
}
void asc_storealign(half *destination, vector_half source, vector_bool mask)
{
    std::memcpy(destination, source.lanes, mask.active * sizeof(half));
}
template <auto function, typename... Args> void asc_vf_call(Args &&...args)
{
    assert(stage == VectorReady || stage == Idle);
    function(std::forward<Args>(args)...);
    stage = Computed;
}
namespace platform_ascendc {
enum class CoreMemType { UB };
struct PlatformAscendCManager {
    static inline bool available = true;
    static inline uint64_t ubBytes = 256 * 1024;
    static inline int64_t cores = 32;
    static PlatformAscendCManager *GetInstance()
    {
        static PlatformAscendCManager instance;
        return available ? &instance : nullptr;
    }
    void GetCoreMemSize(CoreMemType, uint64_t &bytes) { bytes = ubBytes; }
    int64_t GetCoreNumAiv() { return cores; }
};
}
"""

HOST_CHECKS = r"""
int main()
{
    using Platform = platform_ascendc::PlatformAscendCManager;
    Platform::available = false;
    assert(CalcCompiledWarmupTiling() == std::make_tuple(0, 0, 0));
    Platform::available = true;
    Platform::ubBytes = kRequiredUbBytes - 1;
    assert(CalcCompiledWarmupTiling() == std::make_tuple(0, 0, 0));
    Platform::ubBytes = kRequiredUbBytes;
    for (int64_t cores : {-1, 0}) {
        Platform::cores = cores;
        assert(CalcCompiledWarmupTiling() == std::make_tuple(0, 0, 0));
    }
    for (int64_t cores : {1, 3, 32, 64}) {
        Platform::cores = cores;
        auto [blocks, length, bytes] = CalcCompiledWarmupTiling();
        assert(blocks == cores && bytes == kTileBytes && length % kRegisterElements == 0);
        assert(blocks * length >= kWarmupElements);
        assert((length - kRegisterElements) * blocks < kWarmupElements);
    }
    for (int64_t elements : {1, 127, 128, 129, 16383, 16384, 16385, 32769}) {
        for (int64_t blocks : {1, 2, 7, 64}) {
            const int64_t registers = (elements + kRegisterElements - 1) / kRegisterElements;
            const int64_t length = ((registers + blocks - 1) / blocks) * kRegisterElements;
            std::vector<half> data(elements + 2, static_cast<half>(-10));
            std::vector<half> result(3, static_cast<half>(-20));
            gmBegin = data.data() + 1;
            gmEnd = gmBegin + elements;
            scalarOutput = result.data() + 1;
            for (int64_t index = 0; index < elements; ++index) gmBegin[index] = static_cast<half>(index % 8);
            loadBytes = 0;
            storeBytes = 0;
            for (block_idx = 0; block_idx < blocks; ++block_idx) {
                OpsProfilingWarmup(gmBegin, scalarOutput, elements, length, kTileBytes);
                assert(stage == Idle && !eventPending);
            }
            for (int64_t index = 0; index < elements; ++index) {
                assert(gmBegin[index] == static_cast<half>(index % 8 + 1));
            }
            assert(data.front() == static_cast<half>(-10) && data.back() == static_cast<half>(-10));
            assert(result.front() == static_cast<half>(-20) && result.back() == static_cast<half>(-20));
            assert(*scalarOutput == static_cast<half>(0));
            assert(loadBytes == elements * sizeof(half) && storeBytes == loadBytes + sizeof(half));
        }
    }
}
"""


class CompiledWarmupHostModelTest(unittest.TestCase):
    """Host-only mocks check arithmetic and API sequencing, not NPU compilation."""

    def run_host_model(self, architecture: int | None, *, expected_error: str | None = None) -> None:
        compiler = shutil.which("g++")
        if compiler is None:
            self.skipTest("g++ is required for the host-only warmup model")
        source = KERNEL.read_text(encoding="utf-8")
        source = source.split('extern "C" void LaunchCompiledWarmupHalf(', 1)[0]
        source = source.replace('#include "c_api/asc_simd.h"', "")
        source = source.replace('#include "platform/platform_ascendc.h"', "")
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            model = directory / "warmup_host_model.cpp"
            executable = directory / "warmup_host_model"
            model.write_text(HOST_MODEL + source + HOST_CHECKS, encoding="utf-8")
            command = [compiler, "-std=c++17", "-I", str(KERNEL.parent), str(model), "-o", str(executable)]
            if architecture is not None:
                command.append(f"-D__NPU_ARCH__={architecture}")
            build = subprocess.run(command, capture_output=True, text=True, timeout=30)
            if expected_error is not None:
                self.assertNotEqual(build.returncode, 0)
                self.assertIn(expected_error, build.stderr)
                return
            self.assertEqual(build.returncode, 0, build.stderr)
            result = subprocess.run([str(executable)], capture_output=True, text=True, timeout=30)
            self.assertEqual(result.returncode, 0, result.stderr)

    def test_unsupported_device_architecture_is_rejected(self) -> None:
        self.run_host_model(9999, expected_error="Compiled warmup supports NPU architecture 3510 only")

    def test_3510_half_arithmetic_tails_and_events(self) -> None:
        self.run_host_model(3510)

    def test_host_pass_without_device_architecture(self) -> None:
        self.run_host_model(None)

    def test_build_rejects_unsupported_soc_before_loading_torch(self) -> None:
        build_script = ROOT / "assets/compiled_warmup/build.sh"
        result = subprocess.run(
            ["bash", str(build_script), "--soc=unsupported"], capture_output=True, text=True, timeout=10
        )
        self.assertEqual(result.returncode, 2)
        self.assertIn("--soc=ascend950", result.stderr)

    def test_device_source_uses_c_api_and_stable_kernel_name(self) -> None:
        source = KERNEL.read_text(encoding="utf-8")
        self.assertIn('#include "c_api/asc_simd.h"', source)
        self.assertIn('extern "C" __global__ __vector__ void OpsProfilingWarmup(', source)
        self.assertNotIn("AscendC::", source)
        self.assertNotIn("kernel_operator.h", source)
        plugin = (KERNEL.parent.parent / "op_plugin/compiled_warmup_plugin.cpp").read_text(encoding="utf-8")
        self.assertIn("x.scalar_type() == torch::kFloat16", plugin)
        self.assertIn("blockDim > 0 && blockLength > 0 && tileBytes > 0", plugin)


if __name__ == "__main__":
    unittest.main()
