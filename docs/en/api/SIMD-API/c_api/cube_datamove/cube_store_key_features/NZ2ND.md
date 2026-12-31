# NZ2ND

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:42:14.343Z pushedAt=2026-12-28T11:33:30.608Z nl=2 -->

## Feature Description

When a cube is moved out, the Nz2ND function converts the cube from Nz format to ND format.

The Nz2ND conversion process can be referenced in the following pseudocode (all addresses are counted in bytes, and src_matrix_stride_64b is a unified 64B stride notation used to uniformly describe the source cube stride):

```cpp
for (i = 0; i < matrix_num; i++) {
    // fractal_size = 16 * sizeof(L0C_element)
    src_temp_nd_addr = src + src_matrix_stride_64b * fractal_size * i;
    dst_temp_nd_addr = dst + dst_matrix_stride * sizeof(dst_element) * i;
    for (j = 0; j < m_size; j++) {
        src_temp_n_addr = src_temp_nd_addr + j * 16 * sizeof(L0C_element);
        dst_temp_n_addr = dst_temp_nd_addr + j * dst_stride * sizeof(dst_element);
        for (k = 0; k < ((n_size + 15) / 16); k++) {
            src_block_addr = src_temp_n_addr + k * src_stride * 16 * sizeof(L0C_element);
            dst_block_addr = dst_temp_n_addr + k * 16 * sizeof(dst_element);
        }
    }
}
```

The parameters used in the pseudocode are described as follows:

- src indicates the start address of the source operand to be moved.
- dst indicates the start address of the destination operand to be moved.
- The start address of each Nz cube in the source operand is src\_temp\_nd\_addr.
- The start address of each ND cube in the destination operand is dst\_temp\_nd\_addr.
- The start address of each row in each Nz cube in the source operand is src\_temp\_n\_addr.
- The start address of each row in each ND cube in the destination operand is dst\_temp\_n\_addr.
- In each row, every 16 data elements form a data block. The start address of each data block in the source operand is src\_block\_addr, and the start address of each data block in the destination operand is dst\_block\_addr.

The following parameters are user-configurable parameters for Nz2ND. For their meanings and value ranges, see [C API move-out parameters](../cube_compute_store/asc_copy_l0c2gm.md):

- m_size and n_size indicate the dimensions of the cube in the m and n directions, respectively.
- src_stride indicates the stride between different Z fractal columns in the Nz cube, in units of C0\_Size.
- dst_stride indicates the stride between different rows in the target ND cube, in units of elements.
- matrix_num indicates the number of cubes to be converted by Nz2ND.
- src_matrix_stride_64b indicates the stride between different Nz cubes, in units of 64B, that is, 16×sizeof(L0C_element).
- dst_matrix_stride indicates the stride between different target ND cubes, in units of elements.

<!-- npu="A3,910b" id1 -->
Atlas A3 products and Atlas A2 products enable this feature through `nz2nd_en` of [asc_copy_l0c2gm (Atlas A3 products and Atlas A2 products)](../cube_compute_store/asc_copy_l0c2gm_arch_2201.md). The number of cubes and stride are configured by [asc_set_l0c_copy_params](../cube_store_aux_config/asc_set_l0c_copy_params.md).
<!-- end id1 -->
<!-- npu="950" id2 -->
Ascend 950PR&950DT products enable this feature through `enable_nz2nd` of [asc_copy_l0c2gm (Ascend 950PR&950DT products)](../cube_compute_store/asc_copy_l0c2gm_arch_3510.md), and configure the number of cubes and stride through [asc_set_l0c_copy_nz_para](../cube_store_aux_config/asc_set_l0c_copy_nz_para.md).
<!-- end id2 -->
Parameters of different architectures cannot be copied directly. In particular, the unit of the source cube stride must be verified.

## Constraints

- When the Channel Split/Channel Merge function (Nz2Nz) is enabled, this function is unavailable.
- The destination operand addresses must not overlap.

## Usage Example

As shown in the following figure, there are two cubes in Nz format in the L0C Buffer. Each cube has a dimension of 32 in the N direction and a dimension of 48 in the M direction. After Nz2ND conversion, the data format is changed to the layout shown in the right part.

**Figure 1** Nz2ND diagram

![](../../../../figures/fixpipe_nz2nd_c_api.png)

For this scenario, the correspondence between the parameters in the figure and the C API configuration is as follows:

- matrix_num = 2, indicating that the number of cubes to be converted by Nz2ND is 2.
- n_size = 32, indicating that the size of the source Nz cube in the N direction is 32 elements.
- m_size = 48, indicating that the size of the source Nz cube in the M direction is 48 elements.
- src_stride = 64, indicating that the stride between the start addresses of adjacent Z layouts in the source Nz cube is 64 \* C0\_Size\(C0\_Size = 16\*sizeof\(T\), where T is the data type of the operand, \) bytes.
- dst_stride = 64, indicating that the number of elements in each row of the destination ND cube is 64.
- src_matrix_stride_64b = 256, indicating that the stride between the start addresses of different Nz cubes is 256 \* C0\_Size bytes.
- dst_matrix_stride = 4096, indicating that the offset between the start addresses of adjacent destination ND cubes is 4096 elements.
