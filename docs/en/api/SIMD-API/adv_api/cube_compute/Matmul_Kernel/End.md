# End

<!-- md-trans-meta sourceCommit=faa0f0ef1409510e77086e1c6c64219aba73ee71 translatedAt=2026-12-09T02:03:04.624Z pushedAt=2026-12-28T11:34:27.017Z nl=2 -->

## Applicable Products

<!-- npu="950" id3 -->
- Ascend 950PR&950DT products: Supported
<!-- end id3 -->
<!-- npu="A3" id4 -->
- Atlas A3 products: Supported
<!-- end id4 -->
<!-- npu="910b" id5 -->
- Atlas A2 products: Supported
<!-- end id5 -->
<!-- npu="310b" id6 -->
- Atlas 200I/500 A2 inference products: Supported
<!-- end id6 -->
<!-- npu="310p" id7 -->
- AI Core of Atlas inference products: Supported
- Vector Core of Atlas inference products: Not supported
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas training products: Not supported
<!-- end id8 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/adv_api/cube_compute/Matmul_Kernel/End_res.md#id1 -->

## Description

End is used to release Matmul compute resources to prevent compute resource conflicts among multiple Matmul objects. When switching computation among multiple Matmul objects, the End function must be called once.

## Prototype

```cpp
__aicore__ inline void End()
```

## Parameters

None

## Return Value

None

## Constraints

None

## Examples

```cpp
mm1.IterateAll(gm_c1);
mm1.End();
mm2.IterateAll(gm_c2);
mm2.End();
```
