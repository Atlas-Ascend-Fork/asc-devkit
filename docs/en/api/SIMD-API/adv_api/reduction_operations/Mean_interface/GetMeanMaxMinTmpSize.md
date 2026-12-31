# GetMeanMaxMinTmpSize

<!-- md-trans-meta sourceCommit=aa6d602ebc3dbc8f7b50f91dc72aceefdfa67b49 translatedAt=2026-12-09T03:44:47.631Z pushedAt=2026-12-28T11:34:27.194Z nl=2 -->

## Description

The Mean API on the Kernel side requires you to reserve or allocate temporary space for computation. This API is used to obtain the maximum and minimum temporary space sizes to reserve or allocate on the host side. Based on this range, you can select an appropriate space size as a Tiling parameter to pass to the Kernel side.

- To ensure correct functionality, the reserved or allocated temporary space size must not be smaller than the minimum temporary space size.
- Within the range from the minimum to the maximum temporary space size, as the temporary space increases, the computation performance of the Kernel-side API is optimized to a certain extent. To achieve better performance, you can reserve or allocate space based on the actual memory usage. For this API, **the maximum temporary space is currently equal to the minimum temporary space**.

## Prototype

```cpp
void GetMeanMaxMinTmpSize(const uint32_t n, const uint32_t srcTypeSize, const uint32_t accTypeSize, const bool isReuseSource, uint32_t& maxSize, uint32_t& minSize)
```

## Parameters

**Table 1**  API parameter list

| Parameter | Input/Output | Description |
| --- | --- | --- |
| n | Input | Number of elements actually computed in each row of the input data. |
| srcTypeSize | Input | Size of the input data type, in bytes. For example, if the input data type is half, pass 2 here. |
| accTypeSize | Input | Size of the data type (accType) that actually participates in computation, in bytes. For details about the accType parameter, see the [Mean API parameter description](Mean.md). |
| isReuseSource | Input | Whether to reuse the space of the source operand input, consistent with the Mean API. This is a reserved parameter. |
| maxSize | Output | Maximum temporary space size, in bytes, required for the Mean API to complete the calculation. Space exceeding this value is not used by this API.<br> Description: <br>maxSize is only a reference value and may be larger than the remaining UB space. In this case, the developer needs to select an appropriate temporary space size according to the remaining UB space. |
| minSize | Output | Minimum temporary space size, in bytes, required for the Mean API to complete the calculation. To ensure correct functionality, the temporary space reserved/requested during API calculation must not be less than this value. |

## Return Value

None

## Constraints

None

## Examples

```cpp
// The input data type T of the operator is half, accType is float, and isReuseSource uses the default value false.
uint32_t n = 3;
uint32_t srcTypeSize = 2;
uint32_t accTypeSize = 4;
uint32_t maxValue = 0;
uint32_t minValue = 0;
AscendC::GetMeanMaxMinTmpSize(n, srcTypeSize, accTypeSize, false, maxValue, minValue);
```
