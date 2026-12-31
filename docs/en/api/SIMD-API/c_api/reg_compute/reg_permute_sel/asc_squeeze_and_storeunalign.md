# asc_squeeze_and_storeunalign

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:50:01.854Z pushedAt=2026-12-28T11:33:30.930Z nl=2 -->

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

The header file path is `"c_api/reg_compute/compute/reg_permute_sel.h"`.

Reg calculation data move API. It compresses the elements selected by the mask `squeeze_mask` in the source vector data register `src1` into the destination vector data register `dst`, and continuously shifts these elements out to the Unified Buffer (UB). The compressed elements are arranged contiguously from the low bit of `dst` in their original order in `src1`, and the remaining elements in `dst` are set to 0.

This API uses the AR special register to record the total number of bytes of valid data continuously shifted out. Before the first call to this API, you need to call [asc_squeeze_and_storeunalign_init](asc_squeeze_and_storeunalign_init.md) to clear the AR register. Before the API is executed, the value in the AR register indicates the write offset relative to `dst_addr`, in bytes. After the API is executed, the total number of bytes of the elements selected this time is accumulated into the AR register. By calling this API consecutively while keeping `dst_addr` and `src0` unchanged, multiple groups of filtered results can be written to the UB continuously, with no need to update the address manually. The value in the AR register can be obtained via the [asc_get_squeeze_status](../../spr/asc_get_squeeze_status.md) API.

The API writes the main blocks that can be fully composed into 32B to the UB, and temporarily stores the tail block that is not full 32B in the unaligned register `src0`. After one or more consecutive shifts are complete, you need to call [asc_squeeze_and_storeunalign_finalize](asc_squeeze_and_storeunalign_finalize.md) to write the tail block to the UB.

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

```c
__simd_callee__ inline void asc_squeeze_and_storeunalign(__ubuf__ <dtype>* dst_addr,
                                                         vector_<dtype>& dst,
                                                         vector_store_unalign& src0,
                                                         vector_<dtype> src1,
                                                         vector_bool squeeze_mask)
```

### dtype Supported Data Types

The value of `dtype` is: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`.

### Typical Function Prototype Example

```c
__simd_callee__ inline void asc_squeeze_and_storeunalign(__ubuf__ float* dst_addr,
                                                         vector_float& dst,
                                                         vector_store_unalign& src0,
                                                         vector_float src1,
                                                         vector_bool squeeze_mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :--- | :--- | :--- |
| dst_addr | Output | Starting address of the destination operand in the UB. The address does not need to be 32B-aligned, but must be aligned by `sizeof(dtype)` bytes. During continuous shifting out, the actual write position is `dst_addr` plus the byte offset recorded in the AR register. The API does not modify the value of `dst_addr`. |
| dst | Output | Destination operand (vector data register), which returns the compression result by reference. The selected elements are arranged contiguously in the low bits, and the remaining elements are set to 0. |
| src0 | Input, Output | Unaligned register with a length of 32B, used to temporarily store the tail block that is not full 32B. The same register must be used during continuous shifting out and finalization. No pre-initialization of this register is required for the first call. |
| src1 | Input | Source operand (vector data register). |
| squeeze_mask | Input | Source operand mask (mask register). When the corresponding position is 1, the element is selected; when it is 0, the element is not selected. |

For details about the vector data register, mask register, and unaligned register, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Pipeline Type

PIPE_V

## Constraints

### General Constraints

- For the general constraints of Reg vector calculation C APIs, see [General Constraints](../overview.md#constraints).
- The UB capacity upper limit is 256KB, and the available capacity varies with the compile options and programming scenarios. The cumulative number of bytes recorded by `dst_addr` plus the AR register must not exceed the actual available capacity; otherwise, a write out-of-bounds exception is triggered.
- If this instruction has a data dependency with other instructions, you need to insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to ensure that multiple instructions are serialized and prevent abnormal data.

### Instruction Constraints

- Before each group of continuous shifting-out operations starts, you need to call [asc_squeeze_and_storeunalign_init](asc_squeeze_and_storeunalign_init.md) once. When calling this API consecutively, keep `dst_addr` and `src0` unchanged. After the last call, you need to call [asc_squeeze_and_storeunalign_finalize](asc_squeeze_and_storeunalign_finalize.md) once to complete the finalization.

## Examples

After saving the code as `example.asc`, you can compile and run it via the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```cpp
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;


constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t INPUT_COUNT = 139;
// Round up based on the single-round processing capability to ensure that the tail block of non-integer register length is also processed.
constexpr uint32_t REPEAT_COUNT = (INPUT_COUNT + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_INPUT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t SELECTED_PER_REGISTER = 22;
constexpr uint32_t OUTPUT_COUNT = (INPUT_COUNT / ELEMENTS_PER_REGISTER) * SELECTED_PER_REGISTER +
    ((INPUT_COUNT % ELEMENTS_PER_REGISTER) + 2) / 3;
constexpr uint32_t PADDED_OUTPUT_COUNT = ((OUTPUT_COUNT + ELEMENTS_PER_REGISTER - 1) /
    ELEMENTS_PER_REGISTER) * ELEMENTS_PER_REGISTER;
constexpr uint32_t LAST_SELECTED_COUNT = ((INPUT_COUNT % ELEMENTS_PER_REGISTER) + 2) / 3;

constexpr uint32_t DATA_BYTES = INPUT_COUNT * sizeof(float);
// Record the actual processing length uniformly for calculating the number of iterations and limiting the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = INPUT_COUNT;
__simd_vf__ inline void pack_selected(
    __ubuf__ float* output, __ubuf__ float* register_output, __ubuf__ float* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_float src;
    vector_float dst;
    vector_store_unalign unalign_reg;
    vector_bool pattern_mask = asc_create_mask_b32(PAT_M3);
    vector_bool full_mask = asc_create_mask_b32(PAT_ALL);
    // Keep the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = INPUT_COUNT;
    vector_bool store_mask = asc_create_mask_b32(PAT_ALL);

    asc_squeeze_and_storeunalign_init();
    for (uint16_t i = 0; i < repeat_time; ++i) {
        vector_bool valid_mask = asc_update_mask_b32(remaining_length);
        vector_bool squeeze_mask = asc_and(pattern_mask, valid_mask, full_mask);
        asc_loadalign(src, input + i * ELEMENTS_PER_REGISTER);
        asc_squeeze_and_storeunalign(output, dst, unalign_reg, src, squeeze_mask);
    }
    asc_squeeze_and_storeunalign_finalize(output, unalign_reg);
    asc_storealign(register_output, dst, store_mask);
}

__global__ __vector__ void squeeze_and_store_kernel(
    __gm__ float* output, __gm__ float* register_output, __gm__ float* input)
{
    asc_init();
    __ubuf__ float input_local[PADDED_INPUT_COUNT];
    __ubuf__ float output_local[PADDED_OUTPUT_COUNT];
    __ubuf__ float register_local[ELEMENTS_PER_REGISTER];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, PADDED_INPUT_COUNT * sizeof(float));
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(float));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<pack_selected>(output_local, register_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, PADDED_OUTPUT_COUNT * sizeof(float));
    asc_copy_ub2gm_align(register_output, register_local, ELEMENTS_PER_REGISTER * sizeof(float));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<float> input(PADDED_INPUT_COUNT, 0.0F);
    std::vector<float> output(PADDED_OUTPUT_COUNT, 0.0F);
    std::vector<float> register_output(ELEMENTS_PER_REGISTER, 0.0F);
    std::vector<float> golden;
    std::vector<float> register_golden(ELEMENTS_PER_REGISTER, 0.0F);
    for (uint32_t i = 0; i < INPUT_COUNT; ++i) input[i] = static_cast<float>(i) + 0.5F;
    for (uint32_t repeat = 0; repeat < REPEAT_COUNT; ++repeat) {
        const uint32_t offset = repeat * ELEMENTS_PER_REGISTER;
        const uint32_t valid_count = INPUT_COUNT - offset > ELEMENTS_PER_REGISTER ?
            ELEMENTS_PER_REGISTER : INPUT_COUNT - offset;
        for (uint32_t i = 0; i < valid_count; i += 3) {
            golden.push_back(input[offset + i]);
        }
    }
    const uint32_t last_offset = (REPEAT_COUNT - 1) * ELEMENTS_PER_REGISTER;
    for (uint32_t i = 0; i < LAST_SELECTED_COUNT; ++i) {
        register_golden[i] = input[last_offset + i * 3];
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    float* input_device = nullptr;
    float* output_device = nullptr;
    float* register_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), input.size() * sizeof(float),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), PADDED_OUTPUT_COUNT * sizeof(float),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&register_device), register_output.size() * sizeof(float),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, input.size() * sizeof(float), input.data(), input.size() * sizeof(float),
        ACL_MEMCPY_HOST_TO_DEVICE);
    squeeze_and_store_kernel<<<1, 0>>>(output_device, register_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(float), output_device, output.size() * sizeof(float),
        ACL_MEMCPY_DEVICE_TO_HOST);
    aclrtMemcpy(register_output.data(), register_output.size() * sizeof(float), register_device,
        register_output.size() * sizeof(float), ACL_MEMCPY_DEVICE_TO_HOST);

    const bool passed = std::equal(output.begin(), output.begin() + OUTPUT_COUNT, golden.begin()) &&
        std::equal(register_output.begin(), register_output.begin() + LAST_SELECTED_COUNT, register_golden.begin());
    std::cout << (passed ? "[Success] squeeze and unaligned store completed."
                         : "[Failed] output mismatch.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtFree(register_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
