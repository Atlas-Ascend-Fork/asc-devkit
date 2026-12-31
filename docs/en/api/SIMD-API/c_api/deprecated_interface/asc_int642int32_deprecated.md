# asc_int642int32 (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:57:13.389Z pushedAt=2026-12-28T11:33:30.741Z nl=2 -->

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

**The prototype of this API that controls the destination operand write position through the API suffix (including only the source operand, destination operand, and mask register parameters) is deprecated. Use the explicit position parameter overload of [asc_int642int32](../reg_compute/reg_convert/asc_int642int32.md) instead.**

Converts a source operand of the int64_t type to the int32_t type, and supports different saturation modes.

For details about the rounding mode and saturation/non-saturation modes, see [Rounding Mode](../reg_compute/reg_convert/rounding_mode.md).

Because the bit width ratio between the source operand and destination operand types is 2:1, data of one VL size must be divided into two parts when writing data. Depending on the API, data is written to odd-index positions or even-index positions.

## Prototype

```cpp
// Non-saturation mode, data is written to even-index positions.
__simd_callee__ inline void asc_int642int32(vector_int32_t& dst, vector_int64_t src, vector_bool mask)
// Saturation mode, data is written to even-index positions.
__simd_callee__ inline void asc_int642int32_sat(vector_int32_t& dst, vector_int64_t src, vector_bool mask)
// Non-saturation mode, data is written to odd-index positions.
__simd_callee__ inline void asc_int642int32_v2(vector_int32_t& dst, vector_int64_t src, vector_bool mask)
// Saturation mode, data is written to odd-index positions.
__simd_callee__ inline void asc_int642int32_sat_v2(vector_int32_t& dst, vector_int64_t src, vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), which indicates which elements participate in the computation. Elements at positions with a value of 1 participate in the computation, and elements at positions with a value of 0 do not participate in the computation. Elements not selected by mask are set to zero in the output. |

For details about vector data registers and mask registers, see [reg Data Type Definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- mask controls whether the source operand participates in the computation. Elements of the source operand that do not participate in the computation are set to zero at the corresponding positions in the output.
- When data is written to odd-index positions of the destination operand, the values at even-index positions are set to zero, and vice versa.
- When the saturation mode and non-saturation mode are enabled, the ctrl register must be configured. For details about the ctrl register, see [asc_set_ctrl.md](../spr/asc_set_ctrl.md).

## Examples

```cpp
vector_int32_t dst;
vector_int64_t src;
vector_bool mask;
mask = asc_create_mask_b32(PAT_ALL); // The current mask supports only b8, b16, and b32 modes. A low-bit-width fullmask can be used as a fullmask for a high-bit-width data type.
asc_int642int32(dst, src, mask);
asc_int642int32_sat(dst, src, mask);
asc_int642int32_v2(dst, src, mask);
asc_int642int32_sat_v2(dst, src, mask);
```
