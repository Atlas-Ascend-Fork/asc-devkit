# SetMMColumnMajor/SetMMRowMajor

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T13:10:30.776Z pushedAt=2026-12-29T08:12:45.942Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: not supported
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/cube_compute_ISASI/mmad_compute_aux_config/SetMMColumnMajor-SetMMRowMajor_res.md#id1 -->

## Description

Controls which direction of M/N is prioritized by Mmad/MmadWithSparse.

## Prototype

```cpp
__aicore__ inline void SetMMColumnMajor() // Indicates that CUBE generates results by traversing the M direction first and then the N direction.
__aicore__ inline void SetMMRowMajor()   // Represent that CUBE will first pass through the N direction, then pass through the M direction to generate the result.
```

## Parameters

None

## Return Value

None

## Constraints

None

## Examples

```cpp
AscendC::SetMMRowMajor();
```
