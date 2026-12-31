# asc_unsqueeze

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:50:37.807Z pushedAt=2026-12-28T11:33:30.932Z nl=2 -->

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

Decompresses the data in dst according to mask, or returns the decompression result via function returns. Decompression method: the 0th element in dst is set to 0, and the i-th element in dst equals the number of 1s from the 0th to the (i-1)-th element in mask. The most significant bit of mask is ignored and does not participate in the count.

The specific algorithm is shown in Figure 1. The first element of dst is 0. For subsequent elements, when the valid mask bit corresponding to dst[i-1] is 1, the value of dst[i] is dst[i-1] + 1; when the corresponding valid mask bit is 0, the value of dst[i] is dst[i-1].

**Figure 1** unsqueeze process

![unsqueeze process](../../../../figures/asc_unsqueeze.png)

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

```c
// Return the result via function returns.
__simd_callee__ inline vector_uint8_t asc_unsqueeze_u8(vector_bool mask)
__simd_callee__ inline vector_int8_t asc_unsqueeze_s8(vector_bool mask)
__simd_callee__ inline vector_uint16_t asc_unsqueeze_u16(vector_bool mask)
__simd_callee__ inline vector_int16_t asc_unsqueeze_s16(vector_bool mask)
__simd_callee__ inline vector_uint32_t asc_unsqueeze_u32(vector_bool mask)
__simd_callee__ inline vector_int32_t asc_unsqueeze_s32(vector_bool mask)

// Output the result via a reference parameter.
__simd_callee__ inline void asc_unsqueeze(vector_<dtype>& dst,
                                          vector_bool mask)
```

### Supported Data Types of dtype

The values of `dtype` are `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `int32_t`, and `uint32_t`. The returns-type API distinguishes data types by the function name suffix. The correspondence is as follows:

| Function Name Suffix | Data Type |
|---|---|
| u8 | uint8_t |
| s8 | int8_t |
| u16 | uint16_t |
| s16 | int16_t |
| u32 | uint32_t |
| s32 | int32_t |

### Typical Function Prototype Example

```c
// Example: Perform decompression on an int8_t vector data register and return the result via function returns.
__simd_callee__ inline vector_int8_t asc_unsqueeze_s8(vector_bool mask)

// Example: Perform decompression on an int8_t vector data register.
__simd_callee__ inline void asc_unsqueeze(vector_int8_t& dst,
                                          vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Input/Output | Source and destination vector data register. Only the non-returns-type API includes this parameter. The API writes the count result during mask prefix counting. |
| mask | Input | Source mask register, used to provide decompression information for dst. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

For the returns-type API, returns the vector data register that saves the decompression result. The data type is determined by the function name suffix (see the correspondence table in the function prototype).

## Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- dst and mask are vector data registers/mask registers.

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture according to the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510&& ./main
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

template <typename T>
void print_data(const char* label, const std::vector<T>& values)
{
    std::cout << label << ":";
    const size_t count = values.size() < 8 ? values.size() : 8;
    for (size_t i = 0; i < count; ++i) std::cout << ' ' << +values[i];
    if (values.size() > count) std::cout << " ...";
    std::cout << std::endl;
}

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

template <typename T>
bool compare_range_data(const std::vector<T>& actual, const std::vector<T>& expected,
    size_t begin, size_t remaining_length, double tolerance = 0.0)
{
    if (begin + remaining_length > actual.size() || begin + remaining_length > expected.size()) return false;
    for (size_t i = begin; i < begin + remaining_length; ++i) {
        if (actual[i] == expected[i]) continue;
        const double diff = static_cast<double>(actual[i]) - static_cast<double>(expected[i]);
        if (!(diff <= tolerance && diff >= -tolerance)) return false;
    }
    return true;
}

constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t DATA_BYTES = 137 * sizeof(uint32_t);
// Record the actual processing length uniformly to compute the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint32_t);
// Round up according to the single-round processing capability to ensure that tail blocks of non-whole-register length are also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity by whole register blocks to avoid out-of-bounds whole-register access in the tail round; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
__simd_vf__ inline void unsqueeze(__ubuf__ uint32_t* dst, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Retain the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_uint32_t dst_reg;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_unsqueeze(dst_reg, mask);
        asc_storealign(dst + offset, dst_reg, mask);
    }
}
__global__ __vector__ void asc_unsqueeze_kernel(__gm__ uint32_t* dst)
{
    asc_init();
    __ubuf__ uint32_t dst_local[TOTAL_LENGTH];
    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint32_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<unsqueeze>(dst_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, TOTAL_LENGTH * sizeof(uint32_t));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace
int main()
{
    std::vector<uint32_t> input = {TOTAL_LENGTH};
    std::vector<uint32_t> output(TOTAL_LENGTH, 0), golden(TOTAL_LENGTH);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) golden[i] = i % ELEMENTS_PER_REGISTER;
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint32_t* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), (TOTAL_LENGTH) * sizeof(uint32_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    asc_unsqueeze_kernel<<<1, 0>>>(dst_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(uint32_t), dst_device, output.size() * sizeof(uint32_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input mask remaining_length", input);
    print_data("Output", output);
    print_data("Golden", golden);
    const bool passed = compare_data(output, golden);
    std::cout << (passed ? "[Success] asc_unsqueeze passed." : "[Failed] asc_unsqueeze failed.") << std::endl;
    aclrtFree(dst_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
