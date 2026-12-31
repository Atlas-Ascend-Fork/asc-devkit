# SetGradOutputType

<!-- md-trans-meta sourceCommit=22a41aa8a74d7a2c3f454ea4bd5f0f8fb27aee29 translatedAt=2026-12-09T02:00:42.270Z pushedAt=2026-12-28T11:34:27.012Z nl=2 -->

## Description

Sets the position, data format, and data type of GradOutput. These settings must be consistent with those on the kernel side.

## Prototype

```cpp
void SetGradOutputType(ConvCommonApi::TPosition pos, ConvCommonApi::ConvFormat format, ConvCommonApi::ConvDtype dtype)
```

## Parameters

**Table 1**  API parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| pos | Input | [Position](../../../general_description_and_constraints.md#tposition_memory_mapping) of GradOutput in memory. Currently only TPosition::GM is supported. |
| format | Input | Data format of GradOutput. Currently, only ConvFormat::NDC1HWC0 is supported. |
| dtype | Input | Data type of GradOutput. Currently, only ConvDtype::FLOAT16 and ConvDtype::BF16 are supported. |

## Return Value

None

## Constraints

None

## Examples

```cpp
auto ascendcPlatform = platform_ascendc::PlatformAscendCManager::GetInstance();
ConvBackpropApi::Conv3DBpInputTiling conv3DBpDxTiling(*ascendcPlatform);
conv3DBpDxTiling.SetGradOutputType(
    ConvCommonApi::TPosition::GM, ConvCommonApi::ConvFormat::NDC1HWC0, ConvCommonApi::ConvDtype::FLOAT16);
```
