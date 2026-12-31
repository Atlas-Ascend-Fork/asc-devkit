# asc_float2int64

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:14:18.431Z pushedAt=2026-12-28T11:33:30.872Z nl=2 -->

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

Converts `float` type data to `int64_t` type, and supports multiple rounding modes and saturation/non-saturation modes.

For details about rounding modes and saturation/non-saturation modes, see [Rounding Mode and Saturation Mode](rounding_mode.md).

Because the bit width ratio between the source operand and the destination operand types is 1:2, the data of one `VL` size must be divided into two parts when reading. According to the `src_pos` parameter, the even-indexed positions or odd-indexed positions of `src` are selected for reading. The pseudocode is as follows:

```python
# The position check is only for illustrating the API semantics. The actual position parameter is a compile-time constant.
# VL represents the bit width of the vector data register, with a value of 256 bytes.
def asc_float2int64_rn(dst, src, mask, src_pos):
    offset = 0 if src_pos == ASC_POSITION_EVEN else 1
    for i in range(VL // 8):
        dst[i] = 0
        if mask[2 * i + offset]:
            dst[i] = int64_t(src[2 * i + offset])  # float -> int64_t, RINT rounding.
```

This API is a Reg vector calculation API and takes effect only on the AIV.

## Prototype

```c
// Output the result via a reference parameter (placeholder form).
__simd_callee__ inline void asc_float2int64_<round_mode><sat_mode>(vector_int64_t& dst,
                                                                   vector_float src,
                                                                   vector_bool mask,
                                                                   std::integral_constant<asc_position_mode, asc_position_mode::EVEN> src_pos)

__simd_callee__ inline void asc_float2int64_<round_mode><sat_mode>(vector_int64_t& dst,
                                                                   vector_float src,
                                                                   vector_bool mask,
                                                                   std::integral_constant<asc_position_mode, asc_position_mode::ODD> src_pos)

// Return the result via the function return value (placeholder form).
__simd_callee__ inline vector_int64_t asc_float2int64_<round_mode><sat_mode>(vector_float src,
                                                                             vector_bool mask,
                                                                             std::integral_constant<asc_position_mode, asc_position_mode::EVEN> src_pos)

__simd_callee__ inline vector_int64_t asc_float2int64_<round_mode><sat_mode>(vector_float src,
                                                                             vector_bool mask,
                                                                             std::integral_constant<asc_position_mode, asc_position_mode::ODD> src_pos)
```

**The placeholders are described as follows:**

- `<round_mode>` represents the supported rounding modes: `rd` (`FLOOR`), `rn` (`RINT`), `rna` (`ROUND`), `ru` (`CEIL`), and `rz` (`TRUNC`).
- `<sat_mode>` represents the saturation/non-saturation mode. When empty, it indicates the non-saturation mode; when set to `_sat`, it indicates the saturation mode.

### Typical Prototype Example

```c
// RINT rounding mode, non-saturation mode, read the even-indexed positions of the source operand.
__simd_callee__ inline void asc_float2int64_rn(vector_int64_t& dst,
                                               vector_float src,
                                               vector_bool mask,
                                               std::integral_constant<asc_position_mode, asc_position_mode::EVEN> src_pos)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), which indicates the elements that participate in the calculation. A value of 1 at the corresponding position indicates participation in the calculation, and 0 indicates no participation. Elements not selected by `mask` are set to zero in the output. |
| src_pos | Input | Position selection label (compile-time label distribution, with the corresponding implementation selected via compile-time overload). Values are as follows:<br>&bull; `ASC_POSITION_EVEN`: select the even-indexed positions of the source operand.<br>&bull; `ASC_POSITION_ODD`: select the odd-indexed positions of the source operand. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

- The function prototype that outputs the result via a reference parameter has no return value.
- The function prototype that outputs the result via the function return value returns the calculation result. The return value type is the same as the type of the `dst` parameter in the corresponding reference-output function prototype (with the reference removed).

## Constraints

- For general constraints on Reg vector calculation C APIs, see [General Constraints](../overview.md#constraints).
- The position selection label parameter can only use a compile-time constant, based on which the compiler distributes to the corresponding overload at compile time.
- The position selection label selects the indices of the elements in the source operand that participate in the conversion.
- The data types of `src` and `dst` must match the function prototype.
- When a `mask` bit is 0, the corresponding element of `dst` is set to 0.
- When `src_pos` is `ASC_POSITION_EVEN`, the even indices of `src` are read; when it is `ASC_POSITION_ODD`, the odd indices of `src` are read.
- When using the saturation or non-saturation mode, configure it via the [asc_set_saturation_flag](../../spr/asc_set_saturation_flag.md) API. For specific configuration requirements, see the description of that API.

## Examples

After saving the code as `example.asc`, compile and run it with the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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
// Record the actual processing length uniformly to calculate the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint8_t);
// Round up according to the per-round processing capacity to ensure that tail blocks of non-integral register length are also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_BUFFER_BYTES = REPEAT_COUNT * ELEMENTS_PER_REGISTER;

__simd_vf__ inline void convert(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Retain the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = TOTAL_LENGTH / sizeof(uint8_t);
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b8(remaining_length);
        vector_int64_t dst;
        vector_float src;
        asc_loadalign(dst, reinterpret_cast<__ubuf__ int64_t*>(output + offset));
        asc_loadalign(src, reinterpret_cast<__ubuf__ float*>(input + offset));
        asc_float2int64_rn(dst, src, mask, ASC_POSITION_EVEN);
        asc_store(reinterpret_cast<__ubuf__ int64_t*>(output + offset), dst);
    }
}

__global__ __vector__ void asc_float2int64_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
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
    constexpr uint8_t input_pattern[] = {0x00, 0x00, 0x80, 0x3f};
    constexpr uint8_t golden_pattern[] = {0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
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
    asc_float2int64_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(uint8_t), output_device, output.size() * sizeof(uint8_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    output.resize(TOTAL_LENGTH);
    golden.resize(TOTAL_LENGTH);
    std::cout << "Conversion: vector_float -> vector_int64_t" << std::endl;
    print_data("Input 1.0 (raw bytes)", input);
    print_data("Output (raw bytes)", output);
    print_data("Golden 1.0 (raw bytes)", golden);
    const bool passed = compare_data(output, golden);
    std::cout << (passed ? "[Success] asc_float2int64_rn/ASC_POSITION_EVEN passed."
                         : "[Failed] asc_float2int64_rn/ASC_POSITION_EVEN failed.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
