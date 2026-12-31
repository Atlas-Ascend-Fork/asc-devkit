# asc_copy_ub2gm_align_sync (NPU Architecture Version 2201, Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:26:10.881Z pushedAt=2026-12-28T11:33:30.684Z nl=2 -->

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

The header file path is `"c_api/composite/vector_compute_composite.h"`.

**The `asc_copy_ub2gm_align_sync` API is deprecated. Use the [corresponding asynchronous API](../vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align_arch_2201.md) and the synchronization API [asc_sync](../sync/intra_core_sync/asc_sync.md) instead.**

Moves data from the Unified Buffer (UB) to Global Memory (GM), supporting 8-bit/16-bit/32-bit block copy operations.

This API supports the following two data movement methods, neither of which supports setting a fill value:

- Movement of the first n data items

    If the length of the data to be moved is not 32-byte aligned, dummy fake data is automatically supplemented when reading UB data during the move-out, padding the data to 32-byte alignment. The value of the fake data is the value of the first element of the data block. The supplementary dummy fake data is discarded when writing to GM.

- High-dimensional split movement

    High-dimensional split movement uses Normal mode. If the length of a single data block specified by `burst_len` is not 32-byte aligned, each data block specified by `burst_count` is supplemented with dummy fake data to 32-byte alignment when reading UB data. The value of the fake data is the value of the first element of the data block. The supplementary dummy fake data is discarded when writing to GM.

## Prototype

- Synchronization computation

    ```cpp
    __aicore__ inline void asc_copy_ub2gm_align_sync(__gm__ uint8_t* dst, __ubuf__ uint8_t* src, uint32_t size)
    __aicore__ inline void asc_copy_ub2gm_align_sync(__gm__ int8_t* dst, __ubuf__ int8_t* src, uint32_t size)
    __aicore__ inline void asc_copy_ub2gm_align_sync(__gm__ half* dst, __ubuf__ half* src, uint32_t size)
    __aicore__ inline void asc_copy_ub2gm_align_sync(__gm__ uint16_t* dst, __ubuf__ uint16_t* src, uint32_t size)
    __aicore__ inline void asc_copy_ub2gm_align_sync(__gm__ int16_t* dst, __ubuf__ int16_t* src, uint32_t size)
    __aicore__ inline void asc_copy_ub2gm_align_sync(__gm__ bfloat16_t* dst, __ubuf__ bfloat16_t* src, uint32_t size)
    __aicore__ inline void asc_copy_ub2gm_align_sync(__gm__ uint32_t* dst, __ubuf__ uint32_t* src, uint32_t size)
    __aicore__ inline void asc_copy_ub2gm_align_sync(__gm__ float* dst, __ubuf__ float* src, uint32_t size)
    __aicore__ inline void asc_copy_ub2gm_align_sync(__gm__ int32_t* dst, __ubuf__ int32_t* src, uint32_t size)
    __aicore__ inline void asc_copy_ub2gm_align_sync(__gm__ double* dst, __ubuf__ double* src, uint32_t size)
    __aicore__ inline void asc_copy_ub2gm_align_sync(__gm__ int64_t* dst, __ubuf__ int64_t* src, uint32_t size)
    __aicore__ inline void asc_copy_ub2gm_align_sync(__gm__ uint64_t* dst, __ubuf__ uint64_t* src, uint32_t size)
    ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :--- | :--- | :--- |
| dst | Output | Start address of the destination GM. 1-byte alignment is required. |
| src | Input | Start address of the source UB. 32-byte alignment is required. |
| size | Input | Size of the data to be moved, in bytes. Value range: [0, 2097151]. |

## Return Value

None

## Pipeline Type

PIPE_MTE3

## Constraints

- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../general_description_and_constraints.md#storage-unit-description).
- When either `burst_count` or `burst_len` is 0, this API is considered a NOP (no-op).
- When `size` is 0, this API is considered a NOP (no-op).
- If this instruction overlaps with other instructions in UB addresses, the synchronization instructions [asc_sync_notify](../sync/intra_core_sync/asc_sync_notify.md) and [asc_sync_wait](../sync/intra_core_sync/asc_sync_wait.md) must be inserted to serialize multiple instructions and prevent abnormal data.

## Examples

```cpp
// total_length indicates the total length of the data involved in the movement. dst is the externally input uint8_t GM memory.
constexpr uint64_t total_length = 128;
__ubuf__ uint8_t src[total_length];
asc_copy_ub2gm_align_sync(dst, src, total_length * sizeof(uint8_t));
```
