# Data Path

<!-- md-trans-meta sourceCommit=e79f946e30562d3a46782cb98af6948dd05a76d2 translatedAt=2026-12-28T14:58:00.070Z pushedAt=2026-12-29T08:12:46.114Z nl=2 -->

## AI Core Hardware Architecture and Storage Units

The AI Core uses a hierarchical storage architecture. The computation units include Cube, Vector, and Scalar. The storage units include Global Memory (GM), L1 Buffer, L0A/L0B/L0C Buffer, Unified Buffer (UB), BiasTable Buffer, Fixpipe Buffer, and SIMD Register File. MTE1, MTE2, MTE3, and Fixpipe are responsible for transferring data between different storage units.

Figure 1 shows the storage and movement paths of [NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch) to help understand the basic relationship between the storage levels of the AI Core.

**Figure 1** AI Core hardware architecture under NPU architecture version 2201

![AI Core hardware architecture under NPU architecture version 2201](../../../../figures/atlas_a2_a3_architecture.png "AI Core hardware architecture under NPU architecture version 2201")

The internal structure of [NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch) is shown in Figure 2. Compared with Figure 1, the data path has the following main changes:

- The unidirectional data path from L0C Buffer to UB is added.
- The data path from UB to L1 Buffer is added.
- The direct access path from GM to L0A/L0B is no longer provided. Cube input must first be moved to the L1 Buffer.
- The direct access path from the L1 Buffer to GM is no longer provided.
- AIV adds the SIMD Register File. The Vector Function exchanges data with UB through the Reg load and store APIs.

**Figure 2** AI Core hardware architecture and synchronization relationship under NPU architecture version 3510

![AI Core hardware architecture and synchronization relationship under NPU architecture version 3510](../../../../figures/npu_3510_hw_arch_sync.png "AI Core hardware architecture and synchronization relationship under NPU architecture version 3510")

The subsequent API selection in this overview is based on the Ascend 950PR&950DT products (NPU architecture version 3510). For other products, the data path and API support status are subject to the product support table in the corresponding API documentation.

### Storage Unit Purposes

| Storage Unit | C API Address Space or Object | Main Purpose |
| --- | --- | --- |
| GM | `__gm__` | Stores kernel input, output, and cross-core shared data. |
| L1 Buffer | `__cbuf__` | Caches cube input and serves as the intermediate storage between GM and L0A/L0B. |
| L0A Buffer | `__ca__` | Stores the left cube input of cube computation. |
| L0B Buffer | `__cb__` | Stores the right cube input of cube computation. |
| L0C Buffer | `__cc__` | Stores the accumulation result of cube computation. |
| UB | `__ubuf__` | Stores Vector input, output, and intermediate results, and serves as the on-chip storage for data exchange between AIC and AIV. |
| BiasTable Buffer | Passed in as a `uint64_t` destination address | Stores the bias used by Mmad. |
| Fixpipe Buffer | `__fbuf__` | Stores the in-path Vector quantization and in-path ReLU parameters used when moving data out of L0C. |
| SIMD Register File | Register types such as `vector_*` and `vector_bool` [register types](../../defs/type/reg_data_types.md) | Stores the vector data, mask, and address state used by the Vector Function. |

## Data Path and Movement Pipeline

The following table lists the data movement functions available in NPU architecture version 3510 by source and destination storage unit. Each row corresponds to a directly selectable C API form. When the same API has multiple overloads, they are listed separately by function.

**Table 1** Overview of data movement functions in NPU architecture version 3510

| Source (SRC) | Destination (DST) | Pipeline | Function | C API |
| --- | --- | --- | --- | --- |
| GM | L1 Buffer | PIPE_MTE2 | Continuous movement; configures one data block with source and destination strides set to 0 | [asc_copy_gm2l1](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_highdim_split_arch_3510.md) |
| GM | L1 Buffer | PIPE_MTE2 | High-dimensional split movement; describes the layout through the number of data blocks, block length, and source/destination strides | [asc_copy_gm2l1](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_highdim_split_arch_3510.md) |
| GM | L1 Buffer | PIPE_MTE2 | Performs two-dimensional cube movement in units of 512-byte fractals | [asc_copy_gm2l1](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_2d_arch_3510.md) |
| GM | L1 Buffer | PIPE_MTE2 | Converts ND data to Nz layout during movement | [asc_copy_gm2l1_nd2nz](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_nd2nz_arch_3510.md) |
| GM | L1 Buffer | PIPE_MTE2 | Converts DN data to Nz layout during movement | [asc_copy_gm2l1_dn2nz](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_dn2nz.md) |
| GM | L1 Buffer | PIPE_MTE2 | Unaligned movement, supporting Compact, Normal, left/right Padding, and cyclic filling | [asc_copy_gm2l1_align](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_align.md) |
| L0C Buffer | GM | PIPE_FIX | Moves out the cube result, with optional combination of quantization, activation, Nz2ND/Nz2DN, and channel processing | [asc_copy_l0c2gm](../../cube_datamove/cube_compute_store/asc_copy_l0c2gm_arch_3510.md) |
| GM | UB | PIPE_MTE2 | Continuous movement | [asc_copy_gm2ub](../../vector_datamove/asc_copy_gm2ub/asc_copy_gm2ub_arch_3510.md) |
| GM | UB | PIPE_MTE2 | High-dimensional split movement | [asc_copy_gm2ub](../../vector_datamove/asc_copy_gm2ub/asc_copy_gm2ub_arch_3510.md) |
| GM | UB | PIPE_MTE2 | Unaligned continuous movement, with the destination padded to a 32-byte boundary | [asc_copy_gm2ub_align](../../vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md) |
| GM | UB | PIPE_MTE2 | Unaligned high-dimensional split movement, supporting Compact, Normal, and left/right Padding | [asc_copy_gm2ub_align](../../vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md) |
| GM | UB | PIPE_MTE2 | Padding or multi-dimensional data movement of up to five dimensions | [asc_ndim_copy_gm2ub](../../vector_datamove/asc_ndim_copy_gm2ub.md) |
| GM | UB | PIPE_MTE2 | Implements Transpose, Broadcast, or Slice through multi-dimensional stride combinations | [asc_ndim_copy_gm2ub](../../vector_datamove/asc_ndim_copy_gm2ub.md) |
| UB | GM | PIPE_MTE3 | Continuous movement | [asc_copy_ub2gm](../../vector_datamove/asc_copy_ub2gm/asc_copy_ub2gm_arch_3510.md) |
| UB | GM | PIPE_MTE3 | High-dimensional split movement | [asc_copy_ub2gm](../../vector_datamove/asc_copy_ub2gm/asc_copy_ub2gm_arch_3510.md) |
| UB | GM | PIPE_MTE3 | Unaligned continuous movement, discarding the padding data when writing to GM | [asc_copy_ub2gm_align](../../vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align_arch_3510.md) |
| UB | GM | PIPE_MTE3 | Unaligned high-dimensional split movement, supporting Compact and Normal source layouts | [asc_copy_ub2gm_align](../../vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align_arch_3510.md) |
| UB | L1 Buffer | PIPE_MTE3 | Continuous movement | [asc_copy_ub2l1](../../vector_datamove/asc_copy_ub2l1.md) |
| UB | L1 Buffer | PIPE_MTE3 | High-dimensional split movement | [asc_copy_ub2l1](../../vector_datamove/asc_copy_ub2l1.md) |
| L1 Buffer | UB | PIPE_MTE1 | Continuous movement, with the destination AIV specifiable | [asc_copy_l12ub](../../cube_datamove/cube_compute_store/asc_copy_l12ub.md) |
| L1 Buffer | UB | PIPE_MTE1 | High-dimensional split movement, with the destination AIV specifiable | [asc_copy_l12ub](../../cube_datamove/cube_compute_store/asc_copy_l12ub.md) |
| L1 Buffer | L0A Buffer | PIPE_MTE1 | Two-dimensional fractal cube movement | [asc_copy_l12l0a](../../cube_datamove/cube_compute_load/asc_copy_l12l0a_2d_arch_3510.md) |
| L1 Buffer | L0A Buffer | PIPE_MTE1 | Two-dimensional fractal cube movement with transpose | [asc_copy_l12l0a_transpose](../../cube_datamove/cube_compute_load/asc_copy_l12l0a_2d_arch_3510.md) |
| L1 Buffer | L0A Buffer | PIPE_MTE1 | Three-dimensional img2col movement, supporting Feature Map, Filter, Padding, and Repeat configuration | [asc_copy_l12l0a](../../cube_datamove/cube_compute_load/asc_copy_l12l0a_3d_arch_3510.md) |
| L1 Buffer | L0A_MX Buffer | PIPE_MTE1 | Moves the left cube quantization coefficients used by MX cube computation | [asc_copy_l12l0a_mx](../../cube_datamove/cube_compute_load/asc_copy_l12l0a_mx.md) |
| L1 Buffer | L0B Buffer | PIPE_MTE1 | Two-dimensional fractal cube movement | [asc_copy_l12l0b](../../cube_datamove/cube_compute_load/asc_copy_l12l0b_2d_arch_3510.md) |
| L1 Buffer | L0B Buffer | PIPE_MTE1 | Two-dimensional fractal cube movement with transpose | [asc_copy_l12l0b_transpose](../../cube_datamove/cube_compute_load/asc_copy_l12l0b_2d_arch_3510.md) |
| L1 Buffer | L0B Buffer | PIPE_MTE1 | Three-dimensional img2col movement, with automatic transpose during movement | [asc_copy_l12l0b](../../cube_datamove/cube_compute_load/asc_copy_l12l0b_3d_arch_3510.md) |
| L1 Buffer | L0B Buffer | PIPE_MTE1 | Performs two-dimensional fractal transpose by Repeat and fractal interval | [asc_copy_l12l0b_trans](../../cube_datamove/cube_compute_load/asc_copy_l12l0b_trans_arch_3510.md) |
| L1 Buffer | L0B_MX Buffer | PIPE_MTE1 | Moves the right cube quantization coefficients used by MX cube computation | [asc_copy_l12l0b_mx](../../cube_datamove/cube_compute_load/asc_copy_l12l0b_mx.md) |
| L0C Buffer | L1 Buffer | PIPE_FIX | Moves out the cube result, with optional combination of quantization, activation, and format conversion | [asc_copy_l0c2l1](../../cube_datamove/cube_compute_store/asc_copy_l0c2l1_arch_3510.md) |
| L0C Buffer | UB | PIPE_FIX | Moves out the cube result, with optional combination of quantization, activation, format conversion, and dual-destination movement | [asc_copy_l0c2ub](../../cube_datamove/cube_compute_store/asc_copy_l0c2ub.md) |
| L1 Buffer | BiasTable Buffer | PIPE_MTE1 | Continuous bias movement, with optional processing of `half`/`bfloat16_t` to 32-bit data | [asc_copy_l12bt](../../cube_datamove/cube_compute_load/asc_copy_l12bt_arch_3510.md) |
| L1 Buffer | BiasTable Buffer | PIPE_MTE1 | High-dimensional split bias movement | [asc_copy_l12bt](../../cube_datamove/cube_compute_load/asc_copy_l12bt_arch_3510.md) |
| L1 Buffer | Fixpipe Buffer | PIPE_FIX | Continuous movement of quantization or ReLU parameters | [asc_copy_l12fb](../../cube_datamove/cube_compute_load/asc_copy_l12fb_arch_3510.md) |
| L1 Buffer | Fixpipe Buffer | PIPE_FIX | High-dimensional split movement of quantization or ReLU parameters | [asc_copy_l12fb](../../cube_datamove/cube_compute_load/asc_copy_l12fb_arch_3510.md) |
| UB | UB | PIPE_V | Continuous copy | [asc_copy_ub2ub](../../vector_datamove/asc_copy_ub2ub.md) |
| UB | UB | PIPE_V | High-dimensional split copy | [asc_copy_ub2ub](../../vector_datamove/asc_copy_ub2ub.md) |
| UB | SIMD Register File | Vector Function | Aligned, unaligned, broadcast, or masked load | [Reg data move-in](../../reg_compute/load/overview.md) |
| SIMD Register File | UB | Vector Function | Aligned, unaligned, or masked store | [Reg data move-out](../../reg_compute/store/overview.md) |

NPU architecture version 3510 does not support direct movement from GM to L0A/L0B. Data must pass through two paths: GM to L1 Buffer, and L1 Buffer to L0. It also does not support general direct movement from the L1 Buffer to GM or from UB to L0C. Even when an API name is the same across multiple NPU architectures, it cannot be inferred that NPU architecture version 3510 supports that API. The product support status in the API documentation prevails.

For the mode, parameter unit, and key constraints of each path, see the corresponding sections in [Data Movement Overview](../data_move_guide.md). For a complete description of the hardware storage structure, see [NPU Architecture Version 3510 Hardware Specification](../../../../../guide/programming_guide/advanced_programming/hardware_implementation/architecture_spec/npu_arch_3510.md).
