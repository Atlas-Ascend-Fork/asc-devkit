# asc_mem_bar

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:55:38.111Z pushedAt=2026-12-28T11:33:30.940Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Not supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->

## Description

The header file path is `"c_api/reg_compute/reg_sync.h"`.

Synchronization instruction between different pipelines in Reg vector computation. This synchronization instruction specifies the source pipeline and the destination pipeline. As shown in the following figure, the destination pipeline waits for all instructions on the source pipeline to complete before execution.
In read/write scenarios, when the read instruction and the write instruction use the same registers, register ordering is triggered, and instructions execute in code order without requiring a synchronization instruction. When different registers are used, a synchronization instruction is required to ensure the read/write instructions execute. The same applies to write/write scenarios.

![Pipeline wait diagram within a SIMD_VF function](../../../../figures/simd_vf_pipeline_wait_diagram.png)

This API takes effect only on the AIV.

## Prototype

```cpp
__simd_callee__ inline void asc_mem_bar(MEM_TYPE mem_type)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :----- | :------- | :------- |
| mem_type | Input | Type of the synchronization pipeline, of type `MEM_TYPE`. For the value range, see Table 2 `mem_type` value description. |

**Table 2** mem_type value range supported by this API (for the meaning of source pipeline/destination pipeline, see Table 3 Reg computation pipeline description)

| Value | Source Pipeline | Destination Pipeline |
| ------ | -------- | -------- |
| `VV_ALL` | `VEC_ALL` | `VEC_ALL` |
| `VST_VLD` | `VEC_STORE` | `VEC_LOAD` |
| `VLD_VST` | `VEC_LOAD` | `VEC_STORE` |
| `VST_VST` | `VEC_STORE` | `VEC_STORE` |
| `VS_ALL` | `VEC_ALL` | `SCALAR_ALL` |
| `VST_LD` | `VEC_STORE` | `SCALAR_LOAD` |
| `VLD_ST` | `VEC_LOAD` | `SCALAR_STORE` |
| `VST_ST` | `VEC_STORE` | `SCALAR_STORE` |
| `SV_ALL` | `SCALAR_ALL` | `VEC_ALL` |
| `ST_VLD` | `SCALAR_STORE` | `VEC_LOAD` |
| `LD_VST` | `SCALAR_LOAD` | `VEC_STORE` |
| `ST_VST` | `SCALAR_STORE` | `VEC_STORE` |

**Table 3** Reg computation pipeline description

| Pipeline | Meaning |
| ------ | -------- |
| `VEC_STORE` | Vector UB write pipeline within a `SIMD_VF` function.<br>Corresponds to register-to-UB move instructions, for example [asc_storealign](../store/asc_storealign.md). |
| `VEC_LOAD` | Vector UB read pipeline within a `SIMD_VF` function.<br>Corresponds to UB-to-register move instructions, for example [asc_loadalign](../load/asc_loadalign.md). |
| `SCALAR_STORE` | Scalar UB write pipeline within a `SIMD_VF` function. |
| `SCALAR_LOAD` | Scalar UB read pipeline within a `SIMD_VF` function. |
| `VEC_ALL` | All vector UB read/write pipelines within a `SIMD_VF` function. |
| `SCALAR_ALL` | All scalar UB read/write pipelines within a `SIMD_VF` function. |

## Return Value

None

## Constraints

### General Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).

### Instruction Constraints

- In read/write dependency scenarios, if the read instruction and the write instruction use the same registers, register ordering is triggered, and instructions execute in code order without requiring an additional synchronization instruction.
- Redundant synchronization instructions degrade performance. Avoid calling the synchronization instruction multiple times by hoisting it out of the loop or splitting the loop.
- Synchronization is required only when Unified Buffer (UB) data has dependencies. Whether a dependency exists depends on whether the memory read/written by the instructions overlaps. The read/write memory patterns of some move instructions are as follows:
  - Instructions such as [asc_gather](../ub_gather/asc_gather.md)/[asc_scatter](../scatter/asc_scatter.md)/[asc_gather_datablock](../ub_gather/asc_gather_datablock.md) depend on the `index` address offset.
  - [asc_loadalign_brc_elem](../load/asc_loadalign_brc_elem.md) reads 32B of data with a single instruction and then broadcasts the first element.

## Examples

In the following example, the previous loop pass writes the accumulation result to UB via `asc_storealign`, and the next loop pass reads the result from the same UB address space via `asc_loadalign`. Because the two instructions use different vector data registers, `asc_mem_bar(VST_VLD)` must be called before the next loop pass reads UB, to wait for the previous loop pass to complete writing to UB.

The example input contains 323 `float` elements, with up to 64 elements processed per loop pass. The last loop pass processes the remaining 3 elements via `mask`.

After saving the code as `example.asc`, compile and run it with the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```cpp
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;


constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t ELEMENT_COUNT = 323;
// Round up based on the per-pass processing capacity to ensure the tail block of non-whole-register length is also processed.
constexpr uint32_t REPEAT_COUNT =
    (ELEMENT_COUNT + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity by whole register blocks to avoid out-of-bounds whole-register access in the tail iteration; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t OUTPUT_COUNT = ELEMENTS_PER_REGISTER;
constexpr uint32_t INPUT_BYTES = PADDED_ELEMENT_COUNT * sizeof(float);
constexpr uint32_t OUTPUT_BYTES = OUTPUT_COUNT * sizeof(float);

// Record the actual processing length uniformly for calculating the iteration count and limiting the valid range of the tail iteration.
constexpr uint32_t TOTAL_LENGTH = ELEMENT_COUNT;
constexpr uint32_t DATA_BYTES = TOTAL_LENGTH * sizeof(float);
__simd_vf__ inline void accumulate_vf(__ubuf__ float* data, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_float src0;
    vector_float src1;
    vector_float dst;
    // Retain the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = ELEMENT_COUNT > ELEMENTS_PER_REGISTER ?
        ELEMENT_COUNT - ELEMENTS_PER_REGISTER : 0;

    for (uint16_t i = 1; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_mem_bar(VST_VLD);
        asc_loadalign(src0, data);
        asc_loadalign(src1, data + offset);
        asc_add(dst, src0, src1, mask);
        asc_storealign(data, dst, mask);
    }
}

__global__ __vector__ void asc_mem_bar_kernel(__gm__ float* output, __gm__ float* input)
{
    asc_init();
    __ubuf__ float data_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(data_local, input, INPUT_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(float));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<accumulate_vf>(data_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, data_local, OUTPUT_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<float> input(PADDED_ELEMENT_COUNT, 0.0f);
    std::vector<float> output(OUTPUT_COUNT, 0.0f);
    std::vector<float> expected(OUTPUT_COUNT, 0.0f);
    for (uint32_t i = 0; i < ELEMENT_COUNT; ++i) {
        input[i] = static_cast<float>(i);
    }
    for (uint32_t offset = 0; offset < ELEMENT_COUNT; offset += ELEMENTS_PER_REGISTER) {
        const uint32_t valid_count = ELEMENT_COUNT - offset < ELEMENTS_PER_REGISTER ?
            ELEMENT_COUNT - offset : ELEMENTS_PER_REGISTER;
        for (uint32_t i = 0; i < valid_count; ++i) {
            expected[i] += input[offset + i];
        }
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    float* input_device = nullptr;
    float* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), INPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, INPUT_BYTES, input.data(), INPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_mem_bar_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    bool passed = true;
    for (uint32_t i = 0; i < OUTPUT_COUNT; ++i) {
        if (std::fabs(output[i] - expected[i]) > 1e-6f) {
            passed = false;
            break;
        }
    }
    std::cout << (passed ? "[Success] asc_mem_bar completed."
                         : "[Failed] asc_mem_bar output mismatch.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
