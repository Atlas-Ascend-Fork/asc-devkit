# Rounding Mode and Saturation Mode

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T15:25:05.811Z pushedAt=2026-12-29T08:12:46.163Z nl=2 -->

## Overview

When performing data type conversion, Ascend C API supports multiple rounding modes and saturation modes. These modes determine how to process the rounding and overflow of numeric values when the source data type is converted to a target data type with different precision or range.

- **Rounding mode**: Mainly used for conversion between floating-point numbers or from floating-point to integer, determining how to round a high-precision value to a low-precision representation.
- **Saturation mode/non-saturation mode**: Processes the overflow behavior when a numeric value exceeds the representable range of the target data type.

## Rounding Mode Description

Ascend C API supports the following rounding modes:

**Table 1** Rounding mode description

| Rounding Mode | Function Suffix | Description | Example |
| :------ | :------ | :--- | :--- |
| RINT | `_rn` | Round half to even (Banker's Rounding). When the fractional part is 0.5, round to the nearest even number. | 1.5 → 2, 2.5 → 2, 3.5 → 4 |
| ROUND | `_rna` | Round half up. When the fractional part is ≥ 0.5, round up; when < 0.5, round down. | 1.4 → 1, 1.5 → 2, 1.6 → 2 |
| FLOOR | `_rd` | Round toward negative infinity. Always round down. | 1.7 → 1, -1.3 → -2 |
| CEIL | `_ru` | Round toward positive infinity. Always round up. | 1.3 → 2, -1.7 → -1 |
| TRUNC | `_rz` | Round toward zero. Directly truncate the fractional part. | 1.7 → 1, -1.7 → -1 |
| ODD | `_ro` | Round to nearest odd. Round to the nearest odd number. | 1.5 → 1, 2.5 → 3, 3.5 → 3 |
| HYBRID | `_rh` | Hybrid rounding mode. Specifically a kind of random rounding mode used when the output result is hifloat8_t data. | - |

### Detailed Rounding Mode Description

#### RINT (Round Half to Even)

Also known as "Banker's Rounding", it is a statistically unbiased rounding method.

- When the fractional part is less than 0.5, round down
- When the fractional part is greater than 0.5, round up
- When the fractional part is equal to 0.5, round to the nearest even number

**Example:**

```text
1.4 → 1  (fractional part < 0.5, round down)
1.5 → 2  (fractional part = 0.5, round to even)
2.5 → 2  (fractional part = 0.5, round to even)
3.5 → 4  (fractional part = 0.5, round to even)
-1.5 → -2 (fractional part = 0.5, round to even)
```

#### ROUND (Round Half Up)

The most commonly used rounding method, consistent with everyday habits.

- When the fractional part is less than 0.5, round down
- When the fractional part is greater than or equal to 0.5, round up

**Example:**

```text
1.4 → 1  (fractional part < 0.5)
1.5 → 2  (fractional part ≥ 0.5)
1.6 → 2  (fractional part ≥ 0.5)
-1.5 → -2 (round toward the direction of greater absolute value)
```

#### FLOOR (Round Down)

Always round toward negative infinity, making the result smaller.

**Example:**

```text
1.7 → 1   (down)
-1.3 → -2 (toward negative infinity, becomes smaller)
```

#### CEIL (Round Up)

Always round toward positive infinity, making the result larger.

**Example:**

```text
1.3 → 2   (up)
-1.7 → -1 (toward positive infinity, becomes larger)
```

#### TRUNC (Truncate Toward Zero)

Directly truncate the fractional part, rounding toward zero.

**Example:**

```text
1.7 → 1   (toward zero)
-1.7 → -1 (toward zero)
```

#### ODD (Odd Rounding)

Round to the nearest odd number, mainly used in certain special numerical computation scenarios.

**Example:**

```text
1.5 → 1  (nearest odd number)
2.5 → 3  (nearest odd number)
3.5 → 3  (nearest odd number)
```

## Saturation Mode and Non-Saturation Mode Description

When data type conversion is performed, the value of the source data may exceed the representable range of the target data type. In this case, saturation mode or non-saturation mode is needed to process the overflow.

### Configuration Method

When using saturation or non-saturation mode, configuration is required through the [asc_set_saturation_flag](../../spr/asc_set_saturation_flag.md) API. For specific configuration requirements, see the description of that API.

### Non-Saturation Mode

In non-saturation mode, when data exceeds the target type range:

#### Integer Conversion

- **The result is truncated**: Keep only the low-order least significant bits (LSB), and discard the high-order bits directly
- **Binary truncation example**: When converting int32 to int8, keep only the low-order 8 bits

**Binary truncation example (int32 → int8):**

```text
Input value (int32):  0x000001FF (511)
Binary representation: 0000 0000 0000 0000 0000 0001 1111 1111
After truncation (int8): 1111 1111 (0xFF, -1)
Description: Keep only the low-order 8 bits, discard the high-order bits

Input value (int32):  0x00000100 (256)
Binary representation: 0000 0000 0000 0000 0000 0001 0000 0000
After truncation (int8): 0000 0000 (0x00, 0)
Description: Keep only the low-order 8 bits, discard the high-order bits

Input value (int32):  0xFFFFFF00 (-256)
Binary representation: 1111 1111 1111 1111 1111 1111 0000 0000
After truncation (int8): 0000 0000 (0x00, 0)
Description: Keep only the low-order 8 bits, discard the high-order bits
```

#### Floating-Point Conversion

- **Out of range**: Return the corresponding signed inf value of the output type (positive/negative infinity)
- **±inf input**: Return ±inf
- **NaN input**: Returns NaN

**Example (float → half):**

```text
Input value: 70000.0 (out of half range)
Output value: +inf

Input value: -70000.0
Output value: -inf

Input value: NaN
Output value: NaN
```

#### Float-to-Integer Conversion

- **Out of range**: The result is truncated to the data width of the target format
- **±inf input**: Returns the extreme value of the output type
- **NaN input**: Returns 0

**Example (float → int16):**

```text
Input value: 100000.5 (out of int16 range)
Non-saturation mode: The result is truncated (the specific value depends on the binary representation)

Input value: +inf
Output value: 32767 (int16 maximum value)

Input value: NaN
Output value: 0
```

### Saturation Mode

In saturation mode, when data exceeds the target type range, the result is limited to the representable range of the target type:

#### Integer Conversion

- **Out of range**: Returns the maximum or minimum value of the target type
- **Numeric safety preserved**: No unexpected results caused by truncation

**Example (int32 → int8):**

```text
Input value: 511 (out of int8 range)
Saturated output: 127 (int8 maximum value)

Input value: -300 (out of int8 range)
Saturated output: -128 (int8 minimum value)

Input value: 100 (within int8 range)
Saturated output: 100 (remains unchanged)
```

**Example (int32 → uint8):**

```text
Input value: 500 (out of uint8 range)
Saturated output: 255 (uint8 maximum value)

Input value: -10 (out of uint8 range)
Saturated output: 0 (uint8 minimum value)

Input value: 100 (within uint8 range)
Saturated output: 100 (remains unchanged)
```

#### Floating-Point Conversion

- **Out of range**: Returns the corresponding extreme value of the output type
- **±inf input**: Returns the corresponding extreme value of the output type
- **NaN input**: Returns 0

**Example (float → half):**

```text
Input value: 70000.0 (out of half range)
Saturated output: 65504.0 (half maximum value)

Input value: -70000.0
Saturated output: -65504.0 (half minimum value)

Input value: +inf
Saturated output: 65504.0 (half maximum value)

Input value: NaN
Saturated output: 0
```

#### Float-to-Integer Conversion

- **Out of range**: Returns the corresponding extreme value of the output type
- **±inf input**: Returns the corresponding extreme value of the output type
- **NaN input**: Returns 0

**Example (float → int16):**

```text
Input value: 100000.5 (out of int16 range)
Saturated output: 32767 (int16 maximum value)

Input value: -50000.0
Saturated output: -32768 (int16 minimum value)

Input value: +inf
Saturated output: 32767

Input value: NaN
Saturated output: 0
```

### Mode Comparison Summary

**Table 2** Description of saturation and non-saturation modes

| Scenario | Non-saturation mode | Saturation mode |
| :--- | :--- | :--- |
| **Integer-to-integer (overflow)** | Truncate the low-order bits and discard the high-order bits | Return the extreme value of the target type |
| **Floating-point-to-floating-point (out of range)** | Return ±inf | Return the extreme value of the target type |
| **Float-to-integer (out of range)** | Truncate to the target width | Return the extreme value of the target type |
| **Float-to-integer (±inf)** | Return the extreme value of the target type | Return the extreme value of the target type |
| **Floating-point-to-floating-point (±inf)** | Return ±inf | Return the extreme value of the target type |
| **NaN input** | Return NaN or 0 | Return 0 |
