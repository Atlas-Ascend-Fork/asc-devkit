# SetOrgInputShape

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T01:38:55.462Z pushedAt=2026-12-28T11:34:26.992Z nl=2 -->

## Description

Sets the original shape of the feature matrix Input.

## Prototype

```cpp
void SetOrgInputShape(int64_t orgCi, int64_t orgDi, int64_t orgHi, int64_t orgWi)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| orgCi | Input | Size of the original input channel. |
| orgDi | Input | Original Input D dimension size. |
| orgHi | Input | Original Input H dimension size. |
| orgWi | Input | Original Input W dimension size. |

## Return Value

None

## Constraints

None

## Examples

```cpp
// Instantiate the Conv3D API.
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
Conv3dTilingApi::Conv3dTiling conv3dApiTiling(ascendcPlatform);
conv3dApiTiling.SetOrgInputShape(orgCi, orgDi, orgHi, orgWi);
```
