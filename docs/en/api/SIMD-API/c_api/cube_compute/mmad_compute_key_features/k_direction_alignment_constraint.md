# K-Direction Alignment Constraints

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:00:20.743Z pushedAt=2026-12-28T11:33:30.547Z nl=2 -->

**Feature Description:**

<!-- npu="910b,A3" id1 -->
On Atlas A2 products/Atlas A3 products, the asc_mmad API supports enabling this feature.
<!-- end id1 -->

<!-- npu="950" id2 -->
On Ascend 950PR&950DT products, the L0A Buffer uses Nz arrangement rather than Zz arrangement. In the scenario of A cube transpose with non-aligned float data type, the L0A Buffer is 8-aligned in the K direction, and there is no need to enable this feature to ensure computation correctness.
<!-- end id2 -->

<!-- npu="910b,A3" id3 -->
The core function of K-direction alignment is to control, through the k_direction_align parameter, the alignment of the L0A Buffer and L0B Buffer cubes in the K direction when the float data type is used (other data types do not need to pay attention to this feature).

When k_direction_align = true is set, the cube in the L0A Buffer/L0B Buffer will align the K direction to `ceil\(K/16\)\*16`.

![Schematic diagram of K-direction alignment](../../../../figures/mmad_kdirectionalign_c_api.png)

For example, when K=44 and K=36, both are aligned to 48. In this case, for K=44, all 12 fractal blocks in the L0A Buffer/L0B Buffer are fully read into the CUBE; for K=36, although it is also aligned to 48, only 10 of the fractal blocks are read into the CUBE.

![Schematic diagram of K-direction alignment to 48](../../../../figures/kdirectionalign_k_is36.png)

When `k_direction_align = false` is set, the cube in the L0A Buffer/L0B Buffer will align the K direction to `ceil\(K/8\)\*8`.

For example, when K=44, it is aligned to 48, while when K=36, it is aligned to 40. In this case, for K=44, all 12 fractal blocks in the L0A Buffer/L0B Buffer are fully read into the CUBE; for K=36, all 10 fractal blocks in the L0A Buffer/L0B Buffer are read into the CUBE.

![Schematic diagram of K-direction alignment to 40](../../../../figures/kdirectionalign_k_is36_false.png)

1. In the scenario of A cube non-transpose, there is no need to enable k_direction_align.

2. In the scenario of A cube transpose, k_direction_align needs to be enabled.

When the input needs to be transposed, for example, the original cube A has dimensions K×M. After being moved into the L1 Buffer, its storage form changes to Nz arrangement (essentially still K×M). In this case, the cube move-in API with transpose capability should be called. The internal implementation of this API is shown in the following figure: 16-alignment is performed in the K direction (as shown in the left figure). After the transpose is completed, the data is presented in the Zz fractal form as shown in the right figure and stored in the L0A Buffer. To avoid reading invalid data, the k_direction_align parameter can be enabled to read only the valid fractal data.

![Schematic diagram of K-direction alignment transpose](../../../../figures/kdirectionalign_demo.png)

<!-- npu="A3,910b" id4 -->
This parameter is provided in the corresponding overloads of [asc_mmad](../mmad_compute/asc_mmad.md) for the Atlas A3 products and Atlas A2 products. For the fractal arrangement of cubes A and B, see [Key Fractal Format Details](../cube_compute_fractal_intro/key_fractal_format_details.md). For transpose move-in, see [asc_copy_l12l0a_trans](../../cube_datamove/cube_compute_load/asc_copy_l12l0a_trans.md).
<!-- end id4 -->

**Usage Example:**

```cpp
asc_mmad(c, a, b, m, k, n, asc_unit_flag_mode::DISABLE,
         true /* k_direction_align */, false, true);
```
<!-- end id3 -->
