# asc_add

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:22:14.856Z pushedAt=2026-12-28T11:33:31.004Z nl=2 -->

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

The header file path is `"c_api/vector_compute/compute/vector_arith.h"`.

Performs vector addition. The calculation formula is as follows:

$$
dst_i = src0_i + src1_i
$$

## Prototype

- Computation of the first n data elements

```cpp
__aicore__ inline void asc_add(__ubuf__ int16_t* dst, __ubuf__ int16_t* src0, __ubuf__ int16_t* src1, uint32_t count)
__aicore__ inline void asc_add(__ubuf__ half* dst, __ubuf__ half* src0, __ubuf__ half* src1, uint32_t count)
__aicore__ inline void asc_add(__ubuf__ int32_t* dst, __ubuf__ int32_t* src0, __ubuf__ int32_t* src1, uint32_t count)
__aicore__ inline void asc_add(__ubuf__ float* dst, __ubuf__ float* src0, __ubuf__ float* src1, uint32_t count)
```

- High-Dimensional Sharding Computation

```cpp
__aicore__ inline void asc_add(__ubuf__ int16_t* dst, __ubuf__ int16_t* src0, __ubuf__ int16_t* src1, uint8_t repeat,
                               uint8_t dst_block_stride, uint8_t src0_block_stride, uint8_t src1_block_stride, uint8_t dst_repeat_stride,
                               uint8_t src0_repeat_stride, uint8_t src1_repeat_stride)
__aicore__ inline void asc_add(__ubuf__ half* dst, __ubuf__ half* src0, __ubuf__ half* src1, uint8_t repeat,
                               uint8_t dst_block_stride, uint8_t src0_block_stride, uint8_t src1_block_stride, uint8_t dst_repeat_stride,
                               uint8_t src0_repeat_stride, uint8_t src1_repeat_stride)
__aicore__ inline void asc_add(__ubuf__ int32_t* dst, __ubuf__ int32_t* src0, __ubuf__ int32_t* src1, uint8_t repeat,
                               uint8_t dst_block_stride, uint8_t src0_block_stride, uint8_t src1_block_stride, uint8_t dst_repeat_stride,
                               uint8_t src0_repeat_stride, uint8_t src1_repeat_stride)
__aicore__ inline void asc_add(__ubuf__ float* dst, __ubuf__ float* src0, __ubuf__ float* src1, uint8_t repeat,
                               uint8_t dst_block_stride, uint8_t src0_block_stride, uint8_t src1_block_stride, uint8_t dst_repeat_stride,
                               uint8_t src0_repeat_stride, uint8_t src1_repeat_stride)
```

## Parameters

**Table 1** Parameter description

| Parameter       | Input/Output | Description                |
| --------- | ----- | ----------------- |
| dst       | Output    | Destination operand.            |
| src0, src1 | Input    | Starting address of the source operand (vector).             |
| repeat     | Input    | Number of iterations.        |
| dst_block_stride |Input| Address stride between different DataBlocks within a single iteration of the destination operand. |
| src0_block_stride |Input| Address stride between different DataBlocks within a single iteration of source operand 0. |
| src1_block_stride |Input| Address stride between different DataBlocks within a single iteration of source operand 1. |
| dst_repeat_stride |Input| Address stride between the same DataBlock across adjacent iterations of the destination operand. |
| src0_repeat_stride |Input| Address stride between the same DataBlock across adjacent iterations of source operand 0. |
| src1_repeat_stride |Input| Address stride between the same DataBlock across adjacent iterations of source operand 1. |
| count     | Input    | Number of elements involved in the computation.        |

## Return Value

None

## Pipeline Type

PIPE_V

## Constraints

- For operand address overlap constraints, see [General Address Overlap Constraints](../../general_description_and_constraints.md#general-address-overlap-constraints).
- The starting addresses of dst, src0, and src1 must be 32-byte aligned.

## Examples

```cpp
//total_length refers to the data length involved in the computation
constexpr uint64_t total_length = 64;
__ubuf__ half src0[total_length];
__ubuf__ half src1[total_length];
__ubuf__ half dst[total_length];
asc_add(dst, src0, src1, total_length);
```
