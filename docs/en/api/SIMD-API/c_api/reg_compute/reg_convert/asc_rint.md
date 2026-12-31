# asc_rint

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:26:48.048Z pushedAt=2026-12-28T11:33:30.892Z nl=2 -->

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

Rounds the floating-point elements in `src` to integer values using the RINT (round half to even) rounding mode, while the result retains the original floating-point data type. The API supports returning results through function returns and returning results through references and output parameters: the former directly returns the rounding result, and the latter writes the rounding result to `dst`. The rounding rule is equivalent to the semantics of the C standard library `rint` when the rounding direction is set to `FE_TONEAREST`: round to the nearest integer; when the input value is exactly halfway between two integers, round to even (for example, 1.5 -> 2.0, 2.5 -> 2.0, -2.5 -> -2.0), and integer values remain unchanged. Elements not filtered by `mask` are set to zero.

For a detailed description of rounding modes, see [Rounding Modes and Saturation Modes](rounding_mode.md).

This API is a Reg vector calculation API and takes effect only on the AIV.

## Prototype

```cpp
// Return results through function returns (placeholder form).
__simd_callee__ inline vector_<dtype> asc_rint(vector_<dtype> src,
                                               vector_bool mask)

// Return results through references and output parameters (placeholder form).
__simd_callee__ inline void asc_rint(vector_<dtype>& dst,
                                     vector_<dtype> src,
                                     vector_bool mask)
```

### dtype Supported Data Types

`dtype` can be `half`, `bfloat16_t`, or `float`.

### Typical Function Prototype Example

```cpp
// Return results through function returns.
__simd_callee__ inline vector_half asc_rint(vector_half src,
                                            vector_bool mask)

// Return results through references and output parameters.
__simd_callee__ inline void asc_rint(vector_half& dst,
                                     vector_half src,
                                     vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| ------ | --------- | ---- |
| dst | Output | Destination operand (vector data register), used to save the rounding result when returning results through references and output parameters. |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), used to indicate which elements participate in the calculation. Elements at positions where the corresponding bit is 1 participate in the calculation, and those at positions where the bit is 0 do not. Elements not filtered by `mask` are set to zero in the output. |

For a detailed description of vector data registers and mask registers, see [reg Data Type Definition](../../defs/type/data_type_definition.md).

## Return Value

- Return results through function returns: returns a vector data register of type `vector_half`, `vector_bfloat16_t`, or `vector_float`, which saves the rounding result.
- Return results through references and output parameters: no return value; the rounding result is written to `dst`.

## Constraints

- For general constraints on Reg vector calculation C APIs, see [General Constraints](../overview.md#constraints).
- `half` and `bfloat16_t` support saturation mode. The `float` type supports only the non-saturation mode.
- When the `mask` bit is 0, the corresponding element of `dst` is set to 0.

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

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

constexpr uint32_t ELEMENTS_PER_REGISTER = 128;
constexpr uint32_t DATA_BYTES = 133 * sizeof(uint8_t);
// Record the actual processed length uniformly to calculate the number of iterations and limit the valid range of the tail loop.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint8_t);
// Round up to the nearest multiple of the single-round processing capacity to ensure that the tail block of non-integer register length is also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity by complete register blocks to avoid out-of-bounds integer register access in the tail loop; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = TOTAL_LENGTH * sizeof(uint16_t);
constexpr uint32_t PADDED_BUFFER_BYTES = PADDED_ELEMENT_COUNT * sizeof(uint16_t);

__simd_vf__ inline void rint_vf(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Retain the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        vector_half src;
        asc_loadalign(src, reinterpret_cast<__ubuf__ half*>(input + offset * sizeof(uint16_t)));
        vector_half dst = asc_rint(src, mask);
        asc_storealign(reinterpret_cast<__ubuf__ half*>(output + offset * sizeof(uint16_t)), dst, mask);
    }
}

__global__ __vector__ void asc_rint_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[PADDED_BUFFER_BYTES];
    __ubuf__ uint8_t input_local[PADDED_BUFFER_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, PADDED_BUFFER_BYTES);
    asc_copy_gm2ub_align(output_local, input, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint16_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<rint_vf>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    constexpr uint8_t input_pattern[] = {0x00, 0x41};
    constexpr uint8_t golden_pattern[] = {0x00, 0x40};
    std::vector<uint8_t> input(PADDED_BUFFER_BYTES);
    std::vector<uint8_t> output(PADDED_BUFFER_BYTES, 0xff);
    std::vector<uint8_t> golden(PADDED_BUFFER_BYTES);
    for (size_t i = 0; i < PADDED_BUFFER_BYTES; ++i) {
        input[i] = input_pattern[i % sizeof(input_pattern)];
        golden[i] = (i < BUFFER_BYTES) ? golden_pattern[i % sizeof(golden_pattern)] : input[i];
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), PADDED_BUFFER_BYTES,
        ACL_MEM_MALLOC_HUGE_FIRST);
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), PADDED_BUFFER_BYTES,
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, input.size() * sizeof(uint8_t), input.data(), input.size() * sizeof(uint8_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_rint_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(uint8_t), output_device, output.size() * sizeof(uint8_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    std::cout << "Operation: asc_rint(vector_half)" << std::endl;
    print_data("Input 2.5 (raw bytes)", input);
    print_data("Output (raw bytes)", output);
    print_data("Golden 2.0 (raw bytes)", golden);
    const bool passed = compare_data(output, golden);
    std::cout << (passed ? "[Success] asc_rint passed." : "[Failed] asc_rint failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```

## See Also

| API | Description |
| --- | --- |
| [asc_ceil](asc_ceil.md) | Use asc_ceil when you need the smallest integer greater than or equal to the input value. For example, 1.2 is rounded up to 2.0. |
| [asc_floor](asc_floor.md) | Use asc_floor when you need the largest integer less than or equal to the input value. For example, 1.8 is rounded down to 1.0. |
| [asc_round](asc_round.md) | When the input is exactly halfway between two integers, asc_round rounds away from 0. For example, 2.5 is rounded to 3.0. asc_rint rounds to even. |
| [asc_trunc](asc_trunc.md) | Use asc_trunc to round toward 0 when you need to directly discard the fractional part. For example, -1.8 is truncated to -1.0. |
