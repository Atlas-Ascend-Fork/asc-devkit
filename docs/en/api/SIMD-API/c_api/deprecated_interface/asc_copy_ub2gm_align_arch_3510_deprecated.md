# asc_copy_ub2gm_align (NPU Architecture Version 3510, Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:26:06.767Z pushedAt=2026-12-28T11:33:30.683Z nl=2 -->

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

**The high-dimensional sharding movement API is deprecated. Use the `asc_store_l2_cache_mode` enum value to configure the L2 Cache management policy. For the new API form, see [asc_copy_ub2gm_align high-dimensional sharding data movement API](../vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align_arch_3510.md#high-dimensional-sharding-data-movement).**

Provides the function of non-aligned data movement, moving data from the Unified Buffer (UB) to Global Memory (GM), and supports 8-bit/16-bit/32-bit data type movement.

This API uses the high-dimensional sharding movement method and does not support setting a fill value. If the length of the moved data is not 32-byte aligned, the hardware supplements dummy data when reading UB data, padding the moved data to 32-byte alignment. The supplemented dummy data will be discarded when writing to GM. The Normal mode or Compact mode can be selected by configuring the `src_stride` parameter:

- Compact mode: Set `src_stride` to `len_burst`. Multiple data blocks are tightly arranged in UB and are considered as a whole in 32-byte alignment processing. If the total length of all data blocks is not 32-byte aligned, dummy data is supplemented only at the end of the whole to 32-byte alignment, and the supplemented dummy data will be discarded when writing to GM.
- Normal mode: Set `src_stride` to a value not equal to `len_burst` and satisfying 32-byte alignment. Each data block performs 32-byte alignment processing separately.
  - If `len_burst` is 32-byte aligned, dummy data will not be read, and all data read from UB will be written to GM.
  - If `len_burst` is not 32-byte aligned, dummy data is supplemented to 32-byte alignment when reading UB data, and the supplemented dummy data will be discarded when writing to GM.

For example, when moving three data blocks of 48 bytes each:

- In Compact mode, set `src_stride` to 48. The starting offsets of each data block in UB in order are 0, 48, and 96, and 16 bytes of dummy data are supplemented only at the end of the 144 bytes of valid data.
- In Normal mode, set `src_stride` to 64. The starting offsets of each data block in UB in order are 0, 64, and 128, and 16 bytes of dummy data are supplemented for each data block separately.

In both modes, dummy data will not be written to GM. When only one data block is moved, or when `len_burst` is already 32-byte aligned, the movement results of the two modes are the same.

## Prototype

- High-dimensional sharding movement

    ```cpp
    __aicore__ inline void asc_copy_ub2gm_align(__gm__ int8_t* dst, __ubuf__ int8_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t l2_cache_mode, uint64_t dst_stride, uint32_t src_stride)
    __aicore__ inline void asc_copy_ub2gm_align(__gm__ uint8_t* dst, __ubuf__ uint8_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t l2_cache_mode, uint64_t dst_stride, uint32_t src_stride)
    __aicore__ inline void asc_copy_ub2gm_align(__gm__ hifloat8_t* dst, __ubuf__ hifloat8_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t l2_cache_mode, uint64_t dst_stride, uint32_t src_stride)
    __aicore__ inline void asc_copy_ub2gm_align(__gm__ fp8_e5m2_t* dst, __ubuf__ fp8_e5m2_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t l2_cache_mode, uint64_t dst_stride, uint32_t src_stride)
    __aicore__ inline void asc_copy_ub2gm_align(__gm__ fp8_e4m3fn_t* dst, __ubuf__ fp8_e4m3fn_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t l2_cache_mode, uint64_t dst_stride, uint32_t src_stride)
    __aicore__ inline void asc_copy_ub2gm_align(__gm__ int16_t* dst, __ubuf__ int16_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t l2_cache_mode, uint64_t dst_stride, uint32_t src_stride)
    __aicore__ inline void asc_copy_ub2gm_align(__gm__ uint16_t* dst, __ubuf__ uint16_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t l2_cache_mode, uint64_t dst_stride, uint32_t src_stride)
    __aicore__ inline void asc_copy_ub2gm_align(__gm__ half* dst, __ubuf__ half* src, uint16_t n_burst, uint32_t len_burst, uint8_t l2_cache_mode, uint64_t dst_stride, uint32_t src_stride)
    __aicore__ inline void asc_copy_ub2gm_align(__gm__ bfloat16_t* dst, __ubuf__ bfloat16_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t l2_cache_mode, uint64_t dst_stride, uint32_t src_stride)
    __aicore__ inline void asc_copy_ub2gm_align(__gm__ int32_t* dst, __ubuf__ int32_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t l2_cache_mode, uint64_t dst_stride, uint32_t src_stride)
    __aicore__ inline void asc_copy_ub2gm_align(__gm__ uint32_t* dst, __ubuf__ uint32_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t l2_cache_mode, uint64_t dst_stride, uint32_t src_stride)
    __aicore__ inline void asc_copy_ub2gm_align(__gm__ float* dst, __ubuf__ float* src, uint16_t n_burst, uint32_t len_burst, uint8_t l2_cache_mode, uint64_t dst_stride, uint32_t src_stride)
    ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :--- | :--- | :--- |
| dst | Output | Starting address of the destination GM. Requires 1-byte alignment. |
| src | Input | Starting address of the source UB. Requires 32-byte alignment. |
| n_burst | Input | Number of consecutive data blocks to be moved. Value range: [0, 4095]. |
| len_burst | Input | Length of each consecutive data block to be moved, in bytes. Value range: [0, 2097151]. |
| l2_cache_mode | Input | L2 Cache management policy configuration. The parameter type is `uint8_t`. It is recommended to use the [asc_store_l2_cache_mode](../defs/enum/asc_store_l2_cache_mode.md) enum value instead. |
| dst_stride | Input | Distance between adjacent consecutive data blocks of the destination operand (the interval between the head of the preceding data block and the head of the following data block), in bytes.<br>When only one data block is moved, that is, when `n_burst` is set to 1, this parameter can be set to 0. |
| src_stride | Input | Distance between adjacent consecutive data blocks of the source operand (the interval between the head of the preceding data block and the head of the following data block), in bytes, used to select the data movement mode.<br>&bull; Equal to `len_burst`: Compact mode, where source data blocks are tightly arranged in UB, and `src_stride` supports byte alignment.<br>&bull; Not equal to `len_burst`: Normal mode, where `src_stride` needs to satisfy the 32-byte alignment requirement. |

## Return Value

None

## Pipeline Type

PIPE_MTE3

## Constraints

- For the space size and alignment requirement of each storage unit, see [Storage Unit Description](../general_description_and_constraints.md#storage-unit-description).
- When either `n_burst` or `len_burst` is 0, this API is considered as NOP (no operation).
- If multiple `asc_copy_ub2gm_align` instructions need to be executed and the destination addresses of the `asc_copy_ub2gm_align` instructions overlap, synchronization instructions ([asc_sync_notify](../sync/intra_core_sync/asc_sync_notify.md) and [asc_sync_wait](../sync/intra_core_sync/asc_sync_wait.md)) need to be inserted to ensure the serialization of multiple `asc_copy_ub2gm_align` instructions and prevent abnormal data.
- When `src_stride` is not equal to `len_burst`, `src_stride` requires 32-byte alignment.
