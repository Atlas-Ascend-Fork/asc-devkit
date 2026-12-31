# asc_pair_reduce_sum

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:39:50.439Z pushedAt=2026-12-28T11:33:31.064Z nl=2 -->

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

The header file path is `"c_api/vector_compute/compute/vector_reduce.h"`.

Performs a reduction operation on the input data to obtain the total sum. Adjacent two (odd-even) elements are summed. For example, for (a1, a2, a3, a4, a5, a6...), the sum of each pair of adjacent elements is (a1+a2, a3+a4, a5+a6...).

## Prototype

- Continuous computation of the first n data items

    ```cpp
    __aicore__ inline void asc_pair_reduce_sum(__ubuf__ half* dst, __ubuf__ half* src, uint32_t count)
    __aicore__ inline void asc_pair_reduce_sum(__ubuf__ float* dst, __ubuf__ float* src, uint32_t count)
    ```

- High-Dimensional Sharding Computation

    ```cpp
    __aicore__ inline void asc_pair_reduce_sum(__ubuf__ half* dst, __ubuf__ half* src, uint8_t repeat, uint16_t dst_repeat_stride, uint16_t src_block_stride, uint16_t src_repeat_stride)
    __aicore__ inline void asc_pair_reduce_sum(__ubuf__ float* dst, __ubuf__ float* src, uint8_t repeat, uint16_t dst_repeat_stride, uint16_t src_block_stride, uint16_t src_repeat_stride)
    ```

## Parameters

**Table 1** Parameter description

|Parameter|Input/Output|Description|
|------------|------------|-----------|
| dst     | Output     | Start address of the destination operand (vector). |
| src     | Input     | Start address of the source operand (vector). |
| count   | Input     | Number of elements that participate in continuous computation. |
| repeat | Input | Number of iterations.|
| dst_repeat_stride | Input | Address stride of the same DataBlock between adjacent iterations of the destination operand.<br>Measured in the length after one repeat reduction. After PairReduce completes, the length of one repeat is halved.|
| src_block_stride | Input | Address stride between different DataBlocks within a single iteration of the source operand.|
| src_repeat_stride | Input | Address stride of the same DataBlock between adjacent iterations of the source operand.|

## Return Value

None

## Pipeline Type

PIPE_V

## Constraints

- For operand address overlap constraints, see [General Address Overlap Constraints](../../general_description_and_constraints.md#general-address-overlap-constraints).
- The start addresses of dst and src must be 32-byte aligned.

## Examples

```cpp
// Compute the sum of adjacent elements of 256 half values, completed in 2 iterations, with 128 elements processed per iteration and 64 results output.
constexpr uint32_t src_length = 256;
constexpr uint32_t dst_length = 128;
__ubuf__ half src[src_length];
__ubuf__ half dst[dst_length];

// Set the mask when using the high-dimensional split computation API.
asc_set_mask_norm();
asc_set_vector_mask(0xffffffffffffffff, 0xffffffffffffffff);    // Set all elements within each iteration to participate in the computation.

// 256B per repeat, 2 repeats, no gap.
asc_pair_reduce_sum(dst, src, 2, 1, 1, 8);
```

Result example:

```text
Input data src: [1 2 3 ... 16 17 ... 32 ... 225... 256]
Output data dst: [3 7 ... 511]
```

## See Also

| API | Description |
| --- | --- |
| [asc_repeat_reduce_sum](asc_repeat_reduce_sum.md) | Use asc_repeat_reduce_sum when one sum value is required for each Repeat. asc_pair_reduce_sum outputs the sum of each pair of adjacent elements. |
| [asc_datablock_reduce_sum](asc_datablock_reduce_sum.md) | Use asc_datablock_reduce_sum when one sum value is required for each DataBlock. |
