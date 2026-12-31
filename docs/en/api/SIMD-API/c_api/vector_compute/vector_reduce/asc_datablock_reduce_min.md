# asc_datablock_reduce_min

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:38:29.636Z pushedAt=2026-12-28T11:33:31.058Z nl=2 -->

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

Performs the reduce-min operation within a data block.

## Prototype

- Continuous computation of the first n data elements

    ```cpp
    __aicore__ inline void asc_datablock_reduce_min(__ubuf__ half* dst, __ubuf__ half* src, uint32_t count)
    __aicore__ inline void asc_datablock_reduce_min(__ubuf__ float* dst, __ubuf__ float* src, uint32_t count)
    ```

- High-Dimensional Sharding Computation

    ```cpp
    __aicore__ inline void asc_datablock_reduce_min(__ubuf__ half* dst, __ubuf__ half* src, uint8_t repeat, uint16_t dst_repeat_stride, uint16_t src_block_stride, uint16_t src_repeat_stride)
    __aicore__ inline void asc_datablock_reduce_min(__ubuf__ float* dst, __ubuf__ float* src, uint8_t repeat, uint16_t dst_repeat_stride, uint16_t src_block_stride, uint16_t src_repeat_stride)
    ```

## Parameters

**Table 1** Parameter description

|Parameter|Input/Output|Description|
|------------|------------|-----------|
| dst     | Output     | The start address of the destination operand (vector). |
| src     | Input     | The start address of the source operand (vector). |
| count   | Input     | The count of elements that participate in continuous computation. |
| repeat | Input | Number of iterations.|
| dst_repeat_stride | Input | Address stride of the same DataBlock between adjacent iterations of the destination operand.<br>When the input type bit width is 16 bits, the unit is 16 bytes; when the input type bit width is 32 bits, the unit is 32 bytes.|
| src_block_stride | Input | Address stride between different DataBlocks within an iteration of the source operand.|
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
constexpr uint32_t src_length = 256;
constexpr uint32_t dst_length = 16;
__ubuf__ half src[src_length];
__ubuf__ half dst[dst_length];

// Use the high-dimensional sharding computation API, which requires setting the mask.
asc_set_mask_norm();
asc_set_vector_mask(0xffffffffffffffff, 0xffffffffffffffff);    // Set all elements within each iteration to participate in the computation.

// 256B per repeat, 2 repeats, no gap.
asc_datablock_reduce_min(dst, src, 2, 1, 1, 8);
```

Result example:

```text
Input data src: [1 2 3 ... 16 17 ... 32 ... 225... 256]
Output data dst: [1 17 ... 225]
```
