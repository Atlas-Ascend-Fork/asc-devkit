# asc_reduce_max

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T15:29:58.393Z pushedAt=2026-12-29T08:12:46.177Z nl=2 -->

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

The header file path is `"c_api/reg_compute/compute/reg_reduce.h"`.

Performs a reduction maximum operation on the source operand `src` based on `mask` to obtain the reduction result. The result is saved in element 0 of `dst`, the raw bit pattern of the index of the maximum value in `src` is saved in element 1 of `dst`, and the other elements in `dst` are set to 0. If multiple maximum values exist, the minimum index is retained. The calculation formula is as follows:

$$
\begin{aligned}
dst_0 &= \max\{src_i \mid mask_i = 1\} \\
dst_1 &= \operatorname{argmax}\{src_i \mid mask_i = 1\}
\end{aligned}
$$

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

```c
// Return the result via the function returns (placeholder form)
__simd_callee__ inline vector_<dtype> asc_reduce_max(vector_<dtype> src,
                                                     vector_bool mask)

// Output the result via a reference parameter (placeholder form)
__simd_callee__ inline void asc_reduce_max(vector_<dtype>& dst,
                                           vector_<dtype> src,
                                           vector_bool mask)
```

### Supported Data Types of dtype

The value of `dtype` is one of the following: `int16_t`, `uint16_t`, `half`, `int32_t`, `uint32_t`, `float`.

### Typical Function Prototype Example

```c
// Example: Perform a reduction maximum operation on an int16_t vector data register.
__simd_callee__ inline void asc_reduce_max(vector_int16_t& dst,
                                           vector_int16_t src,
                                           vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| ------ | --------- | ---------------------------------------- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Mask register, used to control whether each element participates in the reduction. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

- Output the result via a reference parameter: the reduction result is written to `dst`.
- Return the result via the function returns: returns the reduction result, whose type is a vector data register and is consistent with the data type of `src`.

## Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- Elements not selected by `mask` are treated as the minimum value of the corresponding data type. For floating-point types, the minimum value is `-inf`. If all elements in `src` are not selected by `mask`, the minimum value is written to element 0 of `dst`, and the remaining elements are set to 0.
- The comparison follows $max(-0, +0) = +0$.
- If nan exists in the input data, nan is written to element 0 of `dst`, and the index of the first nan is written to element 1 of `dst`.

## Key Features

**The reduction produces two results, value + index, and the index value requires a forced type conversion**:

The index of `dst` is stored according to the data type of `dst`. For example, when `dst` is of the half type, the index is stored as the half type. Therefore, reading the index requires the reinterpret\_cast method to convert it to an integer type. If the data type is half, use reinterpret\_cast\<uint16_t\*\>; if the data type is float, use reinterpret\_cast\<uint32\_t\*\>. For how to extract the value and the index separately, see [Examples](#examples).

## Examples

Save the following code as `example.asc` and compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```cpp
// This example uses the half type to demonstrate extracting the "value + index" from the reduction result separately.
// In the reduction result, element 0 of dst is the maximum value, and element 1 is the raw bit pattern of the maximum index.
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"
namespace {
constexpr uint8_t MUTEX_ID = 0;

constexpr uint32_t ELEMENTS_PER_REGISTER = 128;
constexpr uint32_t DATA_BYTES = 133 * sizeof(half);
// Record the actual processing length uniformly to compute the number of iterations and limit the valid range of the tail iteration.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(half);
// Round up based on the per-iteration processing capability to ensure that the tail block of a non-entire register length is also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity based on complete register blocks to avoid out-of-bounds access to the entire register in the tail iteration; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = TOTAL_LENGTH * sizeof(half);
constexpr uint32_t PADDED_BUFFER_BYTES = PADDED_ELEMENT_COUNT * sizeof(half);

__simd_vf__ inline void reduce(__ubuf__ half* dst, __ubuf__ half* src, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_half dst_reg, src_reg;
    // Reserve the remaining valid element count for updating the mask to process the tail block.
    uint32_t remaining_length = 2;
    vector_bool result_mask = asc_update_mask_b16(remaining_length);
    uint32_t remaining_length_2 = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b16(remaining_length_2);
        asc_loadalign(src_reg, src + offset);
        asc_reduce_max(dst_reg, src_reg, mask);
        asc_storealign(dst + offset, dst_reg, result_mask);
    }
}
__global__ __vector__ void asc_reduce_max_kernel(__gm__ half* dst, __gm__ half* src)
{
    asc_init();
    __ubuf__ half dst_local[PADDED_ELEMENT_COUNT], src_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src_local, src, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(half));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<reduce>(dst_local, src_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace
int main()
{
    std::vector<half> src(PADDED_ELEMENT_COUNT, half(-1000.0f));
    std::vector<half> output(PADDED_ELEMENT_COUNT, half(0));
    std::vector<half> golden_value(REPEAT_COUNT);
    std::vector<uint16_t> golden_index(REPEAT_COUNT);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        src[i] = half(static_cast<float>(i) + 1.0f);
    }
    for (uint32_t repeat = 0; repeat < REPEAT_COUNT; ++repeat) {
        const uint32_t offset = repeat * ELEMENTS_PER_REGISTER;
        const uint32_t remaining = TOTAL_LENGTH - offset;
        const uint32_t remaining_length_2 = remaining < ELEMENTS_PER_REGISTER ? remaining : ELEMENTS_PER_REGISTER;
        golden_value[repeat] = src[offset + remaining_length_2 - 1];
        golden_index[repeat] = static_cast<uint16_t>(remaining_length_2 - 1);
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    half* src_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    half* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src_device, PADDED_BUFFER_BYTES, src.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_reduce_max_kernel<<<1, 0>>>(dst_device, src_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), PADDED_BUFFER_BYTES, dst_device, PADDED_BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    bool passed = true;
    for (uint32_t repeat = 0; repeat < REPEAT_COUNT; ++repeat) {
        const uint32_t offset = repeat * ELEMENTS_PER_REGISTER;
        half max_value = output[offset];  // Extract the maximum value of the current VL.
        uint16_t max_index = *reinterpret_cast<uint16_t*>(&output[offset + 1]);  // Extract the maximum index of the current VL.
        passed = passed && (static_cast<float>(max_value) == static_cast<float>(golden_value[repeat]))
                 && (max_index == golden_index[repeat]);
    }
    std::cout << (passed ? "[Success] asc_reduce_max passed." : "[Failed] asc_reduce_max failed.") << std::endl;
    aclrtFree(dst_device);
    aclrtFree(src_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
