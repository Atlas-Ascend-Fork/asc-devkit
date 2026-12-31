# Floating-Point Computation Basics

<!-- md-trans-meta sourceCommit=fd9411aa6a86d5c0cc5842f288d30423f6db5ffa translatedAt=2026-12-07T05:48:39.892Z pushedAt=2026-12-28T11:32:46.913Z nl=2 -->

Since the IEEE-754 binary floating-point arithmetic standard was released in 1985, almost all mainstream computing systems have implemented it. IEEE-754 specifies how the result of a floating-point operation should be approximately represented. In a heterogeneous computing environment, the same operation may be executed on different hardware. To obtain the correct result while achieving the highest performance at the required precision, the many characteristics of floating-point computation must be fully considered.

This chapter introduces the basic properties of floating-point computation, including floating-point format, normal and subnormal numbers, special values, associativity and operation order, fused multiply-add, saturation and overflow handling, and rounding modes.

## Floating-Point Format

The format and functions of floating-point numbers are defined by the IEEE-754 standard. The standard specifies that binary floating-point data is encoded from three fields:

- **Sign**: 1 bit, indicating a positive or negative number.
- **Exponent**: the base-2 exponent encoded in bias form.
- **Significand (also called mantissa)**: encodes the fractional part of the numeric value.

**Figure 1** Floating-point number format diagram

![](../../figures/floating_point_format.png)

The IEEE-754 standard defines the encoding and properties of the following binary formats:

- 16 bits, that is, half precision (binary16), corresponding to the data type `half` in Ascend C;
- 32 bits, that is, single precision (binary32), corresponding to the data type `float` in C/C++ and Ascend C;
- 64 bits, that is, double precision (binary64), corresponding to the data type `double` in C/C++;
- 128 bits, that is, quadruple precision (binary128).

**Table 1** IEEE-754 binary floating-point formats

| Format | Total Bits | Sign Bit | Exponent Bit | Mantissa Bit | Exponent Bias |
| --- | --- | --- | --- | --- | --- |
| Half precision (binary16) | 16 | 1 | 5 | 10 | 15 |
| Single precision (binary32) | 32 | 1 | 8 | 23 | 127 |
| Double precision (binary64) | 64 | 1 | 11 | 52 | 1023 |
| Quadruple precision (binary128) | 128 | 1 | 15 | 112 | 16383 |

**Figure 2** IEEE-754 binary floating-point format diagram

![](../../figures/IEEE-754_binary_floating_point_format.png)

For details about the floating-point numbers and their formats supported by Ascend C, see [Ascend C Data Type Summary](./ascendc_data_type_summary.md).

For [normal numbers](#normal-and-subnormal-numbers), the numeric value corresponding to the encoding is computed as follows:

`(-1)^sign × 1.mantissa × 2^(exponent - bias)`

For [subnormal numbers](#normal-and-subnormal-numbers), the formula is modified to:

`(-1)^sign × 0.mantissa × 2^(1 - bias)`

The integer part "1." in the mantissa is implicit and does not occupy encoding bits.

For example, -192 = (-1)^1 × 2^7 × 1.5, encoded as a negative sign bit, exponent 7, and fractional part 0.5. The exponent 7 is represented as 7 + 127 = 134 = `10000110` in single precision, and as 7 + 1023 = 1030 = `10000000110` in double precision. The mantissa 0.5 = 2^-1, that is, the highest bit of the mantissa bit string is 1 and the remaining bits are 0. The binary encodings of -192 in single precision and double precision are shown in Table 2.

**Table 2** Binary encoding example of -192

| Format | Sign | Exponent | Mantissa |
| --- | --- | --- | --- |
| Single precision | 1 | 10000110 | 10000000000000000000000 |
| Double precision | 1 | 10000000110 | 1000000000000000000000000000000000000000000000000000 |

Because the number of bits in the mantissa field is limited, not all real numbers can be represented exactly. For example, the binary representation of two-thirds is 0.10101010..., with infinitely many digits after the decimal point. Therefore, two-thirds must be rounded before being stored in a floating-point number of limited precision. The rules and modes of rounding are specified by IEEE-754, among which the most commonly used is "round-to-nearest-ties-to-even", abbreviated as round-to-nearest. See the [Rounding Mode](#rounding-mode) section in this chapter.

## Normal and Subnormal Numbers

A floating-point value whose exponent field is neither all zeros nor all ones is called a normal number.

An important characteristic of floating-point numbers is that the gap between the smallest representable positive normal number (FLT_MIN in single precision) and 0 is much larger than the gap between FLT_MIN and the next smallest normal number. In other words, if subnormal numbers are not supported, a value will suddenly collapse to 0 on underflow, rather than gradually losing precision.

Subnormal numbers (also called denormals) are introduced precisely to solve this problem. The exponent field of a subnormal number is all zeros, and at least 1 bit in the mantissa is 1. Subnormal numbers are a necessary part of the IEEE-754 standard.

**Table 3** Encoding diagram near 0 in single precision

| Value Category | Sign | Exponent | Mantissa |
| --- | --- | --- | --- |
| Smallest normal number (2^-126) | 0 | 00000001 | 00000000000000000000000 |
| Largest subnormal number | 0 | 00000000 | 11111111111111111111111 |
| Smallest subnormal number (2^-149) | 0 | 00000000 | 00000000000000000000001 |
| +0 | 0 | 00000000 | 00000000000000000000000 |

The value of a subnormal number varies continuously between the smallest and largest subnormal numbers: the exponent field remains all zeros, and the numeric information is carried entirely by the mantissa, which gradually approaches the smallest normal number as the mantissa increases, thereby achieving "gradual underflow".

Among the floating-point data types supported by Ascend C, except for fp8_e8m0_t (which has no mantissa bits and can represent only powers of 2), all other floating-point types encode subnormal numbers in the IEEE-754 style. The subnormal ranges of each type are summarized as follows:

**Table 4** Subnormal ranges of Ascend C floating-point data types

| Type | Sign Bit | Exponent Bit | Mantissa Bit | Smallest Positive Subnormal Number | Largest Positive Subnormal Number | Subnormal Support |
| --- | --- | --- | --- | --- | --- | --- |
| half | 1 | 5 | 10 | 2^-24 | 2^-14 - 2^-24 | Supported |
| bfloat16_t | 1 | 8 | 7 | 2^-133 | 2^-126 - 2^-133 | Supported |
| float | 1 | 8 | 23 | 2^-149 | 2^-126 - 2^-149 | Supported |
| double | 1 | 11 | 52 | 2^-1074 | 2^-1022 - 2^-1074 | Supported |
| fp8_e5m2_t | 1 | 5 | 2 | 2^-16 | 2^-14 - 2^-16 | Supported |
| fp8_e4m3fn_t | 1 | 4 | 3 | 2^-9 | 2^-6 - 2^-9 | Supported |
| fp8_e8m0_t | 0 | 8 | 0 | - | - | Not supported; only pure powers of 2, no mantissa |
| fp4x2_e2m1_t | 1 | 2 | 1 | 0.5 | 0.5 | Supported |
| fp4x2_e1m2_t | 1 | 1 | 2 | 0.25 | 0.75 | Supported |

## Special Values of Floating-Point Numbers

The IEEE-754 standard defines three types of special values for floating-point numbers: zero, infinity, and NaN.

**Zero**:

- Zero in the mathematical sense.
- Floating-point zero has two representations: +0 and -0, which differs from integer zero, which has only one representation.
- The comparison `+0 == -0` returns true.
- Zero is encoded as an exponent field and a mantissa field that are all zeros.

**Infinity**:

- When the result exceeds the representable range, the operation result is +Infinity or -Infinity.
- Infinity is encoded as an exponent field of all ones and a mantissa field of all zeros, with exactly two encodings: +∞ and -∞.
- Arithmetic operations between infinity and finite non-zero values usually produce infinity; indeterminate forms such as Inf × 0.0, Inf - Inf, Inf / Inf, and 0.0 / 0.0 produce NaN.

**NaN (Not-a-Number)**:

NaN is provided in two forms:

- **Quiet NaN (qNaN)**: used to propagate errors produced by invalid operations or invalid values. Invalid arithmetic operations usually produce a quiet NaN, which is encoded with the most significant bit of the mantissa set to 1.
- **Signaling NaN (sNaN)**: used to trigger an invalid operation exception, generally created explicitly by the program, and encoded with the most significant bit of the mantissa set to 0.

NaN has the following four characteristics:

- It represents an undefined or unrepresentable value. Common examples that produce it are 0.0 / 0.0, sqrt(-1.0), and Inf - Inf.
- NaN is encoded as an exponent field of all ones and a mantissa of any non-all-zero pattern, giving a total of 2^(number of mantissa bits + 1) - 2 possible encodings. Taking single precision as an example, there are 2^24 - 2 = 16777214 encodings.
- Any arithmetic operation involving NaN produces NaN as its result.
- Any ordered comparison involving NaN (<, <=, >, >=, ==) returns false, including `NaN == NaN` (non-reflexivity); the unordered comparison `NaN != NaN` returns true.

**Table 5** Summary of special value encodings

| Special Values | Sign | Exponent | Mantissa | Description |
| --- | --- | --- | --- | --- |
| ±0 | 0 or 1 | All zeros | All zeros | +0 and -0 are equal |
| Subnormal number | 0 or 1 | All zeros | At least 1 bit is 1 | Gradual underflow |
| Normal number | 0 or 1 | Not all zeros and not all ones | Any | Regular numeric value |
| ±∞ | 0 or 1 | All ones | All zeros | Exactly two encodings |
| NaN | 0 or 1 | All ones | Not all zeros | The highest mantissa bit is 1 for qNaN and 0 for sNaN |

## Associativity and Operation Order

It should be noted that, due to the limited precision of floating-point numbers, the rules and properties of mathematical arithmetic cannot be directly applied to floating-point arithmetic. The following example shows the case of single-precision values A, B, and C when summed using different association orders:

As a reference, the exact mathematical result is given below, showing the results of the two association orders in pure mathematics, that is, under infinite precision:

```text
A = 2^1 × 1.00000000000000000000001

B = 2^0 × 1.00000000000000000000001

C = 2^3 × 1.00000000000000000000001

(A + B) + C = 2^3 × 1.01100000000000000000001011

A + (B + C) = 2^3 × 1.01100000000000000000001011
```

Mathematically, (A + B) + C and A + (B + C) are equal.

Let rn(x) denote performing one rounding on x. In single-precision floating-point arithmetic, the same computation is executed in the `round-to-nearest` mode specified by IEEE-754, yielding:

```text
A + B = 2^1 × 1.1000000000000000000000110000…

rn(A + B) = 2^1 × 1.10000000000000000000010

B + C = 2^3 × 1.0010000000000000000000100100…

rn(B + C) = 2^3 × 1.00100000000000000000001

A + B + C = 2^3 × 1.0110000000000000000000101100…

rn(rn(A + B) + C) = 2^3 × 1.01100000000000000000010

rn(A + rn(B + C)) = 2^3 × 1.01100000000000000000001
```

It can be seen that the result computed according to IEEE-754 differs from the exact mathematical result; more importantly, rn(rn(A + B) + C) and rn(A + rn(B + C)) also differ from each other. In this example, rn(A + rn(B + C)) is closer to the correct mathematical result than rn(rn(A + B) + C).

This example shows that associativity does not hold in floating-point arithmetic: changing the association order of addition yields different results, even if each operation strictly follows the rounding specified by IEEE-754.

## Fused Multiply-Add

The fused multiply-add (FMA) operation requires only a single rounding to obtain the result. Without FMA, the result requires double rounding: one for multiplication and one for addition. Because only one rounding is performed, FMA can produce a more exact result.

First, consider a decimal example to illustrate how FMA works. Compute x^2 - 1 with five significant digits, that is, four digits after the decimal point:

When x = 1.0008, the correct mathematical result is $x^2 - 1 = 1.60064 \times 10^{-3}$. The closest number representable using only four digits after the decimal point is $1.6006 \times 10^{-3}$.

FMA obtains the correct result with only a single rounding: $rn(x \times x - 1) = 1.6006 \times 10^{-3}$.

Another approach is to execute the multiplication and addition separately. x^2 = 1.00160064, and after rounding $rn(x \times x) = 1.0016$. The final result is $rn(rn(x \times x) - 1) = 1.6000 \times 10^{-3}$.

When the multiplication and addition are rounded separately, the obtained result deviates by $0.00064 \times 10^{-3}$ (that is, $6.4 \times 10^{-7}$); whereas the FMA computation deviates by only $0.00004 \times 10^{-3}$ (that is, $4 \times 10^{-8}$), and its result is closest to the correct mathematical answer. The results are summarized as follows:

$$
\begin{aligned}
x &= 1.0008 \\
x^2 &= 1.00160064 \\
x^2 - 1 &= 1.60064 \times 10^{-3} \quad \text{ (true value)} \\
rn(x^2 - 1) &= 1.6006 \times 10^{-3} \quad \text{ (fused multiply-add)} \\
rn(x^2) &= 1.0016 \\
rn(rn(x^2) - 1) &= 1.6000 \times 10^{-3} \quad \text{ (multiply then add)}
\end{aligned}
$$

The following is another example using binary single-precision values:

$$
\begin{aligned}
A &= 2^0 \times 1.00000000000000000000001 \\
B &= -2^0 \times 1.00000000000000000000010 \\
rn(A \times A + B) &= 2^{-46} \times 1.00000000000000000000000 \quad \text{ (fused multiply-add)} \\
rn(rn(A \times A) + B) &= 0 \quad \text{ (multiply then add)}
\end{aligned}
$$

Computing the multiplication and addition separately causes a complete loss of precision, yielding 0; whereas using FMA yields a result equal to the mathematical true value.

FMA helps prevent precision loss caused by cancellation. Cancellation refers to the situation where adding quantities of similar magnitude and opposite signs cancels out a large number of leading significant bits, reducing the number of significant bits in the result. FMA computes a double-width product in the multiplication stage, so even if cancellation occurs in the addition stage, the product still contains enough significant bits to produce an exact result.

### Differences Between SIMD and SIMT Fused Multiply-Add

In the SIMD and SIMT programming paradigms, the way fused multiply-add is obtained and the granularity of control are fundamentally different.

**SIMD paradigm**: whether fusion occurs is explicitly determined by the API written by the user. SIMD computation is expressed through API calls, each of which independently issues an instruction, so the fused path and the step-by-step path are clearly separable.

- The following APIs are fused APIs:
  - Basic API [Axpy](../../../api/SIMD-API/basic_api/memory_vector_compute/composite_compute/Axpy.md): a single multiply-add instruction.
  - Basic API [MulDstAdd](../../../api/SIMD-API/basic_api/reg_vector_compute/composite_compute/MulDstAdd.md): three-operand fused multiply-add.
  - Advanced API [Fma](../../../api/SIMD-API/adv_api/math_compute/Fma_interface/Fma.md): computes the product of two inputs element-wise and adds it to a third input.
- The following are step-by-step computation APIs: calling [Mul](../../../api/SIMD-API/basic_api/memory_vector_compute/basic_arithmetic/Mul.md) and [Add](../../../api/SIMD-API/basic_api/memory_vector_compute/basic_arithmetic/Add.md) separately, which involves double rounding and allows the intermediate result to be obtained.

**SIMT paradigm**: the scalar expression `x * y + z` is optimized by the compiler into a multiply-add instruction, that is, fused multiply-add is obtained by default. It can also be called explicitly through functions:

- [fmaf](../../../api/SIMT-API/math_functions/float_math_functions/fmaf.md)(x, y, z): fused multiply-add for float.
- `__hfma(x, y, z)`: fused multiply-add for the [bfloat16 data type](../../../api/SIMT-API/math_functions/bfloat16_type/bfloat16_arithmetic_functions/__hfma.md) and the [half data type](../../../api/SIMT-API/math_functions/half_type/half_arithmetic_functions/__hfma.md), which rounds the result following the CAST_RINT mode, with additional [bfloat16 data type __hfma_relu](../../../api/SIMT-API/math_functions/bfloat16_type/bfloat16_arithmetic_functions/__hfma_relu.md) and [half data type __hfma_relu](../../../api/SIMT-API/math_functions/half_type/half_arithmetic_functions/__hfma_relu.md) variants.

## Saturation and Overflow Handling

When the operation result exceeds the range that the floating-point type can represent, the IEEE-754 operation result does not wrap around or report an error, but instead returns +Infinity or -Infinity. For details, see the [Special Values](#special-values-of-floating-point-numbers) section.

In Ascend C floating-point operations, there are saturation mode and non-saturation mode. In type conversion scenarios, saturation mode controls the handling of the special values nan and inf, as well as results that exceed the range of the target type after conversion. There are two modes:

**Table 6** Conversion results in saturation and non-saturation modes

| Input Case | Non-Saturation Mode | Saturation Mode |
| --- | --- | --- |
| Input exceeds the maximum value that the target type can represent | +inf | Maximum of the target type |
| Input exceeds the minimum value that the target type can represent | -inf | Minimum of the target type |
| Input is +inf | +inf | Maximum of the target type |
| Input is -inf | -inf | Minimum of the target type |
| Input is nan | nan | 0 |

Taking float-to-half conversion as an example, the conversion results of the two modes are as follows:

**Table 7** Example conversion results of float-to-half in saturation and non-saturation modes

| Input | Saturation Mode | Non-Saturation Mode |
| --- | --- | --- |
| inf | 65504 (maximum half value) | inf |
| -inf | -65504 | -inf |
| nan | 0 | nan |

### Setting Saturation Mode

The setting of saturation mode is divided into two scenarios, SIMD and SIMT, by programming paradigm: the SIMD scenario has two setting manners, single instruction and register; the SIMT scenario does not support setting saturation mode, and the saturation setting takes effect only through the SIMD side in SIMD and SIMT mixed programming.

#### SIMD Scenario

**Register manner**:

- Set the global saturation switch by mode through [SetSaturationFlag](../../../api/SIMD-API/basic_api/special_register_access/SetSaturationFlag_ISASI.md). In essence, it is an encapsulation of the saturation-related bits of the CTRL register.
- Set the saturation mode by directly reading and writing the corresponding bits through the basic API [SetCtrlSpr](../../../api/SIMD-API/basic_api/special_register_access/SetCtrlSpr_ISASI.md) or the C API [asc_set_ctrl](../../../api/SIMD-API/c_api/spr/asc_set_ctrl.md).

**Single instruction manner**: The saturation mode is encoded into the instruction as an instruction operand at compile time, and is used only for the saturation mode setting of data type conversion.

- [Reg vector computation Cast](../../../api/SIMD-API/basic_api/reg_vector_compute/type_conversion/Cast.md) sets it through the template parameter `CastTrait::satMode`: `SatMode::SAT` is saturation mode, and `SatMode::NO_SAT` is non-saturation mode.
- [Memory vector computation Cast](../../../api/SIMD-API/basic_api/memory_vector_compute/type_conversion/Cast.md) does not provide a single-API saturation mode parameter, and its single-API configuration is fixed to saturation mode.

#### SIMT Scenario

The SIMT programming scenario does not support setting saturation mode: setting the CTRL register is not supported yet. In the SIMD and SIMT mixed programming scenario, the global saturation mode can be controlled through the [SetSaturationFlag](../../../api/SIMD-API/basic_api/special_register_access/SetSaturationFlag_ISASI.md) or [SetCtrlSpr(ISASI)](../../../api/SIMD-API/basic_api/special_register_access/SetCtrlSpr_ISASI.md) API. For details, see [SIMT Saturation Mode Setting](../../../api/SIMT-API/math_functions/common_constraints.md#saturation-mode-setting).

## Rounding Mode

The IEEE-754 standard defines four rounding modes:

**Table 8** IEEE-754 rounding modes

| Rounding Mode | Meaning |
| --- | --- |
| rn | Round to nearest, ties to even |
| rz | Round towards zero |
| ru | Round up, towards +∞ (round towards +∞) |
| rd | Round down, towards -∞ (round towards -∞) |

On this basis, the type conversion APIs of Ascend C provide richer rounding modes:

**Table 9** Rounding modes supported by type conversion APIs

| Rounding Mode | Description |
| --- | --- |
| CAST_NONE | When precision loss exists in the conversion process, it is handled in CAST_RINT mode; when no precision loss exists, no rounding is performed |
| CAST_RINT | Round half to even |
| CAST_FLOOR | Round down |
| CAST_CEIL | Round up |
| CAST_ROUND | Round half away from zero |
| CAST_TRUNC | Round towards zero |
| CAST_ODD | Round to nearest odd |
| CAST_HYBRID | Currently refers to a kind of random rounding used when the output result is hi8 data |

Behavior examples of each rounding mode (float to half, input 0.5 + 2^(-12), written in the float representation form 2^(-1) × (1 + 2^(-11)); the exponent bits of half can represent 2^(-1), but there are only 10 mantissa bits, so rounding is required):

- In CAST_RINT mode, rounding yields mantissa 0000000000, and the final representation result is 0.5;
- In CAST_FLOOR mode, rounding yields mantissa 0000000000, and the final representation result is 0.5;
- In CAST_CEIL mode, rounding yields mantissa 0000000001, and the final representation result is 0.5 + 2^(-11);
- In CAST_ROUND mode, rounding yields mantissa 0000000001, and the final representation result is 0.5 + 2^(-11);
- In CAST_TRUNC mode, rounding yields mantissa 0000000000, and the final representation result is 0.5;
- In CAST_ODD mode, rounding yields mantissa 0000000001, and the final representation result is 0.5 + 2^(-11).

The rounding mode handles precision loss within the representable range of the target type; when the input or conversion result exceeds the representable range of the target type, such as input 1e10 when converting float to half, the rounding mode no longer applies, and the overflow behavior is determined by the saturation mode. In the floating-point to floating-point scenario, the handling behavior of the two types of modes for overflow and special values is as follows:

**Table 10** Saturation and overflow behavior of floating-point to floating-point conversion

| Input Case | Saturation Mode | Non-Saturation Mode |
| --- | --- | --- |
| The absolute value exceeds the maximum of the target type (such as float 1e10 to half) | Saturates to ±MAX (the maximum/minimum finite value of the target type, such as ±65504 for half) | Overflows to ±inf |
| Input ±inf | Saturates to ±MAX | Maintains ±inf |
| Input nan | Saturates to 0 | Maintains nan |

Note: The preceding table applies to target types with inf encoding, such as half and bfloat16_t. fp8_e4m3fn_t has no inf encoding; in non-saturation mode, when the value exceeds the range or the input is ±inf, the output is nan; in saturation mode, the input nan outputs 0 by default. For the special overflow behavior of types such as fp8_e8m0_t and fp4x2_e2m1_t, see [Precision Conversion](../../../api/SIMD-API/basic_api/data_structures/precision_conversion.md).

For specific conversion rule examples of floating-point data types, see [SIMD Precision Conversion](../../../api/SIMD-API/basic_api/data_structures/precision_conversion.md) and [SIMT Precision Conversion](../../../api/SIMT-API/math_functions/data_type_conversion/overview.md).

For the specific rounding type support, see the API manual: [Reg vector computation Cast](../../../api/SIMD-API/basic_api/reg_vector_compute/type_conversion/Cast.md), [Memory vector computation Cast](../../../api/SIMD-API/basic_api/memory_vector_compute/type_conversion/Cast.md), and [SIMT Data Type Conversion APIs](../../../api/SIMT-API/math_functions/data_type_conversion/type_conversion_functions/type_conversion_functions.md).
