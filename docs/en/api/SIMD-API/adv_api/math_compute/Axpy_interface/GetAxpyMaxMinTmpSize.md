# GetAxpyMaxMinTmpSize

<!-- md-trans-meta sourceCommit=aa6d602ebc3dbc8f7b50f91dc72aceefdfa67b49 translatedAt=2026-12-09T02:55:17.459Z pushedAt=2026-12-28T11:34:27.095Z nl=2 -->

## Description

The Axpy API on the kernel-side requires you to allocate temporary space for computation. This API is used to obtain the maximum and minimum temporary space sizes to allocate on the host side. Based on this range, you can select an appropriate space size as a Tiling parameter to pass to the kernel-side.

- To ensure correct functionality, the allocated temporary space size must not be smaller than the minimum temporary space size;
- Within the range from the minimum to the maximum temporary space size, as the temporary space increases, the computation performance of the kernel-side API improves to a certain extent. To achieve better performance, you can allocate space based on the actual memory usage.

## Prototype

```cpp
void GetAxpyMaxMinTmpSize(const AscendC::TensorShape& srcShape, const uint32_t typeSize, const bool isReuseSource, uint32_t& maxValue, uint32_t& minValue)
```

## Parameters

**Table 1**  API parameter list

| Parameter | Input/Output | Description |
| --- | --- | --- |
| srcShape | Input | Input shape information. The parameter type is [AscendC::TensorShape](../../data_structures/TensorShape.md). |
| typeSize | Input | Size of the input data type, in bytes. For example, if the input data type is half, pass 2 here. |
| isReuseSource | Input | Whether to reuse the space of the source operand input, consistent with the Axpy API. |
| maxValue | Output | Maximum temporary buffer size required for the Axpy API to complete computation, in bytes. Space exceeding this value is not used by this API. Within the minimum temporary buffer size to maximum temporary buffer size range, as the temporary buffer size increases, the computation performance of the API on the kernel function side is improved to some extent. To achieve better performance, the developer can request space based on the actual memory usage. A maximum space size of 0 indicates that no temporary buffer is needed for computation.<br><br>Note that maxValue is only a reference value and may be larger than the remaining space of the Unified Buffer (UB). In this case, the developer needs to select an appropriate temporary buffer size based on the remaining space of the UB. |
| minValue | Output | Minimum temporary buffer size required for the Axpy API to complete computation, in bytes. To ensure functional correctness, the temporary buffer requested during API computation must not be less than this value. A minimum space size of 0 indicates that no temporary buffer is needed for computation. |

## Return Value

None

## Constraints

None

## Examples

For the complete call example, see [More Examples](../more_examples.md).

```cpp
// Input shape information is 1024; the operator input data type is half; the source operand cannot be modified.
std::vector<int64_t> shape_vec = {1024};
AscendC::TensorShape shape(shape_vec);
uint32_t maxValue = 0;
uint32_t minValue = 0;
AscendC::GetAxpyMaxMinTmpSize(shape, 2, false, maxValue, minValue);
```
