# SetBiasType

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T01:37:26.776Z pushedAt=2026-12-28T11:34:26.990Z nl=2 -->

## Description

Sets the position, data format, and data type of the bias in memory.

## Prototype

```cpp
void SetBiasType(const ConvCommonApi::TPosition pos, const ConvCommonApi::ConvFormat format, const ConvCommonApi::ConvDtype dtype)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| pos | Input | In-memory [Position](../../../general_description_and_constraints.md#tposition_memory_mapping) of the bias. Currently, only TPosition::GM is supported. |
| format | Input | Data format of the bias. Currently, only ConvFormat::ND is supported. |
| dtype | Input | Data type of the bias. Currently, only ConvDtype::FLOAT16 and ConvDtype::FLOAT are supported. |

## Return Value

None

## Constraints

This API is optional and can be called before the GetTiling API. If this API is not called, the bias defaults to pos=TPosition::GM, format=ConvFormat::ND, and dtype=ConvDtype::FLOAT16.

## Examples

```cpp
// Instantiate the Conv3D Api.
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
Conv3dTilingApi::Conv3dTiling conv3dApiTiling(ascendcPlatform);
conv3dApiTiling.SetBiasType(
    ConvCommonApi::TPosition::GM, ConvCommonApi::ConvFormat::ND, ConvCommonApi::ConvDtype::FLOAT32);
```
