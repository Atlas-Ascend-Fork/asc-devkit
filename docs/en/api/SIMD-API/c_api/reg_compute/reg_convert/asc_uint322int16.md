# asc_uint322int16

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:28:36.847Z pushedAt=2026-12-28T11:33:30.896Z nl=2 -->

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

Converts `uint32_t` data to `int16_t` data, supporting saturation and non-saturation modes.

For details about rounding modes and saturation/non-saturation modes, see [Rounding Mode](rounding_mode.md).

Because the bit-width ratio between the source operand and the destination operand is 2:1, the data of one `VL` size must be split into two parts when writing. According to the `dst_pos` parameter, the result is written to either the even-indexed positions or the odd-indexed positions of `dst`.

```python
# The position check is used only to describe the API semantics. The actual position parameter is a compile-time constant.
# VL indicates the bit width of the vector data register, with a value of 256 bytes.
def asc_uint322int16(dst, src, mask, dst_pos):
    offset = 0 if dst_pos == ASC_POSITION_EVEN else 1
    for i in range(64):
        dst[2 * i] = 0
        dst[2 * i + 1] = 0
        if mask[i]:
            dst[2 * i + offset] = int16_t(src[i])
```

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

```c
// Output the result via a reference parameter (placeholder form).
__simd_callee__ inline void asc_uint322int16<sat_mode>(vector_int16_t& dst,
                                                       vector_uint32_t src,
                                                       vector_bool mask,
                                                       std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

__simd_callee__ inline void asc_uint322int16<sat_mode>(vector_int16_t& dst,
                                                       vector_uint32_t src,
                                                       vector_bool mask,
                                                       std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)

// Return the result via the function return value (placeholder form).
__simd_callee__ inline vector_int16_t asc_uint322int16<sat_mode>(vector_uint32_t src,
                                                                 vector_bool mask,
                                                                 std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

__simd_callee__ inline vector_int16_t asc_uint322int16<sat_mode>(vector_uint32_t src,
                                                                 vector_bool mask,
                                                                 std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)
```

**The placeholders are described as follows:**

- `<sat_mode>` indicates the saturation/non-saturation mode. When empty, it indicates non-saturation mode; when set to `_sat`, it indicates saturation mode.

### Typical Function Prototype Example

```c
// Example: even block position, non-saturation mode.
__simd_callee__ inline void asc_uint322int16(vector_int16_t& dst,
                                             vector_uint32_t src,
                                             vector_bool mask,
                                             std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), used to indicate which elements participate in the computation. A value of 1 at the corresponding position means the element participates in the computation, and 0 means it does not. Elements not selected by `mask` are set to zero in the output. |
| dst_pos | Input | Position selection label (compile-time label distribution, selecting the corresponding implementation via compile-time overload). Values are as follows:<br>&bull; `ASC_POSITION_EVEN`: selects writing the result to the even-indexed positions of the destination operand, clearing other positions to zero.<br>&bull; `ASC_POSITION_ODD`: selects writing the result to the odd-indexed positions of the destination operand, clearing other positions to zero. |

For details about vector data registers and mask registers, see [reg Data Type Definition](../../defs/type/data_type_definition.md).

## Return Value

- The function prototype that outputs the result via a reference parameter has no return value.
- The function prototype that outputs the result via the function return value returns the computation result. The return value type is the same as the type of the `dst` parameter in the corresponding reference-output function prototype (with the reference removed).

## Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- The position selection label parameter can only use a compile-time constant, based on which the compiler distributes to the corresponding overload at compile time.
- The position selection label selects the write address of the destination operand, and other positions are cleared to zero.
- The data types of `src` and `dst` must match the function prototype.
- When a `mask` bit is 0, the corresponding element of `dst` is set to 0.
- When the result is written to the odd-indexed positions of `dst`, the even-indexed positions are set to zero; when the result is written to the even-indexed positions, the odd-indexed positions are set to zero.
- When using saturation or non-saturation mode, configure it via the [asc_set_saturation_flag](../../spr/asc_set_saturation_flag.md) API. For specific configuration requirements, see the description of that API.

## Examples

After saving the code as `example.asc`, compile and run it with the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture according to the actual product model. For the mapping between specific products and NPU architectures, see [__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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

constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
constexpr uint32_t DATA_BYTES = 260;
// Record the actual processing length uniformly to compute the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint8_t);
// Round up according to the per-round processing capacity to ensure that tail blocks of non-integral register length are also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_BUFFER_BYTES = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
__simd_vf__ inline void convert(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Retain the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = TOTAL_LENGTH / sizeof(uint32_t);
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        vector_int16_t dst_0;
        vector_uint32_t src_0;
        asc_loadalign(dst_0, reinterpret_cast<__ubuf__ int16_t*>(output + offset));
        asc_loadalign(src_0, reinterpret_cast<__ubuf__ uint32_t*>(input + offset));
        asc_uint322int16_sat(dst_0, src_0, mask, ASC_POSITION_EVEN);
        asc_storealign(reinterpret_cast<__ubuf__ int16_t*>(output + offset), dst_0, mask);
        vector_int16_t dst_1;
        vector_uint32_t src_1;
        // Different destination registers reuse the same UB segment. Read only after the previous write completes.
        asc_mem_bar(VST_VLD);
        asc_loadalign(dst_1, reinterpret_cast<__ubuf__ int16_t*>(output + offset));
        asc_loadalign(src_1, reinterpret_cast<__ubuf__ uint32_t*>(input + offset));
        asc_uint322int16(dst_1, src_1, mask, ASC_POSITION_EVEN);
        asc_storealign(reinterpret_cast<__ubuf__ int16_t*>(output + offset), dst_1, mask);
    }
}
__global__ __vector__ void asc_uint322int16_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[PADDED_BUFFER_BYTES];
    __ubuf__ uint8_t input_local[PADDED_BUFFER_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, PADDED_BUFFER_BYTES);
    asc_copy_gm2ub_align(output_local, input, PADDED_BUFFER_BYTES);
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
} // namespace
int main()
{
    constexpr uint8_t input_pattern[] = {0x05, 0x00, 0x00, 0x00};
    constexpr uint8_t golden_pattern[] = {0x05, 0x00, 0x00, 0x00};
    std::vector<uint8_t> input(PADDED_BUFFER_BYTES);
    std::vector<uint8_t> output(PADDED_BUFFER_BYTES, 0xff);
    std::vector<uint8_t> golden(PADDED_BUFFER_BYTES);
    for (size_t i = 0; i < PADDED_BUFFER_BYTES; ++i) {
        input[i] = input_pattern[i % sizeof(input_pattern)];
        golden[i] = (i < TOTAL_LENGTH) ? golden_pattern[i % sizeof(golden_pattern)] : input[i];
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
    asc_uint322int16_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(uint8_t), output_device, output.size() * sizeof(uint8_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    output.resize(TOTAL_LENGTH);
    golden.resize(TOTAL_LENGTH);
    std::cout << "Conversion: vector_uint32_t -> vector_int16_t" << std::endl;
    print_data("Input (raw bytes)", input);
    print_data("Output (raw bytes)", output);
    print_data("Golden (raw bytes)", golden);
    const bool passed = compare_data(output, golden);
    std::cout << (passed ? "[Success] asc_uint322int16/asc_uint322int16_sat/ASC_POSITION_EVEN passed."
                          : "[Failed] asc_uint322int16/asc_uint322int16_sat/ASC_POSITION_EVEN failed.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
