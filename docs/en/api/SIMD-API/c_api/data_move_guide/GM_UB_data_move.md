# GM and UB Data Movement

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:42:35.121Z pushedAt=2026-12-28T11:33:30.611Z nl=2 -->

GM and UB data movement is the primary path for loading inputs and writing back results on the Vector side. GM-to-UB movement is performed by PIPE_MTE2, and UB-to-GM movement is performed by PIPE_MTE3. The related APIs take effect only on AIV. NPU architecture version 3510 supports contiguous, high-dimensional tiling, unaligned, and NDDMA multi-dimensional GM-to-UB movement.

## Overview

| Direction | Movement Mode | API | Main Parameter Unit |
| --- | --- | --- | --- |
| GM to UB | Contiguous | [asc_copy_gm2ub](../vector_datamove/asc_copy_gm2ub/asc_copy_gm2ub_arch_3510.md) | `size`: byte |
| GM to UB | High-dimensional sharding | [asc_copy_gm2ub](../vector_datamove/asc_copy_gm2ub/asc_copy_gm2ub_arch_3510.md) | Block length, source/destination stride: byte |
| GM to UB | Unaligned contiguous | [asc_copy_gm2ub_align](../vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md) | `size`: byte |
| GM to UB | Unaligned high-dimensional tiling | [asc_copy_gm2ub_align](../vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md) | Valid length, source/destination stride: byte; left and right padding: element |
| GM to UB | Padding, Transpose, Broadcast, or Slice of up to five dimensions | [asc_ndim_copy_gm2ub](../vector_datamove/asc_ndim_copy_gm2ub.md) | Loop size, stride, padding: element |
| UB to GM | Contiguous | [asc_copy_ub2gm](../vector_datamove/asc_copy_ub2gm/asc_copy_ub2gm_arch_3510.md) | `size`: byte |
| UB to GM | High-dimensional sharding | [asc_copy_ub2gm](../vector_datamove/asc_copy_ub2gm/asc_copy_ub2gm_arch_3510.md) | Block length, source/destination stride: byte |
| UB to GM | Unaligned contiguous | [asc_copy_ub2gm_align](../vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align_arch_3510.md) | `size`: byte |
| UB to GM | Unaligned high-dimensional tiling | [asc_copy_ub2gm_align](../vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align_arch_3510.md) | Valid length, source/destination stride: byte |

Ordinary APIs express the valid length in bytes and only require data type byte alignment; the valid length does not need to be an integer multiple of 32 bytes. A non-32-byte valid length still causes alignment padding access on the UB side, and the capacity calculation must include this range. When explicit control of the on-chip padding layout, GM-to-UB left and right padding, L2 Cache policy, or a larger high-dimensional tiling parameter range is required, select the corresponding `*_align` high-dimensional tiling prototype. When describing a layout of three or more dimensions or implementing multi-dimensional rearrangement, select NDDMA.

## asc_copy_gm2ub (GM-to-UB Contiguous Data Movement)

In this mode, `size` bytes are read contiguously from GM and written to UB in the original layout. The data format and content remain unchanged.

```c
__aicore__ inline void asc_copy_gm2ub(__ubuf__ void* dst,
                                      __gm__ void* src,
                                      uint32_t size)
```

- `dst` requires 32-byte alignment, and `src` requires 1-byte alignment.
- `size` is in bytes, with a valid range of [1, $2^{21}-1$], and must satisfy data type byte alignment.
- `size` does not need to satisfy 32-byte alignment. Do not increase `size` to reach 32 bytes or read data outside the valid GM range. When the length is not 32-byte aligned, the hardware writes dummy data at the end of the destination UB to pad to the 32-byte boundary. Therefore, UB must reserve space for the padded range.

## asc_copy_gm2ub (GM-to-UB High-Dimensional Sharding Data Movement)

In this mode, `burst_count` data blocks are moved, each containing `burst_len` bytes. `src_stride` and `dst_stride` respectively represent the distance between the **start addresses** of adjacent source and destination data blocks, both in bytes.

```c
__aicore__ inline void asc_copy_gm2ub(__ubuf__ void* dst,
                                      __gm__ void* src,
                                      uint16_t burst_count,
                                      uint16_t burst_len,
                                      uint16_t src_stride,
                                      uint16_t dst_stride)
```

- `dst` requires 32-byte alignment, and `src` requires 1-byte alignment.
- `burst_len` must satisfy data type byte alignment. When only one data block is moved, both strides can be set to 0.
- When `dst_stride` equals `burst_len`, the layout is Compact. All valid data blocks are tightly arranged, and padding is applied only at the overall end to the 32-byte boundary.
- When `dst_stride` does not equal `burst_len`, the layout is Normal. `dst_stride` requires 32-byte alignment, and each data block is padded respectively to the 32-byte boundary.
- The source GM span is calculated as the start offset of the last data block plus `burst_len`. The destination UB span must also include the Compact overall padding or the Normal per-block padding.

## asc_copy_gm2ub_align (GM-to-UB Unaligned Data Movement)

This API pads data that is not 32-byte aligned to the 32-byte boundary when moving it into UB. It supports 8-bit, 16-bit, and 32-bit data types. The contiguous mode only passes `size`. The high-dimensional tiling mode can also configure left and right padding, the padding value source, the L2 Cache policy, and the source/destination stride.

### Continuous Mode

```c
__aicore__ inline void asc_copy_gm2ub_align(__ubuf__ <dtype>* dst,
                                            __gm__ <dtype>* src,
                                            uint32_t size)
```

When `size` is not an integer multiple of 32 bytes, the hardware pads the destination data to the 32-byte boundary, and the padding value is fixed to the first element of the data block. This contiguous prototype does not provide constant fill selection. If constant fill is required, use the high-dimensional tiling prototype, set `burst_count` to 1 and `enable_constant_pad` to `true`, and first configure the fill value through [asc_set_copy_pad_val](../vector_datamove/asc_set_copy_pad_val.md). The destination UB must reserve space for the padded range.

### High-Dimensional Sharding Mode

The high-dimensional tiling mode supports the following two destination layouts:

- **Compact mode:** `dst_stride` equals `burst_len`, and both left and right padding are 0. Multiple valid data blocks are tightly arranged in UB, and all data is padded only at the overall end to the 32-byte boundary.
- **Normal mode:** `dst_stride` does not equal `burst_len` and is an integer multiple of 32 bytes. Each data block is padded respectively, and elements can be filled on both sides through `left_padding_num` and `right_padding_num`.

When left and right padding are non-zero, `enable_constant_pad` does not take effect, and `asc_set_copy_pad_val` must be called first to configure the fill value. When both left and right padding are 0, `enable_constant_pad` set to `false` means padding with the first element of the data block, and set to `true` means using the constant configured by `asc_set_copy_pad_val`, in which case the configuration API must also be called first. When the same movement mode needs to be executed repeatedly, two layers of loops can be configured through [asc_set_gm2ub_loop_size](../vector_datamove/asc_set_gm2ub_loop_size.md), [asc_set_gm2ub_loop1_stride](../vector_datamove/asc_set_gm2ub_loop1_stride.md), and [asc_set_gm2ub_loop2_stride](../vector_datamove/asc_set_gm2ub_loop2_stride.md).

## asc_ndim_copy_gm2ub (GM-to-UB Multi-Dimensional Data Movement)

NDDMA describes GM-to-UB data access through five layers of loops. Each dimension can configure the element count, source stride, destination stride, and left and right padding. Unused high dimensions must still be filled with valid loop sizes as required by the API.

```c
__aicore__ inline void asc_ndim_copy_gm2ub(__ubuf__ <dtype>* dst,
                                           __gm__ <dtype>* src,
                                           uint32_t loop0_size,
                                           uint32_t loop1_size,
                                           uint32_t loop2_size,
                                           uint32_t loop3_size,
                                           uint32_t loop4_size,
                                           uint8_t loop0_lp_count,
                                           uint8_t loop0_rp_count,
                                           bool padding_mode,
                                           asc_load_l2_cache_mode l2_cache_mode)
```

- Before calling the main API, the source and destination strides of each dimension must be configured through [asc_set_ndim_loop_stride](../vector_datamove/asc_set_ndim_loop_stride.md).
- Use [asc_set_ndim_pad_count](../vector_datamove/asc_set_ndim_pad_count.md) to set the left and right padding counts for dimensions 1 to 4. The padding count for dimension 0 is passed through the main API.
- Constant padding is set through [asc_set_ndim_pad_value](../vector_datamove/asc_set_ndim_pad_value.md). When `padding_mode` is `false`, the nearest boundary value is used for filling.
- The destination stride of each dimension must avoid write overlap between loops. The total address range accessible by one instruction cannot exceed 40 bits.
- When multiple cores may read the same GM block and the data may be updated by other cores, call [asc_ndim_copy_dci](../vector_datamove/asc_ndim_copy_dci.md) before the movement to flush the NDDMA DataCache.

NDDMA can implement multi-dimensional padding, Transpose, Broadcast, and Slice through stride combinations, but it supports only the GM-to-UB direction.

## asc_copy_ub2gm (UB-to-GM Contiguous Data Movement)

In this mode, `size` bytes are read contiguously from UB and written to GM. The data format and content remain unchanged.

```c
__aicore__ inline void asc_copy_ub2gm(__gm__ void* dst,
                                      __ubuf__ void* src,
                                      uint32_t size)
```

- `src` requires 32-byte alignment, and `dst` requires 1-byte alignment.
- `size` is in bytes, with a valid range of [1, $2^{21}-1$], and must satisfy data type byte alignment.
- `size` does not need to satisfy 32-byte alignment. The API writes only the valid bytes specified by `size` to GM and does not write other data within the alignment range in UB to GM. However, the hardware reads from UB a range padded to the 32-byte boundary, and the source UB must reserve valid space for this range.

## asc_copy_ub2gm (UB-to-GM High-Dimensional Sharding Data Movement)

In this mode, `burst_count` and `burst_len` describe multiple valid data blocks. `src_stride` and `dst_stride` respectively represent the byte distance between the start addresses of adjacent source and destination data blocks.

```c
__aicore__ inline void asc_copy_ub2gm(__gm__ void* dst,
                                      __ubuf__ void* src,
                                      uint16_t burst_count,
                                      uint16_t burst_len,
                                      uint16_t dst_stride,
                                      uint16_t src_stride)
```

When `src_stride` equals `burst_len`, the layout is Compact, and the hardware pads the read only at the overall end of all valid data. When `src_stride` does not equal `burst_len`, the layout is Normal, `src_stride` requires 32-byte alignment, and the hardware pads the read for each data block respectively. The padded portion is not written to GM but must be within the valid UB range. Setting `src_stride` to 0 to implement Broadcast is not recommended. When the same source data block needs to be broadcast to multiple GM locations, configure loops through [asc_set_ub2gm_loop_size](../vector_datamove/asc_set_ub2gm_loop_size.md), [asc_set_ub2gm_loop1_stride](../vector_datamove/asc_set_ub2gm_loop1_stride.md), and [asc_set_ub2gm_loop2_stride](../vector_datamove/asc_set_ub2gm_loop2_stride.md) as described in the API documentation.

## asc_copy_ub2gm_align (UB-to-GM Unaligned Data Movement)

This API allows the valid data length to not be an integer multiple of 32 bytes. When reading from UB, the hardware supplements dummy data to 32-byte alignment and discards the supplemented portion when writing to GM. Therefore, dummy data is not written to GM, and configuring a fill value is not supported.

The high-dimensional tiling mode supports two source layouts:

- **Compact mode:** `src_stride` equals `burst_len`. Source data blocks are tightly arranged in UB, and padding data is read only at the end of all valid data.
- **Normal mode:** `src_stride` does not equal `burst_len` and is an integer multiple of 32 bytes. Each data block is read respectively to the 32-byte boundary.

Even though the padding data is not written to GM, the source UB must still reserve valid space for the alignment range read by the hardware.

## Synchronization and Boundary Check

- When PIPE_MTE2 writes to UB and PIPE_V reads from it, establish an event dependency from PIPE_MTE2 to PIPE_V. When PIPE_V generates results and PIPE_MTE3 reads them, establish an event dependency from PIPE_V to PIPE_MTE3.
- When the destination addresses of multiple PIPE_MTE2 or PIPE_MTE3 movements overlap, use [asc_sync_pipe](../sync/intra_core_sync/asc_sync_pipe.md) to ensure the execution order within the same pipeline.
- The GM access range is calculated based on the valid source stride. The UB access range must also include the maximum offset caused by alignment padding, padding, and loop stride.
- The stride semantics of ordinary, unaligned, and NDDMA APIs differ. The same set of unconverted parameters cannot be reused.
