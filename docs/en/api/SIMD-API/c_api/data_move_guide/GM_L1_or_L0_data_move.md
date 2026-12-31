# GM and L1/L0 Data Movement

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:41:37.511Z pushedAt=2026-12-28T11:33:30.610Z nl=2 -->

NPU architecture version 3510 provides two direct paths: GM to L1 Buffer and L0C Buffer to GM. When cube input enters L0A Buffer/L0B Buffer from GM, it must first be moved to L1 Buffer through PIPE_MTE2, and then loaded to L0A Buffer/L0B Buffer through PIPE_MTE1. Cube computation results can be moved directly back to GM from L0C Buffer through PIPE_FIX. NPU architecture version 3510 does not provide direct movement from GM to L0A Buffer/L0B Buffer or from L1 Buffer to GM.

## Overview

| Direction | Movement Mode | API | Pipeline |
| --- | --- | --- | --- |
| GM to L1 | Contiguous movement, supporting channel padding | [asc_copy_gm2l1](../cube_datamove/cube_compute_load/asc_copy_gm2l1_highdim_split_arch_3510.md) | PIPE_MTE2 |
| GM to L1 | High-dimensional sharding movement, supporting channel padding | [asc_copy_gm2l1](../cube_datamove/cube_compute_load/asc_copy_gm2l1_highdim_split_arch_3510.md) | PIPE_MTE2 |
| GM to L1 | 2D fractal cube movement | [asc_copy_gm2l1](../cube_datamove/cube_compute_load/asc_copy_gm2l1_2d_arch_3510.md) | PIPE_MTE2 |
| GM to L1 | ND to Nz format conversion | [asc_copy_gm2l1_nd2nz](../cube_datamove/cube_compute_load/asc_copy_gm2l1_nd2nz_arch_3510.md) | PIPE_MTE2 |
| GM to L1 | DN to Nz format conversion | [asc_copy_gm2l1_dn2nz](../cube_datamove/cube_compute_load/asc_copy_gm2l1_dn2nz.md) | PIPE_MTE2 |
| GM to L1 | Unaligned movement and padding | [asc_copy_gm2l1_align](../cube_datamove/cube_compute_load/asc_copy_gm2l1_align.md) | PIPE_MTE2 |
| L0C to GM | Cube result move-out, with optional combination of quantization, activation, and format conversion | [asc_copy_l0c2gm](../cube_datamove/cube_compute_store/asc_copy_l0c2gm_arch_3510.md) | PIPE_FIX |

## asc_copy_gm2l1 (GM to L1 Contiguous or High-Dimensional Sharding Data Movement)

This API performs movement according to the data block count specified by `n_burst`. Each data block contains `len_burst` 32-byte units. `src_stride` and `dst_stride` represent the distance between the start addresses of adjacent data blocks in the source and destination, with the unit also being 32 bytes. When moving only one contiguous segment of data, `n_burst` can be set to 1 and both strides can be set to 0.

```c
__aicore__ inline void asc_copy_gm2l1(__cbuf__ void* dst,
                                      __gm__ void* src,
                                      uint32_t n_burst,
                                      uint32_t len_burst,
                                      asc_channel_pad_mode pad_mode,
                                      uint64_t src_stride,
                                      uint32_t dst_stride)
```

- `dst` requires 32-byte alignment, and `src` requires 1-byte alignment.
- `pad_mode` is used to select no processing, inserting padding by channel, or deleting padding. When using the padding insertion mode, first configure the padding value through [asc_set_gm2l1_padding](../cube_datamove/cube_load_aux_config/asc_set_gm2l1_padding.md). This configuration API does not set the padding mode.
- When inserting padding, `len_burst` of each data block needs to be set according to the API requirements. The actual amount of data written to L1 may differ from the amount read from GM.
- When deleting padding, the actual write amount at the destination is determined by the deletion mode. When calculating L1 space, the source read amount alone cannot be used.

## asc_copy_gm2l1 (GM to L1 2D Fractal Cube Movement)

The two-dimensional mode selects complete fractals from the GM cube according to the row and column start positions and strides, and writes them to L1. Each fractal is fixed at 512 bytes, and no format conversion is performed during the movement.

```c
__aicore__ inline void asc_copy_gm2l1(__cbuf__ <dtype>* dst,
                                      __gm__ <dtype>* src,
                                      uint32_t m_start_position,
                                      uint32_t k_start_position,
                                      uint16_t dst_stride,
                                      uint16_t m_step,
                                      uint16_t k_step,
                                      asc_load_l2_cache_mode l2_cache_mode)
```

- `m_start_position` and `m_step` use 16 elements as the unit, and `k_start_position` and `k_step` use 32 bytes as the unit.
- `dst_stride` uses 512 bytes as the unit, representing the distance between the start addresses of adjacent fractals in the destination cube column direction.
- When `m_step` or `k_step` is 0, no movement is performed. The API does not support moving only a portion of elements within a fractal.
- When the boundary is insufficient for one fractal, a complete fractal should be prepared on the GM side according to the subsequent cube computation requirements.

## asc_copy_gm2l1_nd2nz (GM to L1 Inline ND2Nz Movement)

This API reads an ND-layout cube from GM and converts it to Nz fractal layout when writing to L1. The source cube can contain multiple ND cubes. `src_d_value` describes the distance between the start addresses of adjacent rows in the same cube, and `src_nd_matrix_stride` describes the distance between the start addresses of adjacent ND cubes.

```c
__aicore__ inline void asc_copy_gm2l1_nd2nz(__cbuf__ <dtype>* dst,
                                            __gm__ <dtype>* src,
                                            uint64_t src_d_value,
                                            asc_load_l2_cache_mode l2_cache_mode,
                                            uint16_t n_value,
                                            uint32_t d_value,
                                            uint64_t src_nd_matrix_stride,
                                            bool enable_small_c0)
```

- Before calling, set the destination Nz cube stride and ND cube count through [asc_set_gm2l1_nz_para](../cube_datamove/cube_load_aux_config/asc_set_gm2l1_nz_para.md).
- `src_d_value` and `src_nd_matrix_stride` are in bytes, and `n_value` and `d_value` are in elements.
- When the valid data of each row is insufficient for 32-byte alignment, the standard mode pads 0 to the 32-byte boundary in the destination cube.
- The SmallC0 mode can be enabled only when `d_value` is not greater than 4. At this time, padding is performed at a granularity of 4 elements.

## asc_copy_gm2l1_dn2nz (GM to L1 Inline DN2Nz Movement)

This API converts the DN layout in GM to the Nz layout in L1 during movement, and is suitable for data that is contiguous in the depth direction. The parameter form is similar to that of the ND2Nz API, but `n_value` represents the DN cube column count and `d_value` represents the DN cube row count.

- Before calling, similarly set the destination Nz cube stride and DN cube count through `asc_set_gm2l1_nz_para`.
- When `src_nd_matrix_stride` is 0 and the cube count is greater than 1, it represents repeatedly reading the first DN cube.
- The enabling condition of SmallC0, address alignment, and L1 capacity requirements are consistent with the API document.

## asc_copy_gm2l1_align (GM to L1 Unaligned Data Movement)

This API supports data whose valid block length is not an integer multiple of 32 bytes, and can perform padding in the destination L1. The high-dimensional sharding mode describes the movement through data block count, valid byte count, left and right padding, padding source, L2 Cache policy, and source/destination strides.

```c
__aicore__ inline void asc_copy_gm2l1_align(__cbuf__ <dtype>* dst,
                                            __gm__ <dtype>* src,
                                            uint32_t burst_count,
                                            uint32_t burst_len,
                                            uint8_t left_padding_count,
                                            uint8_t right_padding_count,
                                            bool enable_data_select,
                                            asc_load_l2_cache_mode l2_cache_mode,
                                            uint64_t src_stride,
                                            uint32_t dst_stride)
```

- **Compact mode:** `dst_stride` is equal to `burst_len`, and the left and right padding are 0. Multiple data blocks are tightly arranged in L1, and only the overall end is padded to the 32-byte boundary.
- **Normal mode:** `dst_stride` is not equal to `burst_len` and is an integer multiple of 32 bytes, and each data block is padded separately. This alignment constraint still takes effect when `burst_count` is 1.
- **Padding value source:** When both left and right padding are 0, `enable_data_select` set to `false` means using the first element of each data block for padding, and set to `true` means using the constant preconfigured through [asc_set_gm2l1_pad](../cube_datamove/cube_load_aux_config/asc_set_gm2l1_pad.md). When `enable_data_select` is `true`, the padding value must be configured first even if both left and right padding are 0.
- **Left and right padding mode:** When `left_padding_count` or `right_padding_count` is non-zero, the unit of the left and right counts is element, `enable_data_select` does not take effect, and the hardware forces the use of constant padding. At this time, `asc_set_gm2l1_pad` must be called first to configure the padding value.
- **Cyclic padding mode:** Two-level loops are configured through [asc_set_gm2l1_loop_size](../cube_datamove/cube_load_aux_config/asc_set_gm2l1_loop_size.md), [asc_set_gm2l1_loop1_stride](../cube_datamove/cube_load_aux_config/asc_set_gm2l1_loop1_stride.md), and [asc_set_gm2l1_loop2_stride](../cube_datamove/cube_load_aux_config/asc_set_gm2l1_loop2_stride.md), and cannot be enabled simultaneously with left and right padding.

The units of `burst_len`, `src_stride`, and `dst_stride` are all bytes. `src` requires 1-byte alignment, and `dst` requires 32-byte alignment. The loop1 and loop2 destination strides in the cyclic padding mode must also be 32-byte aligned, and this still takes effect when the corresponding loop count is 1. The destination L1 space must include valid data, left and right padding, dummy data padded to the 32-byte boundary, and the maximum offset produced by `dst_stride` and the loop destination strides.

## asc_copy_l0c2gm (L0C to GM Inline Processing Movement)

This API moves the Cube computation result from L0C to GM, and can combine the following capabilities in PIPE_FIX:

- Output Nz layout, or perform Nz2ND or Nz2DN format conversion.
- Convert `int32_t` or `float` results to 4-bit, 8-bit, 16-bit, or 32-bit destination types.
- Perform scalar or tensor quantization.
- Perform activation modes such as Normal, Scalar, Vector, or Clip ReLU.
- Perform channel splitting when the data type and layout constraints are satisfied.
- Establish fractal-granularity pipeline parallelism with cube computation through UnitFlag.

Before calling, configure the following states according to the function combination:

| Function | Configuration API |
| --- | --- |
| Nz2ND/Nz2DN | [asc_set_l0c_copy_nz_para](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_nz_para.md) |
| Nz2DN channel parameters | [asc_set_l0c_copy_channel_para](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_channel_para.md) |
| Scalar quantization | [asc_set_l0c_copy_prequant](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_prequant.md) |
| Tensor quantization parameter address | [asc_set_l0c_copy_config](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_config.md) |
| ReLU/Leaky ReLU parameters | [asc_set_l0c_copy_relu_alpha](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_relu_alpha.md), [asc_set_l0c_copy_lrelu_alpha](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_lrelu_alpha.md) |

`src` requires 64-byte alignment, and `dst` requires 1-byte alignment. `n_size`, `m_size`, `dst_stride`, and the source and destination data types must match the format conversion, quantization, and activation combination. The destination GM space should be calculated according to the converted data type and layout.

## Two-Stage Movement from GM to L0A/L0B

The cube input of NPU architecture version 3510 needs to be prepared in the following order:

1. Use the GM to L1 APIs in this chapter to move the input data or fractals to L1.
2. Establish a data dependency between PIPE_MTE2 and PIPE_MTE1.
3. Use the two-dimensional, three-dimensional, transpose, or MX APIs in [L1 and L0 Data Movement](L1_L0_data_move.md) to load L1 data to L0A/L0B.
4. Establish a dependency between PIPE_MTE1 and PIPE_M, and then initiate cube computation.

The stride units of the two-stage movement are different. GM to L1 high-dimensional sharding describes block length and start address distance in 32 bytes, while L1 to L0 two-dimensional movement describes cube positions using a mixture of 16 elements, 32 bytes, and 512-byte fractals. Parameters cannot be directly reused.
