# Overview

<!-- md-trans-meta sourceCommit=469aed2f5d74d6ccb4caa70ba692072826672661 translatedAt=2026-12-09T03:05:56.686Z pushedAt=2026-12-28T11:35:01.095Z nl=2 -->

Type conversion includes implicit conversion and explicit conversion. Implicit conversion is performed automatically by the system when types do not match. Explicit conversion is actively completed by calling the type conversion API, which converts the input data from the source type to the target type and returns the conversion result. The entire conversion process follows the specified processing rules. The result of type conversion is affected by the rounding mode and the saturation mode. For details about the representation of floating-point numbers and rounding rules, see [type conversion](../../../SIMD-API/basic_api/memory_vector_compute/type_conversion/Cast.md#section618mcpsimp).

## Implicit Conversion

Implicit conversion is the behavior in which the system automatically converts data from the source type to the target type without explicitly specifying the target type.

The following is an example of implicit conversion.

```cpp
int32_t a;
a = 2.2f; // a = 2
```

- Integer input and integer output:
  The input and output are int8_t/uint8_t/int16_t/uint16_t/int32_t/uint32_t/int64_t/uint64_t, and the rounding rule follows [CAST_TRUNC](../../../SIMD-API/basic_api/data_structures/precision_conversion.md#tab1).
- Floating-point input and integer output:
  - The input is float, and the output is int32_t/uint32_t/int64_t/uint64_t
  - The input is half or bfloat16_t, and the output is int32_t/uint32_t

  The rounding rule follows [CAST_TRUNC](../../../SIMD-API/basic_api/data_structures/precision_conversion.md#tab1).

  When wide-range data is converted to narrow-range data:
  - If the input is +inf, or exceeds the maximum value that this type can represent, the conversion result is the maximum value.
  - If the input is -inf, or is less than the minimum value that this type can represent, the conversion result is the minimum value.
  - If the input is nan, the conversion result is 0.
- Integer input, floating-point output:
  - int32_t/uint32_t input, float/half/bfloat16_t output
  - int64_t/uint64_t input, float output
  The rounding rule follows [CAST_RINT](../../../SIMD-API/basic_api/data_structures/precision_conversion.md#tab1).

  When wide-range data is converted to narrow-range data:
  - If the input exceeds the range that this type can represent, the conversion result is the inf value of the corresponding sign.
- Floating-point input, floating-point output:
  - Input is float, and output is half/bfloat16_t
  - Input is half, and output is float/bfloat16_t
  - Input is bfloat16_t, and output is float/half

  The rounding rule follows [CAST_RINT](../../../SIMD-API/basic_api/data_structures/precision_conversion.md#tab1).

  When wide-range data is converted to narrow-range data:
  - If the input exceeds the range representable by the type, the conversion result is the inf value of the corresponding sign.
  - If the input is nan, the conversion result is nan.

The following is an example of implicit conversion:

```cpp
// Convert int8_t to uint8_t.
int8_t a = -100;
uint8_t b = a; // b = 156

// Convert half to int32_t.
half a = 60000.6;
int32_t b = a; // b = 60000

// Convert int32_t to half.
int32_t a = 100000;
half b = a; // b = inf. 100000 exceeds the range representable by the half type.

// Convert float to half.
float a = -100000.0f;
half b = a; // b = -inf. -100000.0f exceeds the range representable by the half type.
```

## Rounding Mode

The rounding mode controls how precision loss is handled during type conversion.

**Table 1** Rounding modes supported by type conversion APIs

| Rounding Mode | Description | API Name Format |
| --- | --- | --- |
| CAST_RINT | Round to nearest, ties to even | srctype2dsttype_rn |
| CAST_FLOOR | Round down | srctype2dsttype_rd |
| CAST_CEIL | Round up | srctype2dsttype_ru |
| CAST_ROUND | Round half away from zero | srctype2dsttype_rna |
| CAST_TRUNC | Round toward zero | srctype2dsttype_rz |
| CAST_ODD | Round to nearest odd | srctype2dsttype_ro |
| CAST_HYBRID | A stochastic rounding currently used specifically when the output result is hi8 data | srctype2dsttype_rh |

The table above lists the API name format corresponding to each input mode, where srctype indicates the input source operand type and dsttype indicates the output target type. For example, the API name for converting a float type to a half type with CAST\_RINT mode rounding is \_\_float2half\_rn.

## Saturation Behavior

Saturation behavior controls the handling of special values such as nan and inf, as well as results that exceed the target type range after conversion. For the description of the two modes of saturation behavior and the way the CTRL register and API suffix control saturation behavior, see [Saturation Mode Setting](../common_constraints.md#saturation-mode-setting).

## Data Type Conversion Rule Examples

- Input data type is float:
  - Output data type is float:

     Round src according to the rounding mode (precision conversion processing mode; see [Table 1](#rounding-mode)), and store the result in dst in float format.

     Example: For input 0.5, CAST_RINT mode outputs 0.0, CAST_FLOOR mode outputs 0.0, CAST_CEIL mode outputs 1.0, CAST_ROUND mode outputs 1.0, and CAST_TRUNC mode outputs 0.0.
  - Output data type is half:

    Example 1: For input 0.5 + 2^(-12), written in float representation: 2^(-1) \* (1 + 2^(-11)), therefore E = -1 + 127 = 126 and M = 2^(-11). The exponent bits of half can represent 2^(-1), with E = -1 + 15 = 14, but half has only 10 mantissa bits, so rounding is required.

    CAST_RINT mode rounding yields mantissa 0000000000, E = 14, M = 0, and the final representation result is 0.5;

    CAST_FLOOR mode rounding yields mantissa 0000000000, E = 14, M = 0, and the final representation result is 0.5;

    CAST_CEIL mode rounding yields mantissa 0000000001, E = 14, M = 2^(-10), and the final representation result is 0.5 + 2^(-11);

    CAST_ROUND mode rounding yields mantissa 0000000001, E = 14, M = 2^(-10), and the final representation result is 0.5 + 2^(-11);

    CAST_TRUNC mode rounding yields mantissa 0000000000, E = 14, M = 0, and the final representation result is 0.5;

    CAST_ODD mode rounding yields mantissa 0000000001, E = 14, M = 2^(-10), and the final representation result is 0.5 + 2^(-11).

    For the final saturation behavior of float-to-half conversion, see [Table 2 in *Common Constraints*](../common_constraints.md#ways-to-control-saturation-behavior).

    Example 2: For input inf, the saturation mode outputs 65504, and the non-saturation mode outputs inf.

    Example 3: For input -inf, the saturation mode outputs -65504, and the non-saturation mode outputs -inf.

    Example 4: For input nan, the saturation mode outputs 0, and the non-saturation mode outputs nan.
  - When the output data type is bfloat16_t:

    Example 1: For input 0.5 + 2^(-9) + 2^(-11), written in the float representation form: 2^(-1) \* (1 + 2^(-8) + 2^(-10)), therefore E = -1 + 127 = 126, M = 2^(-8) + 2^(-10). The number of exponent bits of bfloat16_t is the same as that of float, with E = 126, but bfloat16_t has only 7 mantissa bits, so rounding is required.

    CAST_RINT mode rounding yields mantissa 0000001, E = 126, M = 2^(-7), and the final representation result is 0.5 + 2^(-8);

    CAST_FLOOR mode rounding yields a mantissa of 0000000, E = 126, M = 0, and the final representation result is 0.5;

    CAST_CEIL mode rounding yields a mantissa of 0000001, E = 126, M = 2^(-7), and the final representation result is 0.5 + 2^(-8);

    CAST_ROUND mode rounding yields a mantissa of 0000001, E = 126, M = 2^(-7), and the final representation result is 0.5 + 2^(-8);

    CAST_TRUNC mode rounding yields a mantissa of 0000000, E = 126, M = 0, and the final representation result is 0.5.

    For the final saturation behavior of float-to-bfloat16_t conversion, see [Table 2 in *Common Constraints*](../common_constraints.md#ways-to-control-saturation-behavior).

    Example 2: For input inf, the saturation mode outputs approximately 3.39\*10^38, and the non-saturation mode outputs inf.

    Example 3: For input -inf, the saturation mode outputs approximately -3.39\*10^38, and the non-saturation mode outputs -inf.

    Example 4: For input nan, the saturation mode outputs 0, and the non-saturation mode outputs nan.
  - When the output data type is int32_t:

    Example 1: For input 2^22 + 0.5, CAST_RINT mode outputs 2^22, CAST_FLOOR mode outputs 2^22, CAST_CEIL mode outputs 2^22 + 1, CAST_ROUND mode outputs 2^22 + 1, and CAST_TRUNC mode outputs 2^22.

    Example 2: Input inf, output 2^31-1.

    Example 3: Input -inf, output -2^31.

    Example 4: Input nan, output 0.
  - Output data type is uint32_t:

    Example 1: Input 2^22 + 0.5, CAST_RINT mode outputs 2^22, CAST_FLOOR mode outputs 2^22, CAST_CEIL mode outputs 2^22 + 1, CAST_ROUND mode outputs 2^22 + 1, CAST_TRUNC mode outputs 2^22.

    Example 2: Input inf, output 2^32-1.

    Example 3: Input -inf, output 0.

    Example 4: Input nan, output 0.
  - Output data type is int64_t:

    Example 1: Input 2^22 + 0.5, CAST_RINT mode outputs 2^22, CAST_FLOOR mode outputs 2^22, CAST_CEIL mode outputs 2^22 + 1, CAST_ROUND mode outputs 2^22 + 1, CAST_TRUNC mode outputs 2^22.

    Example 2: Input inf, output 2^63-1.

    Example 3: Input -inf, output -2^63.

    Example 4: Input nan, output 0.
  - Output data type is uint64_t:

    Example 1: Input 2^22 + 0.5, CAST_RINT mode outputs 2^22, CAST_FLOOR mode outputs 2^22, CAST_CEIL mode outputs 2^22 + 1, CAST_ROUND mode outputs 2^22 + 1, CAST_TRUNC mode outputs 2^22.

    Example 2: Input inf, output 2^64-1.

    Example 3: Input -inf, output 0.

    Example 4: Input nan, output 0.
  - Output data type is hifloat8_t:

    Round src according to the rounding mode, and store the result in dst in hifloat8_t format (overflow is handled by saturation by default).

    Example: For input 1.75, the CAST_ROUND mode outputs 1.75; for CAST_HYBRID, see [Table 9](../../../SIMD-API/basic_api/reg_vector_compute/type_conversion/Cast.md#float-to-hifloat8_t-conversion-rule) for the output.
  - The output data type is float8_e4m3_t:

    Round src according to the rounding mode, and store the result in dst in float8_e4m3_t format (overflow is handled by saturation by default).

    Example: For input 2.5, the CAST_RINT mode outputs 2.5.
  - The output data type is float8_e5m2_t:

    Round src according to the rounding mode, and store the result in dst in float8_e5m2_t format (overflow is handled by saturation by default).

    Example: For input 2.5, the CAST_RINT mode outputs 2.5.
- Input data type is half:
  - Output data type is half:

    Round src according to the rounding mode and store it in dst in half format.

    Example: Input 0.5,

    CAST_RINT mode outputs 0.0, CAST_FLOOR mode outputs 0.0, CAST_CEIL mode outputs 1.0, CAST_ROUND mode outputs 1.0, and CAST_TRUNC mode outputs 0.0.
  - Output data type is float:

    There is no precision conversion issue, and the rounding mode has no effect.

    Example 1: Input 1.5 - 2^(-10), output 1.5 - 2^(-10). Converting half to float supports only the non-saturation mode.

    Example 2: Input inf, output inf.

    Example 3: Input -inf, output -inf.

    Example 4: Input nan, output nan.
  - Output data type is bfloat16_t:

    Example 1: Input 0.5 + 2^(-9) + 2^(-11), written in the half representation form: 2^(-1) \* (1 + 2^(-8) + 2^(-10)), so E = -1 + 15 = 14 and M = 2^(-8) + 2^(-10). The exponent bits of bfloat16_t can represent 2^(-1), E = -1 + 127 = 126, but bfloat16_t has only 7 mantissa bits, so rounding is required.

    In CAST_RINT mode rounding, the mantissa is 0000001, E = 126, M = 2^(-7), and the final representation result is 0.5 + 2^(-8);

    In CAST_FLOOR mode rounding, the mantissa is 0000000, E = 126, M = 0, and the final representation result is 0.5;

    In CAST_CEIL mode rounding, the mantissa is 0000001, E = 126, M = 2^(-7), and the final representation result is 0.5 + 2^(-8);

    In CAST_ROUND mode rounding, the mantissa is 0000001, E = 126, M = 2^(-7), and the final representation result is 0.5 + 2^(-8);

    In CAST_TRUNC mode rounding, the mantissa is 0000000, E = 126, M = 0, and the final representation result is 0.5.

    For the final saturation behavior of half-to-bfloat16_t conversion, see [Table 3 in *Common Constraints*](../common_constraints.md#ways-to-control-saturation-behavior).

    Example 2: For input inf, the saturation mode outputs approximately 3.39\*10^38, and the non-saturation mode outputs inf.

    Example 3: For input -inf, the saturation mode outputs approximately -3.39\*10^38, and the non-saturation mode outputs -inf.

    Example 4: For input nan, the saturation mode outputs 0, and the non-saturation mode outputs nan.
  - When the output data type is int32_t:

    Example 1: For input 2^9 + 0.5, the CAST_RINT mode outputs 2^9, the CAST_FLOOR mode outputs 2^9, the CAST_CEIL mode outputs 2^9 + 1, the CAST_ROUND mode outputs 2^9 + 1, and the CAST_TRUNC mode outputs 2^9.

    Example 2: For input inf, the output is 2^31-1.

    Example 3: For input -inf, the output is -2^31.

    Example 4: For input nan, the output is 0.
  - The output data type is uint32_t:

    Example 1: For input 2^9 + 0.5, the CAST_RINT mode outputs 2^9, the CAST_FLOOR mode outputs 2^9, the CAST_CEIL mode outputs 2^9 + 1, the CAST_ROUND mode outputs 2^9 + 1, and the CAST_TRUNC mode outputs 2^9.

    Example 2: For input inf, the output is 2^32-1.

    Example 3: For input -inf, the output is 0.

    Example 4: For input nan, the output is 0.
  - The output data type is hifloat8_t:

    Round src according to the rounding mode and store the result in dst in hifloat8_t format (overflow is handled by saturation by default).

    Example: input 1.75,

    The CAST_ROUND mode outputs 1.75. For the CAST_HYBRID mode, see [Table 10](../../../SIMD-API/basic_api/reg_vector_compute/type_conversion/Cast.md#half-to-hifloat8_t-conversion-rule) for the output.
- Input data type is bfloat16_t:
  - Output data type is bfloat16_t:

    Round src according to the rounding mode and store the result in dst in bfloat16_t format.

    Example: input 0.5,

    CAST_RINT mode outputs 0.0, CAST_FLOOR mode outputs 0.0, CAST_CEIL mode outputs 1.0, CAST_ROUND mode outputs 1.0, and CAST_TRUNC mode outputs 0.0.
  - Output data type is float:

    There is no precision conversion issue, and the rounding mode has no effect.

    Example 1: Input 1.5 - 2^(-6), output 1.5 - 2^(-6). bfloat16_t to float conversion supports only non-saturation mode.

    Example 2: Input inf, output inf.

    Example 3: Input -inf, output -inf.

    Example 4: Input nan, output nan.
  - Output data type is half:

    Example 1: Input 1.5 - 2^(-6), output 1.5 - 2^(-6). For the final saturation behavior of bfloat16_t-to-half conversion, see [Table 2 in *Common Constraints*](../common_constraints.md#ways-to-control-saturation-behavior).

    Example 2: Input inf, saturation mode outputs 65504, non-saturation mode outputs inf.

    Example 3: Input -inf, saturation mode outputs -65504, non-saturation mode outputs -inf.

    Example 4: Input nan, saturation mode outputs 0, non-saturation mode outputs nan.
  - Output data type is int32_t:

    Example 1: For input 2^6 + 0.5, the CAST_RINT mode outputs 2^6, the CAST_FLOOR mode outputs 2^6, the CAST_CEIL mode outputs 2^6 + 1, the CAST_ROUND mode outputs 2^6 + 1, and the CAST_TRUNC mode outputs 2^6.

    Example 2: For input inf, the output is 2^31-1.

    Example 3: For input -inf, the output is -2^31.

    Example 4: For input nan, the output is 0.
  - Output data type is uint32_t:

    Example 1: For input 2^6 + 0.5, the CAST_RINT mode outputs 2^6, the CAST_FLOOR mode outputs 2^6, the CAST_CEIL mode outputs 2^6 + 1, the CAST_ROUND mode outputs 2^6 + 1, and the CAST_TRUNC mode outputs 2^6.

    Example 2: For input inf, the output is 2^32-1.

    Example 3: For input -inf, the output is 0.

    Example 4: For input nan, the output is 0.
- Input data type is hifloat8_t:
  - Output data type is float:

    Store src in dst in float format. There is no precision conversion issue and no rounding mode.

    Example: input 2, output 2.
  - Output data type is half:

    Store src in dst in half format. There is no precision conversion issue and no rounding mode.

    Example: input 2, output 2.
- The input data type is float8_e4m3_t:
  - Output data type is float:

    Store src in dst in float format. There is no precision conversion issue and no rounding mode.

    Example: input 2, output 2.
- The input data type is float8_e5m2_t:
  - Output data type is float:

    Store src in dst in float format. There is no precision conversion issue and no rounding mode.

    Example: input 2, output 2.
- Input data type is int32_t:
  - Output data type is float:

    Example 1: input 2^25 + 3, written in float representation form: 2^25 \* (1 + 2^(-24) + 2^(-25)), requiring E = 25 + 127 = 152 and M = 2^(-24) + 2^(-25). Since float has only 23 mantissa bits, rounding is required.

    In CAST_RINT mode, rounding yields mantissa 00000000000000000000001, E = 152, M = 2^(-23), and the final representation result is 2^25 + 4;

    In CAST_FLOOR mode, rounding yields mantissa 00000000000000000000000, E = 152, M = 0, and the final representation result is 2^25;

    In CAST_CEIL mode, rounding yields mantissa 00000000000000000000001, E = 152, M = 2^(-23), and the final representation result is 2^25 + 4;

    In CAST_ROUND mode, rounding yields the mantissa 00000000000000000000001, with E = 152 and M = 2^(-23), so the final representation is 2^25 + 4;

    In CAST_TRUNC mode, rounding yields the mantissa 00000000000000000000000, with E = 152 and M = 0, so the final representation is 2^25.
  - When the output data type is half:

    Example 1: For the input 2^12 + 3, written in the half representation form: 2^12 \*(1 + 2^(-11) + 2^(-12)), which requires E = 12 + 15 = 27 and M = 2^(-11) + 2^(-12). Since half has only 10 mantissa bits, rounding is required.

    In CAST_RINT mode, rounding yields the mantissa 0000000001, with E = 27 and M = 2^(-10), so the final representation is 2^12 + 4;

    In CAST_FLOOR mode, rounding yields the mantissa 0000000000, with E = 27 and M = 0, so the final representation is 2^12;

    In CAST_CEIL mode, rounding yields the mantissa 0000000001, with E = 27 and M = 2^(-10), so the final representation is 2^12 + 4;

    In CAST_ROUND mode, rounding yields the mantissa 0000000001, with E = 27 and M = 2^(-10), so the final representation is 2^12 + 4;

    In CAST_TRUNC mode, rounding yields the mantissa 0000000000, with E = 27 and M = 0, so the final representation is 2^12.

    Example 2: For the input 2^31 - 1, the SAT mode returns 65504.0, and the NO_SAT mode returns inf.

    Example 3: For input -2^31, SAT mode returns -65504.0, and NO_SAT mode returns -inf.
  - Output data type bfloat16_t:

    Example 1: For input 2^9 + 3, written in the bfloat16_t representation form: 2^9 \*(1 + 2^(-8) + 2^(-9)), requiring E = 9 + 127 = 136 and M = 2^(-8) + 2^(-9). Since bfloat16_t has only 7 mantissa bits, rounding is required.

    CAST_RINT mode rounding yields mantissa 0000001, E = 136, M = 2^(-7), and the final representation result is 2^9 + 4;

    CAST_FLOOR mode rounding yields mantissa 0000000, E = 136, M = 0, and the final representation result is 2^9;

    CAST_CEIL mode rounding yields mantissa 0000001, E = 136, M = 2^(-7), and the final representation result is 2^9 + 4;

    CAST_ROUND mode rounding yields mantissa 0000001, E = 136, M = 2^(-7), and the final representation result is 2^9 + 4;

    CAST_TRUNC mode rounding yields mantissa 0000000, E = 136, M = 0, and the final representation result is 2^9.
- Input data type uint32_t:
  - Output data type float:

    Example 1: Input 2^25 + 3, written in the float representation form: 2^25 \* (1 + 2^(-24) + 2^(-25)), requiring E = 25 + 127 = 152, M = 2^(-24) + 2^(-25). Since float has only 23 mantissa bits, rounding is required.

    In CAST_RINT mode, rounding yields mantissa 00000000000000000000001, E = 152, M = 2^(-23), and the final representation result is 2^25 + 4;

    In CAST_FLOOR mode, rounding yields mantissa 00000000000000000000000, E = 152, M = 0, and the final representation result is 2^25;

    In CAST_CEIL mode, rounding yields mantissa 00000000000000000000001, E = 152, M = 2^(-23), and the final representation result is 2^25 + 4;

    In CAST_ROUND mode, rounding yields mantissa 00000000000000000000001, E = 152, M = 2^(-23), and the final representation result is 2^25 + 4;

    In CAST_TRUNC mode, rounding yields mantissa 00000000000000000000000, E = 152, M = 0, and the final representation result is 2^25.
  - Output data type is half:

    Example 1: Input 2^12 + 3, written in the half representation form: 2^12 \*(1 + 2^(-11) + 2^(-12)), requiring E = 12 + 15 = 27, M = 2^(-11) + 2^(-12). Since half has only 10 mantissa bits, rounding is required.

    In CAST_RINT mode, rounding yields mantissa 0000000001, E = 27, M = 2^(-10), and the final representation result is 2^12 + 4;

    In CAST_FLOOR mode, rounding yields mantissa 0000000000, E = 27, M = 0, and the final representation result is 2^12;

    In CAST_CEIL mode rounding, the mantissa is 0000000001, E = 27, M = 2^(-10), and the final representation result is 2^12 + 4;

    In CAST_ROUND mode rounding, the mantissa is 0000000001, E = 27, M = 2^(-10), and the final representation result is 2^12 + 4;

    In CAST_TRUNC mode rounding, the mantissa is 0000000000, E = 27, M = 0, and the final representation result is 2^12.

    Example 2: For input 2^32 - 1, SAT mode returns 65504.0, and NO_SAT mode returns inf.
  - When the output data type is bfloat16_t:

    Example 1: For input 2^9 + 3, written in the bfloat16_t representation form: 2^9 \*(1 + 2^(-8) + 2^(-9)), requiring E = 9 + 127 = 136 and M = 2^(-8) + 2^(-9). Since bfloat16_t has only 7 mantissa bits, rounding is required.

    In CAST_RINT mode rounding, the mantissa is 0000001, E = 136, M = 2^(-7), and the final representation result is 2^9 + 4;

    In CAST_FLOOR mode rounding, the mantissa is 0000000, E = 136, M = 0, and the final representation result is 2^9;

    In CAST_CEIL mode rounding, the mantissa is 0000001, E = 136, M = 2^(-7), and the final representation result is 2^9 + 4;

    In CAST_ROUND mode rounding, the mantissa is 0000001, E = 136, M = 2^(-7), and the final representation result is 2^9 + 4;

    CAST_TRUNC mode rounding yields mantissa 0000000, E = 136, M = 0, and the final representation result is 2^9.
- Input data type is int64_t:
  - Output data type is float:

    Example 1: Input 2^25 + 3, written in float representation form: 2^25 \* (1 + 2^(-24) + 2^(-25)), requiring E = 25 + 127 = 152, M = 2^(-24) + 2^(-25). Since float has only 23 mantissa bits, rounding is required.

    CAST_RINT mode rounding yields mantissa 00000000000000000000001, E = 152, M = 2^(-23), and the final representation result is 2^25 + 4;

    CAST_FLOOR mode rounding yields mantissa 00000000000000000000000, E = 152, M = 0, and the final representation result is 2^25;

    CAST_CEIL mode rounding yields mantissa 00000000000000000000001, E = 152, M = 2^(-23), and the final representation result is 2^25 + 4;

    CAST_ROUND mode rounding yields mantissa 00000000000000000000001, E = 152, M = 2^(-23), and the final representation result is 2^25 + 4;

    CAST_TRUNC mode rounding yields mantissa 00000000000000000000000, E = 152, M = 0, and the final representation result is 2^25.
- Input data type is uint64_t:
  - Output data type is float:

    Example 1: Input 2^25 + 3, written in float representation form: 2^25 \* (1 + 2^(-24) + 2^(-25)), requiring E = 25 + 127 = 152, M = 2^(-24) + 2^(-25). Since float has only 23 mantissa bits, rounding is required.

    CAST_RINT mode rounding yields mantissa 00000000000000000000001, E = 152, M = 2^(-23), and the final representation result is 2^25 + 4;

    CAST_FLOOR mode rounding yields mantissa 00000000000000000000000, E = 152, M = 0, and the final representation result is 2^25;

    CAST_CEIL mode rounding yields mantissa 00000000000000000000001, E = 152, M = 2^(-23), and the final representation result is 2^25 + 4;

    CAST_ROUND mode rounding yields mantissa 00000000000000000000001, E = 152, M = 2^(-23), and the final representation result is 2^25 + 4;

    CAST_TRUNC mode rounding yields mantissa 00000000000000000000000, E = 152, M = 0, and the final representation result is 2^25.
