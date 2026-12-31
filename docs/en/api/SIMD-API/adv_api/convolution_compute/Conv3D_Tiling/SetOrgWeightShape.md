# SetOrgWeightShape

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T01:39:41.330Z pushedAt=2026-12-28T11:34:26.993Z nl=2 -->

## Description

Sets the original shape of the weight matrix Weight.

## Prototype

```cpp
void SetOrgWeightShape(int64_t orgCo, int64_t orgKd, int64_t orgKh, int64_t orgKw)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| orgCo | Input | Original output channel size. |
| orgKd | Input | Original Weight D dimension size. |
| orgKh | Input | Original Weight H dimension size. |
| orgKw | Input | Original Weight W dimension size. |

## Return Value

None

## Constraints

None

## Examples

```cpp
// Instantiate the Conv3D API.
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
Conv3dTilingApi::Conv3dTiling conv3dApiTiling(ascendcPlatform);
conv3dApiTiling.SetOrgWeightShape(cout, kd, kh, kw);
```
