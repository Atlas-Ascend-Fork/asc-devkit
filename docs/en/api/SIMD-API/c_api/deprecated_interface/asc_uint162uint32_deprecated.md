# asc_uint162uint32 (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:22:44.188Z pushedAt=2026-12-28T11:33:30.794Z nl=2 -->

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

**The prototype of this API, which controls the source operand read position through the API suffix (including only the three parameters: source operand, destination operand, and mask register), is deprecated. Use the explicit position parameter overload of [asc_uint162uint32](../reg_compute/reg_convert/asc_uint162uint32.md) instead.**

Converts uint16_t data to uint32_t type.

Because the bit width ratio between the source operand and the destination operand is 1:2, the data of one VL size is divided into two parts when reading data. Depending on the API, the input data at positions with odd indexes or positions with even indexes is selected.

## Prototype

```cpp
// Read data at positions with even indexes.
__simd_callee__ inline void asc_uint162uint32(vector_uint32_t& dst, vector_uint16_t src, vector_bool mask)    
// Read data at positions with odd indexes.
__simd_callee__ inline void asc_uint162uint32_v2(vector_uint32_t& dst, vector_uint16_t src, vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), which indicates the elements involved in the calculation. Elements at positions with a value of 1 are involved in the calculation, and elements at positions with a value of 0 are not involved in the calculation. Elements of the source operand that are not selected by mask are set to zero in the output. |

For details about vector data registers and mask registers, see [reg data type definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- mask controls whether the source operand is involved in the calculation. Elements of the source operand that are not involved in the calculation are set to zero at the corresponding positions in the output.

## Examples

```cpp
vector_uint16_t src;
vector_uint32_t dst;
vector_bool mask = asc_create_mask_b16(PAT_ALL);
asc_loadalign(src, src_addr); // src_addr is the address of the external input Unified Buffer (UB) memory space.
asc_uint162uint32(dst, src, mask);
```
