# asc_int162int32 (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:49:42.674Z pushedAt=2026-12-28T11:33:30.730Z nl=2 -->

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

The header file path is: `"c_api/reg_compute/reg_convert.h"`.

**The prototype of this API, which controls the source operand read position through the API suffix (including only the three parameters: source operand, destination operand, and mask register), has been deprecated. Use the explicit position parameter overload of [asc_int162int32](../reg_compute/reg_convert/asc_int162int32.md) instead.**

Converts the int16_t elements in src to int32_t and writes the results to dst.

Because the bit width ratio between the source operand and the destination operand is 1:2, the data of one VL size is divided into two parts when read. Depending on the API, the input data at odd-indexed or even-indexed positions is selected.

## Prototype

```cpp
// Select the even-indexed elements of src (indexes 0, 2, 4, ...) for conversion. The mask is grouped in 2 bits, and the int16_t element at the corresponding position is selected only when the LSB within the group is 1.
__simd_callee__ inline void asc_int162int32(vector_int32_t& dst, vector_int16_t src, vector_bool mask)
// Select the odd-indexed elements of src (indexes 1, 3, 5, ...) for conversion. The mask is grouped in 2 bits, and the int16_t element at the corresponding position is selected only when the LSB within the group is 1.
__simd_callee__ inline void asc_int162int32_v2(vector_int32_t& dst, vector_int16_t src, vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), which indicates the elements involved in the computation. A value of 1 at the corresponding position indicates that the element is involved in the computation, and 0 indicates that it is not. The elements of src that are not selected by the mask are set to zero in the output. |

For details about the vector data register and the mask register, see [reg data type definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

mask controls whether the source operand is involved in the computation. The elements of the source operand that are not involved in the computation are set to zero at the corresponding positions in the output.

## Examples

```cpp
__simd_vf__ inline void int162int32_vf(__ubuf__ int32_t* dst_addr, __ubuf__ int16_t* src_addr, uint32_t count, uint16_t one_repeat_size, uint16_t repeat_time)
{
    vector_int32_t dst;
    vector_int16_t src;
    vector_bool mask;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        mask = asc_update_mask_b16(count);
        asc_loadalign(src, src_addr + i * one_repeat_size);
        asc_int162int32(dst, src, mask);
        asc_storealign(dst_addr + i * one_repeat_size, dst, mask);
    }
}
```
