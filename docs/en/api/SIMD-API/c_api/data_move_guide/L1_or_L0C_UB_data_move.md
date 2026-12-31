# L1/L0C and UB Data Movement

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:47:25.824Z pushedAt=2026-12-28T11:33:30.612Z nl=2 -->

NPU architecture version 3510 supports three on-chip paths: L1 to UB, UB to L1, and L0C to UB, which are used to exchange inputs or intermediate results between the Cube side and the Vector side. All three paths are unidirectional and belong to PIPE_MTE1, PIPE_MTE3, and PIPE_FIX respectively. NPU architecture version 3510 does not provide general movement from UB to L0C.

## Overview

| Direction | Movement Mode | API | Pipeline | Execution Scope |
| --- | --- | --- | --- | --- |
| UB to L1 | Contiguous | [asc_copy_ub2l1](../vector_datamove/asc_copy_ub2l1.md) | PIPE_MTE3 | AIV |
| UB to L1 | High-dimensional sharding | [asc_copy_ub2l1](../vector_datamove/asc_copy_ub2l1.md) | PIPE_MTE3 | AIV |
| L1 to UB | Contiguous | [asc_copy_l12ub](../cube_datamove/cube_compute_store/asc_copy_l12ub.md) | PIPE_MTE1 | AIC |
| L1 to UB | High-dimensional sharding | [asc_copy_l12ub](../cube_datamove/cube_compute_store/asc_copy_l12ub.md) | PIPE_MTE1 | AIC |
| L0C to UB | Move out cube results, with optional combination of quantization, activation, format conversion, or dual-target write | [asc_copy_l0c2ub](../cube_datamove/cube_compute_store/asc_copy_l0c2ub.md) | PIPE_FIX | AIC |

## asc_copy_ub2l1 (UB to L1 Contiguous Data Movement)

In contiguous mode, data is moved from UB to L1 by the number of bytes specified by `size`, with the data format and content unchanged.

```c
__aicore__ inline void asc_copy_ub2l1(__cbuf__ void* dst,
                                      __ubuf__ void* src,
                                      uint32_t size)
```

- Both the source UB address and the target L1 address must be 32-byte aligned.
- `size` is in bytes, with a range of [32, 4095×32], and must be an integer multiple of 32.
- When `size` is not aligned, the hardware truncates it by `size / 32`, and the extra bytes are not moved.

## asc_copy_ub2l1 (UB to L1 High-Dimensional Sharding Data Movement)

The high-dimensional split mode describes a non-contiguous layout through the data block count, the length of each block, and the source and target inter-block intervals.

```c
__aicore__ inline void asc_copy_ub2l1(__cbuf__ void* dst,
                                      __ubuf__ void* src,
                                      uint16_t burst_count,
                                      uint16_t burst_len,
                                      uint16_t src_gap,
                                      uint16_t dst_gap)
```

- `burst_len` is in units of 32-byte DataBlock.
- `src_gap` and `dst_gap` represent the interval between the end address of the previous data block and the start address of the next data block, also in units of DataBlock.
- When `burst_count` is 1, the two intervals can be set to 0. For multi-block movement, both the source and target maximum access spans must include the inter-block interval.

## asc_copy_l12ub (L1 to UB Data Movement)

This API is issued from the AIC and writes L1 data to the UB of the specified AIV. The high-dimensional split layout is described through `burst_count`, `burst_len`, `src_gap`, and `dst_gap`. In a contiguous scenario, one data block can be configured, or the interval between multiple data blocks can be set to 0.

```c
__aicore__ inline void asc_copy_l12ub(__ubuf__ void* dst_addr,
                                      __cbuf__ void* src_addr,
                                      int8_t sub_blockid,
                                      uint16_t burst_count,
                                      uint16_t burst_len,
                                      uint16_t src_gap,
                                      uint16_t dst_gap)
```

- Both `src_addr` and `dst_addr` must be 32-byte aligned.
- When `sub_blockid` is 0, data is written to the UB of AIV0; when it is 1, data is written to the UB of AIV1.
- `burst_len`, `src_gap`, and `dst_gap` are all in units of 32 bytes. `src_gap` and `dst_gap` represent the gap between data blocks, not the spacing between the start addresses of adjacent blocks.
- The L1 capacity upper limit is 512KB. The nominal UB capacity is 256KB, but the actual available space must deduct the SIMD VF stack, reserved space, and the possibly enabled SIMT Data Cache.

## asc_copy_l0c2ub (L0C to UB Inline Processing Movement)

This API writes the Cube computation result directly to the UB of one or two AIVs, and can combine type conversion, quantization, activation, and format conversion in PIPE_FIX.

```c
__aicore__ inline void asc_copy_l0c2ub(__ubuf__ <dst_dtype>* dst,
                                       __cc__ <src_dtype>* src,
                                       uint16_t n_size,
                                       uint16_t m_size,
                                       uint32_t dst_stride,
                                       uint16_t src_stride,
                                       int8_t sub_blockid,
                                       asc_dual_dst_mode dual_dst_ctrl,
                                       asc_unit_flag_mode unit_flag_mode,
                                       asc_quant_mode quant_pre_mode,
                                       asc_relu_pre_mode relu_pre_mode,
                                       bool enable_channel_split,
                                       bool enable_nz2nd,
                                       bool enable_nz2dn,
                                       bool enable_clip_relu_pre)
```

### Target AIV Selection

- In single-target mode, `sub_blockid` selects AIV0 or AIV1, and the complete cube is written to the corresponding UB.
- `asc_dual_dst_mode::DUAL_DST_SPLIT_M` splits the cube into two along the M dimension and writes them to two UBs respectively. M must be a multiple of 2.
- `asc_dual_dst_mode::DUAL_DST_SPLIT_N` splits along the N dimension. N must be a multiple of 32.
- Dual-target only supports the ordinary Nz2Nz or Nz2ND scenario and cannot be arbitrarily combined with other inline capabilities.

### Format, Quantization, and Activation

| Function | Main API Parameter | Pre-configuration |
| --- | --- | --- |
| Nz2ND | `enable_nz2nd` | [asc_set_l0c_copy_nz_para](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_nz_para.md) |
| Nz2DN | `enable_nz2dn` | `asc_set_l0c_copy_nz_para`, [asc_set_l0c_copy_channel_para](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_channel_para.md) |
| Scalar quantization | `quant_pre_mode` | [asc_set_l0c_copy_prequant](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_prequant.md) |
| Tensor quantization | `quant_pre_mode` | [asc_set_l0c_copy_config](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_config.md) |
| ReLU/Leaky ReLU | `relu_pre_mode`, `enable_clip_relu_pre` | [asc_set_l0c_copy_relu_alpha](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_relu_alpha.md), [asc_set_l0c_copy_lrelu_alpha](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_lrelu_alpha.md) |

`src_dtype` is `int32_t` or `float`, and the target type is determined by the quantization or Cast mode. The source and target data types must match `quant_pre_mode`, and the quantization coefficients cannot be INF, NAN, or denormalized numbers.

### Stride and Boundary

- The source L0C address must be 64-byte aligned, and the target UB address must be 32-byte aligned.
- `src_stride` is in units of 64 bytes and represents the distance between the start addresses of adjacent Z layouts in the source Nz cube.
- `dst_stride` is in units of elements. For Nz output, it represents the spacing between adjacent Z layouts; for ND/DN output, it represents the number of elements in one row, and the corresponding byte length must be 32-byte aligned.
- The L0C and UB access ranges must not exceed 256KB and the actually allocated UB space respectively. In dual-target mode, the target ranges of the two AIVs must be checked separately.

## Synchronization Requirements

- After the AIV writes UB to L1 through PIPE_MTE3, the inter-core synchronization from AIV to AIC must be completed before the AIC reads L1, and the subsequent pipeline dependency must be established. When the AIC depends on all AIVs in the same group, use mode 2 with [asc_sync_block_arrive](../sync/inter_core_sync/asc_sync_block_arrive.md) and [asc_sync_block_wait](../sync/inter_core_sync/asc_sync_block_wait.md), where each AIV sends a notification and the AIC waits. When depending on only a single AIV, use mode 4 with [asc_sync_intra_arrive](../sync/inter_core_sync/asc_sync_intra_arrive.md) and [asc_sync_intra_wait](../sync/inter_core_sync/asc_sync_intra_wait.md).
- After the AIC writes L1 to UB through PIPE_MTE1, or writes L0C to UB through PIPE_FIX, the synchronization from AIC to the target AIV must be completed before the AIV reads UB. When all AIVs consume the data, use mode 2, where the AIC sends a notification and each AIV waits. When only the specified AIV consumes the data, use mode 4.
- L0C is generated by PIPE_M, and synchronization is required before PIPE_FIX moves it out. When the conditions are met, UnitFlag can also be used to make the cube computation and move-out run in parallel by fractal.
- When multiple instructions write to the same L1 or UB range, they must be serialized according to the [Synchronization Control](../sync/overview.md#synchronization-control-overview) requirements, and cannot rely only on the source code order.
