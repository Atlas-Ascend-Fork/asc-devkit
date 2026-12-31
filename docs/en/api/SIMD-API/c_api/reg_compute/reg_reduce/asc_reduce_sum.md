# asc_reduce_sum

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T15:29:31.204Z pushedAt=2026-12-29T08:12:46.174Z nl=2 -->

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

Performs a reduction summation on the source operand `src` according to `mask`, summing all elements in `src` that participate in computation to obtain the reduction result. The result is saved at position 0 in `dst`. Reference pseudocode:

```python
def asc_reduce_sum(dst, src, mask):
    values = [src[i] if mask[i] else 0 for i in range(len(src))]
    while len(values) > 1:
        values = [values[i] + values[i + 1]
                  for i in range(0, len(values), 2)]
    dst[0] = values[0]                  # Summation value
    for i in range(1, len(dst)):
        dst[i] = 0                      # Set the remaining positions to 0
```

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

```c
// Return the result via the function return value (placeholder form)
__simd_callee__ inline vector_<dst_dtype> asc_reduce_sum(vector_<src_dtype> src,
                                                         vector_bool mask)

// Output the result via reference parameters (placeholder form)
__simd_callee__ inline void asc_reduce_sum(vector_<dst_dtype>& dst,
                                           vector_<src_dtype> src,
                                           vector_bool mask)
```

### Data Types Supported by src_dtype and dst_dtype

| `src_dtype` | `dst_dtype` |
| ----------- | ----------- |
| `int16_t` | `int32_t` |
| `uint16_t` | `uint32_t` |
| `half` | `half` |
| `int32_t` | `int32_t` |
| `uint32_t` | `uint32_t` |
| `float` | `float` |

### Typical Prototype Example

```c
// Example: Perform reduction summation on a float vector data register
__simd_callee__ inline void asc_reduce_sum(vector_float& dst,
                                           vector_float src,
                                           vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| ------ | --------- | ---------------------------------------- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Mask register, which controls whether each element participates in the reduction. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

- Output the result via reference parameters: The reduction result is written to `dst`.
- Return the result via the function return value: The reduction result is returned, with a type of vector data register consistent with the data type of `dst_dtype`.

## Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- The accumulation order within the instruction uses binary tree accumulation, and the result is written continuously to the destination operand, with the other elements in the destination operand set to 0.
- When no element participates in computation (`mask` is all 0), 0 is written to the corresponding position of the destination operand (specifically, +0 for floating-point numbers).
- For inputs of type `uint16_t`/`int16_t`, the precision is promoted to `uint32_t`/`int32_t` for computation.

## Key Features

**asc_reduce_sum accumulation order**:

The sum of the valid elements in the source operand `src` is computed using binary tree accumulation.

Taking the summation of data of type `half` as an example, when `src` contains 128 numbers, they are added pairwise in a binary tree manner. The computation process is shown in the following figure:

1. data1 and data2 are added to obtain data01, data3 and data4 are added to obtain data02, ..., data125 and data126 are added to obtain data63, and data127 and data128 are added to obtain data64;
2. data01 and data02 are added to obtain data001, data03 and data04 are added to obtain data002, ..., and data63 and data64 are added to obtain data032;
3. By analogy, the destination operand is obtained as one `half`-type datum sum.

**Figure 1** reg_reduce_index

![reg_reduce_index](../../../../figures/reg_reduce_index.png "reg_reduce_index")

## Examples

After saving the code as `example.asc`, it can be compiled and run using the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture according to the actual product model. For the mapping between specific products and NPU architectures, see [__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```c
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"
namespace {
constexpr uint8_t MUTEX_ID = 0;

template <typename T>
bool compare_data(const std::vector<T>& actual, const std::vector<T>& expected, double tolerance = 0.0)
{
    if (actual.size() != expected.size()) return false;
    for (size_t i = 0; i < actual.size(); ++i) {
        if (actual[i] == expected[i]) continue;
        const double diff = static_cast<double>(actual[i]) - static_cast<double>(expected[i]);
        if (!(diff <= tolerance && diff >= -tolerance)) return false;
    }
    return true;
}

constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t DATA_BYTES = 137 * sizeof(uint32_t);
// Record the actual processing length uniformly to calculate the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint32_t);
// Round up according to the processing capacity of a single round to ensure that tail blocks of non-whole-register length are also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity by complete register blocks to avoid out-of-bounds access to the whole register in the tail round; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
__simd_vf__ inline void reduce(__ubuf__ uint32_t* dst, __ubuf__ uint32_t* src, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Reserve the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_uint32_t dst_reg, src_reg;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_loadalign(src_reg, src + offset);
        asc_reduce_sum(dst_reg, src_reg, mask);
        asc_storealign(dst + offset, dst_reg, mask);
    }
}
__global__ __vector__ void asc_reduce_sum_kernel(__gm__ uint32_t* dst, __gm__ uint32_t* src)
{
    asc_init();
    __ubuf__ uint32_t dst_local[PADDED_ELEMENT_COUNT], src_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src_local, src, TOTAL_LENGTH * sizeof(uint32_t));
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint32_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<reduce>(dst_local, src_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, TOTAL_LENGTH * sizeof(uint32_t));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace
int main()
{
    std::vector<uint32_t> src(TOTAL_LENGTH), output(TOTAL_LENGTH, 0), golden(TOTAL_LENGTH, 0);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) src[i] = i + 1;
    for (uint32_t offset = 0; offset < TOTAL_LENGTH; offset += ELEMENTS_PER_REGISTER) {
        uint32_t sum = 0;
        const uint32_t end = (offset + ELEMENTS_PER_REGISTER < TOTAL_LENGTH) ?
            offset + ELEMENTS_PER_REGISTER : TOTAL_LENGTH;
        for (uint32_t i = offset; i < end; ++i) sum += src[i];
        golden[offset] = sum;
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint32_t* src_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src_device), (TOTAL_LENGTH) * sizeof(uint32_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    uint32_t* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), (TOTAL_LENGTH) * sizeof(uint32_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src_device, src.size() * sizeof(uint32_t), src.data(), src.size() * sizeof(uint32_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_reduce_sum_kernel<<<1, 0>>>(dst_device, src_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(uint32_t), dst_device, output.size() * sizeof(uint32_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    const bool passed = compare_data(output, golden);
    std::cout << (passed ? "[Success] asc_reduce_sum passed."
                         : "[Failed] asc_reduce_sum failed.")
              << std::endl;
    aclrtFree(dst_device);
    aclrtFree(src_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```

## See Also

| API | Description |
| --- | --- |
| [asc_pair_reduce_sum](asc_pair_reduce_sum.md) | Use asc_pair_reduce_sum when the sum value of each adjacent element pair needs to be retained. |
| [asc_reduce_sum_datablock](asc_reduce_sum_datablock.md) | Use asc_reduce_sum_datablock when the elements participating in computation within each 32-byte DataBlock need to be summed separately, with each DataBlock outputting one sum value. |
