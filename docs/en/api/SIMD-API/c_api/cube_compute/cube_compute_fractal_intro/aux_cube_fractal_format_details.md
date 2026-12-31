# Auxiliary Cube Fractal Format Details

<!-- npu="950" id1 -->
<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T06:53:51.175Z pushedAt=2026-12-28T11:33:30.531Z nl=1 -->

## MX Coefficient Cube

For Ascend 950PR&950DT products:

Floating-point numbers are widely used in scientific computing, image processing, neural networks, and other fields. Taking AI training as an example, existing floating-point formats either have an insufficient numerical range or low precision, which affects the convergence speed and performance of models. Meeting both the numerical range and precision requirements at the same time would lead to excessive memory usage, thereby increasing the cost of data storage and transmission. To address this, the industry has proposed a new floating-point format: the Microscaling (MX) format. Floating-point numbers in the MX format can support AI training and inference at lower bit widths while consuming less memory. Data formats compliant with the MX standard can achieve robust AI training and inference model precision when using 8 bits or fewer.

The MX format is a block data format. Multiple data elements can form a block (or a group), and data is organized in units of blocks. Data in the MX format consists of three parts:

- A shared scaling factor X with a bit width of w bits;
- Private elements P<sub>i</sub> with a bit width of d bits;
- A block size k, which indicates how many low-bit data elements form a block;

All k elements P<sub>i</sub> have the same bit width and data type and share a single scaling factor X. Each block containing k elements can be encoded using (w+k\*d) bits. The data type of the elements and the scaling factor can be selected independently.

The following figure shows the data structure of floating-point numbers in the MX format. S, E, and M represent the sign, exponent, and mantissa fields of a floating-point number, respectively. The shared scaling factor X is a scaling factor applied to the entire data block, and it determines the dynamic range of all elements in the data block. By introducing a shared scaling factor, data in the MX format can flexibly represent data of different ranges while maintaining a low bit width. The block size k refers to the number of low-bit data elements that form a data block (or group). A private element P<sub>i</sub> refers to each low-bit data element in the data block. After being adjusted by the scaling factor X, these elements jointly represent a high-precision floating-point number or integer.

**Figure 1** MX format composition  
![](../../../../figures/mx_format.png "MX format composition")

MX matrix multiplication is matrix multiplication with a quantization coefficient X, that is, both the left cube and the right cube have corresponding quantization coefficient cubes, namely the left quantization coefficient cube scaleA and the right quantization coefficient cube scaleB. The computation formula is: C = \(scaleA ⊗ A\) \* \(scaleB ⊗ B\) + Bias, where "⊗" represents broadcast multiplication. When the left/right cube is multiplied by the left/right quantization coefficient cube, every 32 elements in the K direction share one quantization factor. As shown in the figure below, A is the left cube with shape \[M, K\]; scaleA is the left quantization coefficient cube with shape \[M, K/32\]; B is the right cube with shape \[K, N\]; and scaleB is the right quantization coefficient cube with shape \[K/32, N\].

**Figure 2** MX matrix multiplication  
![](../../../../figures/mx_matrix_computation_demo.png "MX matrix multiplication")

- **Introduction to MX scaleA Coefficient Cube Fractals**

  - **Physical position:** Global Memory/L1 Buffer/Unified Buffer (UB): stores the offline/online generated left cube quantization coefficient data.

  - **Design principle:** In MX matrix multiplication, the A cube and the scaleA cube are mapped one-to-one to physical addresses. The asc_copy_l12l0a_mx/asc_copy_l12l0b_mx (coefficient movement) API requires that the scaleA cube on the L1 Buffer satisfy the row-read requirement. Therefore, on the L1 Buffer, the scaleA cube is in the row-major small-z large-Z layout (Zz).

  - **Format conversion process:** Assume the original A cube size is (M, K). The corresponding scaleA cube size is (M, K/32). The scaleA cube is divided into M1 \* K1 fractals, arranged in row-major order and shaped like a Z glyph. Each fractal contains M0 \* K0 elements, arranged in row-major order and shaped like a Z glyph. Therefore, this data format is called the Zz format. Here, \(M0, K0\) represents the shape of a fractal. Its fractal must remain consistent with the physical memory layout of the L0A_MX Buffer, and the data type must be fp8_e8m0_t with a shape of 16x2.

      The conversion process is expressed by the following formula:

      ```text
      (…, B, M, K/32)->pad->(…, B, M1 * M0, K1 * K0)->reshape->(…, B, M1, M0, K1, K0)->transpose->(…, B, M1, K1, M0, K0)
      ```

  - **Fractal size constraint:** The data type is fp8\_e8m0\_t, and the fractal size is 16x2 (M0, K0).

    As shown in the figure below, if the scaleA cube on the GM is in ND layout, it can be moved to the L1 Buffer through the ND2Nz.b16/DN2Nz.b16 instructions to ensure that the fractal on the L1 Buffer is in Zz layout, satisfying the asc_copy_l12l0a_mx/asc_copy_l12l0b_mx (coefficient movement) API requirement.

    **Figure 3** Layout format of the scaleA cube at different positions  
    ![](../../../../figures/mx_scaleA_format.png "Layout format of the scaleA cube at different positions")

- **Introduction to MX scaleB Coefficient Cube Fractals**

  - **Physical position:** Global Memory/L1 Buffer/UB: stores the offline/online generated right cube quantization coefficient data.

  - **Design principle:** In MX matrix multiplication, the B cube and the scaleB cube are mapped one-to-one to physical addresses. The asc_copy_l12l0a_mx/asc_copy_l12l0b_mx (coefficient movement) API requires that the scaleB cube on the L1 Buffer satisfy the column-read requirement. Therefore, on the L1 Buffer, the scaleB cube is in the column-major large-N small-n layout (Nn).

  - **Format conversion process:** Assume the original B cube size is (K, N). The corresponding scaleB cube size is (K/32, N). The scaleB cube is divided into K1 \* N1 fractals, arranged in column-major order and shaped like an N glyph. Each fractal contains K0 \* N0 elements, arranged in column-major order and shaped like an n glyph. Therefore, this data format is called the Nn format. Here, (K0, N0) represents the shape of a fractal. Its fractal must remain consistent with the physical memory layout of the L0B_MX Buffer, and the data type must be fp8_e8m0_t with a shape of 2x16.

      The conversion process is expressed by the following formula:

      ```text
      (…, B, K/32, N)->pad->(…, B, K1 * K0, N1 * N0)->reshape->(…, B, K1, K0, N1, N0)->transpose->(…, B, N1, K1, N0, K0)
      ```

  - **Fractal size constraint:** The data type is fp8\_e8m0\_t, and the fractal size is 2x16 (K0, N0).

    As shown in the figure below, if the scaleB cube on the Global Memory (GM) is in ND layout, it can be moved to the L1 Buffer through the ND2Nz.b16/DN2Nz.b16 instructions to ensure that the fractal on the L1 Buffer is in Nn layout, satisfying the asc_copy_l12l0a_mx/asc_copy_l12l0b_mx (coefficient movement) API requirement.

    **Figure 4** Layout format of the scaleB cube at different positions  
    ![](../../../../figures/mx_scaleB_format.png "Layout format of the scaleB cube at different positions")

For the coefficient movement API, see [asc_copy_l12l0a_mx](../../cube_datamove/cube_compute_load/asc_copy_l12l0a_mx.md) and [asc_copy_l12l0b_mx](../../cube_datamove/cube_compute_load/asc_copy_l12l0b_mx.md).
<!-- end id1 -->

<!-- npu="A3,910b" id2 -->

## 4:2 Sparse Index Cube

For Atlas A2 products and Atlas A3 products:

- Definition: The index cube generated during the densification process of the original B cube. Assume that every 4 elements of the original B cube contain at least 2 zero elements. The densified B cube is a dense cube that filters out the 2 zeros.
- Scenario: It usually resides in the Global Memory (GM). Before performing sparse matrix operations, it usually needs to be generated offline and converted to the large-Z small-n format (Zn) to adapt to the Cube unit.
- Generation process: The index cube generated during the densification process is shown in the figure below. Assume that every 4 elements of the original B cube contain at least 2 zero elements. The densified B cube is a dense cube that filters out the 2 zeros. For every 4 elements in the original cube B, 2 two-bit indices are generated in the index cube and encoded according to the following rules. The indices must be within the range of \{0, 1, 2\}.

    **Figure 5** Index generation  
    ![](../../../../figures/index_generation.png "Index generation")
  - The first index indicates the relative position of the first nonzero element among the first 3 elements.
  - The second index indicates the relative position of the second nonzero element among the last 3 elements.
  - One uint8 element in the index cube is composed of 4 uint2\_t. For example, in the figure above, the generated index data is 1 2 0 1. The layout of the index data in the Global Memory (GM) address from high-order bits to low-order bits is 1 0 2 1, where 1 0 2 1 (corresponding to the first four bits 1 2 0 1 of the index cube) is one uint8\_t.

**Figure 6** Densified B cube  
![](../../../../figures/density_B_matrix_demo.png "Densified B cube")

Here, "densification" refers to 4-select-2 compression: for every 4 original elements, 2 storage slots are retained and the position indices are recorded. The densified B cube mentioned below is the compressed B cube. For specific rules, refer to the following table, where "-" indicates that the value at that position is not of concern because it is filtered out during the subsequent Sparse asc_mmad computation.

<table><thead>
<tr><th>Example</th><th>B cube element 0</th><th>B cube element 1</th><th>B cube element 2</th><th>B cube element 3</th><th>Index data 0</th><th>Index data 1</th>
</tr></thead><tbody>
<tr><td rowspan="6">Two nonzero elements within four elements</td>
<td>0</td><td>0</td><td>X</td><td>Y</td><td>2'b10</td><td>2'b10</td></tr>
<tr><td>0</td><td>X</td><td>0</td><td>Y</td><td>2'b01</td><td>2'b10</td></tr>
<tr><td>X</td><td>0</td><td>0</td><td>Y</td><td>2'b00</td><td>2'b10</td></tr>
<tr><td>0</td><td>X</td><td>Y</td><td>-</td><td>2'b01</td><td>2'b01</td></tr>
<tr><td>X</td><td>0</td><td>Y</td><td>-</td><td>2'b00</td><td>2'b01</td></tr>
<tr><td>X</td><td>Y</td><td>-</td><td>-</td><td>2'b00</td><td>2'b00</td></tr>
<tr><td rowspan="4">One nonzero element within four elements</td>
<td>0</td><td>0</td><td>0</td><td>X</td><td>2'b00</td><td>2'b10</td></tr>
<tr><td>0</td><td>0</td><td>X</td><td>0</td><td>2'b10</td><td>2'b00</td></tr>
<tr><td>0</td><td>X</td><td>0</td><td>0</td><td>2'b01</td><td>2'b00</td></tr>
<tr><td>X</td><td>0</td><td>0</td><td>0</td><td>2'b00</td><td>2'b00</td></tr>
<tr><td>No nonzero element within four elements</td>
<td>0</td><td>0</td><td>0</td><td>0</td><td>2'b00</td><td>2'b00</td>
</tr></tbody></table>

- **Physical position:** GM/L1 Buffer: stores the offline-generated index cube data.

- **Design principle:** Column-read requirement: In sparse matrix multiplication, the B cube and the Index cube are mapped one-to-one to physical addresses. The asc_copy_l12l0b_sparse instruction requires that the B cube and the Index cube on the L1 Buffer satisfy the column-read requirement. Therefore, on the GM/L1 Buffer, the Index cube is in the column-major large-Z small-n layout (Zn).

- **Format conversion process:** Assume the original B cube size is (K, N). After 4-select-2 densification, the B cube and the Index cube size is (K/2, N). The Index cube is divided into K1 \* N1 fractals, arranged in row-major order and shaped like a Z glyph. Each fractal contains N0 \* K0 elements, arranged in column-major order and shaped like an N glyph. Therefore, this data format is called the Zn format. Here, \(N0, K0\) represents the shape of a fractal. Its fractal must remain consistent with the B cube fractal. The B cube data type is int8\_t, and its small fractal shape is 16\*32. In the Index cube fractal, each uint8\_t data is composed of 4 uint2\_t elements concatenated together, and its elements correspond one-to-one to the addresses of the B cube elements. Therefore, the fractal shape is also 16\*32, but the size is 128 Byte.

    The conversion process is expressed by the following formula:

    ```text
    (…, B, K/2, N)->pad->(…, B, K1 * K0, N1 * N0)->reshape->(…, B, K1, K0, N1, N0)->transpose->(…, B, K1, N1, N0, K0)
    ```

- **Fractal size constraint:** When stored as the uint8 data type, the fractal size is 16x8 (N0, K0).
<!-- end id2 -->

When preparing the Bias cube, for the movement API, see [asc_copy_l12bt](../../cube_datamove/cube_compute_load/asc_copy_l12bt.md). For how Bias participates in computation, see [asc_mmad](../mmad_compute/asc_mmad.md). The Scale cube is used for [asc_mmad_mx](../mmad_compute/asc_mmad_mx.md). For moving in and computing the sparse weights and the index cube, see [asc_copy_l12l0b_sparse](../../cube_datamove/cube_compute_load/asc_copy_l12l0b_sparse.md) and [asc_mmad_sparse](../mmad_compute/asc_mmad_sparse.md), respectively.
