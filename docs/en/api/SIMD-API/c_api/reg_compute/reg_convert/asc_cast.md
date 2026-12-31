# asc_cast

<!-- md-trans-meta sourceCommit=8fc4a709d0c5d7287e4f81c9d12163ce1ba1fb26 translatedAt=2026-12-08T10:09:20.942Z pushedAt=2026-12-28T11:33:30.866Z nl=2 -->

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

Converts the elements in the source vector data register `src` to the data type corresponding to the destination vector data register `dst`, and writes the conversion result to `dst`. Depending on the conversion type, use compile-time tags to specify the rounding mode, saturation mode, and source data read position or result write position. For the tags required by each conversion type and their values, see [Data Type](#data-type).

This API is a Reg vector computation API and takes effect only on the vector computation core (AIV). For descriptions of vector data registers and mask registers, see [reg data type definitions](../../defs/type/data_type_definition.md).

## Prototype

```c
// Specify only the rounding mode.
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, <round_value>> round_mode)

// Specify the rounding mode and saturation mode.
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, <round_value>> round_mode,
                                     std::integral_constant<asc_cast_saturation_mode, <saturation_value>> saturation_mode)

// Specify only the source data read position or destination data write position.
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<<position_type>, <position_value>> position)

// Specify the rounding mode and the source data read position or destination data write position.
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, <round_value>> round_mode,
                                     std::integral_constant<<position_type>, <position_value>> position)

// Specify the rounding mode, saturation mode, and source data read position or destination data write position.
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode, <round_value>> round_mode,
                                     std::integral_constant<asc_cast_saturation_mode, <saturation_value>> saturation_mode,
                                     std::integral_constant<<position_type>, <position_value>> position)

// Specify only the saturation mode and the source data read position or destination data write position.
__simd_callee__ inline void asc_cast(vector_<dst_type>& dst,
                                     vector_<src_type> src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_saturation_mode, <saturation_value>> saturation_mode,
                                     std::integral_constant<<position_type>, <position_value>> position)
```

**The placeholders are described as follows:**

- `<src_type>` and `<dst_type>` indicate the source and destination vector data register type combinations declared in the header file. For the complete combinations, see [Data Type](#data-type).
- `<round_value>` indicates an enum value of `asc_cast_round_mode`, for example, `asc_cast_round_mode::RN`. For the enum members supported by each type combination, see [Data Type](#data-type).
- `<saturation_value>` indicates an enum value of `asc_cast_saturation_mode`, for example, `asc_cast_saturation_mode::SAT`. For the enum members supported by each type combination, see [Data Type](#data-type).
- `<position_type>` is `asc_position_mode` or `asc_position_quarter_mode`, and `<position_value>` is the enum value of the corresponding enumeration type, for example, `asc_position_mode::EVEN` or `asc_position_quarter_mode::DISPERSE_FIRST_QUARTER`.
- The name of the `position` formal parameter is determined by the source and destination element bit widths (overloads with the same bit width have no position formal parameter):
  - When the source bit width is smaller than the destination bit width, use `src_pos` to select the source data read position, for example, `half` to `float` (16-bit to 32-bit).
  - When the source bit width is larger than the destination bit width, use `dst_pos` to select the result write position, for example, `float` to `half` (32-bit to 16-bit).
  - For specific type combinations and position types, see [Data Type](#data-type).
- The placeholders in the prototype indicate a group of overloads. For example, after replacing `<round_value>` with `asc_cast_round_mode::RN`, the type of this formal parameter is `std::integral_constant<asc_cast_round_mode, asc_cast_round_mode::RN>`, and the corresponding tag constant `ASC_CAST_RN` is passed in at call time: `asc_cast(dst, src, mask, ASC_CAST_RN)`. For the tag constants of other modes, see [Parameters](#parameters).

### Typical Function Prototype Example

```c
// Convert int16_t to half, specifying the rounding mode.
__simd_callee__ inline void asc_cast(vector_half& dst,
                                     vector_int16_t src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode,
                                                            asc_cast_round_mode::RN> round_mode)

// Convert float to half, specifying rounding, saturation, and the destination data position.
__simd_callee__ inline void asc_cast(vector_half& dst,
                                     vector_float src,
                                     vector_bool mask,
                                     std::integral_constant<asc_cast_round_mode,
                                                            asc_cast_round_mode::RN> round_mode,
                                     std::integral_constant<asc_cast_saturation_mode,
                                                            asc_cast_saturation_mode::SAT> saturation_mode,
                                     std::integral_constant<asc_position_mode,
                                                            asc_position_mode::EVEN> dst_pos)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand, a vector data register used to save the conversion result. |
| src | Input | Source operand, a vector data register. For the supported type combinations, see [Data Type](#data-type). |
| mask | Input | Mask register. When the corresponding bit is 1, the element participates in the conversion; when it is 0, the element does not participate and the corresponding output element is set to 0. The mask should match the data layout of the selected conversion. |
| round_mode | Input | Compile-time tag for the rounding mode. For the available constants, see Table 2. Passed in only when the corresponding overload declares this parameter. |
| saturation_mode | Input | Compile-time tag for the saturation mode. For the available constants, see Table 3. Passed in only when the corresponding overload declares this parameter. |
| src_pos | Input | Compile-time tag for the source data read position. When the bit width increases, it selects the position of the source element to read. For position descriptions, see Table 4. |
| dst_pos | Input | Compile-time tag for the result write position. It selects the write position of the conversion result in the destination register. For position descriptions, see Table 4. |

### Rounding Mode

The rounding mode is defined by `asc_cast_round_mode`. At call time, pass in the corresponding `ASC_CAST_` constant. The constants are compile-time tags of the `std::integral_constant` type and cannot be replaced by enum values or runtime variables. The type definition is located in `"c_api/defs/enum.h"`.

**Table 2** Rounding mode constants

| Compile-Time Constant | Enum Value | Description |
| --- | --- | --- |
| `ASC_CAST_RN` | `asc_cast_round_mode::RN` | Rounds to the nearest representable value, with ties rounding to even, corresponding to RINT. |
| `ASC_CAST_RNA` | `asc_cast_round_mode::RNA` | Rounds to the nearest representable value, with ties rounding away from zero, corresponding to ROUND. |
| `ASC_CAST_RD` | `asc_cast_round_mode::RD` | Rounds toward negative infinity, corresponding to FLOOR. |
| `ASC_CAST_RU` | `asc_cast_round_mode::RU` | Rounds toward positive infinity, corresponding to CEIL. |
| `ASC_CAST_RZ` | `asc_cast_round_mode::RZ` | Rounds toward zero, corresponding to TRUNC. |
| `ASC_CAST_RO` | `asc_cast_round_mode::RO` | Rounds to the nearest odd value, corresponding to ODD. |
| `ASC_CAST_RH` | `asc_cast_round_mode::RH` | Hybrid rounding, corresponding to HYBRID, used for conversions whose output is `hifloat8_t`. |

### Saturation Mode

**Table 3** Saturation mode constants

| Compile-Time Constant | Enum Value | Description |
| --- | --- | --- |
| `ASC_CAST_NO_SAT` | `asc_cast_saturation_mode::NO_SAT` | Non-saturation mode. |
| `ASC_CAST_SAT` | `asc_cast_saturation_mode::SAT` | Saturation mode. |

The saturation mode is defined by `asc_cast_saturation_mode`. The constants are compile-time tags of the `std::integral_constant` type. Overloads with the `saturation_mode` parameter select the saturation mode of a single instruction through the tag. For the handling of overflow, infinity, and non-numeric values, see [Rounding Mode and Saturation Mode](rounding_mode.md).

### Position Mode

**Table 4** Position mode constants

| Position Type | Compile-Time Constant | Description |
| --- | --- | --- |
| `asc_position_mode` | `ASC_POSITION_EVEN`, `ASC_POSITION_ODD` | One-of-two, selecting the even-index or odd-index position respectively. |
| `asc_position_quarter_mode` | `ASC_DISPERSE_FIRST_QUARTER`, `ASC_DISPERSE_SECOND_QUARTER`, `ASC_DISPERSE_THIRD_QUARTER`, `ASC_DISPERSE_FOURTH_QUARTER` | One-of-four, selecting the positions whose index modulo 4 is 0, 1, 2, and 3 respectively. |

For `src_pos`, elements are read from the specified position and converted; for `dst_pos`, the result is written to the specified position and the remaining positions are cleared to zero. For packed types, the position mode selects the position by the index of the packed storage unit. In `int4x2_t` source data, the two 4-bit integers in the same storage unit correspond to one mask bit together; when converting to `int4x2_t`, each source element corresponds to one mask bit, and two adjacent conversion results are packed into the same storage unit. For the specific layout, see [asc_int4x22half](asc_int4x22half.md), [asc_half2int4x2](asc_half2int4x2.md), [asc_bfloat162e2m1x2](asc_bfloat162e2m1x2.md), and [asc_e2m1x22bfloat16](asc_e2m1x22bfloat16.md).

## Data Type

The following lists the type combinations and control parameters supported by this API. Both the source and destination types are vector register types. In the table, the rounding mode and saturation mode columns use the short names of enum members; at call time, use the corresponding compile-time constants in Table 2 and Table 3.

In each row, pass in the parameters in the order of `dst`, `src`, `mask`, `round_mode`, `saturation_mode`, and position tag; parameters marked as "not passed in" must be omitted. The tag values listed in each row can be combined, but cross-row combinations are not supported. Conversions without rounding or saturation tags use the fixed behavior of the corresponding instruction.

**Table 5** Type and tag combinations

| src Type | dst Type | round_mode | saturation_mode | Position Tag |
| --- | --- | --- | --- | --- |
| `vector_int4x2_t` | `vector_int16_t` | Not passed in | Not passed in | `src_pos`: one-of-four |
| `vector_int4x2_t` | `vector_half` | Not passed in | Not passed in | `src_pos`: one-of-four |
| `vector_int4x2_t` | `vector_bfloat16_t` | Not passed in | Not passed in | `src_pos`: one-of-four |
| `vector_int8_t` | `vector_int16_t` | Not passed in | Not passed in | `src_pos`: one-of-two |
| `vector_int8_t` | `vector_half` | Not passed in | Not passed in | `src_pos`: one-of-two |
| `vector_int8_t` | `vector_int32_t` | Not passed in | Not passed in | `src_pos`: one-of-four |
| `vector_uint8_t` | `vector_uint16_t` | Not passed in | Not passed in | `src_pos`: one-of-two |
| `vector_uint8_t` | `vector_half` | Not passed in | Not passed in | `src_pos`: one-of-two |
| `vector_uint8_t` | `vector_uint32_t` | Not passed in | Not passed in | `src_pos`: one-of-four |
| `vector_fp4x2_e2m1_t` | `vector_bfloat16_t` | Not passed in | Not passed in | `src_pos`: one-of-four |
| `vector_fp4x2_e1m2_t` | `vector_bfloat16_t` | Not passed in | Not passed in | `src_pos`: one-of-four |
| `vector_hifloat8_t` | `vector_half` | Not passed in | Not passed in | `src_pos`: one-of-two |
| `vector_hifloat8_t` | `vector_float` | Not passed in | Not passed in | `src_pos`: one-of-four |
| `vector_fp8_e5m2_t` | `vector_float` | Not passed in | Not passed in | `src_pos`: one-of-four |
| `vector_fp8_e4m3fn_t` | `vector_float` | Not passed in | Not passed in | `src_pos`: one-of-four |
| `vector_int16_t` | `vector_uint8_t` | Not passed in | `NO_SAT`, `SAT` | `dst_pos`: one-of-two |
| `vector_int16_t` | `vector_half` | `RN`, `RNA`, `RD`, `RU`, `RZ` | Not passed in | Not passed in |
| `vector_int16_t` | `vector_int32_t` | Not passed in | Not passed in | `src_pos`: one-of-two |
| `vector_int16_t` | `vector_uint32_t` | Not passed in | Not passed in | `src_pos`: one-of-two |
| `vector_int16_t` | `vector_float` | Not passed in | Not passed in | `src_pos`: one-of-two |
| `vector_uint16_t` | `vector_uint8_t` | Not passed in | `NO_SAT`, `SAT` | `dst_pos`: one-of-two |
| `vector_uint16_t` | `vector_uint32_t` | Not passed in | Not passed in | `src_pos`: one-of-two |
| `vector_half` | `vector_int4x2_t` | `RN`, `RNA`, `RD`, `RU`, `RZ` | `NO_SAT`, `SAT` | `dst_pos`: one-of-four |
| `vector_half` | `vector_int8_t` | `RN`, `RNA`, `RD`, `RU`, `RZ` | `NO_SAT`, `SAT` | `dst_pos`: one-of-two |
| `vector_half` | `vector_uint8_t` | `RN`, `RNA`, `RD`, `RU`, `RZ` | `NO_SAT`, `SAT` | `dst_pos`: one-of-two |
| `vector_half` | `vector_hifloat8_t` | `RNA`, `RH` | `NO_SAT`, `SAT` | `dst_pos`: one-of-two |
| `vector_half` | `vector_int16_t` | `RN`, `RNA`, `RD`, `RU`, `RZ` | `NO_SAT`, `SAT` | Not passed in |
| `vector_half` | `vector_bfloat16_t` | `RN`, `RNA`, `RD`, `RU`, `RZ` | Not passed in | Not passed in |
| `vector_half` | `vector_int32_t` | `RN`, `RNA`, `RD`, `RU`, `RZ` | Not passed in | `src_pos`: one-of-two |
| `vector_half` | `vector_float` | Not passed in | Not passed in | `src_pos`: one-of-two |
| `vector_bfloat16_t` | `vector_fp4x2_e2m1_t` | `RN`, `RNA`, `RD`, `RU`, `RZ` | Not passed in | `dst_pos`: one-of-four |
| `vector_bfloat16_t` | `vector_fp4x2_e1m2_t` | `RN`, `RNA`, `RD`, `RU`, `RZ` | Not passed in | `dst_pos`: one-of-four |
| `vector_bfloat16_t` | `vector_half` | `RN`, `RNA`, `RD`, `RU`, `RZ` | `NO_SAT`, `SAT` | Not passed in |
| `vector_bfloat16_t` | `vector_int32_t` | `RN`, `RNA`, `RD`, `RU`, `RZ` | `NO_SAT`, `SAT` | `src_pos`: one-of-two |
| `vector_bfloat16_t` | `vector_float` | Not passed in | Not passed in | `src_pos`: one-of-two |
| `vector_int32_t` | `vector_uint8_t` | Not passed in | `NO_SAT`, `SAT` | `dst_pos`: one-of-four |
| `vector_int32_t` | `vector_int16_t` | Not passed in | `NO_SAT`, `SAT` | `dst_pos`: one-of-two |
| `vector_int32_t` | `vector_uint16_t` | Not passed in | `NO_SAT`, `SAT` | `dst_pos`: one-of-two |
| `vector_int32_t` | `vector_float` | `RN`, `RNA`, `RD`, `RU`, `RZ` | Not passed in | Not passed in |
| `vector_int32_t` | `vector_int64_t` | Not passed in | Not passed in | `src_pos`: one-of-two |
| `vector_uint32_t` | `vector_uint8_t` | Not passed in | `NO_SAT`, `SAT` | `dst_pos`: one-of-four |
| `vector_uint32_t` | `vector_int16_t` | Not passed in | `NO_SAT`, `SAT` | `dst_pos`: one-of-two |
| `vector_uint32_t` | `vector_uint16_t` | Not passed in | `NO_SAT`, `SAT` | `dst_pos`: one-of-two |
| `vector_float` | `vector_hifloat8_t` | `RNA`, `RH` | `NO_SAT`, `SAT` | `dst_pos`: one-of-four |
| `vector_float` | `vector_fp8_e5m2_t` | Not passed in | `NO_SAT`, `SAT` | `dst_pos`: one-of-four |
| `vector_float` | `vector_fp8_e4m3fn_t` | Not passed in | `NO_SAT`, `SAT` | `dst_pos`: one-of-four |
| `vector_float` | `vector_int16_t` | `RN`, `RNA`, `RD`, `RU`, `RZ` | `NO_SAT`, `SAT` | `dst_pos`: one-of-two |
| `vector_float` | `vector_half` | `RN`, `RNA`, `RD`, `RU`, `RZ`, `RO` | `NO_SAT`, `SAT` | `dst_pos`: one-of-two |
| `vector_float` | `vector_bfloat16_t` | `RN`, `RNA`, `RD`, `RU`, `RZ` | `NO_SAT`, `SAT` | `dst_pos`: one-of-two |
| `vector_float` | `vector_int32_t` | `RN`, `RNA`, `RD`, `RU`, `RZ` | `NO_SAT`, `SAT` | Not passed in |
| `vector_float` | `vector_int64_t` | `RN`, `RNA`, `RD`, `RU`, `RZ` | `NO_SAT`, `SAT` | `src_pos`: one-of-two |
| `vector_int64_t` | `vector_int32_t` | Not passed in | `NO_SAT`, `SAT` | `dst_pos`: one-of-two |
| `vector_int64_t` | `vector_float` | `RN`, `RNA`, `RD`, `RU`, `RZ` | Not passed in | `dst_pos`: one-of-two |

## Return Value

None

## Constraints

- For the general constraints of Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- The data types of `src` and `dst`, the number of tag parameters, the parameter order, and the values must match the corresponding overload. No default tag parameters are provided.
- `round_mode`, `saturation_mode`, `src_pos`, and `dst_pos` are all compile-time tags and cannot be replaced by runtime variables.
- When the corresponding bit of `mask` is 0, the output element of the conversion is set to 0; when a destination write position is selected, the unselected positions are also set to 0. Multiple calls cannot be used to accumulate and preserve results at different positions.

## Examples

After saving the code as `example.asc`, compile and run it with the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run commands are as follows:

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

constexpr uint32_t ELEMENTS_PER_REGISTER = 128;
constexpr uint32_t DATA_BYTES = 133 * sizeof(uint8_t);
// Record the actual processing length uniformly to compute the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint8_t);
// Round up by the per-round processing capacity to ensure that tail blocks of non-entire-register length are also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity by complete register blocks to avoid out-of-bounds access to the entire register in the tail round; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = TOTAL_LENGTH * sizeof(uint16_t);
constexpr uint32_t PADDED_BUFFER_BYTES = PADDED_ELEMENT_COUNT * sizeof(uint16_t);
__simd_vf__ inline void convert(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Reserve the remaining valid element count for updating the mask to process the tail block.
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        vector_half dst;
        vector_int16_t src;
        asc_loadalign(dst, reinterpret_cast<__ubuf__ half*>(output + offset * sizeof(uint16_t)));
        asc_loadalign(src, reinterpret_cast<__ubuf__ int16_t*>(input + offset * sizeof(uint16_t)));
        asc_cast(dst, src, mask, ASC_CAST_RN);
        asc_storealign(reinterpret_cast<__ubuf__ half*>(output + offset * sizeof(uint16_t)), dst, mask);
    }
}
__global__ __vector__ void asc_cast_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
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
    constexpr uint8_t input_pattern[] = {0x01, 0x00};
    constexpr uint8_t golden_pattern[] = {0x00, 0x3c};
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
    asc_cast_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(uint8_t), output_device, output.size() * sizeof(uint8_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    std::cout << "Conversion: vector_int16_t -> vector_half" << std::endl;
    print_data("Input 1.0 (raw bytes)", input);
    print_data("Output (raw bytes)", output);
    print_data("Golden 1.0 (raw bytes)", golden);
    const bool passed = compare_data(output, golden);
    std::cout << (passed ? "[Success] asc_cast passed." : "[Failed] asc_cast failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
