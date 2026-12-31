# asc_half2int4x2

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:17:44.832Z pushedAt=2026-12-28T11:33:30.876Z nl=2 -->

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

The header file path is `"c_api/reg_compute/reg_convert.h"`.

Converts the `half` type elements in `src` that participate in the computation to the `int4x2_t` type according to `mask`, and outputs the result via a reference parameter or the function returns.

Each `half` type element in `src` corresponds to a mask bit in `mask`. Two consecutive `half` type elements are converted to two consecutive 4-bit signed integers, and the conversion results are packed into the same `int4x2_t` storage unit in input order, occupying 1 Byte in total. When a mask bit in `mask` is 0, the corresponding 4-bit conversion result is set to 0.

Because the type bit-width ratio of the source operand to the destination operand is 4:1, the `int4x2_t` storage units in `dst` are divided into four groups by index. The `dst_quarter_pos` parameter discretely selects index positions at intervals of 4 storage units in `dst` to write the conversion results, specifically indices 0, 4, 8, ..., indices 1, 5, 9, ..., indices 2, 6, 10, ..., or indices 3, 7, 11, ..., and the other positions are set to zero.

For a detailed description of the rounding mode and saturation/non-saturation mode, see [Rounding Mode and Saturation Mode](rounding_mode.md).

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

```cpp
// Output the result via a reference parameter (placeholder form).
__simd_callee__ inline void asc_half2int4x2_<round_mode><sat_mode>(vector_int4x2_t& dst,
                                                                   vector_half src,
                                                                   vector_bool mask,
                                                                   std::integral_constant<asc_position_quarter_mode, <quarter_pos>> dst_quarter_pos)

// Return the result via the function returns (placeholder form).
__simd_callee__ inline vector_int4x2_t asc_half2int4x2_<round_mode><sat_mode>(vector_half src,
                                                                              vector_bool mask,
                                                                              std::integral_constant<asc_position_quarter_mode, <quarter_pos>> dst_quarter_pos)
```

**The placeholders are described as follows:**

- `<round_mode>` supports `rd` (FLOOR), `rn` (RINT), `rna` (ROUND), `ru` (CEIL), and `rz` (TRUNC).
- `<sat_mode>` indicates the saturation/non-saturation mode. When empty, it indicates the non-saturation mode; when the value is `_sat`, it indicates the saturation mode.

`<quarter_pos>` supports the four values of the `asc_position_quarter_mode` enum class:

```c
enum class asc_position_quarter_mode {
    DISPERSE_FIRST_QUARTER = 0,
    DISPERSE_SECOND_QUARTER,
    DISPERSE_THIRD_QUARTER,
    DISPERSE_FOURTH_QUARTER
};
```

### Typical Prototype Examples

```cpp
// ROUND rounding mode, non-saturation mode, output the result via a reference parameter.
__simd_callee__ inline void asc_half2int4x2_rna(vector_int4x2_t& dst,
                                                vector_half src,
                                                vector_bool mask,
                                                std::integral_constant<asc_position_quarter_mode,
                                                                       asc_position_quarter_mode::DISPERSE_FIRST_QUARTER> dst_quarter_pos)

// ROUND rounding mode, non-saturation mode, return the result via the function returns.
__simd_callee__ inline vector_int4x2_t asc_half2int4x2_rna(vector_half src,
                                                           vector_bool mask,
                                                           std::integral_constant<asc_position_quarter_mode,
                                                                                  asc_position_quarter_mode::DISPERSE_FIRST_QUARTER> dst_quarter_pos)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| ------ | --------- | ---- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Mask register that controls whether each element participates in the computation. When the bit in `mask` corresponding to an element is 1, the element participates in the computation; when it is 0, the element does not participate in the computation. |
| dst_quarter_pos | Input | Quarter position selection label (compile-time label dispatch, selecting the corresponding implementation via compile-time overloading), used to select the write position of the destination operand, with other positions cleared to zero. The corresponding compile-time labels that can be passed are `ASC_DISPERSE_FIRST_QUARTER`, `ASC_DISPERSE_SECOND_QUARTER`, `ASC_DISPERSE_THIRD_QUARTER`, and `ASC_DISPERSE_FOURTH_QUARTER`. |

For a detailed description of the vector data register and mask register, see [reg Data Type Definition](../../defs/type/data_type_definition.md).

## Return Value

- The function prototype that outputs the result via a reference parameter has no return value.
- The function prototype that outputs the result via the function returns returns the computation result, and the return value type is the same as the type of the `dst` parameter in the corresponding reference-output function prototype (with the reference removed).

## Constraints

- For the general constraints of Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- The position selection label parameter can only use the compile-time constants described above.
- When using the saturation or non-saturation mode, configure it via the [asc_set_saturation_flag](../../spr/asc_set_saturation_flag.md) API. For specific configuration requirements, see the description of that API.
- When a mask bit in `mask` is 0, the corresponding element in `dst` is set to 0.

## Examples

After saving the code as `example.asc`, compile and run it via the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture according to the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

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

constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
constexpr uint32_t DATA_BYTES = 260;
// Record the actual processing length uniformly to compute the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint8_t);
// Round up according to the single-round processing capacity to ensure that tail blocks of non-integral register length are also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_BUFFER_BYTES = REPEAT_COUNT * ELEMENTS_PER_REGISTER;

__simd_vf__ inline void convert(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Retain the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = TOTAL_LENGTH / sizeof(uint16_t);
    uint32_t remaining_length_store = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        vector_bool store_mask = asc_update_mask_b8(remaining_length_store);
        vector_int4x2_t dst;
        vector_half src;
        asc_loadalign(dst, reinterpret_cast<__ubuf__ int4b_t*>(output + offset));
        asc_loadalign(src, reinterpret_cast<__ubuf__ half*>(input + offset));
        asc_half2int4x2_rna(dst, src, mask, ASC_DISPERSE_FIRST_QUARTER);
        asc_storealign(reinterpret_cast<__ubuf__ int4b_t*>(output + offset), dst, store_mask);
    }
}
} // namespace

__global__ __vector__ void asc_half2int4x2_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[PADDED_BUFFER_BYTES];
    __ubuf__ uint8_t input_local[PADDED_BUFFER_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, PADDED_BUFFER_BYTES);
    asc_copy_gm2ub_align(output_local, output, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<convert>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}

int main()
{
    constexpr uint8_t input_pattern[] = {0x00, 0x3c};
    constexpr uint8_t golden_pattern[] = {0x11, 0x00, 0x00, 0x00};
    std::vector<uint8_t> input(PADDED_BUFFER_BYTES);
    std::vector<uint8_t> output(PADDED_BUFFER_BYTES, 0);
    std::vector<uint8_t> golden(PADDED_BUFFER_BYTES);
    for (size_t i = 0; i < PADDED_BUFFER_BYTES; ++i) {
        input[i] = input_pattern[i % sizeof(input_pattern)];
        golden[i] = (i < TOTAL_LENGTH) ? golden_pattern[i % sizeof(golden_pattern)] : output[i];
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, PADDED_BUFFER_BYTES, input.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, PADDED_BUFFER_BYTES, output.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_half2int4x2_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), PADDED_BUFFER_BYTES, output_device, PADDED_BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    bool passed = true;
    for (size_t i = 0; i < PADDED_BUFFER_BYTES; ++i) passed = passed && (output[i] == golden[i]);
    std::cout << (passed ? "[Success] asc_half2int4x2_rna passed."
                         : "[Failed] asc_half2int4x2_rna failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
