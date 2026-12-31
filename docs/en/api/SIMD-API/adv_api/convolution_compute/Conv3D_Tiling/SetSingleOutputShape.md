# SetSingleOutputShape

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T01:42:45.929Z pushedAt=2026-12-28T11:34:26.995Z nl=2 -->

## Description

Sets the shape of the result matrix Output on a single core.

## Prototype

```cpp
void SetSingleOutputShape(int64_t singleCo, int64_t singleDo, int64_t singleM)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| singleCo | Input | Size of the output channel on a single core. |
| singleDo | Input | Size of the Output D dimension on a single core. |
| singleM | Input | Size of the Output M dimension on a single core. |

## Return Value

None

## Constraints

None

## Examples

```cpp
// Instantiate Conv3D Api.
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
Conv3dTilingApi::Conv3dTiling conv3dApiTiling(ascendcPlatform);
conv3dApiTiling.SetSingleOutputShape(singleCo, singleDo, singleM);
```
