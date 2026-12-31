# asc_copy_gm2ub_align (NPU Architecture Version 2201)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-09T04:15:38.671Z pushedAt=2026-12-28T11:35:01.215Z nl=2 -->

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

The header file path is: `"c_api/vector_datamove/vector_datamove.h"`.

Moves data from Global Memory (GM) to Unified Buffer (UB). It supports moving data whose length is not a multiple of 32 bytes and pads the data to 32-byte alignment during the movement. This API supports 8-bit/16-bit/32-bit data type movement. The data movement length must still meet the byte alignment requirement of the corresponding data type. For the alignment requirements of the source and destination start addresses, see [Parameters](#parameters).

This API supports the following two data movement modes:

- Movement of the first n data elements

    If the data movement length is not 32-byte aligned, the moved data is padded to 32-byte alignment. The following two padding modes are supported:

  - Manual padding: Call [asc_set_copy_pad_val](../asc_set_copy_pad_val.md) to configure the padding value before the movement.
  - Automatic padding: When `asc_set_copy_pad_val` is not called, dummy padding data is automatically padded by hardware. The value of the dummy padding data is the value of the first element of the data block.

- High-dimensional tiling data movement

    High-dimensional tiling data movement uses Normal mode. If the length of a single data block specified by `burst_len` is not 32-byte aligned, each data block specified by `burst_count` is padded to 32-byte alignment respectively. The following two padding modes are supported in non-32-byte-aligned scenarios:

  - Manual padding: Call `asc_set_copy_pad_val` to set the padding value before the movement.
  - Automatic padding: When `asc_set_copy_pad_val` is not called, dummy padding data is automatically padded by hardware. The value of the dummy padding data is the value of the first element of the data block.

    For configuration APIs related to loop movement mode, see [asc_set_gm2ub_loop_size](../asc_set_gm2ub_loop_size.md), [asc_set_gm2ub_loop1_stride](../asc_set_gm2ub_loop1_stride.md), and [asc_set_gm2ub_loop2_stride](../asc_set_gm2ub_loop2_stride.md). `asc_set_gm2ub_loop_size` is used to set the iteration counts of the two loop levels. `asc_set_gm2ub_loop1_stride` and `asc_set_gm2ub_loop2_stride` are used to set the start address offsets of the source operand and destination operand data blocks for two adjacent iterations in the inner loop `loop1` and the outer loop `loop2`, respectively. For the product support of the related APIs, see the respective API documents.

## Prototype

- Movement of the first n data elements

    ```cpp
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ int8_t* dst, __gm__ int8_t* src, uint32_t size)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ uint8_t* dst, __gm__ uint8_t* src, uint32_t size)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ int16_t* dst, __gm__ int16_t* src, uint32_t size)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ uint16_t* dst, __gm__ uint16_t* src, uint32_t size)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ half* dst, __gm__ half* src, uint32_t size)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ bfloat16_t* dst, __gm__ bfloat16_t* src, uint32_t size)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ int32_t* dst, __gm__ int32_t* src, uint32_t size)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ uint32_t* dst, __gm__ uint32_t* src, uint32_t size)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ float* dst, __gm__ float* src, uint32_t size)
    ```

- High-dimensional tiling data movement

    ```cpp
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ int8_t* dst, __gm__ int8_t* src, uint16_t burst_count, uint32_t burst_len, uint8_t left_padding_num, uint8_t right_padding_num, uint32_t src_gap, uint32_t dst_gap)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ uint8_t* dst, __gm__ uint8_t* src, uint16_t burst_count, uint32_t burst_len, uint8_t left_padding_num, uint8_t right_padding_num, uint32_t src_gap, uint32_t dst_gap)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ int16_t* dst, __gm__ int16_t* src, uint16_t burst_count, uint32_t burst_len, uint8_t left_padding_num, uint8_t right_padding_num, uint32_t src_gap, uint32_t dst_gap)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ uint16_t* dst, __gm__ uint16_t* src, uint16_t burst_count, uint32_t burst_len, uint8_t left_padding_num, uint8_t right_padding_num, uint32_t src_gap, uint32_t dst_gap)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ half* dst, __gm__ half* src, uint16_t burst_count, uint32_t burst_len, uint8_t left_padding_num, uint8_t right_padding_num, uint32_t src_gap, uint32_t dst_gap)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ bfloat16_t* dst, __gm__ bfloat16_t* src, uint16_t burst_count, uint32_t burst_len, uint8_t left_padding_num, uint8_t right_padding_num, uint32_t src_gap, uint32_t dst_gap)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ int32_t* dst, __gm__ int32_t* src, uint16_t burst_count, uint32_t burst_len, uint8_t left_padding_num, uint8_t right_padding_num, uint32_t src_gap, uint32_t dst_gap)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ uint32_t* dst, __gm__ uint32_t* src, uint16_t burst_count, uint32_t burst_len, uint8_t left_padding_num, uint8_t right_padding_num, uint32_t src_gap, uint32_t dst_gap)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ float* dst, __gm__ float* src, uint16_t burst_count, uint32_t burst_len, uint8_t left_padding_num, uint8_t right_padding_num, uint32_t src_gap, uint32_t dst_gap)
    ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :--- | :--- | :--- |
| dst | Output | Start address of the destination UB. 32-byte alignment is required. |
| src | Input | Start address of the source GM. 1-byte alignment is required. |
| size | Input | Size of the data to be moved, in bytes. Value range: [0, 2097151]. |
| burst_count | Input | Number of consecutive data blocks to be moved. Value range: [0, 4095]. |
| burst_len | Input | Length of each consecutive data block to be moved, in bytes. Value range: [0, 2097151]. |
| left_padding_num | Input | Number of elements to be padded on the left side of the consecutive data blocks. The padding data size corresponding to this parameter must not exceed 32 bytes. |
| right_padding_num | Input | Number of elements to be padded on the right side of the consecutive data blocks. The padding data size corresponding to this parameter must not exceed 32 bytes. |
| src_gap | Input | Distance between adjacent consecutive data blocks of the source operand (the gap between the end of the preceding data block and the start of the following data block), in bytes. |
| dst_gap | Input | Distance between adjacent consecutive data blocks of the destination operand (the gap between the end of the preceding data block and the start of the following data block), in DataBlock (32 bytes). |

## Return Value

None

## Pipeline Type

PIPE_MTE2

## Constraints

- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../../general_description_and_constraints.md#storage-unit-description).
- When either `burst_count` or `burst_len` is 0, this API is treated as a NOP (no-op).
- When `size` is 0, this API is treated as a NOP (no-op).
- If this instruction has data dependencies with other instructions, insert [synchronization instructions](../../sync/overview.md#synchronization-control-overview) to ensure that multiple instructions are serialized and prevent abnormal data.
- The padding data size corresponding to `left_padding_num` and `right_padding_num` must not exceed 32 bytes.

## Examples

```cpp
// total_length indicates the total length of the data involved in the movement. src is the externally input GM memory.
constexpr uint64_t total_length = 128;
__ubuf__ uint8_t dst[total_length];
asc_copy_gm2ub_align(dst, src, total_length * sizeof(uint8_t));
```
