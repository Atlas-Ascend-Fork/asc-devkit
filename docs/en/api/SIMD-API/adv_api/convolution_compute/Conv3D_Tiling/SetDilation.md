# SetDilation

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T01:37:54.432Z pushedAt=2026-12-28T11:34:26.991Z nl=2 -->

## Description

Sets the dilation information.

## Prototype

```cpp
void SetDilation(int64_t dilationD, int64_t dilationH, int64_t dilationW)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dilationD | Input | Dilation size in the D direction. |
| dilationH | Input | Dilation size in the H direction. |
| dilationW | Input | Dilation size in the W direction. |

## Return Value

None

## Constraints

This API is optional and can be called before calling the GetTiling API. If this API is not called, dilationD=1, dilationH=1, and dilationW=1 by default.

## Examples

```cpp
// Instantiate the Conv3D API.
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
Conv3dTilingApi::Conv3dTiling conv3dApiTiling(ascendcPlatform);
conv3dApiTiling.SetDilation(dilationD, dilationH, dilationW);
```
