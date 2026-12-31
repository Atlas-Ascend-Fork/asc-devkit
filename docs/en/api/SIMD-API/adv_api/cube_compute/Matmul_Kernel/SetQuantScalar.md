# SetQuantScalar

<!-- md-trans-meta sourceCommit=faa0f0ef1409510e77086e1c6c64219aba73ee71 translatedAt=2026-12-09T02:17:22.678Z pushedAt=2026-12-28T11:34:27.036Z nl=2 -->

## Applicable Products

<!-- npu="950" id2 -->
- Ascend 950PR&950DT products: Supported
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3 products: Supported
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2 products: Supported
<!-- end id4 -->
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2 inference products: Supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- AI Core of Atlas inference products: Supported
- Vector Core of Atlas inference products: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/adv_api/cube_compute/Matmul_Kernel/SetQuantScalar_res.md#id1 -->

## Description

This API quantizes or dequantizes all values of the output cube using the same coefficient, that is, the entire C cube corresponds to one quantization parameter, and the shape of the quantization parameter is \[1\].

Matmul dequantization scenario: During Matmul computation, the input of the left and right cubes is of type int8\_t or int4b\_t, and the output is of type half; or the input of the left and right cubes is of type int8\_t, and the output is of type int8\_t. In this scenario, when the data of the output C cube is moved from the L0C Buffer (CO1) to Global Memory, a dequantization operation is performed to dequantize the final result into the corresponding half or int8\_t type.

Matmul quantization scenario: During Matmul computation, the input of the left and right cubes is of type half or bfloat16\_t, and the output is of type int8\_t. In this scenario, when the data of the output C cube is moved from the L0C Buffer (CO1) to Global Memory, a quantization operation is performed to quantize the final result into the int8\_t type.

## Prototype

```cpp
__aicore__ inline void SetQuantScalar(const uint64_t quantScalar)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| quantScalar | Input | Quantization or dequantization coefficient. |

## Return Value

None

## Constraints

The quantization parameter cannot be inf/nan or a denormalized number.

It must be consistent with [SetDequantType](../Matmul_Tiling/SetDequantType.md).

This API must be called before [Iterate](Iterate.md) or [IterateAll](IterateAll.md).

## Examples

The following example passes the quantize or dequantize coefficient by bit pattern: the 32-bit bit pattern of a `float` variable is read through `reinterpret_cast`, converted to the `uint64_t` type, and then passed to `quantScalar`.

```cpp
REGIST_MATMUL_OBJ(&pipe, GetSysWorkSpacePtr(), mm, &tiling);
float tmp = 0.1; // The value is multiplied by 0.1 when output to GM.
// Convert the quantization or dequantization coefficient of the floating-point value to the uint64_t type.
uint64_t ans = static_cast<uint64_t>(*reinterpret_cast<int32_t*>(&tmp));
mm.SetQuantScalar(ans);
mm.SetTensorA(gm_a);
mm.SetTensorB(gm_b);
if (tiling.isBias) {
    mm.SetBias(biasGlobal);
}
mm.IterateAll(gm_c);
mm.End();
```
