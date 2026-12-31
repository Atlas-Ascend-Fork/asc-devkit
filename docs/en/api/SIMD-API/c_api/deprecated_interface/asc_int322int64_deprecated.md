# asc_int322int64 (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:54:13.052Z pushedAt=2026-12-28T11:33:30.734Z nl=2 -->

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

**The prototype of this API that controls the source operand read position through the API suffix (including only the three parameters: source operand, destination operand, and mask register) is deprecated. Use the explicit position parameter overload of [asc_int322int64](../reg_compute/reg_convert/asc_int322int64.md) instead.**

Converts each `int32_t` element in `src` to `int64_t` based on `mask`, and writes the result to `dst`. Because the type bit width ratio of the source operand to the destination operand is 1:2, the data of one `VL` size is divided into two parts when reading data. Depending on the API, the input data at odd index positions or even index positions is selected. The pseudocode is as follows:

```python
def asc_int322int64(dst, src, mask):
    for i in range(32):
        if mask[2 * i]:                  # Even index positions participate in calculation.
            dst[i] = int64(src[2 * i])   # int32 -> int64 widening conversion.
        else:
            dst[i] = 0                   # Not selected by mask, set to zero.

def asc_int322int64_v2(dst, src, mask):
    for i in range(32):
        if mask[2 * i + 1]:              # Odd index positions participate in calculation.
            dst[i] = int64(src[2 * i + 1])
        else:
            dst[i] = 0
```

### Migration Description

**Table 1** Correspondence between old and new position parameters

| Old prototype position suffix | New prototype position parameter |
| --- | --- |
| No position suffix | `ASC_POSITION_EVEN` |
| `_v2` | `ASC_POSITION_ODD` |

During migration, remove the position suffix from the function name and pass the corresponding position constant as the fourth parameter. For the new prototype, see [asc_int322int64](../reg_compute/reg_convert/asc_int322int64.md).

## Prototype

```c
// Placeholder form
__simd_callee__ inline void asc_int322int64<position_mode>(vector_int64_t& dst,
                                                           vector_int32_t src,
                                                           vector_bool mask)
```

**The placeholders are described as follows:**

- `<position_mode>` indicates the position from which `src` is read. When empty, the elements at even index positions of `src` are read; when set to `_v2`, the elements at odd index positions of `src` are read.

### Typical Function Prototype Example

```c
// Data read index is at even positions.
__simd_callee__ inline void asc_int322int64(vector_int64_t& dst,
                                            vector_int32_t src,
                                            vector_bool mask)
```

## Parameters

**Table 2** Parameters

| Parameter | Input/Output | Description                                                                                                               |
| ------ | --------- | ------------------------------------------------------------------------------------------------------------------ |
| dst  | Output      | Destination operand (vector data register).                                                                                     |
| src  | Input      | Source operand (vector data register).                                                                                       |
| mask | Input      | Mask register, used to control whether each element participates in calculation. When the bit in `mask` corresponding to an element is 1, the element participates in calculation; when it is 0, the element does not participate in calculation. |

For details about vector data registers and mask registers, see [reg data type definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- The data types of `src` and `dst` must match the function prototype.
- When the mask bit of `mask` is 0, the corresponding element of `dst` is set to 0.

## Examples

```cpp
__simd_vf__ inline void int322int64_vf(__ubuf__ int32_t* src_addr, __ubuf__ int64_t* dst_addr, uint32_t count, uint16_t one_repeat_size, uint16_t one_block_size, uint16_t repeat_time)
{
    vector_int32_t src;
    vector_int64_t dst;
    vector_bool mask;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        mask = asc_update_mask_b32(count);
        asc_loadalign_postupdate(src, src_addr, one_repeat_size);
        asc_int322int64(dst, src, mask);
        asc_storealign_pack_postupdate(dst_addr, dst, one_block_size, mask);
    }
}
```
