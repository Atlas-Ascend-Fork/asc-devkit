# asc_ne

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T15:37:09.028Z pushedAt=2026-12-29T08:12:46.194Z nl=2 -->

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

The header file path is `"c_api/vector_compute/compute/vector_compare.h"`.

Determines element by element whether src0 != src1 holds. If it holds, the output result is 1; otherwise, it is 0. The comparison result of each element occupies 1 bit.
When the result is output to the register, call [asc_get_cmp_mask](asc_get_cmp_mask.md) after the computation is complete to obtain the comparison result.

## Prototype

- High-Dimensional Sharding Computation

    ```cpp
    // The result is output to the register.
    __aicore__ inline void asc_ne(__ubuf__ half* src0, __ubuf__ half* src1, uint8_t repeat, uint8_t dst_block_stride, uint8_t src0_block_stride, uint8_t src1_block_stride, uint8_t dst_repeat_stride, uint8_t src0_repeat_stride, uint8_t src1_repeat_stride)
    __aicore__ inline void asc_ne(__ubuf__ float* src0, __ubuf__ float* src1, uint8_t repeat, uint8_t dst_block_stride, uint8_t src0_block_stride, uint8_t src1_block_stride, uint8_t dst_repeat_stride, uint8_t src0_repeat_stride, uint8_t src1_repeat_stride)

    // The result is output to the destination address.
    __aicore__ inline void asc_ne(__ubuf__ uint8_t* dst, __ubuf__ half* src0, __ubuf__ half* src1, uint8_t repeat, uint8_t dst_block_stride, uint8_t src0_block_stride, uint8_t src1_block_stride, uint8_t dst_repeat_stride, uint8_t src0_repeat_stride, uint8_t src1_repeat_stride)
    __aicore__ inline void asc_ne(__ubuf__ uint8_t* dst, __ubuf__ float* src0, __ubuf__ float* src1, uint8_t repeat, uint8_t dst_block_stride, uint8_t src0_block_stride, uint8_t src1_block_stride, uint8_t dst_repeat_stride, uint8_t src0_repeat_stride, uint8_t src1_repeat_stride)
    ```

## Parameters

**Table 1** Parameter description

|Parameter|Input/Output|Description|
| ------------ | ------------ | ------------ |
|dst| Output |Starting address of the destination operand (vector).|
|src0| Input |Starting address of the source operand (vector).|
|src1| Input |Starting address of the source operand (vector).|
| repeat | Input | Number of iterations. |
| dst_block_stride | Input | Address stride between different DataBlocks within a single iteration of dst. |
| src0_block_stride | Input | Address stride between different DataBlocks within a single iteration of src0. |
| src1_block_stride | Input | Address stride between different DataBlocks within a single iteration of src1. |
| dst_repeat_stride | Input | Address stride of the same DataBlock between adjacent iterations of dst. |
| src0_repeat_stride | Input | Address stride of the same DataBlock between adjacent iterations of src0. |
| src1_repeat_stride | Input | Address stride of the same DataBlock between adjacent iterations of src1. |

## Return Value

None

## Pipeline Type

PIPE_V

## Constraints

- For operand address overlap constraints, see [General Address Overlap Constraints](../../general_description_and_constraints.md#general-address-overlap-constraints).
- The starting addresses of dst, src0, and src1 must be 32-byte aligned.
- dst is sorted into a binary result in little-endian order, corresponding to the comparison result of the data at the corresponding position in src.
- When the result is output to the destination address, the mask parameter takes no effect.
- When the register-based API is used, [asc_get_cmp_mask](asc_get_cmp_mask.md) is required to obtain the comparison result.
- When the result is output to the register, 256B of data is processed in a fixed manner, and the repeat field takes no effect.
- When the result is output to the register, if a bit of mask is 0 and the value of the corresponding bit of the output register does not change, the final result may contain residue from the previous computation. To initialize the register, call the [asc_set_cmp_mask](asc_set_cmp_mask.md) API.

## Examples

```cpp
// The input is fixed to 128 elements.
constexpr uint32_t total_length = 128;
__ubuf__ uint8_t dst[total_length / 8];
__ubuf__ half src0[total_length];
__ubuf__ half src1[total_length];
uint8_t repeat = 1;
uint8_t dst_block_stride = 1;
uint8_t src0_block_stride = 1;
uint8_t src1_block_stride = 1;
uint8_t dst_repeat_stride = 8;
uint8_t src0_repeat_stride = 8;
uint8_t src1_repeat_stride = 8;
…… // Data movement and synchronous operation.

// The result is stored in the register, and the comparison result is obtained through the register.
asc_ne(src0, src1, repeat, dst_block_stride, src0_block_stride, src1_block_stride, dst_repeat_stride, src0_repeat_stride, src1_repeat_stride);
…… // Synchronous operation.
asc_get_cmp_mask(dst); // Read the result.

// The result is output to the destination address.
asc_ne(dst, src0, src1, repeat, dst_block_stride, src0_block_stride, src1_block_stride, dst_repeat_stride, src0_repeat_stride, src1_repeat_stride);
```
