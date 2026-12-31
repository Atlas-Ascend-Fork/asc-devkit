# asc_bfloat162int32 (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:04:02.279Z pushedAt=2026-12-28T11:33:30.646Z nl=2 -->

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

**The prototype of this API that controls the source operand read position via the API suffix (including only the three parameters: source operand, destination operand, and mask register) is deprecated. Use the explicit position parameter overload of [asc_bfloat162int32](../reg_compute/reg_convert/asc_bfloat162int32.md) instead.**

Converts each `bfloat16_t` element in `src` that participates in calculation to the `int32_t` type based on `mask`, and writes the result to `dst`. Because the type bit-width ratio between the source operand and the destination operand is 1:2, when reading data, a `VL`-sized data must be divided into two parts, and the API suffix determines whether to read the even-indexed position or the odd-indexed position of `src`. The pseudocode is as follows:

```python
def asc_bfloat162int32_rn(dst, src, mask):
    for i in range(64):
        if mask[i]:
            dst[i] = int32(src[2 * i])   # bfloat16 -> int32, RINT rounding, read even index.
        else:
            dst[i] = 0

def asc_bfloat162int32_rn_v2(dst, src, mask):
    for i in range(64):
        if mask[i]:
            dst[i] = int32(src[2 * i + 1])  # bfloat16 -> int32, RINT rounding, read odd index.
        else:
            dst[i] = 0
```

For a detailed description of the rounding mode and the saturation/non-saturation mode, see [Rounding Mode](../reg_compute/reg_convert/rounding_mode.md).

### Migration

**Table 1** Correspondence between old and new position parameters

| Old prototype position suffix | New prototype position parameter |
| --- | --- |
| No position suffix | `ASC_POSITION_EVEN` |
| `_v2` | `ASC_POSITION_ODD` |

During migration, remove the position suffix from the function name and pass in the corresponding position constant as the fourth parameter. For the new prototype, see [asc_bfloat162int32](../reg_compute/reg_convert/asc_bfloat162int32.md).

## Prototype

```c
// Placeholder form.
__simd_callee__ inline void asc_bfloat162int32_<round_mode><sat_mode><position_mode>(vector_int32_t& dst,
                                                                                     vector_bfloat16_t src,
                                                                                     vector_bool mask)
```

**The placeholders are described as follows:**

- `<round_mode>` indicates the supported rounding mode, supporting `rd` (`FLOOR`), `rn` (`RINT`), `rna` (`ROUND`), `ru` (`CEIL`), and `rz` (`TRUNC`).
- `<sat_mode>` indicates the saturation/non-saturation mode. When empty, it indicates the non-saturation mode; when the value is `_sat`, it indicates the saturation mode.
- `<position_mode>` indicates the read position of `src`. When empty, the result reads the even-indexed position of `src`; when the value is `_v2`, the result reads the odd-indexed position of `src`.

### Typical Function Prototype Example

```c
// RINT rounding mode, non-saturation mode, read the even-indexed position of src.
__simd_callee__ inline void asc_bfloat162int32_rn(vector_int32_t& dst,
                                                  vector_bfloat16_t src,
                                                  vector_bool mask)
```

## Parameters

**Table 2** Parameters

| Parameter | Input/Output | Description |
| ------ | --------- | ---- |
| dst  | Output      | Destination operand (vector data register). |
| src  | Input      | Source operand (vector data register). |
| mask | Input      | Mask register, used to control whether each element participates in calculation. When the bit corresponding to an element in `mask` is 1, the element participates in calculation; when it is 0, the element does not participate in calculation. |

For a detailed description of the vector data register and the mask register, see [reg Data Type Definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- The function prototype that outputs the result via a reference parameter returns directly when called on a non-AIV.
- This API must be called within a Vector Function (a function marked with `__simd_vf__`).
- `mask` must be assigned in advance via the mask setting API before being passed in. The content of an unassigned mask register is undefined, which may cause errors in the positions of valid elements.
- When using the saturation or non-saturation mode, the `ctrl` register must be configured. For a detailed description, see [asc_set_ctrl](../spr/asc_set_ctrl.md).
- When the `mask` bit is 0, the corresponding element of `dst` is set to 0.

## Examples

```cpp
vector_int32_t dst;
vector_bfloat16_t src;
vector_bool mask;
mask = asc_create_mask_b16(PAT_ALL);
asc_bfloat162int32_rd(dst, src, mask);         // FLOOR rounding mode, non-saturation mode, read the even-indexed position of src.
asc_bfloat162int32_rd_sat(dst, src, mask);     // FLOOR rounding mode, saturation mode, read the even-indexed position of src.
asc_bfloat162int32_rd_v2(dst, src, mask);      // FLOOR rounding mode, non-saturation mode, read the odd-indexed position of src.
asc_bfloat162int32_rd_sat_v2(dst, src, mask);  // FLOOR rounding mode, saturation mode, read the odd-indexed position of src.
```
