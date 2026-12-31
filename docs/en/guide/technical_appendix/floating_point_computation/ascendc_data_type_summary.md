# Ascend C Data Type Summary

<!-- md-trans-meta sourceCommit=faa0f0ef1409510e77086e1c6c64219aba73ee71 translatedAt=2026-12-07T05:46:58.940Z pushedAt=2026-12-28T11:32:46.912Z nl=2 -->

## Type Overview and Standard Compliance

Ascend C provides floating-point data types of different bit widths. The floating-point related data types are shown in the following table.

**Table 1** Floating-point data types corresponding to different bit widths

| Bit Width | Data Type |
| --- | --- |
| b8 | fp4x2_e2m1_t, fp4x2_e1m2_t, hifloat8_t, fp8_e8m0_t, fp8_e5m2_t, fp8_e4m3fn_t. |
| b16 | half, bfloat16_t. |
| b32 | float. |

To facilitate the description of these data types, the following data type abbreviations are provided:

**Table 2** Floating-point data type abbreviations

| Data Type Abbreviation | Corresponding Data Type |
| --- | --- |
| HiF8 | hifloat8_t |
| FP8_E4M3 | fp8_e4m3fn_t |
| FP8_E5M2 | fp8_e5m2_t |
| FP8_E8M0 | fp8_e8m0_t |
| FP4_E2M1 | fp4x2_e2m1_t |
| FP4_E1M2 | fp4x2_e1m2_t |
| FP16 | half |
| BF16 | bfloat16_t |
| FP32 | float |

Note: The supported data type ranges differ across products. For details about the support, see [Built-in Data Types](../../../api/SIMD-API/basic_api/data_structures/builtin_data_types.md).

## Data Range and Precision Attributes

The bit distribution, expression range, and special value support of each floating-point data type in Ascend C are summarized as follows. The table provides the complete symmetric value interval of each type (except fp8_e8m0_t, which has no sign bit).

**Table 3** Bit distribution and expression range of each floating-point data type

| Type | Sign Bit | Exponent Bits | Mantissa Bits | Value Range |
| --- | --- | --- | --- | --- |
| half | 1 | 5 | 10 | [$2^{5} - 2^{16}$, $2^{16} - 2^{5}$] |
| bfloat16_t | 1 | 8 | 7 | [$2^{120} - 2^{128}$, $2^{128} - 2^{120}$] |
| float | 1 | 8 | 23 | [$2^{104} - 2^{128}$, $2^{128} - 2^{104}$] |
| fp8_e5m2_t | 1 | 5 | 2 | [$2^{13} - 2^{16}$, $2^{16} - 2^{13}$] |
| fp8_e4m3fn_t | 1 | 4 | 3 | [$2^{6} - 2^{9}$, $2^{9} - 2^{6}$] |
| fp8_e8m0_t | 0 | 8 | 0 | [$2^{-127}$, $2^{127}$] |
| fp4x2_e2m1_t | 1 | 2 | 1 | [$-6$, $6$] |
| fp4x2_e1m2_t | 1 | 1 | 2 | [$-7 * 2^{-2}$, $7 * 2^{-2}$] |
| hifloat8_t | 1 | Determined by point field D | Determined by point field D | Determined by point field D |

**Table 4** Special value support of each floating-point data type

| Type | +0/-0 | ±inf | NaN |
| --- | --- | --- | --- |
| half | Supported | Supported | Supported |
| bfloat16_t | Supported | Supported | Supported |
| float | Supported | Supported | Supported |
| fp8_e5m2_t | Supported | Supported | Supported |
| fp8_e4m3fn_t | Supported | Not supported (replaced by the maximum normal number 448) | Supported (sNaN only) |
| fp8_e8m0_t | Supported (0x00 represents 0) | Not supported (0xFF represents NaN) | Supported (0xFF only) |
| fp4x2_e2m1_t | Supported (exponent field all zeros) | Not supported | Not supported |
| fp4x2_e1m2_t | Supported (exponent field all zeros) | Not supported | Not supported |
| hifloat8_t | Supported | Not supported | Not supported |

> [!NOTE] Note
> The "FN" in fp8_e4m3fn_t means finite: this format does not have inf, and values exceeding ±448 are saturated; NaN has only one sNaN encoding (mantissa = 0b111, exponent all ones).  
> fp8_e8m0_t: 0x00 is encoded as 0, 0xFF is encoded as NaN, and the remaining 254 encodings are all powers of 2 (2^-127 to 2^127).  
> The value range and precision of hifloat8_t are dynamically determined by the value of point field D. For the specific encoding method, see [hifloat8 Data Format](#hifloat8_t).

### float

The float data type is composed of a 1-bit sign bit (S), 8-bit exponent bits (E), and 23-bit mantissa bits (M). The following figure shows an example of a float type normal number, and the result it represents is $(-1)^0 \times 2^{(127 - 127)} \times (1+ 0.75) = 1.75$.

**Figure 1** float data type binary diagram, value 1.75

![float data type binary diagram, value 1.75](../../../api/figures/float-binary-1-75.png)

**Table 5** float type special values

| Special Value | S | E | M |
| - | - | - | - |
| +0 | 0 | all zeros | all zeros |
| -0 | 1 | all zeros | all zeros |
| +inf | 0 | all ones | all zeros |
| -inf | 1 | all ones | all zeros |
| nan | arbitrary | all ones | not all zeros |
| Minimum positive subnormal number | 0 | 8'h00 | 23'h000001 |
| Maximum positive subnormal number | 0 | 8'h00 | 23'h7FFFFF |
| Minimum positive normal number | 0 | 8'h01 | 23'h000000 |
| Maximum positive normal number | 0 | 8'hFE | 23'h7FFFFF |

### half

The half data type is composed of a 1-bit sign bit (S), 5-bit exponent bits (E), and 10-bit mantissa bits (M). The following figure shows an example of a half type normal number, and the result it represents is $(-1)^0 \times 2^{(15 - 15)} \times (1+ 0.75) = 1.75$. The subscript v represents the specific values of each part.

**Figure 2** half data type binary diagram, value 1.75

![half data type binary diagram, value 1.75](../../../api/figures/half-binary-1-75.png)

**Table 6** half type special value bit representation

| Special Value | S | E | M |
| - | - | - | - |
| +0 | 0 | all zeros | all zeros |
| -0 | 1 | all zeros | all zeros |
| +inf | 0 | all ones | all zeros |
| -inf | 1 | all ones | all zeros |
| nan | arbitrary | all ones | not all zeros |
| Minimum positive subnormal number | 0 | 5'h00 | 10'h001 |
| Maximum positive subnormal number | 0 | 5'h00 | 10'h3FF |
| Minimum positive normal number | 0 | 5'h01 | 10'h000 |
| Maximum positive normal number | 0 | 5'h1E | 10'h3FF |

### bfloat16_t

The bfloat16 data type is composed of a 1-bit sign bit (S), 8-bit exponent bits (E), and 7-bit mantissa bits (M). The following figure shows an example of a bfloat16_t data type normal number, and the result it represents is $(-1)^0 \times 2^{(127 - 127)} \times (1+ 0.75) = 1.75$.

**Figure 3** bfloat16_t data type binary diagram, value 1.75

![bfloat16_t data type binary diagram, value 1.75](../../../api/figures/bfloat16_t-binary-1-75.png)

**Table 7** bfloat16_t type special values

| Special Value | S | E | M |
| - | - | - | - |
| +0 | 0 | all zeros | all zeros |
| -0 | 1 | all zeros | all zeros |
| +inf | 0 | all ones | all zeros |
| -inf | 1 | all ones | all zeros |
| nan | arbitrary | all ones | not all zeros |
| Minimum positive subnormal number | 0 | 8'h00 | 7'h01 |
| Maximum positive subnormal number | 0 | 8'h00 | 7'h7F |
| Minimum positive normal number | 0 | 8'h01 | 7'h00 |
| Maximum positive normal number | 0 | 8'hFE | 7'h7F |

## FP8 and FP4 Floating-Point Formats

FP8 and FP4 are low-precision floating-point formats introduced to reduce data storage and movement overhead, mainly oriented to quantization computation scenarios. The FP8 formats supported by Ascend C include fp8_e5m2_t, fp8_e4m3fn_t, and fp8_e8m0_t, and the FP4 formats include fp4x2_e2m1_t and fp4x2_e1m2_t.

**Table 8** FP8/FP4 format overview

| Type | Sign Bit | Exponent Bits | Mantissa Bits | Value Range |
| --- | --- | --- | --- | --- |
| fp8_e5m2_t | 1 | 5 | 2 | [$2^{13} - 2^{16}$, $2^{16} - 2^{13}$] |
| fp8_e4m3fn_t | 1 | 4 | 3 | [$2^{6} - 2^{9}$, $2^{9} - 2^{6}$] |
| fp8_e8m0_t | 0 | 8 | 0 | [$2^{-127}$, $2^{127}$] |
| fp4x2_e2m1_t | 1 | 2 | 1 | [$-6$, $6$] |
| fp4x2_e1m2_t | 1 | 1 | 2 | [$-7 * 2^{-2}$, $7 * 2^{-2}$] |

> [!NOTE] Note
> The fp4x2_e2m1_t and fp4x2_e1m2_t data types pack two independent 4-bit floating-point numbers into one 8-bit storage unit.

### fp8_e5m2_t

fp8_e5m2_t is composed of a 1-bit sign bit, 5-bit exponent bits, and 2-bit mantissa bits. Its encoding style is consistent with IEEE-754: Subnormal is supported, the exponent bias is 15, and the special values include ±0, ±inf, and NaN. The following figure shows an example of the fp8_e5m2_t type, whose sign bit occupies 1 bit, exponent occupies 5 bits, and mantissa occupies 2 bits, and the result it represents is $(-1)^0 \times (1 + 0.5 + 0.25) \times 2^{30-15}=1.75 \times 2^{15}$.

**Figure 4** fp8_e5m2_t data type binary diagram

![](../../../api/figures/f8_1-2.png)

The special value bit representation of fp8_e5m2_t is as follows:

**Table 9** fp8_e5m2_t special value bit representation

| Special Value | S | E | M |
| --- | --- | --- | --- |
| +0 | 0 | all zeros | all zeros |
| -0 | 1 | all zeros | all zeros |
| +inf | 0 | all ones | all zeros |
| -inf | 1 | all ones | all zeros |
| nan | arbitrary | all ones | not all zeros |
| Minimum positive subnormal number | 0 | 5'b00000 | 2'b01 |
| Maximum positive subnormal number | 0 | 5'b00000 | 2'b11 |
| Minimum positive normal number | 0 | 5'b00001 | 2'b00 |
| Maximum positive normal number | 0 | 5'b11110 | 2'b11 |

### fp8_e4m3fn_t

fp8_e4m3fn_t is composed of a 1-bit sign bit, 4-bit exponent bits, and 3-bit mantissa bits. This format does not have inf; Subnormal is supported, the subnormal number range is [$2^{-9}$, $2^{-6} - 2^{-9}$], and the minimum normal number is $2^{-6}$. The following figure shows an example of the fp8_e4m3fn_t type, whose sign bit occupies 1 bit, exponent occupies 4 bits, and mantissa occupies 3 bits, and the result it represents is $(-1)^1 \times 2^{-3} \times 2^{-6}$.

**Figure 5** fp8_e4m3fn_t data type binary diagram

![](../../../api/figures/fp8_e4m3fn_binary.png)

The special value bit representation of fp8_e4m3fn_t is as follows:

**Table 10** fp8_e4m3fn_t special value bit representation

| Special Value | S | E | M |
| --- | --- | --- | --- |
| +0 | 0 | all zeros | all zeros |
| -0 | 1 | all zeros | all zeros |
| nan | arbitrary | all ones | all ones |
| Minimum positive subnormal number | 0 | 4'b0000 | 3'b001 |
| Maximum positive subnormal number | 0 | 4'b0000 | 3'b111 |
| Minimum positive normal number | 0 | 4'b0001 | 3'b000 |
| Maximum positive normal number | 0 | 4'b1111 | 3'b110 |

### fp8_e8m0_t

fp8_e8m0_t has no sign bit and no mantissa bits, and is composed of only 8 exponent bits (its encoding can be regarded as obtained by discarding the sign bit and mantissa bits from the bfloat16 type). Subnormal is not supported, and it can represent only powers of 2: 0x00 is encoded as 0, 0xFF is encoded as NaN, and the remaining 254 encodings are all powers of 2 between $2^{-127}$ and $2^{127}$. This format is mainly used as the shared scale factor of the MX (micro-scaling) format, and is not used for general value computation.

**Figure 6** fp8_e8m0_t data type binary diagram

![](../../../api/figures/f8_1-1.png)

### fp4x2_e2m1_t

Each element of fp4x2_e2m1_t is composed of a 1-bit sign, 2-bit exponent, and 1-bit mantissa, with a value range of [$-6$, $6$], no inf or NaN; Subnormal is supported, the only subnormal number is ±0.5, and the minimum normal number is 1.

**Figure 7** fp4x2_e2m1_t data type binary diagram

![](../../../api/figures/f8_1.png)

### fp4x2_e1m2_t

Each element of fp4x2_e1m2_t is composed of a 1-bit sign, 1-bit exponent, and 2-bit mantissa, with a value range of [$-7 * 2^{-2}$, $7 * 2^{-2}$], no inf or NaN; Subnormal is supported, the subnormal numbers are ±0.25, ±0.5, and ±0.75, and the minimum normal number is 1.

**Figure 8** fp4x2_e1m2_t data type binary diagram

![](../../../api/figures/f8_1-0.png)

### Scenarios

FP8/FP4 are mainly used with quantize/anti-quantize (Quantize/AntiQuantize) APIs: quantization from half, bfloat16_t, and float types to fp8_e5m2_t, fp8_e4m3fn_t, hifloat8_t, int8_t, and other types is supported, along with the corresponding dequantization. FP8 and FP4 can also serve as private elements of the MX format, combined with the fp8_e8m0_t shared scale factor. For details, see the "MX Scale Computation" section. Cube computation (Mmad) also supports fp4x2_e2m1_t, fp4x2_e1m2_t, fp8_e4m3fn_t, and fp8_e5m2_t as inputs. For specific APIs, see [Data Type Conversion](../../../api/SIMT-API/math_functions/data_type_conversion/overview.md) and [Quantization API](../../../api/SIMD-API/adv_api/quantization/quantization.md).

### MX Scale Computation (Microscaling Matmul)

#### MX Data Format (Microscaling)

Existing floating-point formats either have an insufficient value range or low precision; if both the value range and precision requirements are met, the memory footprint becomes too large, resulting in high data storage and transmission costs. To address this, the industry has proposed the micro-scaling (MX) format: data is encoded in blocks, and while maintaining a low bit width, data of different ranges is flexibly represented through a shared scale factor, enabling data with a bit width of 8 bits or less to support robust AI training and inference precision.

The core idea of MX:

- The tensor is divided into fixed-size blocks, each sharing an independent scale factor;
- Elements within a block are stored as extremely low-bit floating-point (4-bit/8-bit);
- The scale factor uses E8M0 (pure 8-bit exponent, representing only powers of 2), enabling extremely fast hardware multiplication.

MX format data is composed of three parts:

- Shared scale factor X, with a bit width of w bits: a block-level scale factor that determines the dynamic range of all elements in the data block;
- Private elements P<sub>i</sub>, with a bit width of d bits: each low-bit-width data element in the data block. All k elements Pi have the same bit width and data type, share a scale factor X, and together represent a high-precision floating-point number or integer after adjustment by X;
- Block size k: the number of low-bit data elements that compose a data block.

Each block containing k elements is encoded with (w + k\*d) bits, and the element data type and scale factor can be selected independently.

**Figure 9** MX format composition diagram

![](../../figures/mx_format.png "MX format composition diagram")

The MX data types supported by Ascend C are as follows, with the block size k fixed at 32 and the shared scale factor fixed at fp8_e8m0_t:

**Table 11** MX data types supported by MxMatmul

| Data Type | Private Element Data Type | Private Element Bit Width (d) | Block Size (k) | Shared Scaling Factor Data Type | Shared Scale Factor Bit Width (w) |
| --- | --- | --- | --- | --- | --- |
| MXFP8 | fp8_e5m2_t | 8 | 32 | fp8_e8m0_t | 8 |
| MXFP8 | fp8_e4m3fn_t | 8 | 32 | fp8_e8m0_t | 8 |
| MXFP4 | fp4x2_e1m2_t | 4 | 32 | fp8_e8m0_t | 8 |
| MXFP4 | fp4x2_e2m1_t | 4 | 32 | fp8_e8m0_t | 8 |

Taking MXFP8 as an example, each element occupies an average of (8 + 8/32) = 8.25 bits; MXFP4 occupies only (4 + 8/32) = 4.25 bits per element, saving more than half of the storage and movement overhead compared with half (16 bits). MXFP8/MXFP4 are not independent data types, but rather a combination of "low-bit-width private elements + fp8_e8m0_t shared scale factor". For the underlying types, see the FP8/FP4 data type subsections in this section.

Converting a raw data vector V of length k into the MX format {X, [P<sub>i</sub>]} follows the algorithm defined by the OCP MX specification, in two steps:

1. Compute the scale factor X. Let amax be the maximum absolute value within the block and $2^{E_{max}}$ be the maximum power of 2 that the private element type can represent, then:

   $$X = 2^{\lfloor \log_2 amax \rfloor - E_{max}}$$

   where $\lfloor \log_2 amax \rfloor$ is the integer exponent of amax, that is, the exponent of the largest power of 2 not greater than amax. The encoding of e8m0 is "exponent + 127".

2. Compute the private elements P<sub>i</sub>: quantize $V_i / X$ to the private element type. When the maximum normal number is exceeded, clamp to the maximum normal value and preserve the sign, with rounding using roundTiesToEven (round to nearest, ties to even).

The maximum normal number and maximum power of 2 for each private element type are as follows:

**Table 12** Maximum normal number and maximum power of 2 for each private element type

| Private Element Type | Maximum Normal Number | Maximum Power of 2 ($2^{E_{max}}$) |
| --- | --- | --- |
| fp8_e4m3fn_t | 448 | $2^8$ = 256 |
| fp8_e5m2_t | 57344 | $2^{15}$ = 32768 |
| fp4x2_e2m1_t | 6 | $2^2$ = 4 |
| fp4x2_e1m2_t | $7 \times 2^{-2}$ = 1.75 | $2^0$ = 1 |

Taking amax = 120000 and the private element fp8_e4m3fn_t as an example: $\lfloor \log_2 120000 \rfloor = 16$, $X = 2^{16-8} = 2^8 = 256$; dividing amax by X yields 468.75, which exceeds the maximum normal number 448 of fp8_e4m3fn_t and is clamped to 448. Correspondingly, when the scale factor X is encoded as fp8_e8m0_t, the 8-bit encoded value is 8 + 127 = 135 (0x87). In this case, the maximum element within the block has a representation error of about 4.4%, while the remaining elements are all represented at full precision. When the values within the block are small overall (for example, amax = 100), $X = 2^{6-8} = 2^{-2} < 1$, and the scale factor amplifies the entire block to the interval where the private element type has the densest precision, so blocks with small values can also maintain precision.

#### MX Scale Computation (MxMatmul)

MxMatmul (Microscaling Matmul) is matrix multiplication with quantize coefficients: both the left cube and the right cube have corresponding quantize coefficient cubes, and the calculation formula is:

C = (scaleA ⊗ A) \* (scaleB ⊗ B) + Bias

where "⊗" represents broadcast multiplication. When the left/right cube and the left/right quantize coefficient cube are multiplied element-wise, every 32 elements in the K direction share a quantize factor. The shape of each operand is:

- A is the left cube, with a shape of [M, K]; scaleA is the left quantize coefficient cube, with a shape of [M, K/32];
- B is the right cube, with a shape of [K, N]; scaleB is the right quantize coefficient cube, with a shape of [K/32, N];
- C is the destination operand, with a shape of [M, N];
- Bias is the matrix multiplication bias, with a shape of [1, N], applied to each row of the result cube.

**Figure 10** MxMatmul matrix multiplication diagram

![](../../figures/mx_matmul.png "MxMatmul matrix multiplication diagram")

The input and output type combinations supported by MxMatmul are as follows (supported only by the Ascend 950PR&950DT products):

**Table 13** Quantization scenarios supported by MxMatmul

| Cube A | Cube B | ScaleA/ScaleB Cube | Bias Cube | Cube C |
| --- | --- | --- | --- | --- |
| fp4x2_e1m2_t | fp4x2_e1m2_t/fp4x2_e2m1_t | fp8_e8m0_t | float/half/bfloat16_t | float/half/bfloat16_t |
| fp4x2_e2m1_t | fp4x2_e2m1_t/fp4x2_e1m2_t | fp8_e8m0_t | float/half/bfloat16_t | float/half/bfloat16_t |
| fp8_e4m3fn_t | fp8_e4m3fn_t/fp8_e5m2_t | fp8_e8m0_t | float/half/bfloat16_t | float/half/bfloat16_t |
| fp8_e5m2_t | fp8_e4m3fn_t/fp8_e5m2_t | fp8_e8m0_t | float/half/bfloat16_t | float/half/bfloat16_t |

#### MX Configuration Method

The APIs for MX scale computation are divided into three categories:

- Basic API: [MmadMx](../../../api/SIMD-API/basic_api/cube_compute_ISASI/mmad_compute/MmadMx.md) executes MX matrix multiply-accumulate computation; data movement uses [LoadData (2D MX movement)](../../../api/SIMD-API/basic_api/cube_compute_ISASI/cube_compute_load/LoadData_2D_MX.md), where the left and right cubes are moved into the L0A/L0B Buffer in units of 512-byte fractals, and the quantize coefficient cubes are moved into the dedicated L0A_MX/L0B_MX Buffer (4 KB each) in units of 32-byte fractals.
- C API: [asc_mmad_mx](../../../api/SIMD-API/c_api/cube_compute/mmad_compute/asc_mmad_mx.md) executes MX matrix multiply-accumulate, and [asc_copy_l12l0a_mx](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_l12l0a_mx.md) and [asc_copy_l12l0b_mx](../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_l12l0b_mx.md) complete the data movement.
- Matmul advanced API: On the Host side, Tiling configures `MatrixMadType::MXMODE` through [SetMadType](../../../api/SIMD-API/adv_api/cube_compute/Matmul_Tiling/SetMadType.md) to enable the MxMatmul scenario, and sets the type information of the quantize coefficient cubes through [SetScaleAType](../../../api/SIMD-API/adv_api/cube_compute/Matmul_Tiling/SetScaleAType.md) and [SetScaleBType](../../../api/SIMD-API/adv_api/cube_compute/Matmul_Tiling/SetScaleBType.md); on the Kernel side, the types of A, scaleA, B, and scaleB are defined through MatmulTypeWithScale, a Matmul object is created with the MatmulWithScalePolicy, and the quantize coefficient cubes are set through [SetTensorScaleA](../../../api/SIMD-API/adv_api/cube_compute/Matmul_Kernel/SetTensorScaleA.md) and [SetTensorScaleB](../../../api/SIMD-API/adv_api/cube_compute/Matmul_Kernel/SetTensorScaleB.md).

Before cube computation, types such as half, bfloat16_t, and float must be quantized to the private elements of the MX format through the quantize API; after computation is complete, they can be restored through the anti-quantize API. [Quantize](../../../api/SIMD-API/adv_api/quantization/Quantize.md) and [AntiQuantize](../../../api/SIMD-API/adv_api/quantization/AntiQuantize.md) support mutual conversion between these types and low-bit-width types such as fp8_e5m2_t, fp8_e4m3fn_t, fp4x2_e2m1_t, fp4x2_e1m2_t, hifloat8_t, and int8_t.

MX cube movement and computation are new capabilities of the Ascend 950PR&950DT products. For the complete usage process and code examples, see [MxMatmul Scenario](../../operator_practice/simd_operator_impl/matrix_advanced_api/feature_scenarios/mx_matmul_scenario.md) and [mmad_mx example](https://gitcode.com/cann/asc-devkit/blob/9.3.0/examples/01_simd_cpp_api/03_basic_api/03_matrix_compute/mmad_mx).

MX scale computation applies only to the SIMD programming paradigm: MxMatmul is a cube computation feature, and all related APIs are SIMD APIs; the SIMT programming paradigm does not provide cube computation capability. In SIMD and SIMT mixed programming scenarios, MX configuration and computation must be completed on the SIMD side.

## hifloat Data Format

### hifloat8_t

hifloat8\_t Compared with other types, this type adds an exponent bit width control field D, which is used to indicate the encoding method of the exponent bits and mantissa bits: the width allocation between the exponent bits and mantissa bits is dynamically adjusted through the point field D, achieving a trade-off between precision and dynamic range within the 8-bit width.

hifloat8_t has different encoding methods according to different values of the point field D. The sign, exponent, and mantissa are abbreviated as 'S', 'E', and 'M', respectively. Their bit distribution is as follows:

**Figure 11** Bit distribution of S, E, and M under different point field D values

![](../../../api/figures/sem_bit_distribution.png "Bit distribution of S-E-M under different point field D values")

The bit width allocation and actual value calculation formula under each point field value are shown in the following table:

**Table 14** hifloat8_t type value range

| Sign Bit Width | Exponent Bit Width Control Field Bit Width | Exponent Bit Width | Mantissa Bit Width | Exponent Bit Width Control Field Value | Sign Value Range ($S_v$) | Exponent Value Range ($E_v$) | Mantissa Value Range ($M_v$) | Actual Value Calculation Formula |
| -------- | -------------------- | -------- | -------- | -------------------- | ----------------------------- | ----------------------------- | ----------------------------- | ---------------- |
| 1 | 4 | 0 | 3 | 4'b0000 | ±1 | - | [0, 7] | $S_v \times 2^{M_v - 23}$ |
| 1 | 4 | 0 | 3 | 4'b0001 | ±1 | 0 | [0, $7 * 2^{-3}$] | $S_v \times 2^{E_v} \times (1 + M_v)$ |
| 1 | 3 | 1 | 3 | 3'b001 | ±1 | ±1 | [0, $7 * 2^{-3}$] | $S_v \times 2^{E_v} \times (1 + M_v)$ |
| 1 | 2 | 2 | 3 | 2'b01 | ±1 | ±[2, 3] | [0, $7 * 2^{-3}$] | $S_v \times 2^{E_v} \times (1 + M_v)$ |
| 1 | 2 | 3 | 2 | 2'b10 | ±1 | ±[4, 7] | [0, $3 * 2^{-2}$] | $S_v \times 2^{E_v} \times (1 + M_v)$ |
| 1 | 2 | 4 | 1 | 2'b11 | ±1 | ±[8, 15] | [0, $2^{-1}$] | $S_v \times 2^{E_v} \times (1 + M_v)$ |

The special value bit representation of hifloat8_t is as follows:

**Table 15** hifloat8_t special value bit representation

| Special Value | S | D | E | M |
| --- | --- | --- | --- | --- |
| +0 | 0 | 0000 | - | 000 |
| nan | 1 | 0000 | - | 000 |
| +inf | 0 | 11 | 0111 | 1 |
| -inf | 1 | 11 | 0111 | 1 |

The calculation formula of the hifloat8_t data type is as follows:

- **Sign bit $S_v$**: s_bit_val represents the value of the sign bit, where 1 indicates a negative number and 0 indicates a non-negative number, $S_v = (-1)^{s\_bit\_val}$.
- **Exponent bits $E_v$**: composed of Es and Em. Es represents the sign of the exponent, and Em represents the value of the exponent. The bit sizes of Es and Em under different D field values are shown in the following table:

    **Table 16** Es and Em bit sizes differ under different D field values

    | D value | Es Value Range | Em Value Range |
    | ---- | --------- | --------- |
    | 3'b001 | 0~1 | - |
    | 2'b01 | 0~1 | 10~11 |
    | 2'b10 | 0~1 | 100~111 |
    | 2'b11 | 0~1 | 1000~1111 |

    es_bit_val represents the value of the exponent sign bit, which is the highest bit of E and is used to calculate the sign value of Ev $Es\_value$; the exponent value $Em\_value$ is the remaining bits of E except the highest bit plus a leading 1, used to calculate the actual value of Ev. The calculation formula of Ev is:

    (1) $Es\_value = (-1)^{es\_bit\_val}$

    (2) $Em\_value = (1 << m) | R$, where R is the remaining bit string of E except the highest bit, and m is its bit width

    (3) $Ev\_value = Es\_value * Em\_value$

    Taking E = 0b1100 (bit width 4) as an example: the highest bit is 1, so $Es\_value = -1$; the remaining bit string R = 0b100 with a leading implicit 1 gives $Em\_value = 0b1100$, that is, 12; therefore $Ev\_value = -12$.

- **Mantissa bits $M_v$**: The calculation formula of Mv is as follows, where M represents the bit value, and bit width of M represents the bit width of M.

    (4) $Mv\_value = M / 2^{\textit{bit width of M}}$

- In Normal and Subnormal modes, the value calculation formulas of floating-point numbers are different:

    In Normal mode, the value is composed of Sv, Ev, and Mv:

    (1) $value = S_v * 2^{E_v} * (1 + M_v)$

    In Subnormal mode, the value is composed of Sv and Mv, where $Mv = M$:

    (2) $value = S_v * 2^{M_v - 23}$

In the following example, the sign bit occupies 1 bit, the exponent bits occupy 2 bits, the mantissa bits occupy 3 bits, the D field is 2 bits b01, $S_v=1$, $E_v=3$, $M_v = 2^{-1} + 2^{-2}$. According to the actual value calculation formula $S_v \times 2^{E_v} \times (1 + M_v)$, the calculated result is 14. The subscript v represents the specific values of each part.

**Figure 12** hifloat8_t data type binary diagram, with a value of 14

![](../../../api/figures/hifloat8_binary.png)

### HF32

HF32 (half-fp32) is a high-performance float32 data format oriented to Cube (cube computation). Within the 32-bit width of fp32, it uses a shorter mantissa to achieve higher cube computation performance. It is not an independent user data type: it has no corresponding C++ type name. fp32 data is rounded to the HF32 format before participating in cube computation, intermediate computation uses HF32, and the final computation result is still output in the fp32 format to ensure compatibility of subsequent processing.

The difference between HF32 and float32 lies only in the mantissa bit width: the HF32 format of the Atlas A3 products and Atlas A2 products is shown in the following figure; the mantissa bit width of the HF32 format of the Ascend 950PR&950DT products is 10 bits.

**Figure 13** HF32 numerical precision diagram

![](../../../api/figures/mmad_hf32.png "HF32 numerical precision diagram")

**Figure 14** HF32 numerical precision diagram of the Ascend 950PR&950DT products

![](../../../api/figures/mmad_hf32_950.png "HF32 numerical precision diagram of the Ascend 950PR&950DT products")

### HF Computation Mode

HF computation mode is a high-performance float32 computation mode oriented to Cube (cube computation). Its target is fp32 matrix multiplication: in the scenario where both input matrices A and B are of the fp32 data type, after HF computation mode is enabled, fp32 data is converted and rounded to the HF32 format to participate in computation before the matrix multiplication operation is executed. The cube unit can therefore process fp32 input with a throughput close to that of half, significantly improving computation performance, at the cost of precision loss caused by one rounding at the input end. Intermediate computation and accumulation are still performed in HF32/wider internal precision, and the final computation result is still output in the fp32 format, which is transparent to the user.

The rounding mode of fp32-to-HF32 conversion and the switch of HF computation mode are configured through the following APIs. For the product support of each API, see the corresponding API document:

- Basic API: [SetHF32Mode](../../../api/SIMD-API/basic_api/cube_compute_ISASI/mmad_compute_aux_config/SetHF32Mode.md) enables or disables HF32 mode. After it is enabled, the fp32 data in L0A Buffer/L0B Buffer is rounded to HF32 before participating in Mmad computation;
- C API: [asc_enable_hf32](../../../api/SIMD-API/c_api/cube_compute/mmad_compute_aux_config/asc_enable_hf32.md) enables, [asc_disable_hf32](../../../api/SIMD-API/c_api/cube_compute/mmad_compute_aux_config/asc_disable_hf32.md) disables, and [asc_set_hf32_round_mode](../../../api/SIMD-API/c_api/cube_compute/mmad_compute_aux_config/asc_set_hf32_round_mode.md) sets the rounding mode.
- Matmul advanced API: on the Kernel side, it is set through [SetHF32](../../../api/SIMD-API/adv_api/cube_compute/Matmul_Kernel/SetHF32.md); on the Tiling side, [SetMadType](../../../api/SIMD-API/adv_api/cube_compute/Matmul_Tiling/SetMadType.md) corresponds to `MatrixMadType::HF32`. **The current version does not support** HF32 mode setting, and it can only be used to enable the MxMatmul scenario.

For the complete characteristic description of HF32, see [HF32 key features](../../../api/SIMD-API/basic_api/cube_compute_ISASI/mmad_compute_key_features/HF32.md).
