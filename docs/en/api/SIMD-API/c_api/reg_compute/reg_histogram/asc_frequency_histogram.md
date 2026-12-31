# asc_frequency_histogram

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:39:27.862Z pushedAt=2026-12-28T11:33:30.914Z nl=2 -->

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

The header file path is `"c_api/reg_compute/compute/reg_histogram.h"`.

Performs frequency statistics on the elements in the input vector data register to generate a histogram. The statistics result is accumulated on top of the original data in the destination vector data register. A mask can be configured to indicate the elements that participate in the statistics: elements with a mask value of 1 participate in the statistics, and elements with a mask value of 0 do not. The mask does not affect the write behavior of the destination vector register.

Because the data type of the source vector data register `src` is `uint8_t` (value range 0 to 255), while each element of the destination vector data register `dst` is `uint16_t`, and one Vector Length can store 128 `uint16_t` data elements, this API supports two modes:

- **Low bit pattern (`BIN0`)**: Counts the occurrence count of values in `src` within the range [0, 127] and accumulates them into `dst`. `dst[0]` represents the occurrence count of value 0, and `dst[127]` represents the occurrence count of value 127.
- **High bit pattern (`BIN1`)**: Counts the occurrence count of values in `src` within the range [128, 255] and accumulates them into `dst`. `dst[0]` represents the occurrence count of value 128, and `dst[127]` represents the occurrence count of value 255.

The following figure shows an example:

![Frequency statistics](../../../../figures/asc_frequency_histogram.png)

This API is a Reg vector calculation API and takes effect only on the AIV.

## Prototype

### Low Bit Pattern

```cpp
__simd_callee__ inline void asc_frequency_histogram_bin0(vector_uint16_t& dst,
                                                         vector_uint8_t src,
                                                         vector_bool mask)
```

### High Bit Pattern

```cpp
__simd_callee__ inline void asc_frequency_histogram_bin1(vector_uint16_t& dst,
                                                         vector_uint8_t src,
                                                         vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Input/Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), which indicates the elements that participate in the calculation. Elements at positions with a value of 1 participate in the calculation, and elements at positions with a value of 0 do not. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

### General Constraints

- For the general constraints of Reg vector calculation C APIs, see [General Constraints](../overview.md#constraints).

### Calculation Constraints

- `mask` is used to filter the source operand and does not affect the original data and write behavior of the positions in `dst` that are not accumulated. When a mask bit is 0, the value at the corresponding position of the source operand `src` is ignored, and the value at the corresponding position of `dst` is the statistics result obtained after ignoring `src` at that position.
- The statistics result in `dst` is accumulated on top of the original data. `dst` must be initialized before the first statistics operation. When this API is called multiple times, the statistics result of each subsequent call is accumulated into the statistics result of the previous call.
- The data type of `dst` is `uint16_t`, and the maximum value of a single statistics result is 65535. The user must ensure that the accumulated statistics result does not exceed this range; otherwise, overflow occurs.

## Examples

After saving the code as `example.asc`, it can be compiled and run using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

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


constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
constexpr uint32_t INPUT_COUNT = 300;
// Round up based on the single-round processing capability to ensure that the tail block of a non-integral register length is also processed.
constexpr uint32_t REPEAT_COUNT = (INPUT_COUNT + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_INPUT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BIN_COUNT = 256;
constexpr uint32_t PADDED_INPUT_BYTES = PADDED_INPUT_COUNT * sizeof(uint8_t);
constexpr uint32_t OUTPUT_BYTES = BIN_COUNT * sizeof(uint16_t);

// Record the actual processing length uniformly for calculating the number of iterations and limiting the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = INPUT_COUNT;
constexpr uint32_t DATA_BYTES = TOTAL_LENGTH * sizeof(uint8_t);
__simd_vf__ inline void histogram_vf(__ubuf__ uint16_t* output, __ubuf__ uint8_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_uint8_t src;
    vector_uint16_t dst0;
    vector_uint16_t dst1;
    vector_bool dst_mask = asc_create_mask_b16(PAT_ALL);

    asc_duplicate_scalar(dst0, static_cast<uint16_t>(0));
    asc_duplicate_scalar(dst1, static_cast<uint16_t>(0));
    // Retain the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = INPUT_COUNT;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool src_mask = asc_update_mask_b8(remaining_length);
        asc_loadalign(src, input + offset);
        asc_frequency_histogram_bin0(dst0, src, src_mask);
        asc_frequency_histogram_bin1(dst1, src, src_mask);
    }
    asc_storealign(output, dst0, dst_mask);
    asc_storealign(output + 128, dst1, dst_mask);
}

__global__ __vector__ void asc_frequency_histogram_kernel(__gm__ uint16_t* output,
                                                           __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t input_local[PADDED_INPUT_COUNT];
    __ubuf__ uint16_t output_local[BIN_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, PADDED_INPUT_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<histogram_vf>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, OUTPUT_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint8_t> input(PADDED_INPUT_COUNT, 0);
    std::vector<uint16_t> output(BIN_COUNT, 0);
    std::vector<uint16_t> expected(BIN_COUNT, 0);
    for (uint32_t i = 0; i < INPUT_COUNT; ++i) {
        input[i] = static_cast<uint8_t>((i * 37U + 11U) & 0xffU);
        ++expected[input[i]];
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint16_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), PADDED_INPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, PADDED_INPUT_BYTES, input.data(), PADDED_INPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_frequency_histogram_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    bool passed = true;
    for (uint32_t i = 0; i < BIN_COUNT; ++i) {
        if (output[i] != expected[i]) {
            passed = false;
            break;
        }
    }
    std::cout << (passed ? "[Success] asc_frequency_histogram completed."
                         : "[Failed] asc_frequency_histogram output mismatch.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```

## See Also

| API | Description |
| --- | --- |
| [asc_cumulative_histogram](asc_cumulative_histogram.md) | Use asc_cumulative_histogram when the number of elements not greater than each threshold needs to be counted directly. |
