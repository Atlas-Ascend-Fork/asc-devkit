# GetReduceMinMaxMinTmpSize

<!-- md-trans-meta sourceCommit=aa6d602ebc3dbc8f7b50f91dc72aceefdfa67b49 translatedAt=2026-12-09T03:49:56.682Z pushedAt=2026-12-28T11:34:27.206Z nl=2 -->

## Description

The ReduceMin API on the kernel side requires you to reserve or allocate temporary space for computation. This API is used to obtain the maximum and minimum temporary space sizes to reserve or allocate on the host side. Based on this range, you can select an appropriate space size as a Tiling parameter to pass to the kernel side.

- To ensure correct functionality, the reserved or allocated temporary space size must not be smaller than the minimum temporary space size.
- Within the range from the minimum to the maximum temporary space size, as the temporary space increases, the computation performance of the kernel-side API is optimized to a certain extent. To achieve better performance, you can reserve or allocate space based on the actual memory usage. For this API, **the maximum temporary space is currently equal to the minimum temporary space**.

## Prototype

```cpp
void GetReduceMinMaxMinTmpSize(const AscendC::TensorShape& srcShape, const AscendC::TensorDataType dataType, ReducePattern pattern, bool isSrcInnerPad, bool isReuseSource, uint32_t& maxValue, uint32_t& minValue)
```

## Parameters

**Table 1**  API parameter list

| Parameter | Input/Output | Description |
| --- | --- | --- |
| srcShape | Input | Input shape information. The parameter type is [AscendC::TensorShape](../../data_structures/TensorShape.md). The parameter value must be consistent with the srcShape parameter of the ReduceMin API. |
| dataType | Input | Input data type. The parameter type is [AscendC::TensorDataType](../../data_structures/TensorDataType.md). The currently supported data types must be consistent with the template parameter T of the ReduceMin API. |
| pattern | Input | Specifies the computation axis of ReduceMin. The type is ReducePattern, which is defined in the following code and includes the Reduce axis and the Normal axis. pattern is formed by a combination of the letters A and R, the number of which is the same as the dimension count of the input vector. The letter A indicates the Normal axis, and the letter R indicates the Reduce axis. The value of this parameter must be consistent with the pattern parameter of the ReduceMin API. Currently, only AscendC::ReducePattern::AR and AscendC::ReducePattern::RA are supported. |
| isSrcInnerPad | Input | Indicates whether the data of the innermost axis that actually needs to be computed is 32-byte aligned. The parameter value must be consistent with the isSrcInnerPad parameter of the ReduceMin API. |
| isReuseSource | Input | Indicates whether to reuse the space of the source operand input. The parameter value must be consistent with the isReuseSource parameter of the ReduceMin API. |
| maxValue | Output | Maximum temporary space size, in bytes, required by the ReduceMin API to complete the calculation. Space exceeding this value is not used by this API.<br> Note: <br>maxValue is provided only as a reference value and may be larger than the remaining UB space. In this case, the developer needs to select an appropriate temporary space size according to the remaining UB space. |
| minValue | Output | Minimum temporary space size, in bytes, required by the ReduceMin API to complete the calculation. To ensure correct functionality, the temporary space reserved/requested during API calculation must not be less than this value. |

```cpp
enum class ReducePattern : uint32_t {
    AR = 0,
    RA = 1,
    R,
    ARA,
    ARAR,
    ARARA,
    ARARAR,
    ARARARA,
    ARARARAR,
    ARARARARA,
    RAR,
    RARA,
    RARAR,
    RARARA,
    RARARAR,
    RARARARA,
};
```

## Return Value

None

## Constraints

None

## Examples

For the complete call example, see [More Examples](../../math_compute/more_examples.md).

```cpp
// The input shape is a 16*32 matrix. The input data type of the operator is float. Modifying the source operand is not allowed.
auto shape = AscendC::TensorShape({16, 32});
uint32_t maxValue = 0;
uint32_t minValue = 0;
bool isSrcInnerPad = true;
bool isReuseSource = false;
AscendC::GetReduceMinMaxMinTmpSize(
    shape, AscendC::TensorDataType::DT_FLOAT, AscendC::ReducePattern::AR, isSrcInnerPad, isReuseSource, maxValue, minValue);
```
