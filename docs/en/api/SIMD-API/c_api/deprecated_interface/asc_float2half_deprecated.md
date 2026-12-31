# asc_float2half (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:37:36.188Z pushedAt=2026-12-28T11:33:30.707Z nl=2 -->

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

**The prototype of this API, which controls the destination operand write position through the API suffix (including only the source operand, destination operand, and mask register parameters), is deprecated. Use the explicit position parameter overload of [asc_float2half](../reg_compute/reg_convert/asc_float2half.md) instead.**

Converts float data to half type and supports multiple rounding modes and saturation modes.

For a detailed description of rounding modes and saturation/non-saturation modes, see [Rounding Mode and Saturation Mode](../reg_compute/reg_convert/rounding_mode.md).

Because the bit width ratio of the source operand to the destination operand is 2:1, data of one VL size must be split into two parts when written. Depending on the API, data is written to odd-indexed positions or even positions.

## Prototype

```cpp
// RINT rounding mode, non-saturation mode, data written to even-indexed positions.
__simd_callee__ inline void asc_float2half_rn(vector_half& dst, vector_float src, vector_bool mask)
// RINT rounding mode, saturation mode, data written to even-indexed positions.
__simd_callee__ inline void asc_float2half_rn_sat(vector_half& dst, vector_float src, vector_bool mask)
// RINT rounding mode, non-saturation mode, data written to odd-indexed positions.
__simd_callee__ inline void asc_float2half_rn_v2(vector_half& dst, vector_float src, vector_bool mask)
// RINT rounding mode, saturation mode, data written to odd-indexed positions.
__simd_callee__ inline void asc_float2half_rn_sat_v2(vector_half& dst, vector_float src, vector_bool mask)
// ROUND rounding mode, non-saturation mode, data written to even-indexed positions.
__simd_callee__ inline void asc_float2half_rna(vector_half& dst, vector_float src, vector_bool mask)
// ROUND rounding mode, saturation mode, data written to even-indexed positions.
__simd_callee__ inline void asc_float2half_rna_sat(vector_half& dst, vector_float src, vector_bool mask)
// ROUND rounding mode, non-saturation mode, data written to odd-indexed positions.
__simd_callee__ inline void asc_float2half_rna_v2(vector_half& dst, vector_float src, vector_bool mask)
// ROUND rounding mode, saturation mode, data written to odd-indexed positions.
__simd_callee__ inline void asc_float2half_rna_sat_v2(vector_half& dst, vector_float src, vector_bool mask)
// FLOOR rounding mode, non-saturation mode, data written to even-indexed positions.
__simd_callee__ inline void asc_float2half_rd(vector_half& dst, vector_float src, vector_bool mask)
// FLOOR rounding mode, saturation mode, data written to even-indexed positions.
__simd_callee__ inline void asc_float2half_rd_sat(vector_half& dst, vector_float src, vector_bool mask)
// FLOOR rounding mode, non-saturation mode, data written to odd-indexed positions.
__simd_callee__ inline void asc_float2half_rd_v2(vector_half& dst, vector_float src, vector_bool mask)
// FLOOR rounding mode, saturation mode, data written to odd-indexed positions.
__simd_callee__ inline void asc_float2half_rd_sat_v2(vector_half& dst, vector_float src, vector_bool mask)
// CEIL rounding mode, non-saturation mode, data written to even-indexed positions.
__simd_callee__ inline void asc_float2half_ru(vector_half& dst, vector_float src, vector_bool mask)
// CEIL rounding mode, saturation mode, data written to even-indexed positions.
__simd_callee__ inline void asc_float2half_ru_sat(vector_half& dst, vector_float src, vector_bool mask)
// CEIL rounding mode, non-saturation mode, data written to odd-indexed positions.
__simd_callee__ inline void asc_float2half_ru_v2(vector_half& dst, vector_float src, vector_bool mask)
// CEIL rounding mode, saturation mode, data written to odd-indexed positions.
__simd_callee__ inline void asc_float2half_ru_sat_v2(vector_half& dst, vector_float src, vector_bool mask)
// TRUNC rounding mode, non-saturation mode, data written to even-indexed positions.
__simd_callee__ inline void asc_float2half_rz(vector_half& dst, vector_float src, vector_bool mask)
// TRUNC rounding mode, saturation mode, data written to even-indexed positions.
__simd_callee__ inline void asc_float2half_rz_sat(vector_half& dst, vector_float src, vector_bool mask)
// TRUNC rounding mode, non-saturation mode, data written to odd-indexed positions.
__simd_callee__ inline void asc_float2half_rz_v2(vector_half& dst, vector_float src, vector_bool mask)
// TRUNC rounding mode, saturation mode, data written to odd-indexed positions.
__simd_callee__ inline void asc_float2half_rz_sat_v2(vector_half& dst, vector_float src, vector_bool mask)
// ODD rounding mode, non-saturation mode, data written to even-indexed positions.
__simd_callee__ inline void asc_float2half_ro(vector_half& dst, vector_float src, vector_bool mask)
// ODD rounding mode, saturation mode, data written to even-indexed positions.
__simd_callee__ inline void asc_float2half_ro_sat(vector_half& dst, vector_float src, vector_bool mask)
// ODD rounding mode, non-saturation mode, data written to odd-indexed positions.
__simd_callee__ inline void asc_float2half_ro_v2(vector_half& dst, vector_float src, vector_bool mask)
// ODD rounding mode, saturation mode, data written to odd-indexed positions.
__simd_callee__ inline void asc_float2half_ro_sat_v2(vector_half& dst, vector_float src, vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), which indicates which elements are involved in the calculation. Elements at positions with a value of 1 are involved in the calculation, and elements at positions with a value of 0 are not involved. Elements not selected by mask are set to zero in the output. |

For a detailed description of vector data registers and mask registers, see [reg Data Type Definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- mask controls whether the source operand is involved in the calculation. Elements of the source operand that are not involved in the calculation are set to zero at the corresponding positions in the output.
- When data is written to odd-indexed positions of the destination operand, the values at even-indexed positions are set to zero, and vice versa.
- When saturation mode and non-saturation mode are enabled, the ctrl register must be configured. For a detailed description of the ctrl register, see [asc_set_ctrl.md](../spr/asc_set_ctrl.md).

## Examples

```cpp
vector_float src;
vector_half dst;
vector_bool mask = asc_create_mask_b32(PAT_ALL);
asc_loadalign(src, src_addr); // src_addr is the address of the external Unified Buffer (UB) memory space.
asc_float2half_rn(dst, src, mask);
```
