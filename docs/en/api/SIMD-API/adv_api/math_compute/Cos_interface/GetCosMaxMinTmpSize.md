# GetCosMaxMinTmpSize

<!-- md-trans-meta sourceCommit=aa6d602ebc3dbc8f7b50f91dc72aceefdfa67b49 translatedAt=2026-12-09T03:01:19.283Z pushedAt=2026-12-28T11:34:27.110Z nl=2 -->

## Description

The Cos API on the kernel-side requires you to reserve or allocate temporary space for computation. This API is used to obtain the maximum and minimum temporary space sizes to reserve or allocate on the host side. Based on this range, you can select an appropriate space size as a Tiling parameter to pass to the kernel-side.

- To ensure correct functionality, the reserved or allocated temporary space size must not be smaller than the minimum temporary space size.
- Within the range from the minimum to the maximum temporary space size, as the temporary space increases, the computation performance of the kernel-side API improves to a certain extent. To achieve better performance, you can reserve or allocate space based on the actual memory usage.

## Prototype

```cpp
void GetCosMaxMinTmpSize(const AscendC::TensorShape& srcShape, const uint32_t typeSize, const bool isReuseSource, uint32_t& maxValue, uint32_t& minValue)
```

```cpp
void GetCosMaxMinTmpSize(const CosConfig& config, const AscendC::TensorShape& srcShape, const uint32_t typeSize, const bool isReuseSource, uint32_t& maxValue, uint32_t& minValue)
```

## Parameters

**Table 1**  API parameter list

| Parameter | Input/Output | Description |
| --- | --- | --- |
| config | Input | Configuration information of the Cos API. The configuration of this parameter must be consistent with that of the config template parameter of the Cos kernel-side API. |
| srcShape | Input | Input shape information. The parameter type is [AscendC::TensorShape](../../data_structures/TensorShape.md). |
| typeSize | Input | Size of the input data type, in bytes. For example, if the input data type is half, pass 2 here. |
| isReuseSource | Input | Whether to reuse the space of the source operand input. This parameter must be consistent with the isReuseSource parameter of the Cos API. This parameter can be enabled for inputs of the float data type, but not for inputs of the half data type. |
| maxValue | Output | Maximum temporary space size required for the Cos API to complete computation, in bytes. Space exceeding this value is not used by this API. Within the range from the minimum temporary space to the maximum temporary space, as the temporary space increases, the kernel function side API computing performance will be optimized to a certain extent. To achieve better performance, the developer can reserve/request space based on the actual memory usage. A maximum space size of 0 indicates that no temporary space is required for computation.<br><br>Note that maxValue is only a reference value and may be larger than the remaining space of the Unified Buffer (UB). In this scenario, the developer needs to select an appropriate temporary space size based on the remaining space of the UB. |
| minValue | Output | Minimum temporary space size required for the Cos API to complete computation, in bytes. To ensure correct functionality, the temporary space reserved/requested during API computation must not be less than this value. A minimum space size of 0 indicates that no temporary space is required for computation. |

## Return Value

None

## Constraints

None

## Examples

For the complete call example, see [More Examples](../more_examples.md).

```cpp
// Input shape information is 1024; the input data type of the operator is half; modification of the source operand is not allowed.
std::vector<int64_t> shape_vec = {1024};
AscendC::TensorShape shape(shape_vec);
uint32_t maxValue = 0;
uint32_t minValue = 0;
AscendC::GetCosMaxMinTmpSize(shape, 2, false, maxValue, minValue);
AscendC::CosConfig config;
config.algo = AscendC::CosAlgo::RADIAN_REDUCTION;
AscendC::GetCosMaxMinTmpSize(config, shape, 2, false, maxValue, minValue);
```
