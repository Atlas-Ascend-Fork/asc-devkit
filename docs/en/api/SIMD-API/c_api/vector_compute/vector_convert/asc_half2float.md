# asc_half2float

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T15:37:41.044Z pushedAt=2026-12-29T08:12:46.193Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Not supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Supported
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

The header file path is `"c_api/vector_compute/compute/vector_convert.h"`.

Converts half type to float type without a rounding mode.

## Prototype

* Compute the first n data

  ```cpp
  //indicates, when precision loss occurs during conversion, the RINT rounding mode; indicates no rounding when no precision loss is involved
  __aicore__ inline void asc_half2float(__ubuf__ float* dst, __ubuf__ half* src, uint32_t count)
  ```

- High-Dimensional Sharding Computation

  ```cpp
  //indicates, when precision loss occurs during conversion, the RINT rounding mode; indicates no rounding when no precision loss is involved
  __aicore__ inline void asc_half2float(__ubuf__ float* dst, __ubuf__ half* src, uint8_t repeat, uint16_t dst_block_stride, uint16_t src_block_stride, uint16_t dst_repeat_stride, uint16_t src_repeat_stride)
  ```

## Parameters

**Table 1** Parameter description

| Parameter    | Input/Output | Description                |
| ------ | ----- | ----------------- |
| dst    | Output    | The start address of the destination operand (vector).            |
| src    | Input    | The start address of the source operand (vector).             |
| count  | Input    | The number of elements involved in continuous computation.      |
| repeat |Input    | Number of iterations. |
| dst_block_stride |Input    | Address stride between different DataBlocks within a single iteration of the destination operand. |
| src_block_stride |Input    | Address stride between different DataBlocks within a single iteration of the source operand. |
| dst_repeat_stride |Input    | Address stride of the same DataBlock between adjacent iterations of the destination operand. |
| src_repeat_stride |Input    | Address stride of the same DataBlock between adjacent iterations of the source operand. |

## Return Value

None

## Pipeline Type

PIPE_V

## Constraints

- For operand address overlap constraints, see [General Address Overlap Constraints](../../general_description_and_constraints.md#general-address-overlap-constraints).
- The start addresses of dst and src must be 32-byte aligned.

## Examples

```cpp
constexpr uint32_t total_length = 256;
__ubuf__ half src[total_length];
__ubuf__ float dst[total_length];
asc_half2float(dst, src, total_length);
```
