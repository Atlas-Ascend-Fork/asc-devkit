# asc_loadalign_mask_upsample

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:35:53.689Z pushedAt=2026-12-28T11:33:30.816Z nl=2 -->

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

The header file path is `"c_api/reg_compute/load/loadalign.h"`.

Reads VL/16 length data from the 16-byte-aligned start address in the Unified Buffer (UB), repeats each bit twice to obtain VL/8 length data, and returns the mask register via the function returns.

This API has the same function as the prototype in [asc_loadalign_upsample](asc_loadalign_upsample.md) whose destination operand is a mask register in the aligned load-in mode, except that this API returns the result via the function returns.

**Figure 1** Upsample load-in mask register

![](../../../../figures/capi_loadalign_mask_upsample.png)

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

```c
__simd_callee__ inline vector_bool asc_loadalign_mask_upsample(__ubuf__ uint32_t* src)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| src | Input | Source UB address. The actual read address must be aligned to 16 bytes, and VL/16 length data is read. |

## Return Value

Returns the mask register that saves the 2x upsample load-in result, of type `vector_bool`, with a valid data length of VL/8.

## Constraints

- For general constraints on Reg vector compute C APIs, see [General Constraints](../overview.md#constraints).
- The actual read address of `src` must be aligned to 16 bytes, and the actual read range must be within the UB address space without exceeding the boundary; otherwise, an error is reported.
- If this instruction has a data dependency on other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to serialize multiple instructions and prevent abnormal data.

## Examples

After saving the code as `example.asc`, it can be compiled and run via the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;


constexpr uint32_t MASK_OUTPUT_WORD_COUNT = 11;
constexpr uint32_t MASK_DATA_WORDS_PER_REPEAT = 4;
constexpr uint32_t MASK_STORAGE_WORDS_PER_REPEAT = 8;
constexpr uint32_t MASK_OUTPUT_WORDS_PER_REPEAT = 8;
// Round up based on the single-round processing capability to ensure that the tail block of a non-integral register length is also processed.
constexpr uint32_t REPEAT_COUNT =
    (MASK_OUTPUT_WORD_COUNT + MASK_OUTPUT_WORDS_PER_REPEAT - 1) / MASK_OUTPUT_WORDS_PER_REPEAT;
constexpr uint32_t MASK_STORAGE_WORD_COUNT = MASK_STORAGE_WORDS_PER_REPEAT * REPEAT_COUNT;
constexpr uint32_t MASK_OUTPUT_STORAGE_WORD_COUNT = MASK_OUTPUT_WORDS_PER_REPEAT * REPEAT_COUNT;
constexpr uint32_t TOTAL_MASK_STORAGE_BYTES = MASK_STORAGE_WORD_COUNT * sizeof(uint32_t);
constexpr uint32_t TOTAL_MASK_OUTPUT_BYTES = MASK_OUTPUT_STORAGE_WORD_COUNT * sizeof(uint32_t);

// Record the actual processing length uniformly for computing the number of iterations and limiting the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = MASK_OUTPUT_WORD_COUNT;
constexpr uint32_t DATA_BYTES = TOTAL_LENGTH * sizeof(uint32_t);
__simd_vf__ inline void asc_loadalign_mask_upsample_vf(
    __ubuf__ uint32_t* output, __ubuf__ uint32_t* mask_input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    uint32_t remaining = MASK_OUTPUT_WORD_COUNT;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t valid_count = remaining > MASK_OUTPUT_WORDS_PER_REPEAT ?
            MASK_OUTPUT_WORDS_PER_REPEAT : remaining;
        const uint32_t input_offset = i * MASK_STORAGE_WORDS_PER_REPEAT;
        const uint32_t output_offset = i * MASK_OUTPUT_WORDS_PER_REPEAT;
        vector_bool mask = asc_loadalign_mask_upsample(mask_input + input_offset);
        asc_storealign(output + output_offset, mask);
        remaining -= valid_count;
    }
}

__global__ __vector__ void asc_loadalign_mask_upsample_kernel(
    __gm__ uint32_t* output, __gm__ uint32_t* mask_input)
{
    asc_init();
    __ubuf__ uint32_t output_local[MASK_OUTPUT_STORAGE_WORD_COUNT];
    __ubuf__ uint32_t mask_local[MASK_STORAGE_WORD_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(mask_local, mask_input, TOTAL_MASK_STORAGE_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = asc_get_vf_len() / sizeof(uint32_t) / 8;
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<asc_loadalign_mask_upsample_vf>(output_local, mask_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, TOTAL_MASK_OUTPUT_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint32_t> output(MASK_OUTPUT_STORAGE_WORD_COUNT, 0);
    std::vector<uint32_t> golden(MASK_OUTPUT_STORAGE_WORD_COUNT, 0x33333333u);
    std::vector<uint32_t> mask_input(MASK_STORAGE_WORD_COUNT, 0);
    for (uint32_t repeat = 0; repeat < REPEAT_COUNT; ++repeat) {
        const uint32_t offset = repeat * MASK_STORAGE_WORDS_PER_REPEAT;
        for (uint32_t i = 0; i < MASK_DATA_WORDS_PER_REPEAT; ++i) {
            mask_input[offset + i] = 0x55555555u;
        }
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    uint32_t* output_device = nullptr;
    uint32_t* mask_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), TOTAL_MASK_OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&mask_device), TOTAL_MASK_STORAGE_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(mask_device, TOTAL_MASK_STORAGE_BYTES, mask_input.data(), TOTAL_MASK_STORAGE_BYTES,
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_loadalign_mask_upsample_kernel<<<1, 0>>>(output_device, mask_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), TOTAL_MASK_OUTPUT_BYTES, output_device, TOTAL_MASK_OUTPUT_BYTES,
        ACL_MEMCPY_DEVICE_TO_HOST);

    bool passed = true;
    for (uint32_t i = 0; i < MASK_OUTPUT_WORD_COUNT; ++i) passed = passed && output[i] == golden[i];
    std::cout << (passed ? "[Success]" : "[Failed]")
              << " asc_loadalign_mask_upsample example." << std::endl;
    aclrtFree(output_device);
    aclrtFree(mask_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
