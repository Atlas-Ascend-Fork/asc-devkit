# asc_float2bfloat16 (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:35:45.513Z pushedAt=2026-12-28T11:33:30.702Z nl=2 -->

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

**The prototype of this API that controls the destination operand write position through the API suffix (including only the source operand, destination operand, and mask register parameters) is deprecated. Use the explicit position parameter overload of [asc_float2bfloat16](../reg_compute/reg_convert/asc_float2bfloat16.md) instead.**

Converts each `float` type data in `src` to `bfloat16_t` type according to `mask`, supports multiple rounding modes and saturation modes, and writes the result to `dst`.
Because the type bit width ratio of the source operand to the destination operand is 2:1, data of one `VL` size is divided into two parts when writing data. Depending on the API, data is written to the odd index position or the even index position. The pseudocode is as follows:

```python
def asc_float2bfloat16_rn(dst, src, mask):
    for i in range(64):
        if mask[i]:
            dst[2 * i] = bfloat16(src[i])   # float -> bfloat16, RINT rounding, write to even index
        else:
            dst[2 * i] = 0
    for i in range(64):
        dst[2 * i + 1] = 0                  # Set odd index to zero

def asc_float2bfloat16_rn_v2(dst, src, mask):
    for i in range(64):
        dst[2 * i] = 0                      # Set even index to zero
        if mask[i]:
            dst[2 * i + 1] = bfloat16(src[i])  # float -> bfloat16, RINT rounding, write to odd index
        else:
            dst[2 * i + 1] = 0
```

For a detailed description of the rounding mode, see [Rounding Mode](../reg_compute/reg_convert/rounding_mode.md).

### Migration

**Table 1** Correspondence between old and new position parameters

| Old prototype position suffix | New prototype position parameter |
| --- | --- |
| No position suffix | `ASC_POSITION_EVEN` |
| `_v2` | `ASC_POSITION_ODD` |

During migration, remove the position suffix from the function name and pass the corresponding position constant as the fourth parameter. For the new prototype, see [asc_float2bfloat16](../reg_compute/reg_convert/asc_float2bfloat16.md).

## Prototype

```c
// Placeholder form
__simd_callee__ inline void asc_float2bfloat16_<round_mode><sat_mode><position_mode>(vector_bfloat16_t& dst,
                                                                                     vector_float src,
                                                                                     vector_bool mask)
```

**The placeholders are described as follows:**

- `<round_mode>` indicates the supported rounding modes, including `rd` (`FLOOR`), `rn` (`RINT`), `rna` (`ROUND`), `ru` (`CEIL`), and `rz` (`TRUNC`).
- `<sat_mode>` indicates the saturation/non-saturation mode. When empty, it indicates the non-saturation mode; when the value is `_sat`, it indicates the saturation mode.
- `<position_mode>` indicates the write position of `dst`. When empty, the result is written to the even index position of `dst`; when the value is `_v2`, the result is written to the odd index position of `dst`.

### Typical Function Prototype Example

```c
// RINT rounding mode, non-saturation mode, data write index is the even position
__simd_callee__ inline void asc_float2bfloat16_rn(vector_bfloat16_t& dst,
                                                  vector_float src,
                                                  vector_bool mask)
```

## Parameters

**Table 2** Parameters

| Parameter | Input/Output | Description                                                                                                               |
| ------ | --------- | ------------------------------------------------------------------------------------------------------------------ |
| dst  | Output      | Destination operand (vector data register).                                                                                     |
| src  | Input      | Source operand (vector data register).                                                                                       |
| mask | Input      | Mask register, used to control whether each element participates in the computation. When the bit corresponding to an element in `mask` is 1, the element participates in the computation; when it is 0, the element does not participate. |

For a detailed description of the vector data register and mask register, see [reg Data Type Definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- The data types of `src` and `dst` must match the function prototype.
- When the `mask` bit is 0, the corresponding element of `dst` is set to 0.
- When the result is written to the odd index position of `dst`, the even index position is set to 0; when the result is written to the even index position, the odd index position is set to 0.
- When the saturation or non-saturation mode is used, the `ctrl` register must be configured. For details, see [asc_set_ctrl](../spr/asc_set_ctrl.md).

## Examples

```cpp
vector_bfloat16_t dst;
vector_float src;
vector_bool mask;
mask = asc_create_mask_b32(PAT_ALL);
asc_float2bfloat16_rd(dst, src, mask);    // FLOOR rounding mode, unsaturated mode, convert src to vector_bfloat16_t type and write to the even index position of dst
asc_float2bfloat16_rd_sat(dst, src, mask);    // FLOOR rounding mode, saturation mode, convert src to vector_bfloat16_t type and write to the even index position of dst
asc_float2bfloat16_rd_v2(dst, src, mask);    // FLOOR rounding mode, unsaturated mode, convert src to vector_bfloat16_t type and write to the odd index position of dst
asc_float2bfloat16_rd_sat_v2(dst, src, mask);    // FLOOR rounding mode, saturation mode, convert src to vector_bfloat16_t type and write to the odd index position of dst
```
