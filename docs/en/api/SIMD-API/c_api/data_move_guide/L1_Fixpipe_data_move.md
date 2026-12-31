# L1 to Fixpipe Buffer Data Movement

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:43:20.662Z pushedAt=2026-12-28T11:33:30.611Z nl=2 -->

The Fixpipe Buffer stores the inline Vector quantize parameters and inline ReLU parameters used when L0C moves data out. In NPU architecture version 3510, parameters are loaded from L1 through [asc_copy_l12fb](../cube_datamove/cube_compute_load/asc_copy_l12fb_arch_3510.md). The API runs on PIPE_FIX and takes effect only on the AIC, supporting both contiguous and high-dimensional slicing modes.

## Parameter Address Space

The quantize parameters and ReLU parameters use independent Fixpipe Buffer address spaces, distinguished by the destination address `dst[19:16]`; `dst[15:0]` indicates the offset within the corresponding address space.

| Parameter Space | Address Selection | Destination Alignment | Capacity Limit |
| --- | --- | --- | --- |
| Inline Vector quantize parameters | `dst[16]=0` | 128 bytes | 4KB |
| Inline ReLU parameters | `dst[16]=1` | 64 bytes | 2KB |

The address offsets of the two types of parameters must be calculated separately. The end address of one space cannot be used as the start address of the other space.

## Contiguous Data Movement

In contiguous mode, the first n bytes of parameters are loaded through `size`:

```c
__aicore__ inline void asc_copy_l12fb(__fbuf__ void* dst,
                                      __cbuf__ void* src,
                                      uint32_t size)
```

- The unit of `size` is bytes, and it must be 64-byte aligned. If it is not aligned, the actual amount moved is rounded down to 64 bytes.
- When `size` is 0, no movement is performed.
- The source L1 address must be 32-byte aligned, and the destination address must satisfy 64-byte or 128-byte alignment according to the parameter space.

## High-Dimensional Sharding Data Movement

In high-dimensional slicing mode, parameters can be loaded from multiple data blocks in L1, with intervals preserved on both the source and destination sides:

```c
__aicore__ inline void asc_copy_l12fb(__fbuf__ void* dst,
                                      __cbuf__ void* src,
                                      uint16_t n_burst,
                                      uint16_t len_burst,
                                      uint16_t src_gap_size,
                                      uint16_t dst_gap_size)
```

- The unit of `len_burst` is 64 bytes.
- `src_gap_size` and `dst_gap_size` indicate the interval from the end address of the previous data block to the start address of the next data block, in units of 32 bytes.
- In the inline quantize parameter scenario, `len_burst` and `dst_gap_size` must be multiples of 2; the inline ReLU parameter scenario has no such even-number constraint.
- When `n_burst` is 0, no movement is performed. When moving multiple blocks, the destination span must not exceed the capacity of the corresponding parameter space.

## Usage and Synchronization

- The total L1 capacity is 512KB. The source address offset and the high-dimensional slicing access span must not be out-of-bounds.
- When the Fixpipe Buffer is out-of-bounds, the hardware may truncate the write and produce incorrect results. Truncation protection must not be relied upon.
- Both parameter loading and L0C result move-out run on PIPE_FIX. Parameters must be prepared before the L0C move-out instruction that consumes them, and must not be overwritten while the corresponding move-out is still executing.
- When parameters are written to L1 by other pipelines, a dependency to PIPE_FIX must be established first. When multiple `asc_copy_l12fb` operations write to overlapping regions, use [asc_sync_pipe](../sync/intra_core_sync/asc_sync_pipe.md) to ensure the order.
- The quantize mode, activation mode, and the layout of parameters in the Fixpipe Buffer are determined by the L0C move-out API. Before loading, parameters must be prepared according to the functional combinations of [asc_copy_l0c2gm](../cube_datamove/cube_compute_store/asc_copy_l0c2gm_arch_3510.md), [asc_copy_l0c2l1](../cube_datamove/cube_compute_store/asc_copy_l0c2l1_arch_3510.md), or [asc_copy_l0c2ub](../cube_datamove/cube_compute_store/asc_copy_l0c2ub.md).
