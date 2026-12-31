# asc_copy_gm2ub_align (NPU Architecture Version 3510, Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:11:33.550Z pushedAt=2026-12-28T11:33:30.661Z nl=2 -->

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

**The high-dimensional split movement API is deprecated. Use the `asc_load_l2_cache_mode` enum value for L2 Cache management policy configuration. For the new API form, see [asc_copy_gm2ub_align high-dimensional split data movement API](../vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md#high-dimensional-sharding-data-movement).**

Provides the function of non-aligned data movement, moving data from Global Memory (GM) to Unified Buffer (UB), and supports 8-bit/16-bit/32-bit data type movement.

This API uses the high-dimensional split movement method. If the length of the data to be moved is not 32-byte aligned, the data is padded to 32-byte alignment. The `dst_stride` parameter can be configured to select Normal mode or Compact mode. The following two padding methods are supported in non-32-byte alignment scenarios:

- Manual padding: Call `asc_set_copy_pad_val` before movement to set the padding value, and set `enable_constant_pad` to `true`.
- Automatic padding: Set `enable_constant_pad` to `false`, and the hardware automatically fills dummy data, whose value is the value of the first element of the data block.

The movement modes are described as follows:

- Compact mode: Set `dst_stride` to `len_burst`, and set `left_padding_num` and `right_padding_num` to 0. Multiple data blocks are tightly permuted in UB and are considered as a whole in 32-byte padding processing. If the total length of all data blocks is not 32-byte aligned, padding is performed only at the end of the whole through the above manual or automatic padding method to 32-byte alignment.
- Normal mode: Set `dst_stride` to a value that is not equal to `len_burst` and satisfies the 32-byte alignment requirement. The starting address interval between adjacent destination data blocks is specified by `dst_stride`. Intervals can be reserved between data blocks without tight permutation.
  - When both `left_padding_num` and `right_padding_num` are 0, each data block is padded separately to 32-byte alignment using the manual or automatic padding method described above.
  - When `left_padding_num` or `right_padding_num` is not 0, `enable_constant_pad` does not take effect, and `asc_set_copy_pad_val` must be called before movement to configure the padding value. If the total byte count of the data block length and the left and right padding is not 32-byte aligned, the hardware continues padding dummy data on the right side to 32-byte alignment, and the value of the dummy data is the value configured by `asc_set_copy_pad_val`.

For example, when moving 3 data blocks of 48 bytes each without left and right padding:

- In Compact mode, set `dst_stride` to 48. The starting offsets of each data block in UB are 0, 48, and 96, respectively. Only 16 bytes are padded at the end of the 144 bytes of valid data.
- In Normal mode, set `dst_stride` to 64. The starting offsets of each data block in UB are 0, 64, and 128, respectively. Each data block is padded separately by 16 bytes.

When only one data block is moved, or when `len_burst` is already 32-byte aligned and there is no left and right padding, the movement results of the two modes are the same.

## Prototype

- High-dimensional split movement

    ```cpp
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ int8_t* dst, __gm__ int8_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t left_padding_num, uint8_t right_padding_num, bool enable_constant_pad, uint8_t l2_cache_mode, uint64_t src_stride, uint32_t dst_stride)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ uint8_t* dst, __gm__ uint8_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t left_padding_num, uint8_t right_padding_num, bool enable_constant_pad, uint8_t l2_cache_mode, uint64_t src_stride, uint32_t dst_stride)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ hifloat8_t* dst, __gm__ hifloat8_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t left_padding_num, uint8_t right_padding_num, bool enable_constant_pad, uint8_t l2_cache_mode, uint64_t src_stride, uint32_t dst_stride)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ fp8_e5m2_t* dst, __gm__ fp8_e5m2_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t left_padding_num, uint8_t right_padding_num, bool enable_constant_pad, uint8_t l2_cache_mode, uint64_t src_stride, uint32_t dst_stride)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ fp8_e4m3fn_t* dst, __gm__ fp8_e4m3fn_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t left_padding_num, uint8_t right_padding_num, bool enable_constant_pad, uint8_t l2_cache_mode, uint64_t src_stride, uint32_t dst_stride)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ int16_t* dst, __gm__ int16_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t left_padding_num, uint8_t right_padding_num, bool enable_constant_pad, uint8_t l2_cache_mode, uint64_t src_stride, uint32_t dst_stride)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ uint16_t* dst, __gm__ uint16_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t left_padding_num, uint8_t right_padding_num, bool enable_constant_pad, uint8_t l2_cache_mode, uint64_t src_stride, uint32_t dst_stride)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ half* dst, __gm__ half* src, uint16_t n_burst, uint32_t len_burst, uint8_t left_padding_num, uint8_t right_padding_num, bool enable_constant_pad, uint8_t l2_cache_mode, uint64_t src_stride, uint32_t dst_stride)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ bfloat16_t* dst, __gm__ bfloat16_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t left_padding_num, uint8_t right_padding_num, bool enable_constant_pad, uint8_t l2_cache_mode, uint64_t src_stride, uint32_t dst_stride)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ int32_t* dst, __gm__ int32_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t left_padding_num, uint8_t right_padding_num, bool enable_constant_pad, uint8_t l2_cache_mode, uint64_t src_stride, uint32_t dst_stride)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ uint32_t* dst, __gm__ uint32_t* src, uint16_t n_burst, uint32_t len_burst, uint8_t left_padding_num, uint8_t right_padding_num, bool enable_constant_pad, uint8_t l2_cache_mode, uint64_t src_stride, uint32_t dst_stride)
    __aicore__ inline void asc_copy_gm2ub_align(__ubuf__ float* dst, __gm__ float* src, uint16_t n_burst, uint32_t len_burst, uint8_t left_padding_num, uint8_t right_padding_num, bool enable_constant_pad, uint8_t l2_cache_mode, uint64_t src_stride, uint32_t dst_stride)
    ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :--- | :--- | :--- |
| dst | Output | Starting address of the destination UB. 32-byte alignment is required. |
| src | Input | Starting address of the source GM. 1-byte alignment is required. |
| n_burst | Input | Number of consecutive data blocks to be moved. Value range: [0, 4095]. |
| len_burst | Input | Length of each consecutive data block to be moved, in bytes. Value range: [0, 2097151]. |
| left_padding_num | Input | Number of elements to be padded on the left side of the consecutive data blocks. The corresponding padding data size of this parameter cannot exceed 32 bytes. In Compact mode, it must be set to 0. |
| right_padding_num | Input | Number of elements to be padded on the right side of the consecutive data blocks. The corresponding padding data size of this parameter cannot exceed 32 bytes. In Compact mode, it must be set to 0. |
| enable_constant_pad | Input | When both `left_padding_num` and `right_padding_num` are 0, configures the padding method for non-alignment scenarios. Value description:  <br>&bull; `true`: Manual padding. The padding value is the value set by the `asc_set_copy_pad_val` API. <br>&bull; `false`: Automatic padding. The hardware pads dummy data, and the value of the dummy data is the value of the first element of the data block.<br>When `left_padding_num` or `right_padding_num` is not 0, this parameter does not take effect. |
| l2_cache_mode | Input | L2 Cache management policy configuration. The type of this parameter is `uint8_t`. It is recommended to use the enum value of the [asc_load_l2_cache_mode](../defs/enum/asc_load_l2_cache_mode.md) type instead. |
| src_stride | Input | Distance between adjacent consecutive data blocks of the source operand (the interval between the head of the preceding data block and the head of the following data block), in bytes.<br>When only one data block is moved, that is, when `n_burst` is set to 1, this parameter can be set to 0. |
| dst_stride | Input | Distance between adjacent consecutive data blocks of the destination operand (the interval between the head of the preceding data block and the head of the following data block), in bytes. It is used to select the data movement mode.<br>&bull; Equal to `len_burst`: Compact mode. The destination data blocks are tightly permuted in UB, and `dst_stride` supports byte alignment.<br>&bull; Not equal to `len_burst`: Normal mode. `dst_stride` must satisfy the 32-byte alignment requirement.<br>When only one data block is moved, that is, when `n_burst` is set to 1, this parameter can be set to 0. |

## Return Value

None

## Pipeline Type

PIPE_MTE2

## Constraints

- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../general_description_and_constraints.md#storage-unit-description).
- When either `n_burst` or `len_burst` is 0, this API is considered as a NOP (no operation).
- If multiple `asc_copy_gm2ub_align` instructions need to be executed and the destination addresses of the `asc_copy_gm2ub_align` instructions overlap, synchronization instructions ([asc_sync_notify](../sync/intra_core_sync/asc_sync_notify.md) and [asc_sync_wait](../sync/intra_core_sync/asc_sync_wait.md)) need to be inserted to ensure the serialization of multiple `asc_copy_gm2ub_align` instructions and prevent abnormal data.
- When `left_padding_num` or `right_padding_num` is not 0, `enable_constant_pad` does not take effect, and `asc_set_copy_pad_val` must be called before movement to configure the padding value. The padding data sizes corresponding to `left_padding_num` and `right_padding_num` must not exceed 32 bytes.
- When `dst_stride` is not equal to `len_burst`, `dst_stride` must be 32-byte aligned.
