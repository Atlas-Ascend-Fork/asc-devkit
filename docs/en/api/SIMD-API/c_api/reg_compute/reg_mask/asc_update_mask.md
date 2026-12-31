# asc_update_mask

<!-- md-trans-meta sourceCommit=c456d42736a5aeb17fbb4c42157cea8f41cfd3fd translatedAt=2026-12-28T15:28:34.329Z pushedAt=2026-12-29T08:12:46.173Z nl=2 -->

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

The header file path is `"c_api/reg_compute/compute/reg_mask.h"`.

Generates a mask based on the element count value and automatically subtracts the number of elements processed by the current vector processing unit from value. Supports three bit-width modes: b8, b16, and b32. Since VL = 256B, the number of elements processed by the vector processing unit in each mode is:

- b8 mode: Processes 256 elements at a time, used for vector computation of 8-bit data types.
- b16 mode: Processes 128 elements at a time, used for vector computation of 16-bit data types.
- b32 mode: Processes 64 elements at a time, used for vector computation of 32-bit data types.

**Figure 1** asc_update_mask update process

![asc_update_mask update process](../../../../figures/capi_update_mask.png)

This API is a Reg vector computation API and takes effect only on AIV.

## Prototype

```c
__simd_callee__ inline vector_bool asc_update_mask_b8(uint32_t& value)
__simd_callee__ inline vector_bool asc_update_mask_b16(uint32_t& value)
__simd_callee__ inline vector_bool asc_update_mask_b32(uint32_t& value)
```

## Parameters

**Table 1** Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| value | Input/output | Element count. After the call, the number of elements processed by the current vector processing unit is automatically subtracted (256, 128, and 64 for b8, b16, and b32 modes, respectively).<br>After this API is executed once, value = (value < VL_T) ? 0 : (value - VL_T), where VL_T indicates the number of elements of data type T that can be stored in a vector data register with a bit width of VL.<br>For example, with 320 elements of the b16 data type and 128 elements processed at a time:<br>On the first call, all elements corresponding to the generated mask are valid data, and value = 320 - 128 = 192.<br>On the second call, all elements corresponding to the generated mask are valid data, and value = 192 - 128 = 64.<br>On the third call, only the lower half of the elements corresponding to the generated mask are valid data, and value = 0.|

For details about vector data registers and mask registers, see [Register Type Definition](../../defs/type/data_type_definition.md).

## Return Value

vector_bool, mask register.

## Constraints

- For the general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- During Reg vector computation, if `mask` is not set properly and causes access to an invalid memory location, undefined behavior occurs.
- The maximum number of mask registers is 8. Mask registers exceeding this limit are written to the reserved 8K Unified Buffer (UB) memory, which may cause performance degradation. The compiler automatically reuses registers and reserved memory whose lifecycles have ended. If both are available, registers are reused first.
- This API must be called within a Vector Function (a function marked with `__simd_vf__`).

## Examples

The following example computes the absolute value of 385 `float` elements. `asc_update_mask_b32` generates a mask and automatically updates the number of remaining elements in each round. The last round processes only one valid element, and the padding area retains its initial values and participates in result verification.

Save the code as `example.asc` and compile and run it with the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compilation and execution command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```cpp
#include <cstdint>
#include <cmath>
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

constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t TOTAL_LENGTH = 385;
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_ELEMENTS = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = BUFFER_ELEMENTS * sizeof(float);

__simd_vf__ inline void exercise(__ubuf__ float* output, __ubuf__ float* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_float src_reg;
    vector_float dst_reg;

    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        // The API automatically updates the number of remaining elements and generates a mask for the tail block.
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_loadalign(src_reg, input + offset);
        asc_abs(dst_reg, src_reg, mask);
        asc_storealign(output + offset, dst_reg, mask);
    }
}

__global__ __vector__ void asc_update_mask_kernel(__gm__ float* output, __gm__ float* input)
{
    asc_init();
    __ubuf__ float output_local[BUFFER_ELEMENTS];
    __ubuf__ float input_local[BUFFER_ELEMENTS];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(output_local, output, BUFFER_BYTES); // Used as a sentinel check.
    asc_copy_gm2ub_align(input_local, input, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint16_t one_repeat_size = asc_get_vf_len() / sizeof(float);
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<exercise>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    constexpr float SENTINEL = -999.0f;
    std::vector<float> input(BUFFER_ELEMENTS, 0.0f);
    std::vector<float> output(BUFFER_ELEMENTS, SENTINEL);
    std::vector<float> golden(BUFFER_ELEMENTS, SENTINEL);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        input[i] = static_cast<float>(static_cast<int32_t>(i % 31) - 15);
        golden[i] = std::fabs(input[i]);
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    float* input_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    float* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, BUFFER_BYTES, input.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, BUFFER_BYTES, output.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_update_mask_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BUFFER_BYTES, output_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input", input);
    print_data("Output", output);
    print_data("Expected", golden);
    const bool passed = compare_data(output, golden);
    std::cout << (passed ? "[Success] asc_update_mask_b32 passed." : "[Failed] asc_update_mask_b32 failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
