# Cube Computation Input Movement Constraints

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T14:49:46.780Z pushedAt=2026-12-29T08:12:46.096Z nl=2 -->

## Alignment Constraints

For details, see [Storage Unit Description](../../general_description_and_constraints.md#storage-unit-description).

- When the source address is in the L1 Buffer, it must be 32-byte aligned; when the source address is in GM, it must be 1-byte aligned.
- When the destination address is in the L0A Buffer/L0B Buffer, it must be 512-byte aligned; when the destination address is in the L1 Buffer, it must be 32-byte aligned.

## Movement Granularity Constraints

- 2D cube movement is performed in units of 512-byte fractals.
- 3D cube movement is performed in units of 512-byte fractals.
<!-- npu="910b,A3" id4 -->
- asc_copy_l12l0b_sparse moves the compressed weight cube stored in units of 512 bytes into the L0B Buffer, and simultaneously moves the index cube in units of 128 bytes into the built-in dedicated buffer space.
<!-- end id4 -->

## Fractal Constraints

Data movement (GM-\>L1 Buffer) does not change the inter-fractal or intra-fractal layout when the on-the-fly ND-to-Nz conversion is disabled, such as Nz2Nz; when the ND-to-Nz conversion is enabled, it always changes the fractal layout, such as ND2Nz.

With transpose disabled, 2D cube movement can only change the inter-fractal layout, such as Nz2Zz; with transpose enabled, it can change both the intra-fractal and inter-fractal layouts, such as Nz2Zn.

Transpose movement always changes the intra-fractal layout and can change the inter-fractal layout as needed, such as Nz2Zn.

In the B32 scenario, transpose movement merges two consecutive 16\*8 fractals of the source operand into one 16\*16 square cube, and then performs the transpose based on that square cube. Therefore, the two consecutive fractals must be merged into a square cube, which requires the cube in the L1 Buffer to satisfy the Nz layout (if and only if Row==16) or the Zn layout (if and only if Col==16).

3D cube movement is mainly used to perform the image-to-column operation on feature maps in the NC1HWC0 format and move the expanded 2D cube into the corresponding memory location. Therefore, for 3D cube movement, the data in the source operand must be laid out in the NC1HWC0 format, and the data in the destination operand must be laid out in a layout mode supported by the destination address L0A Buffer/L0B Buffer.

<!-- npu="910b,A3" id6 -->
asc_copy_l12l0b_sparse is mainly used to move the compressed weight cube stored in units of 512 bytes into the L0B Buffer, and simultaneously move the index cube in units of 128 bytes into the built-in dedicated buffer space (for subsequent reading by the asc_mmad_sparse API). Therefore, both the compressed weight cube and the index cube in the source operand must be laid out in the Zn format, where the compressed weight cube layout is 32\*16\*8bit=512Byte and the index cube layout is 32\*16\*2bit=128Byte.
<!-- end id6 -->

During cube computation, the common fractal support is summarized in the following table:

<!-- npu="910b,A3" id7 -->

### For Atlas A2 Products and Atlas A3 Products

The common fractal support is as follows, for developer reference:

- **Data movement**
  - GM->L1 Buffer
    - ND->Nz:

        ![](../../../../figures/datacopy_gm2l1_nd2nz.png)
    - Nz->Nz:

        ![](../../../../figures/datacopy_gm2l1_nz2nz.png)
    - Zn->Zn:

        ![](../../../../figures/datacopy_gm2l1_zn2zn.png)
- **2D cube movement**
  - GM->L1 Buffer (transpose not supported)
    - Nz->Nz:

        ![](../../../../figures/load2d_gm2l1_nz2nz.png)
    - Zn->Zn:

        ![](../../../../figures/load2d_gm2l1_zn2zn.png)
  - GM->L0A Buffer (transpose not supported) L1 Buffer->L0A Buffer (transpose disabled) (Nz->Zz)

      ![](../../../../figures/load2d_gm2l0a_nz2zz.png)
  - GM->L0B Buffer (transpose not supported) L1 Buffer->L0B Buffer (transpose disabled) (Zn->Zn)

      ![](../../../../figures/load2d_gm2l0b_zn2zn.png)
  - L1 Buffer->L0A Buffer (transpose enabled, only b16 data type supported) (Nz->Zz)

      ![](../../../../figures/load2d_l12l0a_nz2zz.png)
  - L1 Buffer->L0B Buffer (transpose enabled, only b16 data type supported) (Zn->Zn)

      ![](../../../../figures/load2d_l12l0b_zn2zn.png)
- **Transpose movement**
  - L1 Buffer->L0A Buffer (b8) (Nz->Zz)

      ![](../../../../figures/loaddatawithtranspose_l12l0a_b8_nz2zz.png)
  - L1 Buffer->L0B Buffer (b4/b8) (Zn->Zn)

      ![](../../../../figures/loaddatawithtranspose_l12l0b_b4b8_zn2zn.png)
  - L1 Buffer->L0A Buffer (b16) (Nz->Zz)

      ![](../../../../figures/loaddatawithtranspose_l12l0a_b16_nz2zz.png)
  - L1 Buffer->L0B Buffer (b16) (Zn->Zn)

      ![](../../../../figures/loaddatawithtranspose_l12l0b_b16_zn2zn.png)
  - L1 Buffer->L0A Buffer (b32) (Nz (<span>if and only if Row==16</span>)->Zz)

      ![](../../../../figures/loaddatawithtranspose_l12l0a_b32_nz2zz.png)
  - L1 Buffer->L0B Buffer (b32) (Zn (<span>if and only if Col==16</span>)->Zn)

      ![](../../../../figures/loaddatawithtranspose_l12l0b_b32_zn2zn.png)
- **3D cube movement**
  - L1 Buffer->L0A Buffer (NC1HWC0->Zz)

      ![](../../../../figures/load3d_l12l0a_nc1hwc02zz.png)
  - L1 Buffer->L0B Buffer (NC1HWC0->Zn)

      ![](../../../../figures/load3d_l12l0b_nc1hwc02zn.png)
- **asc_copy_l12l0b_sparse**
  - L1 Buffer->L0B Buffer (Zn->Zn)

      ![](../../../../figures/loaddatawithsparse_l12l0b_zn2zn.png)

For support for some uncommon fractal conversions, refer to the following table:

**Table 1** Extended fractal conversion support

| Movement instruction | Data Path | Fractalization Support |
| --- | --- | --- |
| 2D fractal movement | GM->L1 Buffer (transpose not supported) | Nz->Zz, Zn->Nn, Zz->Zz, Zz->Nz, Nn->Nn, Nn->Zn |
| 2D fractal movement | GM->L0A Buffer (transpose not supported),<br>L1 Buffer->L0A Buffer (transpose disabled) | Nz->Nz, Zn->Nn, Zn->Zn, Zz->Zz, Zz->Nz, Nn->Nn, Nn->Zn |
| 2D fractal movement | GM->L0B Buffer (transpose not supported),<br>L1 Buffer->L0B Buffer (transpose disabled) | Nz->Zz, Nz->Nz, Zn->Nn, Zz->Zz, Zz->Nz, Nn->Nn, Nn->Zn |
| 2D fractal movement | L1 Buffer->L0A Buffer (transpose enabled, only b16 data type supported) | Nz->Nz, Zn->Nn, Zn->Zn, Zz->Zz, Zz->Nz, Nn->Nn, Nn->Zn |
| 2D fractal movement | L1 Buffer->L0B Buffer (transpose enabled, only b16 data type supported) | Nz->Zz, Nz->Nz, Zn->Nn, Zz->Zz, Zz->Nz, Nn->Nn, Nn->Zn |
| Block transpose movement | L1 Buffer->L0A Buffer (b8),<br>L1 Buffer->L0A Buffer (b16) | Nz->Nz, Zn->Nn, Zn->Zn, Zz->Zz, Zz->Nz, Nn->Nn, Nn->Zn |
| Block transpose movement | L1 Buffer->L0B Buffer (b4/b8),<br>L1 Buffer->L0B Buffer (b16) | Nz->Zz, Nz->Nz, Zn->Nn, Zz->Zz, Zz->Nz, Nn->Nn, Nn->Zn |
| Block transpose movement | L1 Buffer->L0A Buffer (b32) | Zz->Nz, Zz->Zz |
| Block transpose movement | L1 Buffer->L0B Buffer (b32) | Nn->Zn, Nn->Nn |

<!-- end id7 -->

<!-- npu="950" id8 -->

### For Ascend 950PR&950DT Products

Data movement (GM-\>L1 Buffer) supports enabling the on-the-fly DN-to-Nz conversion, which always changes the fractal layout.

With transpose disabled, 2D cube movement does not change the inter-fractal or intra-fractal layout, such as Nz2Nz; with transpose enabled, it changes both the intra-fractal and inter-fractal layouts, such as Nz2Zn.

The data and coefficients of the MX cube are moved separately: A/B data uses the normal 2D overload or the `_transpose` variant; `asc_copy_l12l0a_mx`/`asc_copy_l12l0b_mx` only moves the E8M0 coefficients and does not provide cube data movement or a transpose switch. The coefficients must be prepared in advance according to the corresponding layout, and coefficient movement itself does not change the intra-fractal layout.

The common fractal support is as follows, for developer reference:

- **Data movement**
  - GM->L1 Buffer
    - ND->Nz:

        ![](../../../../figures/datacopy_gm2l1_nd2nz.png)
    - DN->Nz:

        ![](../../../../figures/datacopy_gm2l1_dn2nz.png)
    - Nz->Nz:

        ![](../../../../figures/datacopy_gm2l1_nz2nz.png)
    - Zn->Zn:

        ![](../../../../figures/datacopy_gm2l1_zn2zn.png)
- **2D cube movement**
  - L1 Buffer->L0A Buffer (Nz->Nz)

      ![](../../../../figures/load2dv2_l12l0a_nz2nz.png)
  - L1 Buffer->L0A Buffer (transpose enabled) (Zn->Nz)

      ![](../../../../figures/load2dv2_l12l0a_zn2nz.png)
  - L1 Buffer->L0B Buffer (Zn->Zn)

      ![](../../../../figures/load2dv2_l12l0b_zn2zn.png)
  - L1 Buffer->L0B Buffer (transpose enabled) (Nz->Zn)

      ![](../../../../figures/load2dv2_l12l0b_nz2zn.png)
- **Independent movement of MX data and coefficients**
  - L1 Buffer->L0A Buffer (data, call asc_copy_l12l0a, Nz->Nz)

      ![](../../../../figures/load2dv2mx_l12l0a_nz2nz.png)
  - L1 Buffer->L0A_MX Buffer (coefficients, call asc_copy_l12l0a_mx)

      ![](../../../../figures/load2dv2mx_l12l0amx.png)
  - L1 Buffer->L0B Buffer (data, call asc_copy_l12l0b, Zn->Zn)

      ![](../../../../figures/load2dv2mx_l12l0b_zn2zn.png)
  - L1 Buffer->L0B_MX Buffer (coefficients, call asc_copy_l12l0b_mx)

      ![](../../../../figures/load2dv2mx_l12l0bmx.png)
- **Transpose movement**
  - L1 Buffer->L0B Buffer (b4/b8) (Zn->Zn)

      ![](../../../../figures/loaddatawithtranspose_l12l0b_b4b8_zn2zn.png)
  - L1 Buffer->L0B Buffer (b16) (Zn->Zn)

      ![](../../../../figures/loaddatawithtranspose_l12l0b_b16_zn2zn.png)
  - L1 Buffer->L0B Buffer (b32) (Zn (<span>if and only if Col==16</span>)->Zn)

      ![](../../../../figures/loaddatawithtranspose_l12l0b_b32_zn2zn.png)
- **3D cube movement**
  - L1 Buffer->L0A Buffer (NC1HWC0->Nz)

      ![](../../../../figures/load3d_l12l0a_nc1hwc02nz.png)
  - L1 Buffer->L0B Buffer (NC1HWC0->Zn)

      ![](../../../../figures/load3d_l12l0b_nc1hwc02zn.png)

For support for some uncommon fractal conversions, refer to the following table:

**Table 2** Extended fractal conversion support

| Movement instruction | Data Path | Fractalization Support |
| --- | --- | --- |
| 2D cube movement | GM->L1 Buffer (transpose not supported) | Nz->Zz, Zn->Nn, Zz->Zz, Zz->Nz, Nn->Nn, Nn->Zn |
| 2D cube movement | L1 Buffer->L0A Buffer (transpose disabled) | Nz->Nz, Zn->Nn, Zn->Zn, Zz->Zz, Zz->Nz, Nn->Nn, Nn->Zn |
| 2D cube movement | L1 Buffer->L0B Buffer (transpose disabled) | Nz->Zz, Nz->Nz, Zn->Nn, Zz->Zz, Zz->Nz, Nn->Nn, Nn->Zn |
| 2D cube movement | L1 Buffer->L0A Buffer (transpose enabled, b16 shown in the figure as an example) | Nz->Nz, Zn->Nn, Zn->Zn, Zz->Zz, Zz->Nz, Nn->Nn, Nn->Zn |
| 2D cube movement | L1 Buffer->L0B Buffer (transpose enabled, b16 shown in the figure as an example) | Nz->Zz, Nz->Nz, Zn->Nn, Zz->Zz, Zz->Nz, Nn->Nn, Nn->Zn |
| Transpose movement | L1 Buffer->L0B Buffer (b4/b8),<br>L1 Buffer->L0B Buffer (b16) | Nz->Zz, Nz->Nz, Zn->Nn, Zz->Zz, Zz->Nz, Nn->Nn, Nn->Zn |
| Transpose movement | L1 Buffer->L0B Buffer (b32) | Nn->Zn, Nn->Nn |

<!-- end id8 -->

## Data Type Constraints

<!-- npu="910b,A3" id9 -->
For Atlas A2 products and Atlas A3 products, the data type constraints are shown in Table 3:

**Table 3** Data type constraints

| API/overload | C API pointer type |
| --- | --- |
| `asc_copy_gm2l1` fractal movement | half, bfloat16_t, int8_t, uint8_t, int32_t, uint32_t, float |
| 2D overloads of `asc_copy_gm2l0a`/`asc_copy_gm2l0b`; `asc_copy_l12l0a`/`asc_copy_l12l0b` | The above types and int4b_t; the specific movement bit width and transpose restrictions still follow each API |
| `asc_copy_l12l0a_trans` / `asc_copy_l12l0b_trans` | half, bfloat16_t, int8_t, uint8_t, int32_t, uint32_t, float |
| `asc_copy_l12l0b_sparse` | int8_t weights and corresponding indices |
| 3D overload of `asc_copy_l12l0a` | half, bfloat16_t, int8_t, uint8_t, int4b_t, int32_t, uint32_t, float |
| 3D overload of `asc_copy_l12l0b` | half, bfloat16_t, int32_t, uint32_t, float |

<!-- end id9 -->

<!-- npu="950" id10 -->
For Ascend 950PR&950DT products, the data type constraints are shown in Table 4:

**Table 4** Data type constraints

| API/overload | C API pointer type |
| --- | --- |
| 2D overload of `asc_copy_gm2l1` | int8_t, uint8_t, int16_t, uint16_t, half, bfloat16_t, int32_t, uint32_t, float, fp4x2_e1m2_t, fp4x2_e2m1_t, fp8_e4m3fn_t, fp8_e5m2_t, hifloat8_t; also has a void bit-width movement overload |
| 2D overloads of `asc_copy_l12l0a`/`asc_copy_l12l0b` and `_transpose` | The above typed overloads and int4b_t |
| `asc_copy_l12l0b_trans` | int8_t, uint8_t, half, bfloat16_t, int32_t, uint32_t, float, int4b_t, fp4x2_e1m2_t, fp4x2_e2m1_t, fp8_e4m3fn_t, fp8_e5m2_t, hifloat8_t |
| 3D overloads of `asc_copy_l12l0a`/`asc_copy_l12l0b` | int8_t, uint8_t, int16_t, uint16_t, half, bfloat16_t, int32_t, uint32_t, float, fp8_e4m3fn_t, fp8_e5m2_t, hifloat8_t |
| `asc_copy_l12l0a_mx`/`asc_copy_l12l0b_mx` | fp8_e8m0_t coefficients; 32B fractal, does not move A/B data |

<!-- end id10 -->

## Movement Instruction Summary

<!-- npu="910b,A3" id11 -->
Based on the above data type and fractal constraints, the usage scenarios of the data move-in APIs are summarized as follows, for developer reference.

For Atlas A2 products and Atlas A3 products, **for the L1 Buffer->L0A Buffer/L0B Buffer path, the common movement instructions are 2D fractal movement, block transpose movement, and asc_copy_l12l0a/asc_copy_l12l0b (3D). The callable instruction summary is shown in Table 5:**

**Table 5** API instruction summary for the L1 Buffer->L0A Buffer/L0B Buffer path

| Transpose/data type | b4 (int4b_t) | b8 | b16 | b32 |
| --- | --- | --- | --- | --- |
| A not transposed (L1 Buffer->L0A Buffer does not need transpose enabled) | asc_copy_l12l0a (3D) | 2D fractal movement, asc_copy_l12l0a (3D) (recommended) | 2D fractal movement, asc_copy_l12l0a (3D) (recommended) | 2D fractal movement, asc_copy_l12l0a (3D) (recommended) |
| A transposed (L1 Buffer->L0A Buffer needs transpose enabled) | Not supported | Block transpose movement | 2D fractal movement, block transpose movement, asc_copy_l12l0a (3D) (recommended) | Block transpose movement (data in the L1 Buffer laid out in the Nz layout (if and only if Row==16)), asc_copy_l12l0a (3D) (recommended) |
| B not transposed (L1 Buffer->L0B Buffer needs transpose enabled) | The current public C API has no corresponding int4 block transpose overload | Block transpose movement | 2D fractal movement, block transpose movement, asc_copy_l12l0b (3D) (recommended) | Block transpose movement (data in the L1 Buffer laid out in the Zn layout (if and only if Col==16)), asc_copy_l12l0b (3D) (recommended) |
| B transposed (L1 Buffer->L0B Buffer does not need transpose enabled) | - | 2D fractal movement | 2D fractal movement | 2D fractal movement |

> [!NOTE] Note
>
> - Because 2D fractal movement and block transpose movement can only perform repeat movement in one direction during movement, data block movement involving multiple directions requires the use of a for loop. In contrast, asc_copy_l12l0a/asc_copy_l12l0b (3D) can complete data block movement in multiple directions by configuring m_extension and k_extension, without the need for a for loop. Therefore, the overall scalar overhead is lower than that of 2D fractal movement and block transpose movement. Therefore, in scenarios that satisfy the constraint conditions for using asc_copy_l12l0a/asc_copy_l12l0b (3D), it is recommended to use the asc_copy_l12l0a/asc_copy_l12l0b (3D) instruction to implement data movement from L1 Buffer to L0A Buffer/L0B Buffer.
<!-- end id11 -->

<!-- npu="950" id12 -->
For Ascend 950PR&950DT products, asc_copy_l12l0a/asc_copy_l12l0b (2D) supports the b4 (fp4)/b8/b16/b32 data types and transpose-scenario movement, and moves data blocks in multiple directions by configuring m_step and k_step. Compared with asc_copy_l12l0a/asc_copy_l12l0b (3D), the instruction has lower bandwidth latency. Therefore, for cube multiplication without quantization coefficients, the asc_copy_l12l0a/asc_copy_l12l0b (2D) instruction is recommended for data movement on the L1 Buffer->L0A Buffer/L0B Buffer path. For cube multiplication with quantization coefficients, the asc_copy_l12l0a_mx/asc_copy_l12l0b_mx (coefficient movement) instruction is required for data movement, where A/B is still moved in by the 2D API; the MX API only performs coefficient movement on the L1 Buffer->L0A_MX Buffer/L0B_MX Buffer path, and the two types of APIs must be called separately.
<!-- end id12 -->

For the specific move-in paths and API selection, refer to [Cube Move-in Overview](cube_compute_load_overall_description.md); for fractal formats and their meanings, refer to [Key Fractal Format Details](../../cube_compute/cube_compute_fractal_intro/key_fractal_format_details.md).
