# asc_float2int64 (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:39:32.644Z pushedAt=2026-12-28T11:33:30.711Z nl=2 -->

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

**The prototype of this API, which controls the source operand read position through the API suffix (including only the three parameters: source operand, destination operand, and mask register), is deprecated. Use the explicit position parameter overload of [asc_float2int64](../reg_compute/reg_convert/asc_float2int64.md) instead.**

Converts float data to int64_t and supports multiple rounding modes as well as saturation and non-saturation modes.

For a detailed description of rounding modes and saturation/non-saturation modes, see [Rounding Modes and Saturation Modes](../reg_compute/reg_convert/rounding_mode.md).

Because the bit-width ratio between the source operand and the destination operand types is 1:2, data of one VL size must be divided into two parts when reading. Depending on the API, select the positions where the input data index is odd or the positions where the input data index is even.

## Prototype

```cpp
// RINT rounding mode, non-saturation mode, positions where the data read index is even.
__simd_callee__ inline void asc_float2int64_rn(vector_int64_t& dst, vector_float src, vector_bool mask)
// RINT rounding mode, saturation mode, positions where the data read index is even.
__simd_callee__ inline void asc_float2int64_rn_sat(vector_int64_t& dst, vector_float src, vector_bool mask)
// RINT rounding mode, non-saturation mode, positions where the data read index is odd.
__simd_callee__ inline void asc_float2int64_rn_v2(vector_int64_t& dst, vector_float src, vector_bool mask)
// RINT rounding mode, saturation mode, positions where the data read index is odd.
__simd_callee__ inline void asc_float2int64_rn_sat_v2(vector_int64_t& dst, vector_float src, vector_bool mask)
// ROUND rounding mode, non-saturation mode, positions where the data read index is even.
__simd_callee__ inline void asc_float2int64_rna(vector_int64_t& dst, vector_float src, vector_bool mask)
// ROUND rounding mode, saturation mode, positions where the data read index is even.
__simd_callee__ inline void asc_float2int64_rna_sat(vector_int64_t& dst, vector_float src, vector_bool mask)
// ROUND rounding mode, non-saturation mode, positions where the data read index is odd.
__simd_callee__ inline void asc_float2int64_rna_v2(vector_int64_t& dst, vector_float src, vector_bool mask)
// ROUND rounding mode, saturation mode, positions where the data read index is odd.
__simd_callee__ inline void asc_float2int64_rna_sat_v2(vector_int64_t& dst, vector_float src, vector_bool mask)
// FLOOR rounding mode, non-saturation mode, positions where the data read index is even.
__simd_callee__ inline void asc_float2int64_rd(vector_int64_t& dst, vector_float src, vector_bool mask)
// FLOOR rounding mode, saturation mode, positions where the data read index is even.
__simd_callee__ inline void asc_float2int64_rd_sat(vector_int64_t& dst, vector_float src, vector_bool mask)
// FLOOR rounding mode, non-saturation mode, positions where the data read index is odd.
__simd_callee__ inline void asc_float2int64_rd_v2(vector_int64_t& dst, vector_float src, vector_bool mask)
// FLOOR rounding mode, saturation mode, positions where the data read index is odd.
__simd_callee__ inline void asc_float2int64_rd_sat_v2(vector_int64_t& dst, vector_float src, vector_bool mask)
// CEIL rounding mode, non-saturation mode, positions where the data read index is even.
__simd_callee__ inline void asc_float2int64_ru(vector_int64_t& dst, vector_float src, vector_bool mask)
// CEIL rounding mode, saturation mode, positions where the data read index is even.
__simd_callee__ inline void asc_float2int64_ru_sat(vector_int64_t& dst, vector_float src, vector_bool mask)
// CEIL rounding mode, non-saturation mode, positions where the data read index is odd.
__simd_callee__ inline void asc_float2int64_ru_v2(vector_int64_t& dst, vector_float src, vector_bool mask)
// CEIL rounding mode, saturation mode, positions where the data read index is odd.
__simd_callee__ inline void asc_float2int64_ru_sat_v2(vector_int64_t& dst, vector_float src, vector_bool mask)
// TRUNC rounding mode, non-saturation mode, positions where the data read index is even.
__simd_callee__ inline void asc_float2int64_rz(vector_int64_t& dst, vector_float src, vector_bool mask)
// TRUNC rounding mode, saturation mode, positions where the data read index is even.
__simd_callee__ inline void asc_float2int64_rz_sat(vector_int64_t& dst, vector_float src, vector_bool mask)
// TRUNC rounding mode, non-saturation mode, positions where the data read index is odd.
__simd_callee__ inline void asc_float2int64_rz_v2(vector_int64_t& dst, vector_float src, vector_bool mask)
// TRUNC rounding mode, saturation mode, positions where the data read index is odd.
__simd_callee__ inline void asc_float2int64_rz_sat_v2(vector_int64_t& dst, vector_float src, vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), which indicates which elements are involved in the calculation. Elements at positions where the value is 1 are involved in the calculation, and elements at positions where the value is 0 are not involved in the calculation. Elements not filtered by mask are set to zero in the output. |

For a detailed description of vector data registers and mask registers, see [reg Data Type Definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- mask controls whether the source operand is involved in the calculation. Elements of the source operand that are not involved in the calculation are set to zero at the corresponding positions in the output.
- When enabling saturation mode and non-saturation mode, the ctrl register must be configured. For a detailed description of the ctrl register, see [asc_set_ctrl.md](../spr/asc_set_ctrl.md).

## Examples

```cpp
vector_float src;
vector_int64_t dst;
vector_bool mask;
mask = asc_create_mask_b32(PAT_ALL);
asc_float2int64_rn(dst, src, mask);
```
