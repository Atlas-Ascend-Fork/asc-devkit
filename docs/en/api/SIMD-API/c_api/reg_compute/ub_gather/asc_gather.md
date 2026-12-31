# asc_gather

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:06:40.723Z pushedAt=2026-12-28T11:33:30.961Z nl=2 -->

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

The header file path is `"c_api/reg_compute/gather/ub_gather.h"`.

Collects elements from the source operand `src` into the destination operand `dst` according to the index position `index`.

**UB source collection mode**: The source operand is a Unified Buffer (UB) address, and the destination operand is a vector data register. According to the per-element indexes saved in the `index` vector register, the elements at the corresponding positions are read from the UB and written to the corresponding positions of `dst`, controlled by the `mask` mask. The positions of `dst` corresponding to the positions where the `mask` bit is 0 are written with 0.

**Figure 1** UB source collection mode

![UB source collection mode](../../../../figures/asc_gather_ub.png)

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

```c
// Output results through reference parameters (placeholder form)
__simd_callee__ inline void asc_gather(vector_<dst_dtype>& dst,
                                       __ubuf__ <src_dtype>* src,
                                       vector_<index_dtype> index,
                                       vector_bool mask)

// Return results through function returns (placeholder form)
__simd_callee__ inline vector_<dst_dtype> asc_gather(__ubuf__ <src_dtype>* src,
                                                     vector_<index_dtype> index,
                                                     vector_bool mask)
```

### Data Type Combination List

**Table 1** Data type combination list supported by the UB source collection mode

| dst_dtype | src_dtype | index_dtype |
| :---------- | :---------- | :-------------- |
| int16_t | int8_t | uint16_t |
| int8_t | int8_t | uint16_t |
| uint16_t | uint8_t | uint16_t |
| uint8_t | uint8_t | uint16_t |
| hifloat8_t | hifloat8_t | uint16_t |
| fp8_e8m0_t | fp8_e8m0_t | uint16_t |
| fp8_e5m2_t | fp8_e5m2_t | uint16_t |
| fp8_e4m3fn_t | fp8_e4m3fn_t | uint16_t |
| int16_t | int16_t | uint16_t |
| int16_t | int16_t | uint32_t |
| uint16_t | uint16_t | uint16_t |
| uint16_t | uint16_t | uint32_t |
| half | half | uint16_t |
| half | half | uint32_t |
| bfloat16_t | bfloat16_t | uint16_t |
| bfloat16_t | bfloat16_t | uint32_t |
| int32_t | int32_t | uint32_t |
| uint32_t | uint32_t | uint32_t |
| float | float | uint32_t |

> Note: The two bit-width extension combinations `int16_t/int8_t` and `uint16_t/uint8_t` support only the "output results through reference parameters" form. The "return results through function returns" form is not supported.

### Typical Function Prototype Example

```c
// Example: The dst_dtype/src_dtype/index_dtype data types are int16_t/int16_t/uint16_t, respectively.
// Output results through reference parameters
__simd_callee__ inline void asc_gather(vector_int16_t& dst,
                                       __ubuf__ int16_t* src,
                                       vector_uint16_t index,
                                       vector_bool mask)

// Return results through function returns
__simd_callee__ inline vector_int16_t asc_gather(__ubuf__ int16_t* src,
                                                 vector_uint16_t index,
                                                 vector_bool mask)
```

## Parameters

**Table 2** Parameters

| Parameter | Input/Output | Description |
| :----- | :------- | :------- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Starting address of the source operand (vector). The starting address in the UB requires 32B alignment and must fall within the UB address space. |
| index | Input | Data index (vector data register). The index position of each element in `dst` relative to `src` in the UB, in units of element count. |
| mask | Input | Source operand mask (mask register). The mask indicates which elements participate in the calculation. A value of 1 at the corresponding position indicates participation in the calculation, and 0 indicates no participation. The unfiltered elements of the mask are set to zero in the output. |

For details about the vector data register and the mask register, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

- The function prototype that outputs results through reference parameters has no return value.
- The function prototype that outputs results through function returns returns the collection result. The return value type is consistent with the type of the `dst` parameter in the corresponding reference output function prototype (with the reference removed).

## Constraints

### General Constraints

- For the general constraints of Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- The source operand is a UB address, and the destination operand is a vector data register.

### UB Source Collection Mode Constraints

- A pointer outside the UB address space cannot be passed as `src`. The starting address of the source operand in the UB requires 32B alignment.
- For the elements that need to be moved as filtered by `mask`, the corresponding addresses must be within the valid range of the UB. For the elements not filtered by `mask`, the corresponding addresses do not trigger any out-of-bounds address exception, and the corresponding elements in `dst` are set to zero.
- When `src` is of the b8 data type and `dst` is of the b16 data type, the implementation is a software emulation implementation of the compiler, and the function prototype that outputs results through function returns is not supported. The lower 8 bits of the destination operand are the same as the source operand, and the upper 8 bits are automatically padded with 0. For example, when `src` is of the `int8_t` data type and `dst` is of the `int16_t` data type:

    src: 40 = 0b00101000 -> 0b0000000000101000, which equals 40 after extension to 16 bits, that is, corresponds to dst being 40;

    src: -40 = 0b11011000 -> 0b0000000011011000, which equals 216 after extension to 16 bits, that is, corresponds to dst being 216.

- When `src` and `dst` have the same data type but a different data type from `index`, the data is written to the even-indexed positions of `dst`, and the odd-indexed positions are set to zero. For example, when `src` is of the `int8_t` data type and `index` is of the `uint16_t` data type, the applicable scenario is shown in the following figure:

![](../../../../figures/asc_gather_different_type.png)

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture according to the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md).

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
void print_data(const char* label, const std::vector<T>& values)
{
    std::cout << label << ":";
    const size_t count = values.size() < 8 ? values.size() : 8;
    for (size_t i = 0; i < count; ++i) std::cout << ' ' << +values[i];
    if (values.size() > count) std::cout << " ...";
    std::cout << std::endl;
}

constexpr uint32_t ELEMENTS_PER_REGISTER = 128;
constexpr uint32_t DATA_BYTES = 133 * sizeof(uint16_t);
// Record the actual processing length uniformly for calculating the number of iterations and limiting the valid range of the tail loop.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint16_t);
// Round up according to the per-loop processing capability to ensure that the tail block of a non-whole-register length is also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Extend the UB capacity according to the complete register block to avoid out-of-bounds whole-register access in the tail loop; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;

__simd_vf__ inline void gather_vf(__ubuf__ uint16_t* output, __ubuf__ uint16_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Retain the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        vector_uint16_t index;
        asc_loadalign(index, input + offset);
        vector_uint16_t dst;
        asc_gather(dst, input, index, mask);
        asc_storealign(output + offset, dst, mask);
    }
}

__global__ __vector__ void asc_gather_kernel(__gm__ uint16_t* output, __gm__ uint16_t* input)
{
    asc_init();
    __ubuf__ uint16_t output_local[PADDED_ELEMENT_COUNT];
    __ubuf__ uint16_t input_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, PADDED_ELEMENT_COUNT * sizeof(uint16_t));
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint16_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<gather_vf>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, TOTAL_LENGTH * sizeof(uint16_t));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint16_t> input(PADDED_ELEMENT_COUNT, 0);
    std::vector<uint16_t> output(TOTAL_LENGTH, 0xff);
    std::vector<uint16_t> golden(TOTAL_LENGTH);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        input[i] = static_cast<uint16_t>(TOTAL_LENGTH - 1 - i);
    }
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        golden[i] = input[input[i]];
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint16_t* input_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), PADDED_ELEMENT_COUNT * sizeof(uint16_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    uint16_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), (TOTAL_LENGTH) * sizeof(uint16_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, input.size() * sizeof(uint16_t), input.data(), input.size() * sizeof(uint16_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_gather_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(uint16_t), output_device, output.size() * sizeof(uint16_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input bytes", input);
    print_data("Output bytes", output);
    print_data("Golden", golden);
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_gather completed." : "[Failed] asc_gather output mismatch.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
