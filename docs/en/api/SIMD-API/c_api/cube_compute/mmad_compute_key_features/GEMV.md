# GEMV

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T06:58:25.474Z pushedAt=2026-12-28T11:33:30.538Z nl=2 -->

**Description:**

The core feature of GEMV is as follows: when the M dimension of cube A is 1, the API automatically enables the GEMV feature, and the operation degenerates into the multiplication between a 1×K row vector and a K×N cube.

<!-- npu="950" id1 -->
For the Ascend 950PR&950DT products, this feature can be disabled by setting the disable_gemv parameter of asc_mmad to true.
<!-- end id1 -->

For computation parameters, see [asc_mmad](../mmad_compute/asc_mmad.md). For the API that moves the input vector, see [asc_copy_l12l0a](../../cube_datamove/cube_compute_load/asc_copy_l12l0a.md). For the organization of the result storage space, see [L0C Buffer Memory Structure Introduction](../../cube_datamove/cube_compute_store/L0C_memory_structure_intro.md).

**Constraints:**

1. The 1×K cube A must satisfy 512B address alignment, and the K data elements are stored contiguously. Taking the half type as an example, when K=256, the software side can view it as a 16\*16 block. After m=1 is configured, the hardware parses it as a 1\*256 vector. The 256 half data elements can be moved from the L1 Buffer to the L0A Buffer through the asc_copy_l12l0a API.

2. Cube C is a (1\*N) vector. When a 1×N vector is divided into multiple 1×16 sub-vectors, each sub-vector occupies 1024B in the L0C Buffer, but the valid data only occupies the lowest 64B. For example, when N=50, the vector is divided into 4 1\*16 sub-vectors, occupying 4\*1024B = 4096B, where each sub-vector can hold 64B and the four blocks can hold 256B. When N=50, the logical valid data is 50×4B=200B.

**Figure 1** GEMV mode, matrix multiplication schematic diagram

![GEMV mode - matrix multiplication schematic diagram](../../../../figures/mmad_gemv.png "GEMV mode - matrix multiplication schematic diagram")

**Advantages:**

When GEMV mode is enabled, the matrix multiplication processes the M direction as an unaligned scenario. Compared with the unaligned processing method, GEMV mode moves less data and reduces the move overhead. The following uses a matrix multiplication example with M=1, K=256, N=32, and the left and right cube data type of half for description.

- GEMV mode

    When cube A is moved from the L1 Buffer to the L0A Buffer, the 1\*256 vector is processed as a 16\*16 cube, and the asc_copy_l12l0a API is called once to complete the move of a 16\*16 fractal-sized cube. The move of cube B and the matrix multiplication computation are the same as in the basic scenario, as shown in the following figure.

    **Figure 2** Matrix multiplication computation schematic diagram in GEMV mode with M=1

    ![Matrix multiplication computation schematic diagram in GEMV mode with M=1](../../../../figures/mmad_gemv_compare.png "Matrix multiplication computation schematic diagram in GEMV mode with M=1")

- Non-GEMV mode

    When cube A is moved from the L1 Buffer to the L0A Buffer, the 1\*256 vector is processed as unaligned cube data, and the M direction is aligned to 32 bytes before the move. In the figure, K/16=16 input fractals need to be covered, and the moved data size increases accordingly. The fractal count is not equal to the number of C API calls. The number of calls must be determined based on the stride and repeat parameters of the selected move API, as shown in the following figure.

    **Figure 3** Matrix multiplication computation schematic diagram in non-GEMV mode with M=1

    ![Matrix multiplication computation schematic diagram in non-GEMV mode with M=1](../../../../figures/mmad_nongemv_compare.png "Matrix multiplication computation schematic diagram in non-GEMV mode with M=1")

**Usage Example:**

**Table 1** Example configuration description

| Cube | Dimension Size | Data Type |
| --- | --- | --- |
| A | 1 * 4096 | half |
| B | 4096 * 256 | half |
| C | 1 * 256 | float |

Cube A is a 1\*4096 vector, which is moved to the L0A Buffer through asc_copy_l12l0a. Cube C is a 1\* 256 vector, which can be divided into 16 sub-vectors of 1 \* 16, occupying 16 \* 1024B = 16384B\(f162f32\), where the valid data is only 16 \* 64B = 1024B.

**Figure 4** GEMV mode matrix multiplication schematic diagram

![GEMV mode - matrix multiplication schematic diagram - demo](../../../../figures/mmad_gemv_demo.png "GEMV mode - matrix multiplication schematic diagram - demo")

```cpp
// m = 1. Enable the GEMV feature.
asc_mmad(c, a, b, 1, k, n, asc_unit_flag_mode::DISABLE,
         false, false, true);
```

<!-- npu="950" id3 -->
For the Ascend 950PR&950DT products, this feature can be disabled by setting the disable_gemv parameter of asc_mmad to true, as shown in the following example:

```cpp
asc_mmad(c, a, b, 1, k, n, asc_unit_flag_mode::DISABLE,
         true /* disable_gemv */, false, true);
```
<!-- end id3 -->
