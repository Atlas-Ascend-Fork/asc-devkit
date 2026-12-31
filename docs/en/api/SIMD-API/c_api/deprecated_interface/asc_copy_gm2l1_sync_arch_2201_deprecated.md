# asc_copy_gm2l1_sync (NPU Architecture Version 2201, Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:09:50.146Z pushedAt=2026-12-28T11:33:30.658Z nl=2 -->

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

The header file path is `"c_api/composite/cube_datamove_composite.h"`.

**The `asc_copy_gm2l1_sync`, `asc_copy_gm2l1_pad1_sync`, `asc_copy_gm2l1_pad2_sync`, `asc_copy_gm2l1_pad3_sync`, `asc_copy_gm2l1_pad4_sync`, `asc_copy_gm2l1_pad5_sync`, `asc_copy_gm2l1_pad6_sync`, `asc_copy_gm2l1_pad7_sync`, and `asc_copy_gm2l1_pad8_sync` APIs are deprecated. Use the [corresponding non-synchronous API](../cube_datamove/cube_compute_load/asc_copy_gm2l1_arch_2201.md) and the synchronous API [asc_sync](../sync/intra_core_sync/asc_sync.md) instead.**

Moves cube data from Global Memory to the L1 Buffer and supports different pad modes.

## Prototype

- Normal movement mode (synchronous)

    ```cpp
    // No pad operation is performed.
    __aicore__ inline void asc_copy_gm2l1_sync(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // In units of 32B, a 31B pad is inserted for every 1B.
    __aicore__ inline void asc_copy_gm2l1_pad1_sync(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // In units of 32B, a 15B pad is inserted for every 1B.
    __aicore__ inline void asc_copy_gm2l1_pad2_sync(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // In units of 32B, a 14B pad is inserted for every 2B.
    __aicore__ inline void asc_copy_gm2l1_pad3_sync(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // In units of 32B, a 12B pad is inserted for every 4B.
    __aicore__ inline void asc_copy_gm2l1_pad4_sync(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // In units of 32B, an 8B pad is inserted for every 8B.
    __aicore__ inline void asc_copy_gm2l1_pad5_sync(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // For every 32B, the highest 28B is removed and the lowest 4B is stored contiguously.
    __aicore__ inline void asc_copy_gm2l1_pad6_sync(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // For every 32B, the highest 24B is removed and the lowest 8B is stored contiguously.
    __aicore__ inline void asc_copy_gm2l1_pad7_sync(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    // For every 32B, the highest 16B is removed and the lowest 16B is stored contiguously.
    __aicore__ inline void asc_copy_gm2l1_pad8_sync(__cbuf__ void* dst, __gm__ void* src, uint32_t size)
    ```

- 2D movement mode (synchronous)

    ```cpp
    // 2D movement of bfloat16_t type cube data (synchronous)
    __aicore__ inline void asc_copy_gm2l1_sync(__cbuf__ bfloat16_t* dst, __gm__ bfloat16_t* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    // 2D movement of half type cube data (synchronous)
    __aicore__ inline void asc_copy_gm2l1_sync(__cbuf__ half* dst, __gm__ half* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    // 2D movement of float type cube data (synchronous)
    __aicore__ inline void asc_copy_gm2l1_sync(__cbuf__ float* dst, __gm__ float* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    // 2D movement of int32_t type cube data (synchronous)
    __aicore__ inline void asc_copy_gm2l1_sync(__cbuf__ int32_t* dst, __gm__ int32_t* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    // 2D movement of int8_t type cube data (synchronous)
    __aicore__ inline void asc_copy_gm2l1_sync(__cbuf__ int8_t* dst, __gm__ int8_t* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    // 2D movement of uint32_t type cube data (synchronous)
    __aicore__ inline void asc_copy_gm2l1_sync(__cbuf__ uint32_t* dst, __gm__ uint32_t* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    // 2D movement of uint8_t type cube data (synchronous)
    __aicore__ inline void asc_copy_gm2l1_sync(__cbuf__ uint8_t* dst, __gm__ uint8_t* src, uint16_t base_idx, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap)
    ```

## Parameters

### Normal Movement Mode Parameters

**Table 1** Normal movement mode parameters

| Parameter | Input/Output | Description                                                              |
|:----------|:------|:----------------------------------------------------------------|
| dst       | Output    | Starting address of the destination operand (vector).                                                 |
| src       | Input    | Starting address of the source operand.                                                      |
| size      | Input    | Size of the moved data (in bytes).                                                     |
| dst_gap   | Input    | Gap between adjacent contiguous data blocks of the destination operand (the gap between the end of the preceding data block and the start of the following data block).<br>The unit is DataBlock (32 bytes). |

### 2D Movement Mode Parameters

**Table 2** 2D movement mode parameters

| Parameter | Input/Output | Description |
| :----- | :------- | :------- |
| dst | Output | Starting address of the destination operand (vector). |
| src | Input | Starting address of the source operand (vector). |
| base_idx | Input | Fractal cube ID, indicating the starting position of the movement as the ordinal number of the fractal in the source operand (0 indicates the first fractal cube in the source operand). Value range: [0, 65535]. The unit is 512B. The default value is 0. |
| repeat | Input | Iteration count. |
| src_stride | Input | Gap between the starting addresses of the preceding fractal and the following fractal of the source operand between adjacent iterations. The unit is 512B. Value range: [0, 65535]. The default value is 0. |
| dst_gap | Input | Gap between the end address of the preceding fractal and the starting address of the following fractal of the destination operand between adjacent iterations. The unit is 512B. Value range: [0, 65536]. The default value is 0. |

## Return Value

None

## Pipeline Type

PIPE_MTE2

## Constraints

- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../general_description_and_constraints.md#storage-unit-description).
- If multiple asc_copy_gm2l1 instructions need to be executed and their destination addresses overlap, a synchronous instruction must be inserted to serialize the multiple asc_copy_gm2l1 instructions and prevent abnormal data.

## Examples

```cpp
// Normal data movement mode
// total_length indicates the total length of the data involved in the movement.
constexpr uint64_t total_length = 128;
__cbuf__ half dst[total_length];
// Number of contiguously moved data blocks
constexpr uint16_t n_burst = 1;
// Length of the contiguously moved data block, which is 512 half elements here.
constexpr uint16_t len_burst = 512 * sizeof(half) / 32;
// The source operand is moved contiguously.
constexpr uint16_t src_gap = 0;
// The destination operand is arranged contiguously.
constexpr uint16_t dst_gap = 0;
// src indicates the starting address of the source operand.
asc_copy_gm2l1_sync((__cbuf__ void*)dst, (__gm__ void*)src, n_burst, len_burst, src_gap, dst_gap);

// 2D data movement mode
// The starting block of the movement is 1.
constexpr uint16_t base_idx = 1;
// The iteration count of the movement is 2.
constexpr uint8_t repeat = 2;
// The input movement stride is 0 bytes, and the output movement stride is 1024 bytes.
constexpr uint16_t src_stride = 0;
constexpr uint16_t dst_gap = 1;
// src indicates the input address of the source operand.
__cbuf__ half dst[256];
asc_copy_gm2l1_sync(dst, src, base_idx, repeat, src_stride, dst_gap);
```
