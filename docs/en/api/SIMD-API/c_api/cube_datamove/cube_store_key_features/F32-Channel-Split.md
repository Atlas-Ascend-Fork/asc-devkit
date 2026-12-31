# F32 Channel Split

<!-- md-trans-meta sourceCommit=8a541c62b3bdf9eeebb6afd47576ccea3b784ef6 translatedAt=2026-12-28T14:56:14.667Z pushedAt=2026-12-29T08:12:46.109Z nl=2 -->

## Feature Description

During the move-out process of matrix computation, when the target type is f32 and Channel Split is enabled, the hardware can convert a 16×16 fractal cube into a 16×8 small-z fractal cube. In this case, each 16×16 fractal cube is split into two independent 16×8 small-z fractal cubes.

<!-- npu="A3,910b" id7 -->
Atlas A3 products and Atlas A2 products set `channel_split=true` in [asc_copy_l0c2gm (Atlas A3 products and Atlas A2 products)](../cube_compute_store/asc_copy_l0c2gm_arch_2201.md). When using this feature, the restrictions on the output format and [UnitFlag](../../cube_compute/mmad_compute_key_features/UnitFlag.md) described below must be satisfied; for differences in format conversion, see [Nz2ND](NZ2ND.md).
<!-- end id7 -->
<!-- npu="950" id8 -->
Ascend 950PR&950DT products set `enable_channel_split=true` in [asc_copy_l0c2gm (Ascend 950PR&950DT products)](../cube_compute_store/asc_copy_l0c2gm_arch_3510.md). When using this feature, the restrictions on the output format and [UnitFlag](../../cube_compute/mmad_compute_key_features/UnitFlag.md) described below must be satisfied; for differences in format conversion, see [Nz2ND](NZ2ND.md) and [Nz2DN](NZ2DN.md).
<!-- end id8 -->

## Constraints

<!-- npu="A3,910b" id3 -->
- For the following product models:

    <!-- npu="A3" id4 -->
    Atlas A3 products
    <!-- end id4 -->

    <!-- npu="910b" id5 -->
    Atlas A2 products
    <!-- end id5 -->

    When both the input and output data types of the Fixpipe instruction are float, Nz is output to GM, and Nz2ND and unitFlag are not enabled, the Channel Split function can be enabled.
<!-- end id3 -->

<!-- npu="950" id6 -->
- For Ascend 950PR&950DT products, when both the input and output data types of the Fixpipe instruction are float, Nz is output, and Nz2ND, Nz2DN, and unitFlag are not enabled, the Channel Split function can be enabled.
<!-- end id6 -->

## Usage Example

As shown in the following figure, after the Channel Split function is enabled, the source operand with the shape \[64,32\] is split into 16 independent 16x8 fractal cubes.

**Figure 1** F32 Channel Split schematic diagram (no invalid data)

![](../../../../figures/Fixpipe_Channel_Split.png)

After the Channel Split function is enabled, n_size (the size of the source Nz matrix in the N direction) must be a multiple of 8. As shown in the following figure, the source operand with the shape \[64,24\] is split into 3 columns of 16x8 fractal cubes.

**Figure 2** F32 Channel Split schematic diagram (with invalid data)

![](../../../../figures/Fixpipe_Channel_Split_with_dirty.png)
