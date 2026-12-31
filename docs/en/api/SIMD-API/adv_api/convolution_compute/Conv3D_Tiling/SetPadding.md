# SetPadding

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T01:41:57.426Z pushedAt=2026-12-28T11:34:26.994Z nl=2 -->

## Description

Sets the padding information.

## Prototype

```cpp
void SetPadding(int64_t padHead, int64_t padTail, int64_t padUp, int64_t padDown, int64_t padLeft, int64_t padRight)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| padHead | Input | Padding size at the front in the D dimension. |
| padTail | Input | Padding size at the back in the D dimension. |
| padUp | Input | Padding size at the top in the H dimension. |
| padDown | Input | Padding size at the bottom in the H dimension. |
| padLeft | Input | Padding size on the left in the W dimension. |
| padRight | Input | Padding size on the right in the W dimension. |

## Return Value

None

## Constraints

This API is optional and can be called before calling the GetTiling API. If this API is not called, the default values are padHead=0, padTail=0, padUp=0, padDown=0, padLeft=0, padRight=0.

## Examples

```cpp
// Instantiate the Conv3D Api.
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
Conv3dTilingApi::Conv3dTiling conv3dApiTiling(ascendcPlatform);
conv3dApiTiling.SetPadding(padHead, padTail, padUp, padDown, padLeft, padRight);
```
