# L1 to BiasTable Data Movement

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:42:21.372Z pushedAt=2026-12-28T11:33:30.609Z nl=2 -->

The BiasTable Buffer stores the bias used by Mmad. In NPU architecture version 3510, [asc_copy_l12bt](../cube_datamove/cube_compute_load/asc_copy_l12bt_arch_3510.md) moves the bias data in L1 into the BiasTable. The API runs on PIPE_MTE1 and takes effect only on the AIC, supporting both contiguous and high-dimensional slicing modes.

## Data Types and Inline Conversion

The supported source data types are `half`, `bfloat16_t`, `int32_t`, and `float`. After being written to the BiasTable, they are processed as follows:

| Source Type | Write Method |
| --- | --- |
| `bfloat16_t` | Automatically converted to `float`. |
| `half` | Converted to `float` when `conv_control` is 1; when it is 0, each element is expanded to 32 bits, with the upper 16 bits as placeholder data. |
| `int32_t`, `float` | The 32-bit data format is retained, and `conv_control` must be set to 0. |

## Contiguous Data Movement

In contiguous mode, a contiguous segment of bias data is specified through `size`:

```c
__aicore__ inline void asc_copy_l12bt(uint64_t dst,
                                      __cbuf__ <dtype>* src,
                                      uint32_t size)
```

- The unit of `size` is bytes, and it must be 32-byte aligned; when it is not aligned, the actual movement amount is rounded down to 32 bytes.
- When the source type is `float` or `int32_t`, `size / 32` must be an even number, that is, the actual movement amount must be 64-byte aligned.
- Contiguous mode does not pass `conv_control`. To control the `half` conversion method, the high-dimensional slicing prototype must be selected, and the data must be configured as a contiguous data block.

## High-Dimensional Sharding Data Movement

In high-dimensional slicing mode, the bias layout is described by the data block count, the length of each block, and the source and destination inter-block strides:

```c
__aicore__ inline void asc_copy_l12bt(uint64_t dst,
                                      __cbuf__ <dtype>* src,
                                      uint16_t conv_control,
                                      uint16_t n_burst,
                                      uint16_t len_burst,
                                      uint16_t source_gap,
                                      uint16_t dst_gap)
```

- `len_burst` is in units of 32 bytes, with a value range of [1, 65535].
- `source_gap` and `dst_gap` represent the stride from the end address of the previous data block to the start address of the next data block, in units of 32 bytes.
- When `n_burst` is 1, both strides can be set to 0; when `n_burst` is 0, no movement is performed.
- When the source type is `float` or `int32_t`, `len_burst` and `dst_gap` must be multiples of 2.
- `conv_control` is valid only for `half`; for other data types, it must be set to 0.

## Address, Capacity, and Synchronization

- The L1 source address must be 32-byte aligned, and the BiasTable destination address must be 64-byte aligned.
- The L1 capacity upper limit is 512KB, and the BiasTable capacity upper limit is 4KB; in high-dimensional slicing scenarios, all strides before the last data block must be included in the address span.
- When L1 is written by other pipelines, a dependency to PIPE_MTE1 must be established before `asc_copy_l12bt` reads it.
- After the BiasTable write is complete, a dependency from PIPE_MTE1 to PIPE_M must be established before Mmad reads the bias through PIPE_M.
- When multiple movements write to overlapping BiasTable regions, same-pipeline synchronization must be used to ensure that the previous instruction completes before overwriting.
