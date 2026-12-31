# GetLogMaxMinTmpSize

<!-- md-trans-meta sourceCommit=aa6d602ebc3dbc8f7b50f91dc72aceefdfa67b49 translatedAt=2026-12-09T03:15:38.224Z pushedAt=2026-12-28T11:34:27.140Z nl=2 -->

## Description

Host-side API used to obtain the minimum temporary space size required for the Log API to complete computation. This space is reserved space, meaning that sufficient physical space must be reserved for computation.

## Prototype

```cpp
void GetLogMaxMinTmpSize(const AscendC::TensorShape& srcShape, const uint32_t typeSize, const bool isReuseSource, uint32_t& maxValue, uint32_t& minValue)
```

```cpp
void GetLog10MaxMinTmpSize(const AscendC::TensorShape& srcShape, const uint32_t typeSize, const bool isReuseSource, uint32_t& maxValue, uint32_t& minValue)
```

```cpp
void GetLog2MaxMinTmpSize(const AscendC::TensorShape& srcShape, const uint32_t typeSize, const bool isReuseSource, uint32_t& maxValue, uint32_t& minValue)
```

## Parameters

**Table 1**  API parameter list

| Parameter | Input/Output | Description |
| --- | --- | --- |
| srcShape | Input | Input shape information. The parameter type is [AscendC::TensorShape](../../data_structures/TensorShape.md). |
| typeSize | Input | Size of the input data type, in bytes. For example, if the input data type is half, pass 2 here. |
| isReuseSource | Input | Whether to reuse the space of the source operand input, consistent with the Log API. |
| maxValue | Output | Maximum temporary space size required by the Log API to complete the calculation, in bytes. Space beyond this value is not used by the API. Within the range from the minimum to the maximum temporary space, as the temporary space increases, the computation performance of the Kernel-side API improves to a certain extent. To achieve better performance, you can reserve or apply for space based on the actual memory usage. A maximum space size of 0 indicates that no temporary space is required for the calculation.<br><br>Note that maxValue is only a reference value and may be larger than the remaining space of the Unified Buffer (UB). In this case, you need to select an appropriate temporary space size based on the remaining UB space. |
| minValue | Output | Minimum temporary space size required by the Log API to complete the calculation, in bytes. To ensure correct functionality, the temporary space reserved or applied for during API computation must not be smaller than this value. A minimum space size of 0 indicates that no temporary space is required for the calculation. |

## Return Value

None

## Constraints

None

## Examples

For the complete call example, see [More Examples](../more_examples.md).

- GetLogMaxMinTmpSize API example:

    ```cpp
    // Input shape information is 1024; the operator input data type is half; the source operand cannot be modified.
    std::vector<int64_t> shape_vec = {1024};
    AscendC::TensorShape shape(shape_vec);
    uint32_t maxValue = 0;
    uint32_t minValue = 0;
    AscendC::GetLogMaxMinTmpSize(shape, 2, false, maxValue, minValue);
    ```

- GetLog10MaxMinTmpSize API example:

    ```cpp
    // Input shape information is 1024; the operator input data type is half; the source operand cannot be modified.
    std::vector<int64_t> shape_vec = {1024};
    AscendC::TensorShape shape(shape_vec);
    uint32_t maxValue = 0;
    uint32_t minValue = 0;
    AscendC::GetLog10MaxMinTmpSize(shape, 2, false, maxValue, minValue);
    ```

- GetLog2MaxMinTmpSize API example:

    ```cpp
    // Input shape information is 1024; the operator input data type is half; the source operand cannot be modified.
    std::vector<int64_t> shape_vec = {1024};
    AscendC::TensorShape shape(shape_vec);
    uint32_t maxValue = 0;
    uint32_t minValue = 0;
    AscendC::GetLog2MaxMinTmpSize(shape, 2, false, maxValue, minValue);
    ```
