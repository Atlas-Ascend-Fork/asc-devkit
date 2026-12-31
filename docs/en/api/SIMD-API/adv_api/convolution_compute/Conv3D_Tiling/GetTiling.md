# GetTiling

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T01:36:49.236Z pushedAt=2026-12-28T11:34:26.990Z nl=2 -->

## Description

Obtains the Tiling parameters.

## Prototype

```cpp
int64_t GetTiling(optiling::TConv3DApiTiling& tiling)
```

```cpp
int64_t GetTiling(AscendC::tiling::TConv3DApiTiling& tiling)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| tiling | Output | Tiling structure of Conv3D, used to store the final tiling result. For details about the TConv3DApiTiling structure, see [TConv3DApiTiling Structure](TConv3DApiTiling_struct.md). |

## Return Value

If the return value is not equal to -1, the Tiling computation succeeds and you can use the values in this Tiling structure. If the return value is -1, the Tiling computation fails and the Tiling result cannot be used.

## Constraints

Before calling the GetTiling API, you must call SetOrgInputShape, SetOrgWeightShape, SetSingleWeightShape, and SetSingleOutputShape.

## Examples

```cpp
// Instantiate the Conv3d API.
auto ascendcPlatform = platform_ascendc::PlatformAscendC(context->GetPlatformInfo());
Conv3dTilingApi::Conv3dTiling conv3dApiTiling(ascendcPlatform);
conv3dApiTiling.SetOrgInputShape(orgCi, orgDi, orgHi, orgWi);
conv3dApiTiling.SetOrgWeightShape(cout, kd, kh, kw);
conv3dApiTiling.SetSingleWeightShape(singleCi, singleKd, singleKh, singleKw);
conv3dApiTiling.SetSingleOutputShape(singleCo, singleDo, singleM);
...
conv3dApiTiling.GetTiling(tilingData.conv3dApiTilingData);
```
