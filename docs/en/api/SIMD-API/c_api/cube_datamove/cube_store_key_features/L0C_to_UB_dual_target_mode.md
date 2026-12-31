# L0C Buffer to UB Dual-Target Mode

<!-- md-trans-meta sourceCommit=8a541c62b3bdf9eeebb6afd47576ccea3b784ef6 translatedAt=2026-12-28T14:56:43.866Z pushedAt=2026-12-29T08:12:46.110Z nl=2 -->

## Feature Description

This feature applies only to 3510. Within the same AI Core, there are one Cube Core and two Vector Cores. When dual-target mode control is enabled, the M×N cube in the L0C Buffer is split into two halves and simultaneously written to the Unified Buffer (UB) of each of the two Vector Cores, where the first half is written to SUB BLOCK0 and the second half is written to SUB BLOCK1.

- Dual-target mode (M dimension): The cube is split in the M dimension into two cubes of shape M / 2 \* N, which are written to the two UBs respectively.
- Dual-target mode (N dimension): The cube is split in the N dimension into two cubes of shape M \* N / 2, which are written to the two UBs respectively.

Call [asc_copy_l0c2ub](../cube_compute_store/asc_copy_l0c2ub.md) and select the M or N dimension for splitting through [asc_dual_dst_mode](../../defs/enum/asc_dual_dst_mode.md). For the output layout, see [Nz2Nz](NZ2NZ.md) or [Nz2ND](NZ2ND.md), and follow the restrictions on inline functions and dimensions described below.

## Constraints

- Dual-target mode is supported only on the L0C Buffer to UB path, in the normal move mode (Nz2Nz) or Nz2ND move scenario. It is not supported in inline function scenarios.
- When splitting in the M dimension, M must be a multiple of 2.
- When splitting in the N dimension, N must be a multiple of 32.

## Usage Example

Enabling dual-target mode in the normal move mode is shown in the following figure. It is divided into splitting by the M dimension and splitting by the N dimension. When splitting by the M dimension, M must be a multiple of 2; when splitting by the N dimension, N must be a multiple of 32:

Split in the N direction:

- n_size = 32, indicating that the size of the cube to be moved in the source Nz cube in the N direction is 32 elements.
- m_size = 48, indicating that the size of the cube to be moved in the source Nz cube in the M direction is 48 elements.
- src_stride = 64, indicating the offset of the start address of the layout of adjacent Z layouts of the cube to be moved in the source Nz cube, that is, the interval between the start address of the first block Z layout cube and the start address of the second Z layout cube in the following figure is 64 \* C0\_Size.
- dst_stride = 64 \* C0, indicating the offset of the start address of adjacent Z layouts in the destination Nz cube. This stride is applied within each UB respectively, not the distance between the address spaces of the two UBs.

Split in the M direction:

- n_size = 32, indicating that the size of the cube to be moved in the source Nz cube in the N direction is 32 elements.
- m_size = 48, indicating that the complete source cube M is 48; after splitting, each UB receives 24 rows. The number of rows after splitting must not be used as the source m_size.
- src_stride = 64, indicating the offset of the start address of the layout of adjacent Z layouts of the cube to be moved in the source Nz cube, that is, the interval between the start address of the first block Z layout cube and the start address of the second Z layout cube in the following figure is 64 \* C0\_Size.
- dst_stride = 40 \* C0, indicating the offset of the start address of adjacent Z layouts in the destination Nz cube, that is, the interval between the start address of the first Z layout and the start address of the second Z layout in UB0 (or UB1) in the following figure is 40 \* 16 elements.

**Figure 1** Nz2Nz dual-target move mode setting diagram

![](../../../../figures/nz2nz_l0c2ub_dual_dst_c_api.png)

Enabling dual-target mode in Nz2ND mode is shown in the following figure. It is divided into splitting by the M dimension and splitting by the N dimension. When splitting by the M dimension, M must be a multiple of 2; when splitting by the N dimension, N must be a multiple of 32:

- nd_num = 2, indicating that the number of source Nz cubes is 2. The red box area in the figure is cube 1, and the blue box area is cube 2.
- n_size = 32, indicating that the size of the source Nz cube (the red box area or the blue box area in the figure) in the N direction is 32 elements.
- m_size = 48, indicating that the size of the source Nz cube in the M direction is 48 elements.
- src_stride = 64, indicating the offset of the start address of adjacent Z layouts in the source Nz cube, that is, the interval between the start address of the light-colored Z layout cube on the left and the start address of the dark-colored Z layout cube on the right in the red box area in the following figure is 64 \* C0\_Size.
- dst_stride = 64, indicating that the number of elements in each row of the destination ND cube is 64.
- src_nd_stride = 240 , indicating that the interval between the start addresses of different Nz cubes is 240 \* C0\_Size.
- dst_nd_stride  = 4096, indicating that the offset between the start addresses of adjacent destination ND cubes is 4096 elements.

**Figure 2** Nz2ND dual-target move-out mode setting diagram

![](../../../../figures/nz2nd_l0c2ub_dual_dst_c_api.png)

In the figure, `nd_num`, `src_nd_stride`, and `dst_nd_stride` correspond to `matrix_num`, `src_nz_matrix_stride`, and `dst_matrix_stride` of [asc_set_l0c_copy_nz_para](../cube_store_aux_config/asc_set_l0c_copy_nz_para.md), respectively. In this example, the values are 2, 240, and 4096. `asc_copy_l0c2ub` selects the split direction through `asc_dual_dst_mode::DUAL_DST_SPLIT_M` or `DUAL_DST_SPLIT_N`. In the Nz output example, C0 is 16, and `dst_stride` is counted by target elements.
