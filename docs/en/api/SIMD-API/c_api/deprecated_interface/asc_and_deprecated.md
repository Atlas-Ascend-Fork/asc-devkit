# asc_and (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:01:01.086Z pushedAt=2026-12-28T11:33:30.640Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Not supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->

## Description

**The floating-point overloads of this API are deprecated. Use the same-width [asc_and](../reg_compute/reg_logic/asc_and.md) integer overload according to the data type instead.**

Performs a bitwise AND (&) operation on the source operands `src0` and `src1` according to `mask`, and writes the result to the destination operand `dst`.

The calculation formula is as follows:

$$
dst_i = src0_i \& src1_i
$$

This API takes effect only on the AIV.

## Prototype

```c
__simd_callee__ inline void asc_and(vector_<dtype>& dst,
                                    vector_<dtype> src0,
                                    vector_<dtype> src1,
                                    vector_bool mask)
```

### dtype Supported Data Types

`dtype` can be: `fp8_e5m2_t`, `fp8_e4m3fn_t`, `half`, `bfloat16_t`, `float`.

### Typical Function Prototype Example

```c
__simd_callee__ inline void asc_and(vector_half& dst,
                                    vector_half src0,
                                    vector_half src1,
                                    vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :----- | :------- | :--- |
| dst | Output | Destination operand (vector data register). |
| src0 | Input | Source operand (vector data register). |
| src1 | Input | Source operand (vector data register). |
| mask | Input | Source operand mask (mask register). When the corresponding position is 1, the element is involved in the calculation; when it is 0, the element is not involved in the calculation, and the elements not involved in the calculation are set to 0 in the output. |

## Return Value

None

## Constraints

- When this API is called on a non-AIV, it returns directly.
- `mask` must be assigned in advance through the [mask setting API](../defs/type/data_type_definition.md#mask-register) before being passed in. The content of an unassigned mask register is undefined, which may cause incorrect positions of valid elements.
- The number of elements involved in the calculation is VL divided by `sizeof(dtype)`.
- When a `mask` bit is 0, the corresponding bit of `dst` is written as 0.

## Examples

The following example uses the deprecated `half` overload only to illustrate compatible calls. For new code, migrate to the same-width integer overload as described in the Function Description.

```cpp
vector_half dst;
vector_half src0;
vector_half src1;
vector_bool mask = asc_create_mask_b16(PAT_ALL);
asc_and(dst, src0, src1, mask);
```
