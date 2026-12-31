# SetStride

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T01:44:00.308Z pushedAt=2026-12-28T11:34:26.996Z nl=2 -->

## Description

Sets the stride information.

## Prototype

```cpp
void SetStride(int64_t strideD, int64_t strideH, int64_t strideW)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| strideD | Input | Stride size in the D direction. |
| strideH | Input | Stride size in the H direction. |
| strideW | Input | Stride size in the W direction. |

## Return Value

None

## Constraints

This API is optional and can be called before calling the GetTiling API. If this API is not called, strideD=1, strideH=1, and strideW=1 by default.

## Examples

```cpp
// Instantiate the Conv3D API.
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
Conv3dTilingApi::Conv3dTiling conv3dApiTiling(ascendcPlatform);
conv3dApiTiling.SetStride(strideD, strideH, strideW);
```
