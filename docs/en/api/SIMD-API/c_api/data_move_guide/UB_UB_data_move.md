# UB-to-UB Data Movement

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:47:47.991Z pushedAt=2026-12-28T11:33:30.614Z nl=2 -->

On NPU architecture version 3510, [asc_copy_ub2ub](../vector_datamove/asc_copy_ub2ub.md) copies data within the UB. The API runs on PIPE_V and takes effect only on AIV. It supports two modes: contiguous and high-dimensional slicing. The data format and content remain unchanged.

## Overview

| Movement Mode | Applicable Scenario | Key Parameter Unit |
| --- | --- | --- |
| Contiguous | Both the source and destination are a contiguous segment of UB data. | `size`: bytes |
| High-dimensional sharding | The source or destination consists of multiple equal-length data blocks with a fixed interval between blocks. | Block length, source/destination interval: 32-byte DataBlock |

When element selection by mask, broadcast, or data type-related rearrangement is required in the UB, use the Reg load, compute, and store APIs in Vector Function. See [Reg-to-UB Data Movement](Reg_UB_data_move.md).

## Contiguous Data Movement

In contiguous mode, `size` bytes are copied from `src` to `dst`:

```c
__aicore__ inline void asc_copy_ub2ub(__ubuf__ void* dst,
                                      __ubuf__ void* src,
                                      uint32_t size)
```

- Both the source and destination addresses require 32-byte alignment.
- The value range of `size` is [32, 65535×32], and it must be an integer multiple of 32.
- When `size` is not aligned, the hardware truncates `size / 32` downward, and the trailing data of less than 32 bytes is not copied.
- In contiguous mode, the valid source and destination ranges must not overlap.

## High-Dimensional Sharding Data Movement

In high-dimensional sharding mode, `burst_count` data blocks are moved, and each data block contains `burst_len` DataBlocks:

```c
__aicore__ inline void asc_copy_ub2ub(__ubuf__ void* dst,
                                      __ubuf__ void* src,
                                      uint16_t burst_count,
                                      uint16_t burst_len,
                                      uint16_t src_gap,
                                      uint16_t dst_gap)
```

- `burst_len` uses the 32-byte DataBlock as the unit.
- `src_gap` and `dst_gap` represent the interval from the end address of the previous data block to the start address of the next data block, also using DataBlock as the unit.
- The source access stride is `(burst_count - 1) * (burst_len + src_gap) + burst_len` DataBlocks. The destination access stride is calculated in the same way using `dst_gap`.
- The source DataBlocks and destination DataBlocks that actually participate in the movement must not overlap. If the inter-block interval keeps the valid DataBlocks disjoint, the overall source and destination address spans may overlap.

## Address Overlap Example

Assume that each data block is 2 DataBlocks long and 2 blocks are moved in total:

- When `src_gap=1`, the valid source blocks are DataBlocks 0, 1 and 3, 4.
- When `dst_gap=2`, the valid destination blocks are DataBlocks 0, 1 and 4, 5.

To determine whether the movement is supported, compare the valid source and destination DataBlocks block by block, rather than comparing only the two overall spans. The API does not provide overlap-copy semantics similar to `memmove`. When an overlapping region must be moved, use non-overlapping temporary UB space to process it in stages, and complete synchronization before reusing the space.

## Capacity and Synchronization

- The source and destination addresses plus the actual access stride must not exceed the allocated UB range. The nominal UB capacity is 256KB, and the actual available capacity is also affected by the SIMD VF stack, reserved space, and SIMT Data Cache.
- `asc_copy_ub2ub` runs on PIPE_V. On NPU architecture version 3510, the execution order within PIPE_V is guaranteed by hardware, so no additional event synchronization is required between multiple `asc_copy_ub2ub` calls.
- When the destination UB is subsequently read by PIPE_MTE3 or another pipeline, use [asc_sync_notify](../sync/intra_core_sync/asc_sync_notify.md) and [asc_sync_wait](../sync/intra_core_sync/asc_sync_wait.md) to establish the dependency from PIPE_V to the consumer pipeline.
