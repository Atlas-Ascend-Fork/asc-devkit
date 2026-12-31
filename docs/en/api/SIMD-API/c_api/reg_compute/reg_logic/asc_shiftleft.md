# asc_shiftleft

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:42:13.597Z pushedAt=2026-12-28T11:33:30.919Z nl=2 -->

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

The header file path is `"c_api/reg_compute/compute/reg_logic.h"`.

Performs a left shift on the elements in the source operand vector data register according to the mask. The number of bits to shift is specified by the corresponding element in the vector data register `shift`, and the result is returned via function returns or written to the destination operand. Elements whose corresponding mask position is 1 participate in calculation, and elements whose corresponding mask position is 0 are set to zero in the output result. The calculation formula is as follows:

$$
dst_i = src_i \ll shift_i
$$

According to the data type of the source operand, the left shift operation is divided into the following two cases:

- **Unsigned integer: execution logic left shift.** A logical left shift moves the binary number to the left by the specified number of bits as a whole. The highest bit is discarded, and the lowest bit uses 0 to fill. For example, after the binary number 1010101010101010 (of the `uint16_t` type) is logically shifted left by 1 bit, the result is 0101010101010100.
- **Signed integer: execute arithmetic left shift.** An arithmetic left shift moves the binary number to the left by the specified number of bits as a whole. The highest bit is discarded (the sign bit is discarded), and the lowest bit uses 0 to fill. For example, after the binary number 1010101010101010 (of the `int16_t` type) is arithmetically shifted left by 1 bit, the result is 0101010101010100; after it is arithmetically shifted left by 3 bits, the result is 0101010101010000.

This API is a Reg vector calculation API and takes effect only on the AIV.

## Prototype

```c
// Return the result via function returns (placeholder form).
__simd_callee__ inline vector_<dtype0> asc_shiftleft(vector_<dtype0> src,
                                                     vector_<dtype1> shift,
                                                     vector_bool mask)

// Output the result via a reference parameter (placeholder form).
__simd_callee__ inline void asc_shiftleft(vector_<dtype0>& dst,
                                          vector_<dtype0> src,
                                          vector_<dtype1> shift,
                                          vector_bool mask)
```

### Supported Data Types of dtype0 and dtype1

| `dtype0` | `dtype1` |
|---|---|
| `int8_t` | `int8_t` |
| `uint8_t` | `int8_t` |
| `int16_t` | `int16_t` |
| `uint16_t` | `int16_t` |
| `int32_t` | `int32_t` |
| `uint32_t` | `int32_t` |

### Typical Function Prototype Example

```c
// Return the result via function returns.
__simd_callee__ inline vector_uint16_t asc_shiftleft(vector_uint16_t src,
                                                     vector_int16_t shift,
                                                     vector_bool mask)

// Output the result via a reference parameter.
__simd_callee__ inline void asc_shiftleft(vector_uint16_t& dst,
                                          vector_uint16_t src,
                                          vector_int16_t shift,
                                          vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand (vector data register). Only the API without a return value type includes this parameter, and its data type must be consistent with `src`. |
| src | Input | Source operand (vector data register). |
| shift | Input | Shift amount (vector data register). Its data type must be consistent with the bit width of `src` and be a signed integer type. |
| mask | Input | Source operand mask (mask register), used to indicate the elements that participate in calculation. When the corresponding position is 1, the element participates in calculation; when it is 0, the element does not participate in calculation and the corresponding element in the output result is set to zero. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

For the API with a return value type, it returns the vector data register that saves the left shift result, and its data type is consistent with `src`.

## Constraints

### General Constraints

- For general constraints of Reg vector calculation C APIs, see [General Constraints](../overview.md#constraints).
- Element positions whose mask bit is 0 do not participate in the left shift operation, and 0 is written to the corresponding position in the output result.

### Shift Constraints

<!-- npu="950" id8 -->
- For Ascend 950PR&950DT products, when the `shift value` is set to a negative number, a right shift operation is performed on the source operand. The right shift rule depends on the data type of the source operand:
  - The source operand is unsigned integer: execution logic right shift, and the high bit is filled with `0`.
  - The source operand is signed integer: execute arithmetic right shift, and the high bit is filled with the sign bit.
- For Ascend 950PR&950DT products, when the `shift value` is negative and its absolute value is greater than the bit width of the data type of `src`, the output result depends on the data type of the source operand:
  - The source operand is unsigned integer: the result is `0`;
  - The source operand is signed integer: the result converges to the sign bit. If the source operand is positive or `0`, the result is `0`; if it is negative, the result is `-1`.
<!-- end id8 -->
- When the `shift value` is positive and its value is greater than the bit width of the data type of `src`, the valid elements in the output result are set to `0`.

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture according to the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id9 -->
Taking the Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id9 -->

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;

constexpr uint32_t ELEMENTS_PER_REGISTER = 128;
constexpr uint32_t DATA_BYTES = 257 * sizeof(uint16_t);
// Record the actual processed length uniformly to calculate the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint16_t);
// Round up according to the per-round processing capability to ensure that the tail block of non-integer register length is also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity by complete register blocks to avoid out-of-bounds access to integer registers in the tail round; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = TOTAL_LENGTH * sizeof(uint16_t);

__simd_vf__ inline void shiftleft_vf(__ubuf__ uint16_t* output,
                                     __ubuf__ uint16_t* input,
                                     __ubuf__ int16_t* shift, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_uint16_t src;
    vector_int16_t shift_reg;
    // Save the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        asc_loadalign(src, input + offset);
        asc_loadalign(shift_reg, shift + offset);
        vector_uint16_t dst = asc_shiftleft(src, shift_reg, mask);
        asc_storealign(output + offset, dst, mask);
    }
}

__global__ __vector__ void asc_shiftleft_kernel(__gm__ uint16_t* output,
                                                __gm__ uint16_t* input,
                                                __gm__ int16_t* shift)
{
    asc_init();
    __ubuf__ uint16_t output_local[PADDED_ELEMENT_COUNT];
    __ubuf__ uint16_t input_local[PADDED_ELEMENT_COUNT];
    __ubuf__ int16_t shift_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, BUFFER_BYTES);
    asc_copy_gm2ub_align(shift_local, shift, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint16_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<shiftleft_vf>(output_local, input_local, shift_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint16_t> input(TOTAL_LENGTH);
    std::vector<int16_t> shift(TOTAL_LENGTH, 1);
    std::vector<uint16_t> output(TOTAL_LENGTH, 0);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        input[i] = static_cast<uint16_t>(i);
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    uint16_t* input_device = nullptr;
    int16_t* shift_device = nullptr;
    uint16_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&shift_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, BUFFER_BYTES, input.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(shift_device, BUFFER_BYTES, shift.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_shiftleft_kernel<<<1, 0>>>(output_device, input_device, shift_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BUFFER_BYTES, output_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    bool passed = true;
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        const uint16_t expected = static_cast<uint16_t>(input[i] << shift[i]);
        if (output[i] != expected) {
            passed = false;
            break;
        }
    }
    std::cout << (passed ? "[Success] asc_shiftleft completed."
                         : "[Failed] asc_shiftleft output mismatch.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(shift_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
