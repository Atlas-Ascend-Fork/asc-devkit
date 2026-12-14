# asc_copy_l12l0_mx Example

## Overview

This example shows how to use C APIs to transfer data from L1 to L0 for MX quantized matrix multiplication.

The inputs are FP4 or FP8 matrices A and B and their `fp8_e8m0_t` scale matrices. The example covers both transposed and non-transposed input layouts for A and B.

1. Use `asc_copy_l12l0a` and `asc_copy_l12l0b` or their `_transpose` variants to move matrix data to L0A and L0B.
2. Use `asc_copy_l12l0a_mx` and `asc_copy_l12l0b_mx` to load the corresponding scales into L0A_MX and L0B_MX.
3. Use `asc_mmad_mx` for MX matrix multiplication and `asc_copy_l0c2gm` to write the result to GM.

## Supported Products and CANN Versions

| Product | CANN Version |
|---------|-------------|
| Ascend 950PR and 950DT series | > CANN 9.3.0 |

## Directory Structure

```
├── asc_copy_l12l0_mx
│   ├── scripts
│   │   ├── gen_data.py             // Script for generating input data and ground truth data
│   │   └── verify_result.py        // Script for verifying whether output data matches ground truth data
│   ├── CMakeLists.txt              // Build project file
│   ├── data_utils.h                // Data read/write functions
│   ├── figures                     // Illustrations
│   ├── asc_copy_l12l0_mx.asc       // Ascend C example implementation and invocation
│   ├── README_en.md                // English example documentation
│   └── README.md                   // Chinese example documentation
```

## Example Description

### 1. Overall Flow

MX matrix multiplication follows the flow below.

```
GM (ND) --> L1 (Nz / Zz / Nn)
        --> L0A (Nz) / L0B (Zn) / L0A_MX (Zz) / L0B_MX (Nn)
        --> L0C (Nz) --> GM (ND)
```

1. **GM -> L1**. Use `asc_copy_gm2l1_nd2nz` for A and B data. Use `asc_copy_gm2l1_nd2nz` or `asc_copy_gm2l1_dn2nz` with a B16 view to arrange the scales in Zz and Nn. Pad the K tail with `asc_fill_l1`.
2. **L1 -> L0**. Select the matrix copies according to the input layouts and issue the corresponding MX copies for the scales. The MX copies use the layouts prepared in the GM-to-L1 step.
3. **Matrix multiplication**. Execute `asc_mmad_mx` with the loaded data and scales.
4. **L0C -> GM**. Use `asc_copy_l0c2gm` to write the valid result in row-major ND format.

`asc_sync_notify` and `asc_sync_wait` enforce the `PIPE_MTE2 -> PIPE_MTE1 -> PIPE_M -> PIPE_FIX` dependencies.

<a name="table1"></a>
<table border="2" align="center">
<caption style="font-weight: normal;">
    <span style="font-weight: bold; font-size: 1.2em;">Table 1: Data Layout Formats in Different Storage Units</span></caption>
  <tr>
    <td></td>
    <td align="center"><span style="font-weight: bold;">GM</span></td>
    <td align="center"><span style="font-weight: bold;">L1</span></td>
    <td align="center"><span style="font-weight: bold;">L0A</span></td>
    <td align="center"><span style="font-weight: bold;">L0A_MX</span></td>
    <td align="center"><span style="font-weight: bold;">L0B</span></td>
    <td align="center"><span style="font-weight: bold;">L0B_MX</span></td>
    <td align="center"><span style="font-weight: bold;">L0C</span></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">A Matrix</span></td>
    <td align="center">ND</td>
    <td align="center">Nz</td>
    <td align="center">Nz</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">B Matrix</span></td>
    <td align="center">ND</td>
    <td align="center">Nz</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">Zn</td>
    <td align="center">-</td>
    <td align="center">-</td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">scale A Matrix</span></td>
    <td align="center">ND</td>
    <td align="center">Zz</td>
    <td align="center">-</td>
    <td align="center">Zz</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">scale B Matrix</span></td>
    <td align="center">ND</td>
    <td align="center">Nn</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">Nn</td>
    <td align="center">-</td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">C Matrix</span></td>
    <td align="center">ND</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">-</td>
    <td align="center">Nz</td>
  </tr>
</table>

This example uses a fixed matrix multiplication specification of `[m, n, k] = [40, 50, 70]`, with output C matrix `[40, 50]`, float type, ND format. The `SCENARIO_NUM` build option selects the scenario. See [Table 2](#table2) for specific input shapes and L1 -> L0 transfer methods.

The six scenarios vary the input types, the A and B input layouts, and whether A transposition uses a loop. The transpose columns also describe the corresponding scale inputs. Scenarios 5 and 6 use a compact L0A stride with M aligned to 16.

<a name="table2"></a>
<table border="2" align="center">
<caption style="font-weight: normal;">
    <span style="font-weight: bold; font-size: 1.2em;">Table 2: Different scenario_num Values, Input Shapes, and L1 -> L0 Transfer Methods</span></caption>
  <tr>
    <td><span style="font-weight: bold;">scenario_num</span></td>
    <td><span style="font-weight: bold;">A / B Data Type</span></td>
    <td><span style="font-weight: bold;">A Matrix Type</span></td>
    <td><span style="font-weight: bold;">B Matrix Type</span></td>
    <td><span style="font-weight: bold;">Input Shape</span></td>
    <td><span style="font-weight: bold;">is_a_transpose</span></td>
    <td><span style="font-weight: bold;">is_b_transpose</span></td>
    <td><span style="font-weight: bold;">A Matrix Transfer</span></td>
    <td><span style="font-weight: bold;">B Matrix Transfer</span></td>
  </tr>
  <tr>
    <td><span style="font-weight: bold;">1</span></td>
    <td>FP4</td>
    <td>fp4x2_e1m2_t</td>
    <td>fp4x2_e2m1_t</td>
    <td>A [40, 70]<br>B [50, 70]<br>scale A [40, 4]<br>scale B [50, 4]</td>
    <td align="center">false</td>
    <td align="center">true</td>
    <td><code>asc_copy_l12l0a</code></td>
    <td><code>asc_copy_l12l0b</code></td>
  </tr>
  <tr>
    <td><span style="font-weight: bold;">2</span></td>
    <td>FP4</td>
    <td>fp4x2_e2m1_t</td>
    <td>fp4x2_e1m2_t</td>
    <td>A [70, 40]<br>B [70, 50]<br>scale A [2, 40, 2]<br>scale B [2, 50, 2]</td>
    <td align="center">true</td>
    <td align="center">false</td>
    <td><code>asc_copy_l12l0a_transpose</code></td>
    <td><code>asc_copy_l12l0b_transpose</code></td>
  </tr>
  <tr>
    <td><span style="font-weight: bold;">3</span></td>
    <td>FP8</td>
    <td>fp8_e4m3fn_t</td>
    <td>fp8_e5m2_t</td>
    <td>A [40, 70]<br>B [50, 70]<br>scale A [40, 4]<br>scale B [50, 4]</td>
    <td align="center">false</td>
    <td align="center">true</td>
    <td><code>asc_copy_l12l0a</code></td>
    <td><code>asc_copy_l12l0b</code></td>
  </tr>
  <tr>
    <td><span style="font-weight: bold;">4</span></td>
    <td>FP8</td>
    <td>fp8_e5m2_t</td>
    <td>fp8_e4m3fn_t</td>
    <td>A [70, 40]<br>B [70, 50]<br>scale A [2, 40, 2]<br>scale B [2, 50, 2]</td>
    <td align="center">true</td>
    <td align="center">false</td>
    <td><code>asc_copy_l12l0a_transpose</code></td>
    <td><code>asc_copy_l12l0b_transpose</code></td>
  </tr>
  <tr>
    <td><span style="font-weight: bold;">5</span></td>
    <td>FP4</td>
    <td>fp4x2_e2m1_t</td>
    <td>fp4x2_e1m2_t</td>
    <td>A [70, 40]<br>B [70, 50]<br>scale A [2, 40, 2]<br>scale B [2, 50, 2]</td>
    <td align="center">true</td>
    <td align="center">false</td>
    <td><code>asc_copy_l12l0a_transpose</code> (loop)</td>
    <td><code>asc_copy_l12l0b_transpose</code></td>
  </tr>
  <tr>
    <td><span style="font-weight: bold;">6</span></td>
    <td>FP8</td>
    <td>fp8_e5m2_t</td>
    <td>fp8_e4m3fn_t</td>
    <td>A [70, 40]<br>B [70, 50]<br>scale A [2, 40, 2]<br>scale B [2, 50, 2]</td>
    <td align="center">true</td>
    <td align="center">false</td>
    <td><code>asc_copy_l12l0a_transpose</code> (loop)</td>
    <td><code>asc_copy_l12l0b_transpose</code></td>
  </tr>
</table>

### 2. Scenario Description

The input shapes for each scenario are shown in [Table 2](#table2). This section only describes the differences in L1 -> L0 transfer, zero padding, and subsequent computation parameters between scenarios.

**Scenario 1: FP4 data type input, is_a_transpose=false, is_b_transpose=true**

- A matrix non-transposed input `[m, k]`, L1 -> L0A does not need transpose.
- B matrix transposed input `[n, k]`, L1 -> L0B does not need transpose.
- scale A input shape is `[m, scale_k]`, scale B input shape is `[n, scale_k]`.

<div align="center">
  <img src="figures/whole_process/B4_A_scaleA_.png" width="1000"><br>
  Figure 1: Scenario 1 MX matrix multiplication GM -> L1 -> L0A / L0A_MX flow diagram
</div>

<div align="center">
  <img src="figures/whole_process/B4_B_scaleB_NK.png" width="1000"><br>
  Figure 2: Scenario 1 MX matrix multiplication GM -> L1 -> L0B / L0B_MX flow diagram
</div>

**Scenario 2: FP4 data type input, is_a_transpose=true, is_b_transpose=false**

- A matrix transposed input `[k, m]`, L1 -> L0A needs transpose.
- B matrix non-transposed input `[k, n]`, L1 -> L0B needs transpose.
- scale A input shape is `[scale_pairs, m, 2]`, scale B input shape is `[scale_pairs, n, 2]`.
- The single transpose writes A to L0A with square tile alignment, so `asc_mmad_mx` needs to set `compute_m = a_l0_rows`, `asc_copy_l0c2gm` skips results from invalid fractals during transfer out.

<div align="center">
  <img src="figures/whole_process/B4_A_scaleA_trans_KM.png" width="1000"><br>
  Figure 3: Scenario 2 MX matrix multiplication GM -> L1 -> L0A / L0A_MX flow diagram
</div>

<div align="center">
  <img src="figures/whole_process/B4_B_scaleB_trans_KN.png" width="1000"><br>
  Figure 4: Scenario 2 MX matrix multiplication GM -> L1 -> L0B / L0B_MX flow diagram
</div>

**Scenario 3: FP8 data type input, is_a_transpose=false, is_b_transpose=true**

Similar to scenario 1, but data type is FP8.

- A and B matrix L1 -> L0 transfers both do not need transpose.
- scale A input shape is `[m, scale_k]`, scale B input shape is `[n, scale_k]`.
- In FP8 data type, when A matrix non-transposed input `[m, k]` and B matrix transposed input `[n, k]`, k is in col direction. `asc_copy_gm2l1_nd2nz` only aligns k direction to 32B. Need to flush k direction tail data to 0 on L1 to prevent dirty data from participating in computation.

<div align="center">
  <img src="figures/whole_process/B8_A_scaleA_.png" width="1000"><br>
  Figure 5: Scenario 3 MX matrix multiplication GM -> L1 -> L0A / L0A_MX flow diagram
</div>

<div align="center">
  <img src="figures/whole_process/B8_B_scaleB_NK.png" width="1000"><br>
  Figure 6: Scenario 3 MX matrix multiplication GM -> L1 -> L0B / L0B_MX flow diagram
</div>

**Scenario 4: FP8 data type input, is_a_transpose=true, is_b_transpose=false**

Similar to scenario 2, but data type is FP8.

- A matrix transposed input `[k, m]`, B matrix non-transposed input `[k, n]`, L1 -> L0 transfers both need transpose.
- scale A input shape is `[scale_pairs, m, 2]`, scale B input shape is `[scale_pairs, n, 2]`.
- The single transpose writes A to L0A with square tile alignment, so `asc_mmad_mx` needs to set `compute_m = a_l0_rows`.
- When A matrix transposed input `[k, m]` and B matrix non-transposed input `[k, n]`, both need to flush remaining dirty data in k direction to 0 on L1.

<div align="center">
  <img src="figures/whole_process/B8_A_scaleA_trans_KM.png" width="1000"><br>
  Figure 7: Scenario 4 MX matrix multiplication GM -> L1 -> L0A / L0A_MX flow diagram
</div>

<div align="center">
  <img src="figures/whole_process/B8_B_scaleB_trans_KN.png" width="1000"><br>
  Figure 8: Scenario 4 MX matrix multiplication GM -> L1 -> L0B / L0B_MX flow diagram
</div>

**Scenario 5: FP4 data type input, is_a_transpose=true, is_b_transpose=false**

- A matrix transposed input `[k, m]`, L1 -> L0A needs transpose, uses for loop to call `asc_copy_l12l0a_transpose` for transfer.
- The next iteration writes over the preceding tile’s unused M tail.
- B matrix non-transposed input `[k, n]`, L1 -> L0B needs transpose, calls `asc_copy_l12l0b_transpose` once.
- scale A input shape is `[scale_pairs, m, 2]`, scale B input shape is `[scale_pairs, n, 2]`.
- Both A and B matrices need to flush remaining dirty data in k direction to 0 on L1.

<div align="center">
  <img src="figures/whole_process/B4_A_scaleA_for_trans_KM.png" width="1000"><br>
  Figure 9: Scenario 5 MX matrix multiplication GM -> L1 -> L0A / L0A_MX flow diagram
</div>

<div align="center">
  <img src="figures/whole_process/B4_B_scaleB_trans_KN.png" width="1000"><br>
  Figure 10: Scenario 5 MX matrix multiplication GM -> L1 -> L0B / L0B_MX flow diagram
</div>

**Scenario 6: FP8 data type input, is_a_transpose=true, is_b_transpose=false**

Similar to scenario 5, but data type is FP8.

- A matrix transposed input `[k, m]`, L1 -> L0A needs transpose, uses for loop to call `asc_copy_l12l0a_transpose` for transfer, using a compact L0A stride along M.
- B matrix non-transposed input `[k, n]`, L1 -> L0B needs transpose, calls `asc_copy_l12l0b_transpose` once.
- scale A input shape is `[scale_pairs, m, 2]`, scale B input shape is `[scale_pairs, n, 2]`.
- Both A and B matrices need to flush remaining dirty data in k direction to 0 on L1.

<div align="center">
  <img src="figures/whole_process/B8_A_scaleA_for_trans_KM.png" width="1000"><br>
  Figure 11: Scenario 6 MX matrix multiplication GM -> L1 -> L0A / L0A_MX flow diagram
</div>

<div align="center">
  <img src="figures/whole_process/B8_B_scaleB_trans_KN.png" width="1000"><br>
  Figure 12: Scenario 6 MX matrix multiplication GM -> L1 -> L0B / L0B_MX flow diagram
</div>

### 3. Parameter Description

- `fractal_rows` and `fractal_cols` give the data fractal dimensions. An FP4 fractal is 16 × 64 and an FP8 fractal is 16 × 32. Both occupy 512B.
- `square_fractals = fractal_cols / fractal_rows` gives the number of fractals in a square transpose tile. The count is 4 for FP4 and 2 for FP8.
- `packed_m`, `packed_n`, and `packed_k` give the dimension in bytes for B8 copies. Each byte holds two FP4 elements or one FP8 element.
- `k_aligned = align_up(matrix_k, 64) = 128` is the K argument to matrix multiplication. `scale_pairs = k_aligned / 64 = 2` counts the scale pairs along K. Each scale applies to 32 K elements, so `scale_k = scale_pairs * 2 = 4`.
- `m_aligned` and `n_aligned` round M and N up to 16. `a_wide` and `b_wide` round M and N up to `fractal_cols`. `a_l0_rows` and `b_l0_cols` give the aligned M and N used by the L0A and L0B layouts.

<a name="table3"></a>
<table border="2" align="center">
<caption style="font-weight: normal;">
    <span style="font-weight: bold; font-size: 1.2em;">Table 3: Fractal Information for Different Data Types</span></caption>
  <tr>
    <td></td>
    <td align="center">Usage in this example</td>
    <td align="center"><code>fractal_rows × fractal_cols</code></td>
    <td align="center">Elements per fractal</td>
    <td align="center"><code>square_fractals</code></td>
    <td align="center"><code>packed_k</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">FP4</span></td>
    <td align="center">A / B matrix FP4 input</td>
    <td align="center">[16, 64]</td>
    <td align="center">1024</td>
    <td align="center">4</td>
    <td align="center"><code>ceil_div(k, 2)</code></td>
  </tr>
    <tr>
    <td align="center"><span style="font-weight: bold;">FP8</span></td>
    <td align="center">A / B matrix FP8 input</td>
    <td align="center">[16, 32]</td>
    <td align="center">512</td>
    <td align="center">2</td>
    <td align="center"><code>k</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">B16</span></td>
    <td align="center">scale matrix transferred using B16 view</td>
    <td align="center">[16, 16]</td>
    <td align="center">256</td>
    <td align="center">-</td>
    <td align="center">-</td>
  </tr>
</table>

### 4. Alignment Requirements

Tables 4 through 6 list the alignment requirements for data and scales in L1 and L0. K aligns to 64 for both data matrices. The input layout and transpose method determine the M and N alignment. In scenarios 5 and 6, the L0A stride uses M aligned to 16. The allocation includes room for the final square transpose tile to write its full tail.

<a name="table4"></a>
<table border="2" align="center">
<caption style="font-weight: normal;">
    <span style="font-weight: bold; font-size: 1.2em;">Table 4: A / B Matrix m-axis / n-axis Alignment Requirements on L1 (L1 Layout Format is Nz)</span></caption>
  <tr>
    <td></td>
    <td align="center"><span style="font-weight: bold;">FP4 (<code>square_fractals = 4</code>)</span></td>
    <td align="center"><span style="font-weight: bold;">FP8 (<code>square_fractals = 2</code>)</span></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">A matrix non-transposed input [m, k]</span></td>
    <td colspan="2" align="center"><code>m_alignment = fractal_rows</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">A matrix transposed input [k, m]</span></td>
    <td align="center" ><code>m_alignment = fractal_cols = 64</code></td>
    <td align="center" ><code>m_alignment = fractal_cols = 32</code></td>
  </tr>
    <tr>
    <td align="center"><span style="font-weight: bold;">B matrix non-transposed input [k, n]</span></td>
    <td align="center" ><code>n_alignment = fractal_cols = 64</code></td>
    <td align="center" ><code>n_alignment = fractal_cols = 32</code></td>
  </tr>
 <tr>
    <td align="center"><span style="font-weight: bold;">B matrix transposed input [n, k]</span></td>
    <td colspan="2" align="center"><code>n_alignment = fractal_rows</code></td>
  </tr>
</table>

<a name="table5"></a>
<table border="2" align="center">
<caption style="font-weight: normal;">
    <span style="font-weight: bold; font-size: 1.2em;">Table 5: A / B Matrix m-axis / n-axis Alignment Requirements on L0</span></caption>
  <tr>
    <td></td>
    <td align="center"><span style="font-weight: bold;">FP4 (<code>square_fractals = 4</code>)</span></td>
    <td align="center"><span style="font-weight: bold;">FP8 (<code>square_fractals = 2</code>)</span></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">A matrix non-transposed input [m, k], L1 -> L0A no transpose needed<br>(Scenario 1 / 3)</span></td>
    <td colspan="2" align="center"><code>m_alignment = fractal_rows</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">A matrix transposed input [k, m], L1 -> L0A transpose needed<br>(Scenario 2 / 4, single call)</span></td>
    <td align="center"><code>m_alignment = fractal_rows * square_fractals = 64</code></td>
    <td align="center"><code>m_alignment = fractal_rows * square_fractals = 32</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">A matrix transposed input [k, m], L1 -> L0A transpose needed<br>(Scenario 5 / 6, for loop call)</span></td>
    <td colspan="2" align="center"><code>m_alignment = fractal_rows</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">B matrix non-transposed input [k, n], L1 -> L0B transpose needed<br>(Scenario 2 / 4 / 5 / 6)</span></td>
    <td align="center"><code>n_alignment = fractal_rows * square_fractals = 64</code></td>
    <td align="center"><code>n_alignment = fractal_rows * square_fractals = 32</code></td>
  </tr>
 <tr>
    <td align="center"><span style="font-weight: bold;">B matrix transposed input [n, k], L1 -> L0B no transpose needed<br>(Scenario 1 / 3)</span></td>
    <td colspan="2" align="center"><code>n_alignment = fractal_rows</code></td>
  </tr>
</table>

<a name="table6"></a>
<table border="2" align="center">
<caption style="font-weight: normal;">
    <span style="font-weight: bold; font-size: 1.2em;">Table 6: scale A / scale B Matrix Alignment Requirements on Each Axis of L1 / L0</span></caption>
  <tr>
    <td></td>
    <td align="center"><span style="font-weight: bold;">scale A Matrix (L1 Layout Format is Zz)</span></td>
    <td align="center"><span style="font-weight: bold;">scale B Matrix (L1 Layout Format is Nn)</span></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">m-axis / n-axis Alignment</span></td>
    <td align="center"><code>m_aligned = align_up(m, fractal_rows)</code></td>
    <td align="center"><code>n_aligned = align_up(n, fractal_rows)</code></td>
  </tr>
  <tr>
    <td align="center"><span style="font-weight: bold;">k-axis Alignment</span></td>
    <td align="center"><code>scale_k = ceil_div(k, 64) * 2</code></td>
    <td align="center"><code>scale_k = ceil_div(k, 64) * 2</code></td>
  </tr>
</table>

### 5. GM to L1 (`asc_copy_gm2l1_nd2nz` / `asc_copy_gm2l1_dn2nz` / `asc_fill_l1`)

`asc_set_gm2l1_nz_para(1, 1, dst_c0_stride, 0)` configures a single matrix copy. Adjacent Nz rows are one 32B block apart, and `dst_c0_stride` is the distance between adjacent C0 column groups in 32B blocks. In `asc_copy_gm2l1_nd2nz` and `asc_copy_gm2l1_dn2nz`, `src_d_value` is in bytes and matrix dimensions are in elements of the pointer type.

Data copies use a B8 view and scale copies use a B16 view. `asc_sync_pipe(PIPE_MTE2)` completes the GM-to-L1 transfers before padding.

In `asc_fill_l1`, `blk_num` and `dst_gap` are in 32B units. For an outer K dimension, set `blk_num = k_aligned - matrix_k` and `dst_gap = matrix_k`, starting at `matrix_k * 32` bytes into the first C0 group. For a contiguous FP8 K dimension, set `blk_num = 1` and `dst_gap = 0` and repeat once per aligned row.

#### 5.1. A Matrix GM -> L1

##### 5.1.1. A Matrix GM Input is [m, k]

<div align="center">
  <img src="figures/GM2L1/FP4_A_GM2L1_MK.png" width="900"><br>
  Figure 13: FP4 data type, A matrix [m, k] input, GM -> L1, ND -> Nz
</div>

<div align="center">
  <img src="figures/GM2L1/FP8_A_GM2L1_MK.png" width="900"><br>
  Figure 14: FP8 data type, A matrix [m, k] input, GM -> L1, ND -> Nz
</div>

K is the contiguous axis. `asc_copy_gm2l1_nd2nz` reads `packed_k` bytes per row with an Nz C0 stride of `m_aligned`. FP8 scenario 3 needs one additional 32B column block. In FP4 scenario 1, rounding to 32B already aligns K to 64 elements.

```cpp
copy_data_to_l1((__cbuf__ uint8_t*)a_l1, a, matrix_m, packed_k, m_aligned);
asc_sync_pipe(PIPE_MTE2);
if constexpr (!is_fp4) {
    pad_inner_k((__cbuf__ uint8_t*)a_l1, m_aligned);
}
```

##### 5.1.2. A Matrix GM Input is [k, m]

<div align="center">
  <img src="figures/GM2L1/FP4_A_GM2L1_TRANS_KM.png" width="700"><br>
  Figure 15: FP4 data type, A matrix [k, m] input, GM -> L1, ND -> Nz
</div>

<div align="center">
  <img src="figures/GM2L1/FP8_A_GM2L1_TRANS_KM.png" width="700"><br>
  Figure 16: FP8 data type, A matrix [k, m] input, GM -> L1, ND -> Nz
</div>

K is the outer axis. Read `packed_m` bytes per row with a C0 stride of `k_aligned`. `asc_fill_l1` zeros rows 70 through 127 in each C0 column group. Each row occupies 32B within the group. The repeat count is `ceil_div(packed_m, 32)`.

```cpp
copy_data_to_l1((__cbuf__ uint8_t*)a_l1, a, matrix_k, packed_m, k_aligned);
asc_sync_pipe(PIPE_MTE2);
pad_outer_k((__cbuf__ uint8_t*)a_l1, packed_m);
```

#### 5.2. B Matrix GM -> L1

##### 5.2.1. B Matrix GM Input is [k, n]

<div align="center">
  <img src="figures/GM2L1/FP4_B_GM2L1_TRANS_KN.png" width="700"><br>
  Figure 17: FP4 data type, B matrix [k, n] input, GM -> L1, ND -> Nz
</div>

<div align="center">
  <img src="figures/GM2L1/FP8_B_GM2L1_TRANS_KN.png" width="700"><br>
  Figure 18: FP8 data type, B matrix [k, n] input, GM -> L1, ND -> Nz
</div>

K is the outer axis. Read `packed_n` bytes per row with a C0 stride of `k_aligned`. Zero rows 70 through 127 in each C0 column group with `ceil_div(packed_n, 32)` repeats.

```cpp
copy_data_to_l1((__cbuf__ uint8_t*)b_l1, b, matrix_k, packed_n, k_aligned);
asc_sync_pipe(PIPE_MTE2);
pad_outer_k((__cbuf__ uint8_t*)b_l1, packed_n);
```

##### 5.2.2. B Matrix GM Input is [n, k]

<div align="center">
  <img src="figures/GM2L1/FP4_B_GM2L1_NK.png" width="800"><br>
  Figure 19: FP4 data type, B matrix [n, k] input, GM -> L1, ND -> Nz
</div>

<div align="center">
  <img src="figures/GM2L1/FP8_B_GM2L1_NK.png" width="800"><br>
  Figure 20: FP8 data type, B matrix [n, k] input, GM -> L1, ND -> Nz
</div>

K is the contiguous axis. Read `packed_k` bytes per row with a C0 stride of `n_aligned`. FP8 scenario 3 pads the last 32B column block as for A.

```cpp
copy_data_to_l1((__cbuf__ uint8_t*)b_l1, b, matrix_n, packed_k, n_aligned);
asc_sync_pipe(PIPE_MTE2);
if constexpr (!is_fp4) {
    pad_inner_k((__cbuf__ uint8_t*)b_l1, n_aligned);
}
```

#### 5.3. scale A Matrix GM -> L1

Each pair of consecutive K scales is copied as one B16 element with a destination C0 stride of `scale_pairs`. This stage prepares the scale layout for L0.

##### 5.3.1. scale A Matrix GM Input is [m, scale_k] (is_a_transpose=false)

<div align="center">
  <img src="figures/GM2L1/scaleA_GM2L1_MK.png" width="900"><br>
  Figure 21: scale A matrix [m, scale_k] input, GM -> L1, ND -> Zz
</div>

GM stores A scales as `[m, scale_k]`. In the B16 view, the DN-to-Nz operation converts `[m, scale_pairs]` to Zz in L1.

```cpp
asc_set_gm2l1_nz_para(1, 1, scale_pairs, 0);
asc_copy_gm2l1_dn2nz(
    (__cbuf__ half*)scale_a_l1, (__gm__ half*)scale_a, scale_pairs * sizeof(half),
    asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, scale_pairs, matrix_m, 0, false);
```

##### 5.3.2. scale A Matrix GM Input is [scale_pairs, m, 2] (is_a_transpose=true)

<div align="center">
  <img src="figures/GM2L1/scaleA_GM2L1_KM.png" width="1000"><br>
  Figure 22: scale A matrix [scale_pairs, m, 2] input, GM -> L1, ND -> Zz
</div>

GM stores A scales as `[scale_pairs, m, 2]`. In the B16 view, the ND-to-Nz operation copies `[scale_pairs, m]`.

```cpp
asc_set_gm2l1_nz_para(1, 1, scale_pairs, 0);
asc_copy_gm2l1_nd2nz(
    (__cbuf__ half*)scale_a_l1, (__gm__ half*)scale_a, matrix_m * sizeof(half),
    asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, scale_pairs, matrix_m, 0, false);
```

#### 5.4. scale B Matrix GM -> L1

Each pair of consecutive K scales is copied as one B16 element with a destination C0 stride of `scale_pairs`. This stage prepares the scale layout for L0.

##### 5.4.1. scale B Matrix GM Input is [scale_pairs, n, 2] (is_b_transpose=false)

<div align="center">
  <img src="figures/GM2L1/scaleB_GM2L1_KN.png" width="1000"><br>
  Figure 23: scale B matrix [scale_pairs, n, 2] input, GM -> L1, ND -> Nn
</div>

GM stores B scales as `[scale_pairs, n, 2]`. In the B16 view, the ND-to-Nz operation copies `[scale_pairs, n]` into Nn in L1.

```cpp
asc_set_gm2l1_nz_para(1, 1, scale_pairs, 0);
asc_copy_gm2l1_nd2nz(
    (__cbuf__ half*)scale_b_l1, (__gm__ half*)scale_b, matrix_n * sizeof(half),
    asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, scale_pairs, matrix_n, 0, false);
```

##### 5.4.2. scale B Matrix GM Input is [n, scale_k] (is_b_transpose=true)

<div align="center">
  <img src="figures/GM2L1/scaleB_GM2L1_NK.png" width="1000"><br>
  Figure 24: scale B matrix [n, scale_k] input, GM -> L1, ND -> Nn
</div>

GM stores B scales as `[n, scale_k]`. In the B16 view, the DN-to-Nz operation converts `[n, scale_pairs]` to Nn in L1.

```cpp
asc_set_gm2l1_nz_para(1, 1, scale_pairs, 0);
asc_copy_gm2l1_dn2nz(
    (__cbuf__ half*)scale_b_l1, (__gm__ half*)scale_b, scale_pairs * sizeof(half),
    asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, scale_pairs, matrix_n, 0, false);
```

### 6. L1 to L0 (`asc_copy_l12l0a_mx` / `asc_copy_l12l0b_mx`)

The data APIs move A and B to L0A and L0B. The MX APIs move the scale factors into the corresponding MX buffers. Both use `PIPE_MTE1`.

#### 6.1. A and B Data Copy Parameters

`asc_copy_l12l0a`, `asc_copy_l12l0b`, and their `_transpose` variants use these parameters.

| Parameter | Meaning |
| --- | --- |
| `dst` / `src` | L0 destination and L1 source addresses |
| `m_start_position` / `m_step` | Source row start and length in groups of 16 elements |
| `k_start_position` / `k_step` | Source column start and length in 32B blocks |
| `src_stride` / `dst_stride` | Strides between adjacent source or destination fractals in 512B units |

The transpose variants combine neighboring fractals into square tiles, transpose the tiles, and adjust the fractal layout.

#### 6.2. Scale Copy Parameters

`asc_copy_l12l0a_mx` and `asc_copy_l12l0b_mx` use these parameters. Each 32B scale fractal holds two groups of K scales for 16 A rows or 16 B columns.

| Parameter | Meaning |
| --- | --- |
| `dst` | Corresponding L0A or L0B data buffer byte address divided by 16, based on 512B data fractals and 32B scale fractals |
| `src` | L1 `fp8_e8m0_t` scale buffer address |
| `x_start_pos` / `x_step` | Start and length along M for A or N for B in groups of 16 positions |
| `y_start_pos` / `y_step` | Start and length along K in 32B fractals, each containing one K scale pair per position |
| `src_stride` / `dst_stride` | Distance between adjacent fractals along M or N in 32B units, set to `scale_pairs` |

The destination address mapping associates each set of scales with its matrix data.

#### 6.3. A Matrix L1 -> L0A, scale A Matrix L1 -> L0A_MX

##### 6.3.1. A Matrix L1 -> L0A No Transpose (Scenario 1 / 3)

<div align="center">
  <img src="figures/L12L0/FP4_A_L12L0_MK.png" width="1000"><br>
  Figure 25: FP4 data type, A matrix [m, k] input, L1 -> L0A no transpose
</div>

<div align="center">
  <img src="figures/L12L0/FP8_A_L12L0_MK.png" width="1000"><br>
  Figure 26: FP8 data type, A matrix [m, k] input, L1 -> L0A no transpose
</div>

<div align="center">
  <img src="figures/L12L0/scaleA_l12l0_KM.png" width="500"><br>
  Figure 27: scale A matrix L1 -> L0A_MX
</div>

The source shape is `[m, k]`. Set `m_step` and both strides to the number of fractals along aligned M. Set `k_step` to the number of 32B blocks along K.

```cpp
asc_copy_l12l0a(
    a_l0, a_l1, 0, 0, m_aligned / fractal_rows, k_aligned / fractal_cols,
    m_aligned / fractal_rows, a_l0_rows / fractal_rows);
asc_copy_l12l0a_mx((uint64_t)(uintptr_t)a_l0 / 16, scale_a_l1, 0, 0,
                   m_aligned / fractal_rows, scale_pairs, scale_pairs, scale_pairs);
```

##### 6.3.2. A Matrix L1 -> L0A Transpose, Single Call (Scenario 2 / 4)

<div align="center">
  <img src="figures/L12L0/FP4_A_L12L0_TRANS_KM.png" width="900"><br>
  Figure 28: FP4 data type, A matrix [k, m] input, L1 -> L0A transpose
</div>

<div align="center">
  <img src="figures/L12L0/FP8_A_L12L0_TRANS_KM.png" width="900"><br>
  Figure 29: FP8 data type, A matrix [k, m] input, L1 -> L0A transpose
</div>

The source shape is `[k, m]`. Set `m_step` and `src_stride` to the fractal count along K, `k_step` to the L1 32B block count along M, and `dst_stride` to the fractal count along M aligned for square transposition.

```cpp
asc_copy_l12l0a_transpose(
    a_l0, a_l1, 0, 0, k_aligned / fractal_rows, a_wide / fractal_cols,
    k_aligned / fractal_rows, a_l0_rows / fractal_rows);
asc_copy_l12l0a_mx((uint64_t)(uintptr_t)a_l0 / 16, scale_a_l1, 0, 0,
                   m_aligned / fractal_rows, scale_pairs, scale_pairs, scale_pairs);
```

##### 6.3.3. A Matrix L1 -> L0A Transpose, For Loop Call (Scenario 5 / 6)

<div align="center">
  <img src="figures/L12L0/FP4_A_L12L0_for_TRANS_KM.png" width="900"><br>
  Figure 30: FP4 data type, A matrix [k, m] input, L1 -> L0A transpose
</div>

<div align="center">
  <img src="figures/L12L0/FP8_A_L12L0_for_TRANS_KM.png" width="900"><br>
  Figure 31: FP8 data type, A matrix [k, m] input, L1 -> L0A transpose
</div>

<div align="center">
  <img src="figures/L12L0/scaleA_l12l0_KM.png" width="500"><br>
  Figure 32: A scale layout from L1 to L0A_MX in scenarios 5 and 6
</div>

Each iteration reads `square_fractals` fractals along the source K rows. The L0A destination advances by `m_aligned * 32` bytes, so the next iteration starts writing at the preceding tile’s unused M tail. Call `asc_sync_pipe(PIPE_MTE1)` between iterations to order the overlapping writes. After the loop, call `asc_copy_l12l0a_mx` once using the mapped L0A base address.

```cpp
constexpr uint16_t tiles = k_aligned / fractal_cols;
constexpr uint16_t dst_tile_elements = m_aligned * fractal_cols / elements_per_byte;
for (uint16_t tile = 0; tile < tiles; ++tile) {
    asc_copy_l12l0a_transpose(
        a_l0 + tile * dst_tile_elements, a_l1, tile * square_fractals, 0, square_fractals,
        a_wide / fractal_cols, k_aligned / fractal_rows, a_l0_rows / fractal_rows);
    if (tile + 1 < tiles) {
        asc_sync_pipe(PIPE_MTE1);
    }
}
asc_copy_l12l0a_mx((uint64_t)(uintptr_t)a_l0 / 16, scale_a_l1, 0, 0,
                   m_aligned / fractal_rows, scale_pairs, scale_pairs, scale_pairs);
```

#### 6.4. B Matrix L1 -> L0B, scale B Matrix L1 -> L0B_MX

The transfer method for B / scale B matrices is similar to A / scale A matrices. The difference is that B matrix has Zn layout on L0B, and scale B matrix has Nn layout on L0B_MX.

##### 6.4.1. B Matrix L1 -> L0B No Transpose (Scenario 1 / 3)

<div align="center">
  <img src="figures/L12L0/FP4_B_L12L0_NK.png" width="900"><br>
  Figure 33: FP4 data type, B matrix [n, k] input, L1 -> L0B no transpose
</div>

<div align="center">
  <img src="figures/L12L0/FP8_B_L12L0_NK.png" width="900"><br>
  Figure 34: FP8 data type, B matrix [n, k] input, L1 -> L0B no transpose
</div>

<div align="center">
  <img src="figures/L12L0/scaleB_l12l0_KN.png" width="700"><br>
  Figure 35: scale B matrix L1 -> L0B_MX
</div>

The source shape is `[n, k]`. Set `m_step` and both strides to the number of fractals along aligned N. Set `k_step` to the number of 32B blocks along K.

```cpp
asc_copy_l12l0b(
    b_l0, b_l1, 0, 0, n_aligned / fractal_rows, k_aligned / fractal_cols,
    n_aligned / fractal_rows, b_l0_cols / fractal_rows);
asc_copy_l12l0b_mx((uint64_t)(uintptr_t)b_l0 / 16, scale_b_l1, 0, 0,
                   n_aligned / fractal_rows, scale_pairs, scale_pairs, scale_pairs);
```

##### 6.4.2. B Matrix L1 -> L0B Transpose (Scenario 2 / 4 / 5 / 6)

<div align="center">
  <img src="figures/L12L0/FP4_B_L12L0_TRANS_KN.png" width="1000"><br>
  Figure 36: FP4 data type, B matrix [k, n] input, L1 -> L0B transpose
</div>

<div align="center">
  <img src="figures/L12L0/FP8_B_L12L0_TRANS_KN.png" width="1000"><br>
  Figure 37: FP8 data type, B matrix [k, n] input, L1 -> L0B transpose
</div>

The source shape is `[k, n]`. Set `m_step` and `src_stride` to the fractal count along K, `k_step` to the L1 32B block count along N, and `dst_stride` to the fractal count along N aligned for square transposition.

```cpp
asc_copy_l12l0b_transpose(
    b_l0, b_l1, 0, 0, k_aligned / fractal_rows, b_wide / fractal_cols,
    k_aligned / fractal_rows, b_l0_cols / fractal_rows);
asc_copy_l12l0b_mx((uint64_t)(uintptr_t)b_l0 / 16, scale_b_l1, 0, 0,
                   n_aligned / fractal_rows, scale_pairs, scale_pairs, scale_pairs);
```

### 7. Matrix multiplication (`asc_mmad_mx`)

`asc_mmad_mx` computes `C = (scale_a ⊗ A) × (scale_b ⊗ B)` with one scale per 32 elements along K. Pass the dimensions in M, K, N order and set `c_matrix_init_val = true` to accumulate from zero.

In scenarios 2 and 4, a single transpose writes the full square tile tail. Use `compute_m = a_l0_rows = 64` for multiplication and write only the first 40 output rows. Scenarios 1, 3, 5, and 6 use `matrix_m = 40`. All scenarios use `k_aligned = 128` and `matrix_n = 50`.

```cpp
constexpr uint16_t compute_m = transpose_l1_to_l0 && !loop_a ? a_l0_rows : matrix_m;
asc_mmad_mx(
    c_l0, a_l0, b_l0, compute_m, k_aligned, matrix_n, asc_unit_flag_mode::DISABLE, false, false, true);
```

### 8. L0C to GM (`asc_copy_l0c2gm`)

`asc_set_l0c_copy_nz_para(1, 0, 0)` configures a single matrix copy. Enable `nz2nd_en` in `asc_copy_l0c2gm` to write the valid 40 × 50 result in row-major order. The destination row stride is `matrix_n` and the source Nz stride is `a_l0_rows`, which is 64 in scenarios 2 and 4 and 48 in the others. Both strides are in elements.

```cpp
asc_set_l0c_copy_nz_para(1, 0, 0);
asc_copy_l0c2gm(
    c, c_l0, matrix_n, matrix_m, matrix_n, a_l0_rows, asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM,
    asc_unit_flag_mode::DISABLE, QuantMode_t::NoQuant, asc_relu_pre_mode::NONE, false, true, false, false);
```

## Build and Run

Build and run the example from its root directory.

- Configure the environment variables for your CANN installation. [CANN installation guide](../../../../../docs/en/quick_start.md#prepare&install)

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > Set `${install_path}` to the CANN installation directory. The default is `/usr/local/Ascend`.

- Install the Python dependencies.

  The `gen_data.py` script uses `ml_dtypes` to generate FP8 inputs and `en_dtypes` to generate FP4 inputs. Use the following versions.

  ```bash
  python3 -m pip install ml_dtypes==0.5.4 en_dtypes==0.0.4
  ```

  The script needs these packages to generate valid FP4 or FP8 input and reference data for the accuracy check.

- Run the example.

  ```bash
  SCENARIO_NUM=1
  mkdir -p build && cd build      # Create and enter the build directory
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=$SCENARIO_NUM ..;make -j;    # Build in NPU mode by default
  python3 ../scripts/gen_data.py -scenarioNum=$SCENARIO_NUM   # Generate test input data
  ./demo            # Run the example
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin   # Compare the output with the reference data
  ```

  Add `-DCMAKE_ASC_RUN_MODE=sim` to build for NPU simulation.

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=$SCENARIO_NUM ..;make -j;
  ```

- Build options

  | Option | Values | Meaning |
  | --- | --- | --- |
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Run mode for NPU execution or simulation |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default) | NPU architecture for the Ascend 950PR and 950DT series |
  | `SCENARIO_NUM` | `1` (default), `2`, `3`, `4`, `5`, `6` | Scenario number |

- Check the result.

  The verifier prints the message below when the accuracy check passes.

  ```bash
  test pass!
  ```
