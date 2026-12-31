# asc_float2int16 (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:38:52.070Z pushedAt=2026-12-28T11:33:30.710Z nl=2 -->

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

**The prototype of this API, which controls the write position of the destination operand through the API suffix (including only the source operand, destination operand, and mask register parameters), is deprecated. Use the explicit position parameter overload of [asc_float2int16](../reg_compute/reg_convert/asc_float2int16.md) instead.**

Converts float data to int16_t data, supporting multiple rounding modes and saturation/non-saturation modes.

For a detailed description of rounding modes and saturation/non-saturation modes, see [Rounding Modes and Saturation Modes](../reg_compute/reg_convert/rounding_mode.md).

Because the bit-width ratio between the source operand and the destination operand is 2:1, data of one VL size must be divided into two parts when written. Depending on the API, data is written to the position at an odd index or the position at an even index.

## Prototype

```cpp
// RINT rounding mode, non-saturation mode, data is written to the position at an even index.
__simd_callee__ inline void asc_float2int16_rn(vector_int16_t& dst, vector_float src, vector_bool mask)
// RINT rounding mode, saturation mode, data is written to the position at an even index.
__simd_callee__ inline void asc_float2int16_rn_sat(vector_int16_t& dst, vector_float src, vector_bool mask)
// RINT rounding mode, non-saturation mode, data is written to the position at an odd index.
__simd_callee__ inline void asc_float2int16_rn_v2(vector_int16_t& dst, vector_float src, vector_bool mask)
// RINT rounding mode, saturation mode, data is written to the position at an odd index.
__simd_callee__ inline void asc_float2int16_rn_sat_v2(vector_int16_t& dst, vector_float src, vector_bool mask)
// ROUND rounding mode, non-saturation mode, data is written to the position at an even index.
__simd_callee__ inline void asc_float2int16_rna(vector_int16_t& dst, vector_float src, vector_bool mask)
// ROUND rounding mode, saturation mode, data is written to the position at an even index.
__simd_callee__ inline void asc_float2int16_rna_sat(vector_int16_t& dst, vector_float src, vector_bool mask)
// ROUND rounding mode, non-saturation mode, data is written to the position at an odd index.
__simd_callee__ inline void asc_float2int16_rna_v2(vector_int16_t& dst, vector_float src, vector_bool mask)
// ROUND rounding mode, saturation mode, data is written to the position at an odd index.
__simd_callee__ inline void asc_float2int16_rna_sat_v2(vector_int16_t& dst, vector_float src, vector_bool mask)
// FLOOR rounding mode, non-saturation mode, data is written to the position at an even index.
__simd_callee__ inline void asc_float2int16_rd(vector_int16_t& dst, vector_float src, vector_bool mask)
// FLOOR rounding mode, saturation mode, data is written to the position at an even index.
__simd_callee__ inline void asc_float2int16_rd_sat(vector_int16_t& dst, vector_float src, vector_bool mask)
// FLOOR rounding mode, non-saturation mode, data is written to the position at an odd index.
__simd_callee__ inline void asc_float2int16_rd_v2(vector_int16_t& dst, vector_float src, vector_bool mask)
// FLOOR rounding mode, saturation mode, data is written to the position at an odd index.
__simd_callee__ inline void asc_float2int16_rd_sat_v2(vector_int16_t& dst, vector_float src, vector_bool mask)
// CEIL rounding mode, non-saturation mode, data is written to the position at an even index.
__simd_callee__ inline void asc_float2int16_ru(vector_int16_t& dst, vector_float src, vector_bool mask)
// CEIL rounding mode, saturation mode, data is written to the position at an even index.
__simd_callee__ inline void asc_float2int16_ru_sat(vector_int16_t& dst, vector_float src, vector_bool mask)
// CEIL rounding mode, non-saturation mode, data is written to the position at an odd index.
__simd_callee__ inline void asc_float2int16_ru_v2(vector_int16_t& dst, vector_float src, vector_bool mask)
// CEIL rounding mode, saturation mode, data is written to the position at an odd index.
__simd_callee__ inline void asc_float2int16_ru_sat_v2(vector_int16_t& dst, vector_float src, vector_bool mask)
// TRUNC rounding mode, non-saturation mode, data is written to the position at an even index.
__simd_callee__ inline void asc_float2int16_rz(vector_int16_t& dst, vector_float src, vector_bool mask)
// TRUNC rounding mode, saturation mode, data is written to the position at an even index.
__simd_callee__ inline void asc_float2int16_rz_sat(vector_int16_t& dst, vector_float src, vector_bool mask)
// TRUNC rounding mode, non-saturation mode, data is written to the position at an odd index.
__simd_callee__ inline void asc_float2int16_rz_v2(vector_int16_t& dst, vector_float src, vector_bool mask)
// TRUNC rounding mode, saturation mode, data is written to the position at an odd index.
__simd_callee__ inline void asc_float2int16_rz_sat_v2(vector_int16_t& dst, vector_float src, vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), which indicates which elements participate in the calculation. A value of 1 at the corresponding position indicates participation in the calculation, and 0 indicates no participation. Elements of the source operand that are not selected by mask are set to zero in the output. |

For a detailed description of vector data registers and mask registers, see [reg Data Type Definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- mask controls whether the source operand participates in the calculation. Elements of the source operand that do not participate in the calculation are set to zero at the corresponding position in the output.
- When data is written to the position at an odd index of the destination operand, the value at the position at an even index is set to zero, and vice versa.
- When saturation mode and non-saturation mode are enabled, the ctrl register must be configured. For a detailed description of the ctrl register, see [asc_set_ctrl.md](../spr/asc_set_ctrl.md).

## Examples

```cpp
vector_float src;
vector_int16_t dst;
vector_bool mask;
mask = asc_create_mask_b32(PAT_ALL);
asc_float2int16_rn(dst, src, mask);
```
