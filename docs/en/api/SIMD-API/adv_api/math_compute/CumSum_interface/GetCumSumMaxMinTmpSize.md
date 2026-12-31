# GetCumSumMaxMinTmpSize

<!-- md-trans-meta sourceCommit=22a41aa8a74d7a2c3f454ea4bd5f0f8fb27aee29 translatedAt=2026-12-09T03:03:40.604Z pushedAt=2026-12-28T11:34:27.115Z nl=2 -->

## Description

The CumSum API on the kernel side requires you to reserve or allocate temporary space for computation. This API is used to obtain the maximum and minimum temporary space sizes to reserve or allocate on the host side. Based on this range, you can select an appropriate space size as a Tiling parameter to pass to the kernel side.

- To ensure correct functionality, the reserved or allocated temporary space size must not be smaller than the minimum temporary space size.
- Within the range from the minimum to the maximum temporary space size, as the temporary space increases, the computation performance of the kernel-side API improves to a certain extent. To achieve better performance, you can reserve or allocate space based on the actual memory usage.

## Prototype

```cpp
void GetCumSumMaxMinTmpSize(const AscendC::TensorShape& srcShape, const uint32_t typeSize, const bool isLastAxis, const bool isReuseSource, uint32_t& maxValue, uint32_t& minValue)
```

## Parameters

**Table 1**  API parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| srcShape | Input | Input shape information. The parameter type is [AscendC::TensorShape](../../data_structures/TensorShape.md). |
| typeSize | Input | Size of the input data type, in bytes. For example, if the input data type is half, pass 2 here. |
| isReuseSource | Input | Whether to reuse the space of the source operand input. |
| isLastAxis | Input | Defines whether to process the first axis or the last axis. |
| maxValue | Output | Maximum temporary space size, in bytes, required for the Cumsum API to complete the calculation. Space exceeding this value is not used by this API.<br><br>Note that maxValue is only a reference value and may be larger than the remaining UB space. In this case, the developer needs to select an appropriate temporary space size according to the remaining UB space. |
| minValue | Output | Minimum temporary space size, in bytes, required for the Cumsum API to complete the calculation. To ensure correct functionality, the temporary space reserved/requested during API calculation must not be less than this value. |

## Return Value

None

## Constraints

- For the operand address alignment requirements, see [General Address Alignment Constraints](../../../general_description_and_constraints.md#alignment_requirements).
- The input supports only a two-dimensional structure.

## Examples

```cpp
// The input shape is a 32*32 matrix. The operator input data type is half. isLastAxis uses the default value true, and isReuseSource uses the default value false.
uint32_t firstDim = 32;
uint32_t lastDim = 32;
std::vector<int64_t> srcShapeDims = {firstDim, lastDim};
auto srcShape = AscendC::TensorShape(srcShapeDims);
uint32_t maxValue = 0;
uint32_t minValue = 0;
AscendC::GetCumSumMaxMinTmpSize(srcShape, 2, true, false, maxValue, minValue);
```
