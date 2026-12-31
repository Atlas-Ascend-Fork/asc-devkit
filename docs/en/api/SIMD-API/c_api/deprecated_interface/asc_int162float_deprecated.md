# asc_int162float (Deprecated)

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T15:10:19.773Z pushedAt=2026-12-29T08:12:46.140Z nl=2 -->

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

**The prototype of this API, which controls the source operand read position through the API suffix (including only the three parameters: source operand, destination operand, and mask register), is deprecated. Use the explicit position parameter overload of [asc_int162float](../reg_compute/reg_convert/asc_int162float.md) instead.**

Converts the int16_t elements in src to the float type and writes the results to dst.

Because the bit-width ratio of the source operand type to the destination operand type is 1:2, the data of one VL size is divided into two parts when read. Depending on the API, the input data at odd-indexed or even-indexed positions is selected.

## Prototype

```cpp
// Select the even-indexed elements of src (indexes 0, 2, 4, ...) for conversion. The mask is grouped in 2-bit units, and the int16_t element at the corresponding position is selected only when the LSB within the group is 1.
__simd_callee__ inline void asc_int162float(vector_float& dst, vector_int16_t src, vector_bool mask)
// Select the odd-indexed elements of src (indexes 1, 3, 5, ...) for conversion. The mask is grouped in 2-bit units, and the int16_t element at the corresponding position is selected only when the LSB within the group is 1.
__simd_callee__ inline void asc_int162float_v2(vector_float& dst, vector_int16_t src, vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), which indicates the elements involved in the calculation. A value of 1 at the corresponding position indicates involvement in the calculation, and 0 indicates no involvement. Elements not selected by the mask are set to zero in the output. |

For details about the vector data register and the mask register, see [reg data type definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

The mask controls whether the source operand is involved in the calculation. Elements of the source operand that are not involved in the calculation are set to zero at the corresponding positions in the output.

## Examples

```cpp
__simd_vf__ inline void int162float_vf(__ubuf__ float* dst_addr, __ubuf__ int16_t* src_addr, uint32_t count, uint16_t one_repeat_size, uint16_t repeat_time)
{
    vector_float dst;
    vector_int16_t src;
    vector_bool mask;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        mask = asc_update_mask_b16(count);
        asc_loadalign(src, src_addr + i * one_repeat_size);
        asc_int162float(dst, src, mask);
        asc_storealign(dst_addr + i * one_repeat_size, dst, mask);
    }
}
```
