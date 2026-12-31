# asc_mul_scalar_float2half_rn (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:07:33.029Z pushedAt=2026-12-28T11:33:30.762Z nl=2 -->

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

The header file path is `"c_api/reg_compute/compute/reg_fused.h"`.

**All four overloads of this API are deprecated. Use [asc_mul_scalar_float2half_rna](../reg_compute/reg_fused/asc_mul_scalar_float2half_rna.md) instead. A deprecation warning is generated starting from CANN 9.3.0, and the API is planned to be removed after 2027/11/02.**

The old API can still be compiled and used, and the parameters, return values, mask, and even/odd position semantics remain compatible. The `_rn` in the old name does not indicate the RINT mode; this API actually uses the ROUND mode, and the replacement API uses `_rna` to make this behavior explicit.

Multiplies the source operand `src` (float type) element-wise by the scalar `value` according to `mask`, and then converts the result to the half type using the ROUND rounding mode to obtain the computation result. The computation formula is as follows:

$$
dst_i = round\_to\_half(src_i \times value)
$$

Because the bit-width ratio of the source operand (float, 32 bits) to the destination operand (half, 16 bits) is 2:1, the converted data of one `vector_float` fills one `vector_half`. The `dst_pos` parameter specifies whether the result is written to the positions with even or odd indexes in `dst`, and the positions that are not written are set to 0.

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

```cpp
// Return the result via the function return value, and write data to the positions with even indexes.
__simd_callee__ inline vector_half asc_mul_scalar_float2half_rn(vector_float src,
                                                                float value,
                                                                vector_bool mask,
                                                                std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

// Return the result via the function return value, and write data to the positions with odd indexes.
__simd_callee__ inline vector_half asc_mul_scalar_float2half_rn(vector_float src,
                                                                float value,
                                                                vector_bool mask,
                                                                std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)

// Output the result via a reference parameter, and write data to the positions with even indexes.
__simd_callee__ inline void asc_mul_scalar_float2half_rn(vector_half& dst,
                                                         vector_float src,
                                                         float value,
                                                         vector_bool mask,
                                                         std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

// Output the result via a reference parameter, and write data to the positions with odd indexes.
__simd_callee__ inline void asc_mul_scalar_float2half_rn(vector_half& dst,
                                                         vector_float src,
                                                         float value,
                                                         vector_bool mask,
                                                         std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| -------- | --------- | -------------------------------------------------------------------------------------------------------------------------------------------------------- |
| dst | Output | Destination operand (vector data register, half type). |
| src | Input | Source operand (vector data register, float type). |
| value | Input | Source operand (scalar, float type). |
| mask | Input | Mask register that controls whether each element participates in the computation. When the bit corresponding to an element in `mask` is 1, the element participates in the computation; when it is 0, the element does not participate. |
| dst_pos | Input | Data write position mode, with the value `ASC_POSITION_EVEN` (even positions) or `ASC_POSITION_ODD` (odd positions). When even positions are selected, the odd positions are set to 0; when odd positions are selected, the even positions are set to 0. |

For details about the vector data register and the mask register, see [reg data type definition](../defs/type/data_type_definition.md).

## Return Value

- Output the result via a reference parameter: the computation result is written to `dst`.
- Return the result via the function return value: returns the computation result, of the type `vector_half`.

## Constraints

- For the general constraints on Reg vector computation C APIs, see [General Constraints](../reg_compute/overview.md#constraints).
- When the `mask` bit is 0, the corresponding element of the result is set to 0.
- When `dst_pos` is `ASC_POSITION_EVEN`, the result is written to the even index positions of `dst`, and the odd index positions are set to 0; when `dst_pos` is `ASC_POSITION_ODD`, the result is written to the odd index positions of `dst`, and the even index positions are set to 0.

## Examples

For the complete example after migration, see [asc_mul_scalar_float2half_rna](../reg_compute/reg_fused/asc_mul_scalar_float2half_rna.md). Replace the function name with `asc_mul_scalar_float2half_rna`; the parameters and call order remain unchanged.
