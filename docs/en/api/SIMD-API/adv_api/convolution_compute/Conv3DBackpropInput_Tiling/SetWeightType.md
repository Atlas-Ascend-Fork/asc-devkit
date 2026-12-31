# SetWeightType

<!-- md-trans-meta sourceCommit=22a41aa8a74d7a2c3f454ea4bd5f0f8fb27aee29 translatedAt=2026-12-09T02:01:16.543Z pushedAt=2026-12-28T11:34:27.013Z nl=2 -->

## Description

Sets the position, data format, and data type of the weight matrix Weight. These settings must be consistent with those on the kernel side.

## Prototype

```cpp
void SetWeightType(ConvCommonApi::TPosition pos, ConvCommonApi::ConvFormat format, ConvCommonApi::ConvDtype dtype)
```

## Parameters

**Table 1**  API parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| pos | Input | [Position](../../../general_description_and_constraints.md#tposition_memory_mapping) of Weight in memory. Currently only TPosition::GM is supported. |
| format | Input | Data format of Weight. Currently, only ConvFormat::FRACTAL_Z_3D is supported. |
| dtype | Input | Data type of Weight. Currently, only ConvDtype::FLOAT16 or ConvDtype::BF16 is supported. |

## Return Value

None

## Constraints

None

## Examples

```cpp
auto ascendcPlatform = platform_ascendc::PlatformAscendCManager::GetInstance();
ConvBackpropApi::Conv3DBpInputTiling conv3DBpDxTiling(*ascendcPlatform);
conv3DBpDxTiling.SetWeightType(
    ConvCommonApi::TPosition::GM, ConvCommonApi::ConvFormat::FRACTAL_Z_3D, ConvCommonApi::ConvDtype::FLOAT16);
```
