# asc_half2hif8 (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:44:02.510Z pushedAt=2026-12-28T11:33:30.719Z nl=2 -->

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

**The prototype of this API that controls the write position of the destination operand through the API suffix (including only the source operand, destination operand, and mask register parameters) is deprecated. Use the explicit position parameter overload of [asc_half2hif8](../reg_compute/reg_convert/asc_half2hif8.md) instead.**

Converts each `half` element in `src` that participates in the computation to the `hifloat8_t` type according to `mask`, and writes the result to `dst`. Because the bit-width ratio of the source operand to the destination operand is 2:1, the data of one `VL` size must be divided into two parts when writing. Based on the API suffix, the result is written to the even-indexed positions or odd-indexed positions of `dst`. The pseudocode is as follows:

```python
def asc_half2hif8_rna(dst, src, mask):
    for i in range(128):
        if mask[i]:
            dst[2 * i] = hifloat8(src[i])   # half -> hifloat8, ROUND rounding, write to even index
        else:
            dst[2 * i] = 0
    for i in range(128):
        dst[2 * i + 1] = 0                  # Odd index set to zero

def asc_half2hif8_rna_v2(dst, src, mask):
    for i in range(128):
        dst[2 * i] = 0                      # Even index set to zero
        if mask[i]:
            dst[2 * i + 1] = hifloat8(src[i])  # half -> hifloat8, ROUND rounding, write to odd index
        else:
            dst[2 * i + 1] = 0
```

For a detailed description of the rounding mode and saturation/non-saturation mode, see [Rounding Mode](../reg_compute/reg_convert/rounding_mode.md).

### Migration

**Table 1** Correspondence between old and new position parameters

| Old Prototype Position Suffix | New Prototype Position Parameter |
| --- | --- |
| No position suffix | `ASC_POSITION_EVEN` |
| `_v2` | `ASC_POSITION_ODD` |

During migration, remove the position suffix from the function name and pass the corresponding position constant as the fourth parameter. For the new prototype, see [asc_half2hif8](../reg_compute/reg_convert/asc_half2hif8.md).

## Prototype

```c
// Placeholder form
__simd_callee__ inline void asc_half2hif8_<round_mode><sat_mode><position_mode>(vector_hifloat8_t& dst,
                                                                                vector_half src,
                                                                                vector_bool mask)
```

**The placeholders are described as follows:**

- `<round_mode>` indicates the supported rounding mode, which supports `rna` (`ROUND`) and `rh` (`HYBRID`).
- `<sat_mode>` indicates the saturation/non-saturation mode. When empty, it indicates the non-saturation mode; when the value is `_sat`, it indicates the saturation mode.
- `<position_mode>` indicates the position where `dst` is written. When empty, the result is written to the even-indexed positions of `dst`; when the value is `_v2`, the result is written to the odd-indexed positions of `dst`.

### Typical Function Prototype Example

```c
// ROUND rounding mode, non-saturation mode, write to the even-indexed positions of dst
__simd_callee__ inline void asc_half2hif8_rna(vector_hifloat8_t& dst,
                                              vector_half src,
                                              vector_bool mask)
```

## Parameters

**Table 2** Parameters

| Parameter | Input/Output | Description |
| ------ | --------- | ---- |
| dst  | Output      | Destination operand (vector data register). |
| src  | Input      | Source operand (vector data register). |
| mask | Input      | Mask register, used to control whether each element participates in the computation. When the bit corresponding to an element in `mask` is 1, the element participates in the computation; when it is 0, the element does not participate in the computation. |

For a detailed description of vector data registers and mask registers, see [reg Data Type Definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- The function prototype that outputs the result through a reference parameter returns directly when called on a non-AIV.
- This API must be called within a Vector Function (a function marked with `__simd_vf__`).
- `mask` must be assigned in advance through the mask setting API before being passed in. The content of an unassigned mask register is undefined, which may cause incorrect valid element positions.
- When data is written to the odd-indexed positions of the destination operand, the values at the even-indexed positions are set to zero, and vice versa.
- When using the saturation or non-saturation mode, the `ctrl` register must be configured. For details, see [asc_set_ctrl](../spr/asc_set_ctrl.md).
- When the `mask` bit is 0, the corresponding element in `dst` is set to 0.

## Examples

```cpp
vector_hifloat8_t dst;
vector_half src;
vector_bool mask;
mask = asc_create_mask_b16(PAT_ALL);
asc_half2hif8_rna(dst, src, mask);         // ROUND rounding mode, non-saturation mode, write to the even-indexed positions of dst
asc_half2hif8_rna_sat(dst, src, mask);     // ROUND rounding mode, saturation mode, write to the even-indexed positions of dst
asc_half2hif8_rna_v2(dst, src, mask);      // ROUND rounding mode, non-saturation mode, write to the odd-indexed positions of dst
asc_half2hif8_rna_sat_v2(dst, src, mask);  // ROUND rounding mode, saturation mode, write to the odd-indexed positions of dst
```
