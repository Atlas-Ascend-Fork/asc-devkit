# SetInputStartPosition

<!-- md-trans-meta sourceCommit=d53878af1e8f36604a23af16966ac6ecfb837d39 translatedAt=2026-12-09T01:48:07.196Z pushedAt=2026-12-28T11:34:27.000Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Not supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- AI Core of Atlas inference products: Not supported
- Vector Core of Atlas inference products: Not supported
<!-- end id5 -->
<!-- npu="910" id6 -->
- Atlas training products: Not supported
<!-- end id6 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/adv_api/convolution_compute/Conv3D_Kernel/SetInputStartPosition_res.md#id1 -->

## Description

Sets the start position for loading the feature matrix Input data on a single core.

## Prototype

```cpp
__aicore__ inline void SetInputStartPosition(int64_t diStartPos, int64_t mStartPos)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| diStartPos | Input | Start position in the Din direction on a single core. |
| mStartPos | Input | Start position in the M direction on a single core. |

## Return Value

None

## Constraints

None

## Examples

```cpp
conv3dApi.SetInputStartPosition(diIdxStart, mIdxStart);
```
