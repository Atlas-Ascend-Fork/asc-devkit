# asc_uint322uint16 (Deprecated)

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T15:15:11.577Z pushedAt=2026-12-29T08:12:46.151Z nl=2 -->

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

**The prototype of this API, which controls the destination operand write position through the API suffix (including only the source operand, destination operand, and mask register parameters), is deprecated. Use the explicit position parameter overload of [asc_uint322uint16](../reg_compute/reg_convert/asc_uint322uint16.md) instead.**

Converts the uint32_t type to the uint16_t type, supporting saturation/non-saturation modes.

For a detailed description of rounding modes and saturation/non-saturation modes, see [Rounding Modes](../reg_compute/reg_convert/rounding_mode.md).

Because the bit-width ratio between the source operand and destination operand types is 2:1, data of one VL size is divided into two parts when written. Depending on the API, data is written to odd-indexed positions or even positions.

## Prototype

```cpp
// Non-saturation mode, data write to even-indexed positions.
__simd_callee__ inline void asc_uint322uint16(vector_uint16_t& dst, vector_uint32_t src, vector_bool mask)
// Saturation mode, data write to even-indexed positions.
__simd_callee__ inline void asc_uint322uint16_sat(vector_uint16_t& dst, vector_uint32_t src, vector_bool mask)
// Non-saturation mode, data write to odd-indexed positions.
__simd_callee__ inline void asc_uint322uint16_v2(vector_uint16_t& dst, vector_uint32_t src, vector_bool mask)
// Saturation mode, data write to odd-indexed positions.
__simd_callee__ inline void asc_uint322uint16_sat_v2(vector_uint16_t& dst, vector_uint32_t src, vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination operand (vector data register). |
| src | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register), which indicates the elements involved in calculation. Elements at positions corresponding to 1 are involved in calculation, and those corresponding to 0 are not. Elements of src that are not selected by mask are set to zero in the output. |

For a detailed description of vector data registers and mask registers, see [reg Data Type Definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- mask controls whether the source operand is involved in calculation. Elements of the source operand that are not involved in calculation are set to zero at the corresponding positions in the output.
- When data is written to odd-indexed positions of the destination operand, the values at even-indexed positions are set to zero, and vice versa.
- When saturation mode or non-saturation mode is enabled, the ctrl register must be configured. For a detailed description of the ctrl register, see [asc_set_ctrl.md](../spr/asc_set_ctrl.md).

## Examples

```cpp
vector_uint32_t src;
vector_uint16_t dst;
vector_bool mask;
mask = asc_create_mask_b32(PAT_ALL);
asc_uint322uint16(dst, src, mask);
```
