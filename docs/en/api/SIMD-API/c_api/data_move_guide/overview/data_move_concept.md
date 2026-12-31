# Data Movement Concepts

<!-- md-trans-meta sourceCommit=e79f946e30562d3a46782cb98af6948dd05a76d2 translatedAt=2026-12-28T14:57:50.123Z pushedAt=2026-12-29T08:12:46.113Z nl=2 -->

Data movement APIs cover capabilities ranging from continuous copy to multi-dimensional addressing, format conversion, and quantized activation. When selecting an API, first determine the source and destination storage units and the executing core, then determine whether the data is continuous, whether it is aligned, and whether real-time processing is required. Parameters with the same name in different APIs may use different units, so the corresponding API documentation should be checked before calling.

## Movement Function Category Overview

| Function Category | Main Purpose | Representative API |
| --- | --- | --- |
| Continuous data movement | Moves a segment of continuous data with format and content unchanged | [asc_copy_gm2ub](../../vector_datamove/asc_copy_gm2ub/asc_copy_gm2ub_arch_3510.md), [asc_copy_ub2gm](../../vector_datamove/asc_copy_ub2gm/asc_copy_ub2gm_arch_3510.md) |
| High-dimensional split data movement | Moves non-continuous data by fixed block count, block length, and stride | [asc_copy_gm2l1](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_highdim_split_arch_3510.md), [asc_copy_ub2ub](../../vector_datamove/asc_copy_ub2ub.md) |
| Multi-dimensional slice and rearrangement | Moves data by 1- to 5-dimensional loops, strides, and padding | [asc_ndim_copy_gm2ub](../../vector_datamove/asc_ndim_copy_gm2ub.md) |
| Real-time format conversion | Completes ND, DN, Nz, and other format conversions during movement | [asc_copy_gm2l1_nd2nz](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_nd2nz_arch_3510.md), [asc_copy_l0c2gm](../../cube_datamove/cube_compute_store/asc_copy_l0c2gm_arch_3510.md) |
| Real-time quantized activation | Completes type conversion, quantization, or activation when moving L0C results out | [asc_copy_l0c2gm](../../cube_datamove/cube_compute_store/asc_copy_l0c2gm_arch_3510.md), [asc_copy_l0c2ub](../../cube_datamove/cube_compute_store/asc_copy_l0c2ub.md) |
| Unaligned data movement | Explicitly controls the on-chip padding layout or padding for non-32-byte block lengths | [asc_copy_gm2ub_align](../../vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md), [asc_copy_gm2l1_align](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_align.md) |
| UB internal copy | Copies data continuously or by blocks within UB | [asc_copy_ub2ub](../../vector_datamove/asc_copy_ub2ub.md) |
| Cube fractal movement | Moves two-dimensional, three-dimensional, or MX cubes between L1 and L0A/L0B | [asc_copy_l12l0a](../../cube_datamove/cube_compute_load/asc_copy_l12l0a.md), [asc_copy_l12l0b](../../cube_datamove/cube_compute_load/asc_copy_l12l0b.md) |
| Reg and UB data exchange | Loads or stores vector and mask data in Vector Function | [Reg data move-in](../../reg_compute/load/overview.md), [Reg data move-out](../../reg_compute/store/overview.md) |

## Continuous Data Movement

Continuous movement reads a segment of continuous data from the source start address and writes it to the destination start address in the original order, without changing the data format and content during transfer. Most continuous APIs specify the total byte count through `size`; cube movement APIs such as L1 to L0A/L0B use a complete fractal as the minimum granularity.

Continuous movement applies to scenarios where both source and destination data are stored continuously and the addresses satisfy the API alignment requirements, for example, loading vector input through `asc_copy_gm2ub`, writing back vector results through `asc_copy_ub2gm`, or loading continuous bias data through `asc_copy_l12bt`.

**Figure 1** Continuous data movement schematic diagram

![Continuous data movement schematic diagram](../../../../figures/continuous_data_copy_diagram_c_api.png "Continuous data movement schematic diagram")

## High-Dimensional Split Data Movement

When the source or destination data consists of multiple equal-length data blocks with a fixed interval between adjacent data blocks, the high-dimensional split mode can be used. Such APIs typically include the following parameters:

- `burst_count` or `n_burst`: number of data blocks to move.
- `burst_len` or `len_burst`: valid length of each data block.
- `src_stride`, `dst_stride`: distance between the start addresses of adjacent data blocks.
- `src_gap`, `dst_gap`: interval between the end address of the previous data block and the start address of the next data block.

Parameter units vary by path. For example, on NPU architecture version 3510, `asc_copy_gm2ub` describes block length and start address spacing in bytes, `asc_copy_ub2ub` describes block length and inter-block interval in 32-byte DataBlocks, and the high-dimensional split mode of `asc_copy_gm2l1` describes block length and start address spacing in 32 bytes. Units cannot be inferred from parameter names alone.

When the source and destination data blocks are contiguous end to end, the movement result is equivalent to a continuous copy, as shown in Figure 2; after configuring a non-zero interval, source data can be skipped or a region can be reserved on the destination side, as shown in Figure 3.

**Figure 2** High-dimensional split continuous movement schematic diagram

![High-dimensional split continuous movement schematic diagram](../../../../figures/continuous_data_copy_diagram_c_api.png "High-dimensional split continuous movement schematic diagram")

**Figure 3** High-dimensional split non-continuous movement schematic diagram

![High-dimensional split non-continuous movement schematic diagram](../../../../figures/discontinuous_data_copy_diagram.png "High-dimensional split non-continuous movement schematic diagram")

## Multi-Dimensional Slice Data Movement

[asc_ndim_copy_gm2ub](../../vector_datamove/asc_ndim_copy_gm2ub.md) describes GM-to-UB data movement through up to five levels of loops. Each dimension independently configures the number of processed elements, source stride, destination stride, and left/right padding element count, so sub-regions can be extracted from a multi-dimensional tensor, and Transpose, Broadcast, and Padding can also be implemented.

Multi-dimensional slice is suitable for extracting ROI from feature maps, selecting Tiling sub-blocks, or skipping invalid boundary regions. The source and destination strides of each dimension are set through [asc_set_ndim_loop_stride](../../vector_datamove/asc_set_ndim_loop_stride.md), and the padding counts for dimensions 1 to 4 are set through [asc_set_ndim_pad_count](../../vector_datamove/asc_set_ndim_pad_count.md).

## Real-Time Format Conversion Movement

Cube computation input usually requires the Nz fractal layout, and the output may also need to be restored to the ND or DN layout. Real-time format conversion can complete the layout change while moving data, reducing additional rearrangement operations:

- [asc_copy_gm2l1_nd2nz](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_nd2nz_arch_3510.md) moves ND data in GM to L1 and converts it to Nz; before calling, configure the destination Nz cube stride and cube count through [asc_set_gm2l1_nz_para](../../cube_datamove/cube_load_aux_config/asc_set_gm2l1_nz_para.md).
- [asc_copy_gm2l1_dn2nz](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_dn2nz.md) moves DN data in GM to L1 and converts it to Nz.
- [asc_copy_l0c2gm](../../cube_datamove/cube_compute_store/asc_copy_l0c2gm_arch_3510.md), [asc_copy_l0c2l1](../../cube_datamove/cube_compute_store/asc_copy_l0c2l1_arch_3510.md), and [asc_copy_l0c2ub](../../cube_datamove/cube_compute_store/asc_copy_l0c2ub.md) can perform Nz2ND or Nz2DN conversion when moving L0C results out.

Real-time conversion changes the data layout and actual occupied space on the destination side, so the destination stride and boundary should be calculated according to the converted format.

**Figure 4** ND2Nz format conversion schematic diagram

![ND2Nz format conversion schematic diagram](../../../../figures/nd2nz_conversion_half.png "ND2Nz format conversion schematic diagram")

## Real-Time Quantized Activation Movement

Cube computation results reside in the L0C Buffer, and the source data type is usually `float` or `int32_t`. The L0C move-out APIs can combine type conversion, scalar/tensor quantization, ReLU or Leaky ReLU processing when writing to GM, L1, or UB, and can be combined with format conversions such as Nz2ND and Nz2DN.

Before enabling real-time processing, the quantization parameters, activation parameters, and format conversion parameters must be set through the corresponding configuration APIs. For example, tensor quantization requires configuring the address where the quantization parameters reside, and Nz2DN requires configuring the channel parameters. The source and destination data types must match `quant_pre_mode`, and the destination space should be reserved according to the converted data type and layout.

## Unaligned Data Movement

Movement APIs usually require the UB or L1 start address to satisfy 32-byte alignment, but the valid length constraint varies by API. `asc_copy_gm2ub` and `asc_copy_ub2gm` express the valid length in bytes, and the length only needs to satisfy the data type byte alignment, so it does not have to be an integer multiple of 32 bytes. For the normal API, GM-to-UB still writes with padding on the UB side, and UB-to-GM also reads UB with padding, so the capacity calculation cannot use only the valid length. When explicit control of the on-chip padding layout for non-32-byte data, left/right padding, L2 Cache policy, or a larger high-dimensional split parameter range is required, use the dedicated unaligned APIs:

- For GM-to-UB, use [asc_copy_gm2ub_align](../../vector_datamove/asc_copy_gm2ub_align/asc_copy_gm2ub_align_arch_3510.md). The destination side of the high-dimensional split prototype can select Compact or Normal mode, and supports constant or first-element fill.
- For UB-to-GM, use [asc_copy_ub2gm_align](../../vector_datamove/asc_copy_ub2gm_align/asc_copy_ub2gm_align_arch_3510.md). The hardware supplements dummy data when reading UB and discards the supplemented part when writing to GM.
- For GM-to-L1, use [asc_copy_gm2l1_align](../../cube_datamove/cube_compute_load/asc_copy_gm2l1_align.md), which supports Compact, Normal, left/right padding, and loop fill modes.

Unaligned APIs may access the on-chip space after alignment padding. Even if there is only a small amount of valid data, sufficient capacity must be reserved for the padded range, and the movement range cannot be expanded through the normal API to access unallocated addresses.

## UB Internal Data Movement

[asc_copy_ub2ub](../../vector_datamove/asc_copy_ub2ub.md) performs continuous or high-dimensional split copy within UB and runs on PIPE_V. The continuous mode specifies the byte count through `size`; the high-dimensional split mode describes the address layout through the data block count, block length, and source/destination interval, where the block length and interval are in units of 32-byte DataBlocks.

The DataBlocks that actually participate in the movement on the source and destination sides cannot overlap. If elements need to be selected by mask in Vector Function, or data processing needs to be completed in Reg, the Reg load, compute, and store APIs should be used instead of expanding the capability boundary of UB copy.

## Cube Fractal Movement

The L1-to-L0A/L0B APIs use the cube fractal as the main movement granularity to prepare the left and right cubes for cube computation. NPU architecture version 3510 supports the following modes:

- Two-dimensional fractal movement: loads data by row/column start position, fractal stride, and source/destination cube spacing, and can select a prototype with accompanying transpose.
- Three-dimensional img2col movement: extracts convolution windows by Feature Map, Filter, Stride, and Padding configuration, and supports the Repeat mode.
- Two-dimensional fractal transpose: completes transposition by repetition count and fractal interval through [asc_copy_l12l0b_trans](../../cube_datamove/cube_compute_load/asc_copy_l12l0b_trans_arch_3510.md).
- MX quantization coefficient movement: moves quantization coefficients to the corresponding MX Buffer through `asc_copy_l12l0a_mx` or `asc_copy_l12l0b_mx`, and establishes a mapping with the cube data addresses.

The complete fractal of two-dimensional movement is usually 512 bytes, and the L0A/L0B destination address usually requires 512-byte alignment. The specific fractal shape varies with the data bit width and the A/B cube direction.

## Multi-Dimensional Data Movement NDDMA

NDDMA describes GM-to-UB data access through 1- to 5-dimensional loops, where each dimension can independently configure the element count, source stride, destination stride, and left/right padding. Through stride combinations, multi-dimensional padding, Transpose, Broadcast, and Slice can be implemented, making it more suitable for irregular multi-dimensional layouts than the fixed data block mode.

The unit of each dimension stride is the element count. Padding supports constant fill and nearest-value fill; the constant value is set through [asc_set_ndim_pad_value](../../vector_datamove/asc_set_ndim_pad_value.md). When multiple cores may read the same GM block and the data may be updated by other cores, [asc_ndim_copy_dci](../../vector_datamove/asc_ndim_copy_dci.md) should be called before movement to refresh the NDDMA DataCache. NDDMA covers only the GM-to-UB direction.

## Reg and UB Data Exchange

Vector Function reads UB data into vector data registers, mask registers, or unaligned registers through load APIs, and writes results back to UB through store APIs. Aligned access usually uses 32 bytes as the baseline; tail blocks or arbitrary start addresses can use unaligned load and store APIs, and the `vector_load_unalign` or `vector_store_unalign` state must be reused as specified.

The valid element count of Reg APIs is determined by the data type and mask together. When multiple Reg instructions access overlapping UB regions and read/write conflicts exist, [asc_mem_bar](../../reg_compute/reg_sync/asc_mem_bar.md) should be used to establish the order according to the API constraints.
