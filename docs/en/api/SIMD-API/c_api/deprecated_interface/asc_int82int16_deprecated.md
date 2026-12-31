# asc_int82int16 (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:58:23.146Z pushedAt=2026-12-28T11:33:30.744Z nl=2 -->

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

**The prototype of this API, which controls the source operand read position through the API suffix (including only the three parameters: source operand, destination operand, and mask register), has been deprecated. Use the explicit position parameter overload of [asc_int82int16](../reg_compute/reg_convert/asc_int82int16.md) instead.**

Converts int8_t data to int16_t.

Because the bit-width ratio between the source operand and the destination operand is 1:2, when reading data, one VL-sized data block is divided into two parts. Depending on the API, the position with an even index or the position with an odd index of the input data is selected.

## Prototype

```cpp
// Data read index is the position with an even index.
__simd_callee__ inline void asc_int82int16(vector_int16_t& dst, vector_int8_t src, vector_bool mask)
// Data read index is the position with an odd index.
__simd_callee__ inline void asc_int82int16_v2(vector_int16_t& dst, vector_int8_t src, vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), which indicates which elements participate in the calculation. Elements at positions where the mask is 1 participate in the calculation, and elements at positions where the mask is 0 do not. Elements of the source operand that are not selected by the mask are set to zero in the output. |

For details about vector data registers and mask registers, see [reg Data Type Definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- mask controls whether the source operand participates in the calculation. Elements of the source operand that do not participate in the calculation are set to zero at the corresponding positions in the output.

## Examples

```cpp
vector_int16_t dst;
vector_int8_t src;
vector_bool mask = asc_create_mask_b8(PAT_ALL);
asc_loadalign(src, src_addr); // src_addr is the address of the external Unified Buffer (UB) memory space.
asc_int82int16(dst, src, mask);
```
