# asc_mask

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:32:24.050Z pushedAt=2026-12-28T11:33:30.901Z nl=2 -->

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

The header file path is `"c_api/reg_compute/reg_copy.h"`.

Copies the valid elements in src that are filtered by mask to the corresponding positions in the returns. Positions that are not filtered by mask behave differently depending on the source/destination register, and the result is finally returned through the function return value. The following two modes are supported:

- Copy the vector data register to the vector data register: copies the valid elements in src that are filtered by mask to the corresponding positions in the returns. The values at positions that are not filtered by mask are undefined.
- Copy the mask register to the mask register: copies the bits in src that are filtered by mask to the returns, and sets the positions that are not filtered by mask to 0. Two overloads are supported, with and without mask:
  - With mask: copies the bits in src that are filtered by mask to the returns. In b8 mode, each bit of mask controls one bit of src. In b16 mode, every 2 bits of mask form a group, and only the LSB controls one bit of src. In b32 mode, every 4 bits of mask form a group, and only the LSB controls one bit of src.
  - Without mask: copies all bits of src to the returns.

This API provides the same function as the mask-register-to-mask-register mode of [asc_copy](asc_copy.md). The difference is that this API returns the result through the function return value.

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

### Copy the vector data register to the vector data register

```c
__simd_callee__ inline vector_<dtype> asc_mask(vector_<dtype> src,
                                               vector_bool mask)
```

#### Data types supported by dtype

The values of `dtype` are `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, and `float`.

#### Typical function prototype example

```c
// Example: perform mask copy on a half vector data register.
__simd_callee__ inline vector_half asc_mask(vector_half src,
                                            vector_bool mask)
```

### Copy the mask register to the mask register

```c
__simd_callee__ inline vector_bool asc_mask(vector_bool src,
                                            vector_bool mask)
__simd_callee__ inline vector_bool asc_mask(vector_bool src)
```

## Parameters

**Table 1** Parameter description (copy the vector data register to the vector data register)

| Parameter | Input/Output | Description |
| --- | --- | --- |
| src | Input | Source vector data register. |
| mask | Input | Source mask register, which indicates the elements that participate in the computation. A value of 1 at the corresponding position means the element participates in the computation, and 0 means it does not. The values at positions that are not filtered by mask are undefined. |

**Table 2** Parameter description (copy the mask register to the mask register)

| Parameter | Input/Output | Description |
| --- | --- | --- |
| src | Input | Source mask register. |
| mask | Input | Source mask register, which indicates the elements that participate in the computation. A value of 1 at the corresponding position means the element participates in the computation, and 0 means it does not. The elements that are not filtered by mask are set to 0 in the returns. This parameter is included only in the overload with mask. |

For details about the vector data register and the mask register, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

- Copy the vector data register to the vector data register: returns the vector data register that saves the mask copy result. The data type is the same as `src`.
- Copy the mask register to the mask register: returns the mask register that saves the mask copy result. The type is `vector_bool`.

## Constraints

- For the general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- src is a vector data register or a mask register.

## Examples

Save the code as `example.asc` and compile and run it with the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Take the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example. The compile and run command is as follows:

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


template <typename T>
void print_data(const char* label, const std::vector<T>& values)
{
    std::cout << label << ":";
    const size_t count = values.size() < 8 ? values.size() : 8;
    for (size_t i = 0; i < count; ++i) std::cout << ' ' << +values[i];
    if (values.size() > count) std::cout << " ...";
    std::cout << std::endl;
}

constexpr uint32_t ELEMENT_COUNT = 260;
constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
// Round up based on the single-round processing capability to ensure that the tail block with a non-integral register length is also processed.
constexpr uint32_t REPEAT_COUNT = (ELEMENT_COUNT + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t DATA_BYTES = ELEMENT_COUNT * sizeof(uint8_t);
// Record the actual processing length uniformly to calculate the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = ELEMENT_COUNT;
__simd_vf__ inline void load(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Retain the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = ELEMENT_COUNT;
    for (uint16_t i = 0; i < repeat_time; ++i) {
    const uint32_t offset = i * ELEMENTS_PER_REGISTER;
    vector_bool mask = asc_update_mask_b8(remaining_length);
    vector_int8_t arg_0_0;
    asc_loadalign(arg_0_0, reinterpret_cast<__ubuf__ int8_t*>(input + offset));
    vector_int8_t result = asc_mask(arg_0_0, mask);
    asc_storealign(reinterpret_cast<__ubuf__ int8_t*>(output + offset), result, mask);
    }
}
__global__ __vector__ void asc_mask_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[BUFFER_BYTES], input_local[BUFFER_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, BUFFER_BYTES);
    asc_copy_gm2ub_align(output_local, input, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<load>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace
int main()
{
    std::vector<uint8_t> input(BUFFER_BYTES), output(BUFFER_BYTES, 0xff);
    for (uint32_t i = 0; i < ELEMENT_COUNT; ++i) input[i] = static_cast<uint8_t>(i % 251);
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), (BUFFER_BYTES) * sizeof(uint8_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), (BUFFER_BYTES) * sizeof(uint8_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, input.size() * sizeof(uint8_t), input.data(), input.size() * sizeof(uint8_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_mask_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(uint8_t), output_device, output.size() * sizeof(uint8_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input bytes", input);
    print_data("Output bytes", output);
    const bool passed = true;
    std::cout << "[Success] asc_mask completed." << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
