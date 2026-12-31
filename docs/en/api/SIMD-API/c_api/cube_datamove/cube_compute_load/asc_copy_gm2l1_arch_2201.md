# asc_copy_gm2l1 (NPU Architecture Version 2201)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:01:18.947Z pushedAt=2026-12-28T11:33:30.547Z nl=2 -->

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

The header file path is `"c_api/cube_datamove/cube_datamove.h"`.

Moves cube data from Global Memory to the L1 Buffer and supports different pad modes.

For the data arrangement before the move, see [Key Fractal Format Details](../../cube_compute/cube_compute_fractal_intro/key_fractal_format_details.md). For address alignment and movement granularity requirements, see [Cube Compute Input Movement Constraints](cube_compute_input_move_constraint.md), and use them together with the parameters and constraints of this API.

## Prototype

- Normal movement mode

    ```cpp
    // No pad operation is performed.
    __aicore__ inline void asc_copy_gm2l1(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // In units of 32B, insert 31B of pad for every 1B.
    __aicore__ inline void asc_copy_gm2l1_pad1(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // In units of 32B, insert 15B of pad for every 1B.
    __aicore__ inline void asc_copy_gm2l1_pad2(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // In units of 32B, insert 14B of pad for every 2B.
    __aicore__ inline void asc_copy_gm2l1_pad3(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // In units of 32B, insert 12B of pad for every 4B.
    __aicore__ inline void asc_copy_gm2l1_pad4(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // In units of 32B, insert 8B of pad for every 8B.
    __aicore__ inline void asc_copy_gm2l1_pad5(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // For every 32B, delete the most significant 28B and store the least significant 4B contiguously.
    __aicore__ inline void asc_copy_gm2l1_pad6(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // For every 32B, delete the most significant 24B and store the least significant 8B contiguously.
    __aicore__ inline void asc_copy_gm2l1_pad7(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // For every 32B, delete the most significant 16B and store the least significant 16B contiguously.
    __aicore__ inline void asc_copy_gm2l1_pad8(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    ```

- Normal movement mode (high-dimensional split)

    ```cpp
    // No pad operation is performed.
    __aicore__ inline void asc_copy_gm2l1(__cbuf__ void* dst, __gm__ void* src, uint16_t n_burst,
                                      uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    // In units of 32B, insert 31B of pad for every 1B.
    __aicore__ inline void asc_copy_gm2l1_pad1(__cbuf__ void* dst, __gm__ void* src, uint16_t n_burst,
                                      uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    // In units of 32B, insert 15B of pad for every 1B.
    __aicore__ inline void asc_copy_gm2l1_pad2(__cbuf__ void* dst, __gm__ void* src, uint16_t n_burst,
                                      uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    // In units of 32B, insert 14B of pad for every 2B.
    __aicore__ inline void asc_copy_gm2l1_pad3(__cbuf__ void* dst, __gm__ void* src, uint16_t n_burst,
                                      uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    // In units of 32B, insert 12B of pad for every 4B.
    __aicore__ inline void asc_copy_gm2l1_pad4(__cbuf__ void* dst, __gm__ void* src, uint16_t n_burst,
                                      uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    // In units of 32B, insert 8B of pad for every 8B.
    __aicore__ inline void asc_copy_gm2l1_pad5(__cbuf__ void* dst, __gm__ void* src, uint16_t n_burst,
                                      uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    // For every 32B, delete the most significant 28B and store the least significant 4B contiguously.
    __aicore__ inline void asc_copy_gm2l1_pad6(__cbuf__ void* dst, __gm__ void* src, uint16_t n_burst,
                                      uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    // For every 32B, delete the most significant 24B and store the least significant 8B contiguously.
    __aicore__ inline void asc_copy_gm2l1_pad7(__cbuf__ void* dst, __gm__ void* src, uint16_t n_burst,
                                      uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    // For every 32B, delete the most significant 16B and store the least significant 16B contiguously.
    __aicore__ inline void asc_copy_gm2l1_pad8(__cbuf__ void* dst, __gm__ void* src, uint16_t n_burst,
                                      uint16_t len_burst, uint16_t src_gap, uint16_t dst_gap)
    ```

- 2D movement mode

    ```cpp
    // Move bfloat16_t type cube data in 2D.
    __aicore__ inline void asc_copy_gm2l1(__cbuf__ bfloat16_t* dst, __gm__ bfloat16_t* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    // Move half type cube data in 2D.
    __aicore__ inline void asc_copy_gm2l1(__cbuf__ half* dst, __gm__ half* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    // Move float type cube data in 2D.
    __aicore__ inline void asc_copy_gm2l1(__cbuf__ float* dst, __gm__ float* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    // Move int32_t type cube data in 2D.
    __aicore__ inline void asc_copy_gm2l1(__cbuf__ int32_t* dst, __gm__ int32_t* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    // Move int8_t type cube data in 2D.
    __aicore__ inline void asc_copy_gm2l1(__cbuf__ int8_t* dst, __gm__ int8_t* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    // Move uint32_t type cube data in 2D.
    __aicore__ inline void asc_copy_gm2l1(__cbuf__ uint32_t* dst, __gm__ uint32_t* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    // Move uint8_t type cube data in 2D.
    __aicore__ inline void asc_copy_gm2l1(__cbuf__ uint8_t* dst, __gm__ uint8_t* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    ```

## Parameters

### Normal Movement Mode Parameters

**Table 1** Normal movement mode parameters

| Parameter | Input/Output | Description |
|:----------|:------|:----------------------------------------------------------------|
| dst       | Output    | Start address of the destination operand (vector). |
| src       | Input    | Start address of the source operand. |
| size      | Input    | Size of the moved data (in bytes). |
| n_burst   | Input    | Number of contiguous data blocks to be moved. Value range: [1, 4095]. |
| len_burst | Input    | Length of each contiguous data block to be moved, in units of DataBlock (32 bytes). Value range: [1, 65535]. |
| src_gap   | Input    | Interval between adjacent contiguous data blocks of the source operand (the interval between the tail of the preceding data block and the head of the following data block).<br>In units of DataBlock (32 bytes). |
| dst_gap   | Input    | Interval between adjacent contiguous data blocks of the destination operand (the interval between the tail of the preceding data block and the head of the following data block).<br>In units of DataBlock (32 bytes). |

### 2D Movement Mode Parameters

**Table 2** 2D movement mode parameters

| Parameter | Input/Output | Description |
| :----- | :------- | :------- |
| dst | Output | Start address of the destination operand (vector). |
| src | Input | Start address of the source operand (vector). |
| base_idx | Input | Fractal cube ID, indicating the fractal position in the source operand where the movement starts (0 indicates the first fractal cube in the source operand). Value range: [0, 65535]. Unit: 512B. Defaults to 0. |
| repeat | Input | Iteration count. |
| src_stride | Input | Interval between the start addresses of the preceding and following fractals of the source operand across adjacent iterations, in units of 512B. Value range: [0, 65535]. Defaults to 0. |
| dst_gap | Input | Interval between the end address of the preceding fractal and the start address of the following fractal of the destination operand across adjacent iterations, in units of 512B. Value range: [0, 65536]. Defaults to 0. |

## Return Value

None

## Pipeline Type

PIPE_MTE2

## Constraints

- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../../general_description_and_constraints.md#storage-unit-description).
- If this instruction has data dependencies with other instructions, insert [synchronization instructions](../../sync/overview.md#synchronization-control-overview) to serialize multiple instructions and prevent abnormal data.

## Examples

```cpp
// Normal data movement mode
// total_length indicates the total length of the data involved in the movement.
constexpr uint64_t total_length = 128;
__cbuf__ half dst[total_length];
// Number of contiguous data blocks moved
constexpr uint16_t n_burst = 1;
// Length of the contiguous data block moved, which is 512 half elements here
constexpr uint16_t len_burst = 512 * sizeof(half) / 32;
// The source operand is moved contiguously
constexpr uint16_t src_gap = 0;
// The destination operand is arranged contiguously
constexpr uint16_t dst_gap = 0;
// src indicates the start address of the source operand
asc_copy_gm2l1((__cbuf__ void*)dst, (__gm__ void*)src, n_burst, len_burst, src_gap, dst_gap);

// 2D data movement mode
// The starting block of the movement is 1
constexpr uint16_t base_idx = 1;
// The iteration count of the movement is 2
constexpr uint8_t repeat = 2;
// The input movement stride is 0 bytes, and the output movement stride is 1024 bytes
constexpr uint16_t src_stride = 0;
constexpr uint16_t dst_gap = 1;
// src indicates the input address of the source operand.
__cbuf__ half dst[256];
asc_copy_gm2l1(dst, src, base_idx, repeat, src_stride, dst_gap);
```
