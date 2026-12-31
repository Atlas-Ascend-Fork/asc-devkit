# SetOutputType

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T01:40:22.366Z pushedAt=2026-12-28T11:34:26.993Z nl=2 -->

## Description

Sets the position, data format, and data type of the result matrix Output in memory.

## Prototype

```cpp
void SetOutputType(const ConvCommonApi::TPosition pos, const ConvCommonApi::ConvFormat format, const ConvCommonApi::ConvDtype dtype)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| pos | Input | In-memory [position](../../../general_description_and_constraints.md#tposition_memory_mapping) of Output. Currently only TPosition::CO1 is supported. |
| format | Input | Data format of Output. Currently, only ConvFormat::NDC1HWC0 is supported. |
| dtype | Input | Data type of Output. Currently, only ConvDtype::FLOAT16 and ConvDtype::BF16 are supported. |

## Return Value

None

## Constraints

This API is optional and can be called before the GetTiling API. If this API is not called, the default Bias is pos=TPosition::CO1, format=ConvFormat::NDC1HWC0, and dtype=ConvDtype::FLOAT16.

## Examples

```cpp
// Instantiate the Conv3D API.
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
Conv3dTilingApi::Conv3dTiling conv3dApiTiling(ascendcPlatform);
conv3dApiTiling.SetOutputType(
    ConvCommonApi::TPosition::CO1, ConvCommonApi::ConvFormat::NDC1HWC0, ConvCommonApi::ConvDtype::BF16);
```
