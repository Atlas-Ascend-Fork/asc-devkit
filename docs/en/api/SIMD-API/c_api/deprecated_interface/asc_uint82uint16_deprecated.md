# asc_uint82uint16 (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:25:36.571Z pushedAt=2026-12-28T11:33:30.801Z nl=2 -->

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

**The prototype of this API, which controls the source operand read position through the API suffix (including only the three parameters: source operand, destination operand, and mask register), is deprecated. Use the explicit positional parameter overload of [asc_uint82uint16](../reg_compute/reg_convert/asc_uint82uint16.md) instead.**

Converts each `uint8_t` element in the source operand `src` to the `uint16_t` type according to `mask`, and writes the result to `dst`. Because the bit width ratio between the source operand and the destination operand is 1:2, the data of one `VL` size must be divided into two parts when reading. The positional parameter selects the positions with odd or even input data indices. The reference pseudocode is as follows:

```python
# The position check is used only to illustrate the API semantics. The actual positional parameter is a compile-time constant.
# VL indicates the bit width of the vector data register, with a value of 256 bytes.
def asc_uint82uint16(dst, src, mask, src_pos):
    offset = 0 if src_pos == ASC_POSITION_EVEN else 1
    for i in range(VL // 2):
        src_index = 2 * i + offset
        dst[i] = uint16(src[src_index]) if mask[src_index] else 0
```

### Migration

**Table 1** Correspondence between old and new positional parameters

| Old prototype position suffix | New prototype positional parameter |
| --- | --- |
| No position suffix | `ASC_POSITION_EVEN` |
| `_v2` | `ASC_POSITION_ODD` |

All old three-parameter overloads have been deprecated since CANN 9.2.0. During migration, remove the position suffix from the function name and pass the corresponding position constant as the fourth parameter according to the table above, directly using the [explicit positional parameter overload](../reg_compute/reg_convert/asc_uint82uint16.md#prototype).

## Prototype

```c
__simd_callee__ inline void asc_uint82uint16(vector_uint16_t& dst,
                                             vector_uint8_t src,
                                             vector_bool mask)

__simd_callee__ inline void asc_uint82uint16_v2(vector_uint16_t& dst,
                                                vector_uint8_t src,
                                                vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description                                                                                                               |
| ------ | --------- | ------------------------------------------------------------------------------------------------------------------ |
| dst  | Output      | Destination operand (vector data register).                                                                                     |
| src  | Input      | Source operand (vector data register).                                                                                       |
| mask | Input      | Mask register, which controls whether each element participates in the computation. When the bit corresponding to an element in `mask` is 1, the element participates in the computation; when it is 0, the element does not participate. |

For details about the vector data register and the mask register, see [reg data type definition](../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- The data types of `src` and `dst` must match the function prototype.
- When the `mask` bit is 0, the corresponding element in `dst` is set to 0.

## Examples

```c
vector_uint8_t src;
vector_uint16_t dst;
vector_bool mask = asc_create_mask_b8(PAT_ALL);
asc_loadalign(src, src_addr); // src_addr is the address of the external input Unified Buffer (UB) memory space.
asc_uint82uint16(dst, src, mask);
```
