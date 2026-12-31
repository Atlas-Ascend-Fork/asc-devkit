# NZ2DN

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T14:56:45.129Z pushedAt=2026-12-29T08:12:46.111Z nl=2 -->

## Feature Description

During the move-out process of cube computation, the core function of Nz2DN is to transform an Nz-format cube into a DN-format cube.

The Nz2DN conversion process can be described by the following pseudocode:

```cpp
for (int h = 0; h < matrix_num; h++) {
    src_tmp3_addr = src + h * 16 * sizeof(src_element) * src_nz_matrix_stride;
    dst_tmp3_addr = dst + h * sizeof(dst_element) * dst_matrix_stride;
    for (int i = 0; i < ((n_size + 15) / 16); i++) {
        src_tmp2_addr = src_tmp3_addr + i * sizeof(src_element) * 16 * src_stride;
        dst_tmp2_addr = dst_tmp3_addr + i * sizeof(dst_element) * 16 * dst_stride;
        for (int j = 0; j < 16; j++) {
            if (i * 16 + j < n_size) {
                src_block_addr = src_tmp2_addr + j * sizeof(src_element);
                dst_block_addr = dst_tmp2_addr + j * sizeof(dst_element) * dst_stride;
                for (int k = 0; k < m_size; k++) {
                    src_ele_addr = src_block_addr + k * sizeof(src_element) * 16 * src_nz_fractal_stride;
                    dst_ele_addr = dst_block_addr + k * sizeof(dst_element);
                }
            }
        }
    }
}
```

The parameters used in the pseudocode are described as follows:

- src indicates the start address of the source operand to be moved.
- dst indicates the start address of the destination operand to be moved.
- The start address of each Nz cube of the source operand is src\_tmp3\_addr.
- The start address of each DN cube of the destination operand is dst\_tmp3\_addr.
- The source operand Nz cube uses each 16 columns as a group of data, and the start address of each group of data is src\_tmp2\_addr.
- The destination operand DN cube uses each 16 rows as a group of data, and the start address of each group of data is dst\_tmp2\_addr.
- In each group of data of the above source Nz cube, each column of elements is then used as a group of data, and the start address of each group of data is src\_block\_addr.
- In each group of data of the above source DN cube, each row of elements is then used as a group of data, and the start address of each group of data is dst\_block\_addr.
- src\_ele\_addr is the address of each element in one column of the Nz cube, and dst\_ele\_addr is the address of each element in one row of the DN cube. The two have a one-to-one correspondence, which completes the Nz2DN format conversion.

The following parameters are user-configurable parameters of Nz2DN. For their meanings and value ranges, see [asc_copy_l0c2gm](../cube_compute_store/asc_copy_l0c2gm_arch_3510.md):

- matrix_num indicates the number of cubes to be transformed by Nz2DN.
- m_size and n_size indicate the dimensions of the cube in the m direction and n direction, respectively.
- src_stride indicates the interval between start addresses of adjacent Z arrangements in the source Nz cube, with the unit of C0\_Size.
- dst_stride indicates the number of elements in each row of the destination DN cube, with the unit of element.
- src_nz_matrix_stride indicates the interval between start addresses of different source Nz cubes, with the unit of C0\_Size.
- dst_matrix_stride indicates the interval between start addresses of adjacent destination DN cubes, with the unit of element.
- src_nz_fractal_stride indicates the address offset of adjacent rows in the source cube Nz fractal, with the unit of C0\_Size.

<!-- npu="950" id1 -->
This feature applies to Ascend 950PR&950DT products. Taking [asc_copy_l0c2gm](../cube_compute_store/asc_copy_l0c2gm_arch_3510.md) as an example, it is enabled through `enable_nz2dn`; the number of cubes and the cube interval are configured by [asc_set_l0c_copy_nz_para](../cube_store_aux_config/asc_set_l0c_copy_nz_para.md), and the source Nz fractal row interval is configured by [asc_set_l0c_copy_channel_para](../cube_store_aux_config/asc_set_l0c_copy_channel_para.md). For the mutual exclusion between channel split/merge and [dual-target mode](L0C_to_UB_dual_target_mode.md), see the feature constraints below.
<!-- end id1 -->

## Constraints

- When Channel Split/Channel Merge (Nz2Nz) is enabled, this feature is unavailable.
- When dual-target mode is enabled for moving data from the L0C Buffer to the Unified Buffer (UB), this feature is unavailable.
- The addresses of the target operands must not overlap.

## Usage Example

As shown in the following figure, there are two Nz-format cubes in the L0C Buffer. Each cube has a dimension of 32 in the N direction and 48 in the M direction. After Nz2DN conversion, the data format is changed to the arrangement shown in the right part.

**Figure 1** Nz2DN diagram

![](../../../../figures/fixpipe_nz2dn_c_api.png)

For this scenario, the correspondence between the parameters in the figure and the C API configuration is as follows:

- matrix_num = 2, indicating that the number of cubes to be transformed by Nz2DN is 2.
- n_size = 32, indicating that the size of the source Nz cube in the N direction is 32 elements.
- m_size = 48, indicating that the size of the source Nz cube in the M direction is 48 elements.
- src_stride = 80, indicating that the interval between start addresses of adjacent Z arrangements in the source Nz cube is 80 \* C0\_Size\(C0\_Size = 16\*sizeof\(T\), where T is the data type of the operand, \) bytes.
- dst_stride = 80, indicating that the number of elements in each row of the destination DN cube is 80.
- src_nz_matrix_stride = 240, indicating that the interval between start addresses of different source Nz cubes is 240 \* C0\_Size.
- dst_matrix_stride = 48 \* 80, indicating that the interval between start addresses of adjacent destination DN cubes is 48 \* 80 = 3840 elements, where 48 is the number of rows between start addresses of the destination cubes, and 80 is dst_stride (the number of elements in each row).
- src_nz_fractal_stride = 1: indicating that the address offset of adjacent rows in the source cube Nz fractal is 1 \* C0\_Size.
