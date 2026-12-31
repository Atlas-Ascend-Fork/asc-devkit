# Cube Move-In Overview

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T14:50:02.459Z pushedAt=2026-12-29T08:12:46.097Z nl=2 -->

Cube computation load-in is a core category of APIs in the Ascend C programming framework for data movement, primarily implementing efficient data transfer between Global Memory and L0A Buffer/L0B Buffer. This category of APIs provides multiple data movement modes that satisfy the movement requirements of data such as the left and right cube in cube computation, and is typically used together with the Mmad API.

The cube computation load APIs support multiple data movement scenarios, including but not limited to **two-dimensional format data movement, three-dimensional format conversion, compressed data decompression, cube transpose movement, and sparse data processing**. By flexibly configuring different parameter structures, you can precisely control key information such as the data movement path, start position, and movement length, fully leveraging the hardware data movement capability to maximize the overall execution performance of the operator.

The cube computation load-in APIs support multiple data paths, each corresponding to a specific storage hierarchy and access characteristics.

**Table 1** **Data paths and storage hierarchies**

| Source position | Source address alignment requirement | Destination position | Destination Address Alignment Requirement | Typical application scenario |
| --- | --- | --- | --- | --- |
| Global Memory | 1 byte | L1 Buffer (`__cbuf__`, A cube) | 32 bytes | Load left cube data from global memory to L1 Buffer. |
| Global Memory | 1 byte | L1 Buffer (`__cbuf__`, B cube) | 32 bytes | Load right cube data from global memory to L1 Buffer. |
| Global Memory | 1 byte | L0A Buffer (`__ca__`) | 512 bytes | Load left cube data from global memory to L0A Buffer. |
| Global Memory | 1 byte | L0B Buffer (`__cb__`) | 512 bytes | Load right cube data from global memory to L0B Buffer. |
| L1 Buffer (`__cbuf__`, A cube) | 32 bytes | L0A Buffer (`__ca__`) | 512 bytes | Load left cube data from L1 Buffer to L0A Buffer. |
| L1 Buffer (`__cbuf__`, B cube) | 32 bytes | L0B Buffer (`__cb__`) | 512 bytes | Load right cube data from L1 Buffer to L0B Buffer. |
| L1 Buffer | 32 bytes | BiasTable Buffer | 64 bytes | Load the Bias data required for cube computation from L1 Buffer to BiasTable Buffer. |
| L1 Buffer | 32 bytes | Fixpipe Buffer | 128 bytes | Load data such as quantize parameters required during Fixpipe movement from L1 Buffer to Fixpipe Buffer. |

<!-- npu="950" id1 -->
> [!NOTE] Note
> Due to hardware changes, the Ascend 950PR&950DT products remove the data paths from GM to L0A Buffer and L0B Buffer. As a result, the original data movement from GM to L0A Buffer and L0B Buffer must be split into two steps: data movement from GM to L1 Buffer and data movement from L1 Buffer to L0A Buffer and L0B Buffer.
<!-- end id1 -->

## API Categories and Usage Scenarios of GM->L1 Buffer

**Table 2** GM->L1 Buffer APIs

| API Category | Main function | Supported path | Typical application scenario |
| --- | --- | --- | --- |
| [asc_copy_gm2l1](asc_copy_gm2l1.md), contiguous/high-dimensional tiling overload | Copy laid-out data, preserving content and format | GM-\>L1 Buffer | Complete cube, non-contiguous cube tiling |
| [asc_copy_gm2l1_nd2nz](asc_copy_gm2l1_nd2nz.md) | Move and convert ND to Nz | GM-\>L1 Buffer | Linear cube input |
| [asc_copy_gm2l1](asc_copy_gm2l1.md), 2D fractal overload | Move by fractal | GM-\>L1 Buffer | Offline fractal data |

<!-- npu="950" id2 -->
For the Ascend 950PR&950DT products, the following GM->L1 Buffer APIs are newly added. Refer to Table 3.

**Table 3** GM->L1 Buffer APIs

| API Category | Main function | Supported path | Typical application scenario |
| --- | --- | --- | --- |
| [asc_copy_gm2l1_dn2nz](asc_copy_gm2l1_dn2nz.md) | DN-\>Nz | GM-\>L1 Buffer | Column-major cube input |
| [asc_copy_gm2l1_align](asc_copy_gm2l1_align.md) | Non-aligned movement and left/right padding | GM-\>L1 Buffer | Byte length and boundary do not satisfy normal block copy requirements |
| [asc_copy_gm2l1 (2D)](asc_copy_gm2l1_2d_arch_3510.md) | 2DV2 fractal movement with configurable L2 Cache policy | GM-\>L1 Buffer | Multi-directional fractal block input |
| [asc_copy_gm2l1 (high-dimensional tiling)](asc_copy_gm2l1_highdim_split_arch_3510.md) | Supports `asc_channel_pad_mode` channel padding/compression | GM-\>L1 Buffer | Expand the valid region by 32B channels or remove high-order bytes |
<!-- end id2 -->

<!-- npu="950" id5 -->

## API Categories and Usage Scenarios of UB->L1 Buffer

**Table 4** UB->L1 Buffer APIs

| API Category | Main function | Supported path | Typical application scenario |
| --- | --- | --- | --- |
| [asc_copy_ub2l1](../../vector_datamove/asc_copy_ub2l1.md) contiguous overload | Contiguous data movement | UB-\>L1 Buffer | Vector results fed into cube computation |
| High-dimensional tiling overload of the same API | Configure length and interval by 32B blocks | UB-\>L1 Buffer | Non-contiguous vector result movement |
<!-- end id5 -->

## API Categories and Usage Scenarios of L1 Buffer->L0A Buffer/L0B Buffer

**Table 5** L1 Buffer->L0A/B Buffer APIs

| API Category | Main function | Supported path | Typical application scenario |
| --- | --- | --- | --- |
| 2D overload of [asc_copy_l12l0a](asc_copy_l12l0a.md) and [asc_copy_l12l0b](asc_copy_l12l0b.md) | Move by 512B fractal | L1 Buffer-\>L0A Buffer/L0B Buffer | Normal cube input |
| 3D overload of the same API | Online img2col for NC1HWC0 input | L1 Buffer-\>L0A Buffer/L0B Buffer | Convolution expansion |
| [asc_copy_l12l0a_trans](asc_copy_l12l0a_trans.md) and [asc_copy_l12l0b_trans](asc_copy_l12l0b_trans.md) | Transpose movement after fractal concatenation | L1 Buffer-\>L0A Buffer/L0B Buffer | Block transpose of specific bit width |
| [asc_copy_l12bt](asc_copy_l12bt.md) | Bias load-in | L1 Buffer-\>BiasTable | Accumulation initial value |
| [asc_copy_l12fb](asc_copy_l12fb.md) | Inline coefficient load-in | L1 Buffer-\>Fixpipe Buffer | Quantize/activation |

<!-- npu="910b,A3" id8 -->
For the Atlas A2 products and Atlas A3 products, the following L1 Buffer->L0B Buffer APIs are supported. Refer to Table 6.

**Table 6** Sparse cube movement

| API Category | Main function | Supported path | Typical application scenario |
| --- | --- | --- | --- |
| [asc_copy_l12l0b_sparse](asc_copy_l12l0b_sparse.md) | Move the densified weight cube and index cube required for 4-select-2 structured sparse cube computation. | L1 Buffer->L0B Buffer | Data load-in for sparse cube multiplication computation. |
<!-- end id8 -->

<!-- npu="950" id9 -->
For the Ascend 950PR&950DT products, the following APIs are newly added. Refer to Table 7.

**Table 7** 3510 2D and MX extension

| API | Function | Usage |
| --- | --- | --- |
| 2D overload of `asc_copy_l12l0a` / `asc_copy_l12l0b` | 2D fractal movement, supporting FP4/FP8/HiFloat8 and integer bit widths | Set `m_step`, `k_step`, and source/destination strides |
| `asc_copy_l12l0a_transpose` / `asc_copy_l12l0b_transpose` | Transpose variant of the same 2DV2 instruction | Corresponds to the parameter layout of the normal 2D overload; not the `_trans` instruction |
| [asc_copy_l12l0a_mx](asc_copy_l12l0a_mx.md) / [asc_copy_l12l0b_mx](asc_copy_l12l0b_mx.md) | Move only the E8M0 coefficient of the 32B fractal | Called separately from A/B data movement, matching the mapped address |
<!-- end id9 -->

## Auxiliary Configuration API Description

**Table 8** Auxiliary configuration APIs

| API | Function | Architecture/Precautions |
| --- | --- | --- |
| [asc_fill_l1](../cube_load_aux_config/asc_fill_l1.md), [asc_fill_l0a](../cube_load_aux_config/asc_fill_l0a.md), [asc_fill_l0b](../cube_load_aux_config/asc_fill_l0b.md) | Initialize Buffer | Supports L1 Buffer, L0A Buffer, and L0B Buffer |
| [asc_set_l13d_fmatrix](../cube_load_aux_config/asc_set_l13d_fmatrix.md), [asc_set_l13d_fmatrix_b](../cube_load_aux_config/asc_set_l13d_fmatrix_b.md) | FeatureMap size and padding boundary | Select based on the A/B side and `f_matrix_ctrl` |
| [asc_set_l12l0a_3d_padding](../cube_load_aux_config/asc_set_l12l0a_3d_padding.md), [asc_set_l12l0b_3d_padding](../cube_load_aux_config/asc_set_l12l0b_3d_padding.md) | Padding configuration | Select based on the A/B side and `f_matrix_ctrl` |
| [asc_set_l13d_size](../cube_load_aux_config/asc_set_l13d_size.md) | L1 Buffer boundary size | Per the corresponding 3D API requirements |
| [asc_set_l13d_rpt](../cube_load_aux_config/asc_set_l13d_rpt.md) | 3D repetition and stride | Per the corresponding overload configuration |
| [asc_load_image_to_cbuf](../cube_load_aux_config/asc_load_image_to_cbuf.md) | Image load-in to L1 Buffer | Configure per the supported range of this API |
| [asc_copy_l12l0c](asc_copy_l12l0c.md) | L1 Buffer-\>L0C Buffer initial value movement | Supplement to the initialization path |
| [asc_set_l12l0a_3d_padding](../cube_load_aux_config/asc_set_l12l0a_3d_padding.md), [asc_set_l12l0b_3d_padding](../cube_load_aux_config/asc_set_l12l0b_3d_padding.md) | Typed padding value configuration | Note the registers on both sides and the shared configuration |
