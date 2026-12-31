# asc_half2float (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:43:25.561Z pushedAt=2026-12-28T11:33:30.719Z nl=2 -->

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

**The prototype of this API, which controls the source operand read position via the API suffix (including only the three parameters: source operand, destination operand, and mask register), is deprecated. Use the explicit position parameter overload of [asc_half2float](../reg_compute/reg_convert/asc_half2float.md) instead.**

Converts each `half` type element in `src` that participates in calculation to the `float` type according to `mask`, and writes the result to `dst`. Because the type bit width ratio of the source operand to the destination operand is 1:2, data of one `VL` size must be divided into two parts when reading. The API suffix determines whether to read the position with an even index or the position with an odd index in `src`. The pseudocode is as follows:

```python
def asc_half2float(dst, src, mask):
    for i in range(64):
        if mask[2 * i]:
            dst[i] = float(src[2 * i])   # half -> float, read the even index.
        else:
            dst[i] = 0

def asc_half2float_v2(dst, src, mask):
    for i in range(64):
        if mask[2 * i + 1]:
            dst[i] = float(src[2 * i + 1])  # half -> float, read the odd index.
        else:
            dst[i] = 0
```

### Migration Description

**Table 1** Correspondence between old and new position parameters

| Old prototype position suffix | New prototype position parameter |
| --- | --- |
| No position suffix | `ASC_POSITION_EVEN` |
| `_v2` | `ASC_POSITION_ODD` |

During migration, remove the position suffix from the function name and pass the corresponding position constant as the fourth parameter. For the new prototype, see [asc_half2float](../reg_compute/reg_convert/asc_half2float.md).

## Prototype

```c
// Placeholder form.
__simd_callee__ inline void asc_half2float<position_mode>(vector_float& dst,
                                                          vector_half src,
                                                          vector_bool mask)
```

**The placeholder is described as follows:**

- `<position_mode>` indicates the position read from `src`. When it is empty, the result reads the even index position of `src`; when its value is `_v2`, the result reads the odd index position of `src`.

### Typical Function Prototype Example

```c
// Read the position with an even index in src.
__simd_callee__ inline void asc_half2float(vector_float& dst,
                                           vector_half src,
                                           vector_bool mask)
```

## Parameters

**Table 2** Parameters

| Parameter | Input/Output | Description |
| ------ | --------- | ---- |
| dst  | Output      | Destination operand (vector data register). |
| src  | Input      | Source operand (vector data register). |
| mask | Input      | Mask register, used to control whether each element participates in calculation. When the bit corresponding to an element in `mask` is 1, the element participates in calculation; when it is 0, the element does not participate in calculation. |

For details about vector data registers and mask registers, see [reg data type definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- The function prototype that outputs the result via a reference parameter returns directly when called on a non-AIV.
- This API must be called within a Vector Function (a function marked with `__simd_vf__`).
- `mask` must be assigned a value in advance via the mask setting API before being passed in. The content of an unassigned mask register is undefined, which may cause incorrect valid element positions.
- When the mask bit of `mask` is 0, the corresponding element in `dst` is set to 0.

## Examples

```cpp
vector_float dst;
vector_half src;
vector_bool mask;
mask = asc_create_mask_b16(PAT_ALL);
asc_half2float(dst, src, mask);     // Read the position with an even index in src.
asc_half2float_v2(dst, src, mask);  // Read the position with an odd index in src.
```
