# asc_half2int4x2 (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:46:10.853Z pushedAt=2026-12-28T11:33:30.724Z nl=2 -->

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

**The prototype of this API without explicit position parameters is deprecated. Use the explicit position parameter overload of [asc_half2int4x2](../reg_compute/reg_convert/asc_half2int4x2.md) instead.**

Converts half data to int4x2 data, supporting multiple rounding modes and saturation/non-saturation modes.

For a detailed description of rounding modes and saturation/non-saturation modes, see [Rounding Mode](../reg_compute/reg_convert/rounding_mode.md).

## Prototype

```cpp
// FLOOR rounding mode, non-saturation mode, selected index 0 position.
__simd_callee__ inline void asc_half2int4x2_rd(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// FLOOR rounding mode, non-saturation mode, selected index 1 position.
__simd_callee__ inline void asc_half2int4x2_rd_v2(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// FLOOR rounding mode, saturation mode, selected index 0 position.
__simd_callee__ inline void asc_half2int4x2_rd_sat(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// FLOOR rounding mode, saturation mode, selected index 1 position.
__simd_callee__ inline void asc_half2int4x2_rd_sat_v2(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// FLOOR rounding mode, non-saturation mode, selected index 2 position.
__simd_callee__ inline void asc_half2int4x2_rd_v3(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// FLOOR rounding mode, saturation mode, selected index 2 position.
__simd_callee__ inline void asc_half2int4x2_rd_sat_v3(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// FLOOR rounding mode, non-saturation mode, selected index 3 position.
__simd_callee__ inline void asc_half2int4x2_rd_v4(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// FLOOR rounding mode, saturation mode, selected index 3 position.
__simd_callee__ inline void asc_half2int4x2_rd_sat_v4(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// RINT rounding mode, non-saturation mode, selected index 0 position.
__simd_callee__ inline void asc_half2int4x2_rn(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// RINT rounding mode, non-saturation mode, selected index 1 position.
__simd_callee__ inline void asc_half2int4x2_rn_v2(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// RINT rounding mode, saturation mode, selected index 0 position.
__simd_callee__ inline void asc_half2int4x2_rn_sat(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// RINT rounding mode, saturation mode, selected index 1 position.
__simd_callee__ inline void asc_half2int4x2_rn_sat_v2(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// RINT rounding mode, non-saturation mode, selected index 2 position.
__simd_callee__ inline void asc_half2int4x2_rn_v3(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// RINT rounding mode, saturation mode, selected index 2 position.
__simd_callee__ inline void asc_half2int4x2_rn_sat_v3(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// RINT rounding mode, non-saturation mode, selected index 3 position.
__simd_callee__ inline void asc_half2int4x2_rn_v4(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// RINT rounding mode, saturation mode, selected index 3 position.
__simd_callee__ inline void asc_half2int4x2_rn_sat_v4(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// ROUND rounding mode, non-saturation mode, selected index 0 position.
__simd_callee__ inline void asc_half2int4x2_rna(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// ROUND rounding mode, non-saturation mode, selected index 1 position.
__simd_callee__ inline void asc_half2int4x2_rna_v2(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// ROUND rounding mode, saturation mode, selected index 0 position.
__simd_callee__ inline void asc_half2int4x2_rna_sat(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// ROUND rounding mode, saturation mode, selected index 1 position.
__simd_callee__ inline void asc_half2int4x2_rna_sat_v2(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// ROUND rounding mode, non-saturation mode, selected index 2 position.
__simd_callee__ inline void asc_half2int4x2_rna_v3(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// ROUND rounding mode, saturation mode, selected index 2 position.
__simd_callee__ inline void asc_half2int4x2_rna_sat_v3(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// ROUND rounding mode, non-saturation mode, selected index 3 position.
__simd_callee__ inline void asc_half2int4x2_rna_v4(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// ROUND rounding mode, saturation mode, selected index 3 position.
__simd_callee__ inline void asc_half2int4x2_rna_sat_v4(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// CEIL rounding mode, non-saturation mode, selected index 0 position.
__simd_callee__ inline void asc_half2int4x2_ru(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// CEIL rounding mode, non-saturation mode, selected index 1 position.
__simd_callee__ inline void asc_half2int4x2_ru_v2(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// CEIL rounding mode, saturation mode, selected index 0 position.
__simd_callee__ inline void asc_half2int4x2_ru_sat(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// CEIL rounding mode, saturation mode, selected index 1 position.
__simd_callee__ inline void asc_half2int4x2_ru_sat_v2(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// CEIL rounding mode, non-saturation mode, selected index 2 position.
__simd_callee__ inline void asc_half2int4x2_ru_v3(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// CEIL rounding mode, saturation mode, selected index 2 position.
__simd_callee__ inline void asc_half2int4x2_ru_sat_v3(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// CEIL rounding mode, non-saturation mode, selected index 3 position.
__simd_callee__ inline void asc_half2int4x2_ru_v4(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// CEIL rounding mode, saturation mode, selected index 3 position.  
__simd_callee__ inline void asc_half2int4x2_ru_sat_v4(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// TRUNC rounding mode, non-saturation mode, selected index 0 position.
__simd_callee__ inline void asc_half2int4x2_rz(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// TRUNC rounding mode, non-saturation mode, selected index 1 position.
__simd_callee__ inline void asc_half2int4x2_rz_v2(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// TRUNC rounding mode, saturation mode, selected index 0 position.
__simd_callee__ inline void asc_half2int4x2_rz_sat(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// TRUNC rounding mode, saturation mode, selected index 1 position.
__simd_callee__ inline void asc_half2int4x2_rz_sat_v2(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// TRUNC rounding mode, non-saturation mode, selected index 2 position.
__simd_callee__ inline void asc_half2int4x2_rz_v3(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// TRUNC rounding mode, saturation mode, selected index 2 position.
__simd_callee__ inline void asc_half2int4x2_rz_sat_v3(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// TRUNC rounding mode, non-saturation mode, selected index 3 position.
__simd_callee__ inline void asc_half2int4x2_rz_v4(vector_int4x2_t& dst, vector_half src, vector_bool mask)
// TRUNC rounding mode, saturation mode, selected index 3 position. 
__simd_callee__ inline void asc_half2int4x2_rz_sat_v4(vector_int4x2_t& dst, vector_half src, vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| ------------ | ------------ | ------------ |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), which indicates the elements that participate in the computation. A value of 1 at the corresponding position indicates participation in the computation, and a value of 0 indicates no participation. Elements not selected by the mask are set to zero in the output. |

For a detailed description of vector data registers and mask registers, see [reg Data Type Definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- When saturation mode and non-saturation mode are enabled, the ctrl register must be configured. For a detailed description of the ctrl register, see [asc_set_ctrl.md](../spr/asc_set_ctrl.md).

## Examples

```cpp
vector_half src;
vector_int4x2_t dst;
vector_bool mask = asc_create_mask_b16(PAT_ALL);
asc_loadalign(src, src_addr); // src_addr is the address of the external Unified Buffer (UB) memory space.
asc_half2int4x2_rna(dst, src, mask);
```
