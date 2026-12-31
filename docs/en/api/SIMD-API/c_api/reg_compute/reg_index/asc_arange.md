# asc_arange

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:40:05.207Z pushedAt=2026-12-28T11:33:30.916Z nl=2 -->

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

The header file path is `"c_api/reg_compute/compute/reg_index.h"`.

Starting from the passed-in `value`, this API generates increment/decrement indices and saves the generated indices in `dst`. [Vector Length (VL)](../../defs/type/data_type_definition.md) represents the bit width of the vector data register, and `VL_T` represents the number of elements that the register can store. The algorithm logic is as follows:

```cpp
// Increment.
{value, value + 1, value + 2, ... value + VL_T - 2, value + VL_T - 1}
// Decrement.
{value + VL_T - 1, value + VL_T - 2, value + VL_T - 3, ... value + 1, value}
```

Take the int16_t data type with the start value `value=10` as an example:
The increment indices are {10, 11, 12, 13, ... 135, 136, 137}, and the decrement indices are {137, 136, 135, 134, ... 12, 11, 10}.

This API is a Reg vector calculation API and takes effect only on the AIV.

## Prototype

### Increment Mode

```c
// Output result through reference parameters (placeholder form).
__simd_callee__ inline void asc_arange(vector_<dtype>& dst,
                                       <dtype> value)

// Return result through function return value (placeholder form).
__simd_callee__ inline vector_<dtype> asc_arange(<dtype> value)
```

#### dtype Supported Data Types

The value of `dtype` is `int8_t`, `int16_t`, `half`, `int32_t`, or `float`.

#### Typical Example of Function Prototype

```c
// Example: Generate an increment sequence based on a half scalar.
// Output result through reference parameters.
__simd_callee__ inline void asc_arange(vector_half& dst,
                                       half value)

// Return result through function return value.
__simd_callee__ inline vector_half asc_arange(half value)
```

### Decrement Mode

```c
// Output result through reference parameters (placeholder form).
__simd_callee__ inline void asc_arange_descend(vector_<dtype>& dst,
                                               <dtype> value)

// Return result through function return value (placeholder form).
__simd_callee__ inline vector_<dtype> asc_arange_descend(<dtype> value)
```

#### dtype Supported Data Types

The value of `dtype` is `int8_t`, `int16_t`, `half`, `int32_t`, or `float`.

#### Typical Example of Function Prototype

```c
// Example: Generate a decrement sequence based on a half scalar.
// Output result through reference parameters.
__simd_callee__ inline void asc_arange_descend(vector_half& dst,
                                               half value)

// Return result through function return value.
__simd_callee__ inline vector_half asc_arange_descend(half value)
```

## Parameters

### Increment Mode

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --------- | ----- | ----------------- |
| dst | Output | Destination operand (vector data register). |
| value | Input | Source operand (scalar). dtype must be consistent with dst. Serves as the start of the increment sequence. The element at sequence position 0 is equal to value, and subsequent elements follow an increment of 1. The value range is the representable range of this dtype. |

### Decrement Mode

**Table 2** Parameters

| Parameter | Input/Output | Description |
| --------- | ----- | ----------------- |
| dst | Output | Destination operand (vector data register). |
| value | Input | Source operand (scalar). dtype must be consistent with dst. Serves as the start of the decrement sequence. The element at sequence position 0 is equal to `value + VL_T - 1`, and subsequent elements follow a decrement of 1. The value range is the representable range of this dtype. |

For details about the vector data register, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

- The function prototype that outputs the result through reference parameters has no return value.
- The function prototype that outputs the result through the function return value returns the calculation result. The return value type is consistent with the type of the `dst` parameter in the corresponding reference-output function prototype (with the reference removed).

## Constraints

- For general constraints on Reg vector calculation C APIs, see [General Constraints](../overview.md#constraints).
- For integer dtypes (int8_t, int16_t, int32_t), the result wraps around when it exceeds the representable range of the dtype, without triggering an exception. For example, for int8_t with value=127, the first 128 elements of the sequence are 127, −128, −127, …, -2; with value=−128, the first 128 elements of the sequence are −128, −127, …, −1.

## Examples

After saving the code as `example.asc`, compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Take the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example. The compile and run command is as follows:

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
void print_data(const char* label, const std::vector<T>& values)
{
    std::cout << label << ":";
    const size_t count = values.size() < 8 ? values.size() : 8;
    for (size_t i = 0; i < count; ++i) std::cout << ' ' << +values[i];
    if (values.size() > count) std::cout << " ...";
    std::cout << std::endl;
}

constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t DATA_BYTES = 137 * sizeof(int32_t);
// Record the actual processing length uniformly to calculate the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(int32_t);
// Round up based on the per-round processing capability to ensure that the tail block of non-whole-register length is also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity by complete register blocks to avoid out-of-bounds whole-register access in the tail round; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr int32_t START_VALUE = 10;

__simd_vf__ inline void arange_vf(__ubuf__ int32_t* ascending, __ubuf__ int32_t* descending, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Retain the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_int32_t ascending_reg;
        vector_int32_t descending_reg;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_arange(ascending_reg, START_VALUE + static_cast<int32_t>(offset));
        asc_arange_descend(descending_reg, START_VALUE + static_cast<int32_t>(offset));
        asc_storealign(ascending + offset, ascending_reg, mask);
        asc_storealign(descending + offset, descending_reg, mask);
    }
}

__global__ __vector__ void asc_arange_kernel(__gm__ int32_t* ascending, __gm__ int32_t* descending)
{
    asc_init();
    __ubuf__ int32_t ascending_local[PADDED_ELEMENT_COUNT];
    __ubuf__ int32_t descending_local[PADDED_ELEMENT_COUNT];
    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(int32_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<arange_vf>(ascending_local, descending_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(ascending, ascending_local, TOTAL_LENGTH * sizeof(int32_t));
    asc_copy_ub2gm_align(descending, descending_local, TOTAL_LENGTH * sizeof(int32_t));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<int32_t> input = {START_VALUE};
    std::vector<int32_t> ascending(TOTAL_LENGTH, 0), descending(TOTAL_LENGTH, 0);
    aclInit(nullptr);
    aclrtSetDevice(0);
    int32_t* ascending_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&ascending_device), (TOTAL_LENGTH) * sizeof(int32_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    int32_t* descending_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&descending_device), (TOTAL_LENGTH) * sizeof(int32_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    asc_arange_kernel<<<1, 0>>>(ascending_device, descending_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(ascending.data(), ascending.size() * sizeof(int32_t), ascending_device, ascending.size() * sizeof(int32_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    aclrtMemcpy(descending.data(), descending.size() * sizeof(int32_t), descending_device, descending.size() * sizeof(int32_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input start", input);
    print_data("Ascending output", ascending);
    print_data("Descending output", descending);
    aclrtFree(ascending_device);
    aclrtFree(descending_device);
    aclrtResetDevice(0);
    aclFinalize();
    return 0;
}
```
