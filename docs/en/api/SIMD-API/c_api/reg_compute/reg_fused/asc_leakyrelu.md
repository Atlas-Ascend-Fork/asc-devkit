# asc_leakyrelu

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:35:15.314Z pushedAt=2026-12-28T11:33:30.906Z nl=2 -->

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

The header file path is `"c_api/reg_compute/compute/reg_fused.h"`.

Performs the Leaky ReLU operation on the elements in the source vector data register based on the mask, and returns the result via the function return value or writes it to the destination vector data register. Elements greater than 0 in the source operand are written directly to the output result, and elements less than or equal to 0 are multiplied by a scalar immediate value before being written to the output result. Elements whose corresponding mask position is 1 participate in the computation, and elements whose corresponding mask position is 0 are set to zero in the output result. The calculation formula is as follows:

$$
dst_i = \begin{cases} src_i & src_i > 0 \\ src_i \times \alpha & src_i \leq 0 \end{cases}
$$

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

```c
// Return the result via the function return value (placeholder form).
__simd_callee__ inline vector_<dtype> asc_leakyrelu(vector_<dtype> src,
                                                    <dtype> alpha,
                                                    vector_bool mask)

// Output the result via a reference parameter (placeholder form).
__simd_callee__ inline void asc_leakyrelu(vector_<dtype>& dst,
                                          vector_<dtype> src,
                                          <dtype> alpha,
                                          vector_bool mask)
```

### dtype Supported Data Types

`dtype` can be `half` or `float`.

### Typical Function Prototype Example

```c
// Return the result via the function return value.
__simd_callee__ inline vector_half asc_leakyrelu(vector_half src,
                                                 half alpha,
                                                 vector_bool mask)

// Output the result via a reference parameter.
__simd_callee__ inline void asc_leakyrelu(vector_half& dst,
                                          vector_half src,
                                          half alpha,
                                          vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Destination operand (vector data register). This parameter is included only in the return type API, and its data type must be consistent with `src`. |
| src | Input | Source operand (vector data register). |
| alpha | Input | Slope of the negative half-axis (scalar). Its data type must be consistent with `src`. |
| mask | Input | Source operand mask (mask register), which indicates the elements that participate in the computation. Elements whose corresponding position is 1 participate in the computation, and elements whose corresponding position is 0 do not participate. Elements not selected by `mask` are set to zero in the output. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

For the return type API, a vector data register that saves the Leaky ReLU computation result is returned, and its data type is consistent with `src`.

## Constraints

### General Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- Elements whose mask bit is 0 do not participate in the computation, and 0 is written to the corresponding position of the output result.

### Computation Constraints

- When the data in the source vector data register is negative zero (-0), it is processed as a negative number, and the multiplication complies with the IEEE 754 floating-point multiplication rules.

## Examples

After saving the code as `example.asc`, compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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
constexpr uint32_t DATA_BYTES = 137 * sizeof(float);
// Record the actual processing length uniformly to calculate the number of iterations and limit the valid range of the tail iteration.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(float);
// Round up based on the per-iteration processing capability to ensure that the tail block of a non-full register length is also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity by full register blocks to avoid out-of-bounds full register access in the tail iteration; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = TOTAL_LENGTH * sizeof(float);
constexpr float ALPHA = 0.1f;

__simd_vf__ inline void leakyrelu_vf(__ubuf__ float* output, __ubuf__ float* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_float src;
    // Retain the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_loadalign(src, input + offset);
        vector_float dst = asc_leakyrelu(src, ALPHA, mask);
        asc_storealign(output + offset, dst, mask);
    }
}

__global__ __vector__ void asc_leakyrelu_kernel(__gm__ float* output, __gm__ float* input)
{
    asc_init();
    __ubuf__ float output_local[PADDED_ELEMENT_COUNT];
    __ubuf__ float input_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(float));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<leakyrelu_vf>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<float> input(TOTAL_LENGTH);
    std::vector<float> output(TOTAL_LENGTH, 0.0f);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        input[i] = static_cast<float>(static_cast<int32_t>(i) - 64);
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    float* input_device = nullptr;
    float* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, BUFFER_BYTES, input.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_leakyrelu_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BUFFER_BYTES, output_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    bool passed = true;
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        const float expected = input[i] > 0.0f ? input[i] : input[i] * ALPHA;
        if (std::fabs(output[i] - expected) > 1e-6f) {
            passed = false;
            break;
        }
    }
    std::cout << (passed ? "[Success] asc_leakyrelu completed."
                         : "[Failed] asc_leakyrelu output mismatch.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
