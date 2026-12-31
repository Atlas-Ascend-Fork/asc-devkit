# SetSingleWeightShape

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T01:43:17.471Z pushedAt=2026-12-28T11:34:26.995Z nl=2 -->

## Description

Sets the shape of the weight matrix Weight on a single core.

## Prototype

```cpp
void SetSingleWeightShape(int64_t singleCi, int64_t singleKd, int64_t singleKh, int64_t singleKw)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| singleCi | Input | Size of the input channel on a single core. |
| singleKd | Input | D dimension size of Weight on a single core. |
| singleKh | Input | H dimension size of Weight on a single core. |
| singleKw | Input | W dimension size of Weight on a single core. |

## Return Value

None

## Constraints

None

## Examples

```cpp
// Instantiate the Conv3D Api.
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
Conv3dTilingApi::Conv3dTiling conv3dApiTiling(ascendcPlatform);
conv3dApiTiling.SetSingleWeightShape(singleCi, singleKd, singleKh, singleKw);
```
