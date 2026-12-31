# SetTensorA

<!-- md-trans-meta sourceCommit=faa0f0ef1409510e77086e1c6c64219aba73ee71 translatedAt=2026-12-09T02:20:20.291Z pushedAt=2026-12-28T11:34:27.040Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/adv_api/cube_compute/Matmul_Kernel/SetTensorA_res.md#id1 -->

## Description

Sets the left cube A of the cube multiplication.

## Prototype

```cpp
__aicore__ inline void SetTensorA(const GlobalTensor<SrcAT>& gm, bool isTransposeA = false)
```

```cpp
__aicore__ inline void SetTensorA(const LocalTensor<SrcAT>& leftMatrix, bool isTransposeA = false)
```

```cpp
__aicore__ inline void SetTensorA(SrcAT aScalar)
```

<!-- npu="310p" id19 -->
The AI Core of Atlas inference products does not support the SetTensorA\(SrcAT aScalar\) API prototype.
<!-- end id19 -->

<!-- npu="310b" id20 -->
Atlas 200I/500 A2 inference products do not support the SetTensorA\(SrcAT aScalar\) API prototype.
<!-- end id20 -->

## Parameters

**Table 1**  Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| gm | Input | Cube A. The type is [GlobalTensor](../../../basic_api/data_structures/GlobalTensor/GlobalTensor.md). The SrcAT parameter represents the data type of cube A. For the data types supported by different models, see [Data types supported by gm and leftMatrix](#li12616155731720).|
| leftMatrix | Input | Cube A. The type is [LocalTensor](../../../basic_api/data_structures/LocalTensor/LocalTensor.md), and the supported TPosition is TSCM/VECOUT. The SrcAT parameter represents the data type of cube A. For the data types supported by different models, see [Data types supported by gm and leftMatrix](#li12616155731720)<br><br>If the TSCM start address is set, the cube can be fully loaded by default and is already located in TSCM, so the Iterate API does not need to perform GM->L1 Buffer (A1/B1) transfer. |
| aScalar | Input | Value set in cube A. Scalar data can be passed in, and the scalar data is expanded into a tensor of shape [1, K] to participate in cube multiplication, where all values in the tensor are the scalar value. For example, developers can set aScalar to 1 to implement the reduce sum operation of cube B in the K direction. The SrcAT parameter represents the data type of cube A. For the data types supported by different models, see [Data types supported by aScalar](#li12616155731723). |
| isTransposeA | Input | Whether matrix A needs to be transposed.<br><br>Note:<br>If the ISTRANS parameter of MatmulType for matrix A is set to true, this parameter can be set to either true or false, that is, transposed and non-transposed modes can be used alternately at runtime.<br>If the ISTRANS parameter of MatmulType for matrix A is set to false, this parameter can only be set to false. If it is forcibly set to true, the precision will be abnormal.<br>Transposition is not supported when the format of matrix A is CubeFormat::VECTOR.<br>For scenarios where the input type is neither half nor bfloat16_t, to ensure that the L1 Buffer space size calculated on the Tiling side is consistent with that on the kernel function side and that the result precision is correct, the value of this parameter must be consistent with the [ISTRANS](Matmul_usage.md) parameter of MatmulType for matrix A defined on the kernel function side and the [isTrans](../Matmul_Tiling/SetAType.md) parameter of the SetAType() API on the Tiling side. That is, the three parameters must be set to true or false at the same time.<!-- npu="310p" id21 --><br><br>For Atlas inference products AI Core, transposition is not supported when matrix A is of the int8_t data type, that is, setting this parameter to true is not supported.<!-- end id21 --><!-- npu="910b" id22 --><br><br>For Atlas A2 products, transposition is not supported when matrix A is of the int4b_t data type, that is, setting this parameter to true is not supported.<!-- end id22 --><!-- npu="A3" id23 --><br><br>For Atlas A3 products, transposition is not supported when matrix A is of the int4b_t data type, that is, setting this parameter to true is not supported.<!-- end id23 --> |

## Return Value

None

## Constraints

- The address space size of the passed TensorA must be no smaller than singleM \* singleK.
<!-- npu="950,A3,910b,310p,310b" id24 -->
- Data types supported by gm and leftMatrix<a id="li12616155731720"></a>

    <!-- npu="950" id9 -->
    Ascend 950PR&950DT products support the following data types: half, bfloat16_t, int8_t, float, fp8_e4m3fn_t, fp8_e5m2_t, hifloat8_t.
    <!-- end id9 -->

    <!-- npu="A3" id10 -->
    Atlas A3 products support the following data types: int4b_t, half, bfloat16_t, int8_t, float.
    <!-- end id10 -->

    <!-- npu="910b" id11 -->
    Atlas A2 products support the following data types: int4b_t, half, bfloat16_t, int8_t, float.
    <!-- end id11 -->

    <!-- npu="310p" id12 -->
    The AI Core of Atlas inference products supports the following data types: half, int8_t, float.
    <!-- end id12 -->

    <!-- npu="310b" id13 -->
    For Atlas 200I/500 A2 inference products, the supported data types are: half, bfloat16_t, int8_t, float.
    <!-- end id13 -->

- Data types supported by aScalar<a id="li12616155731723"></a>

    <!-- npu="950" id14 -->
    For Ascend 950PR&950DT products, the supported data types are: half, float.
    <!-- end id14 -->

    <!-- npu="A3" id15 -->
    For Atlas A3 products, the supported data types are **half** and **float**.
    <!-- end id15 -->

    <!-- npu="910b" id16 -->
    For Atlas A2 products, the supported data types are **half** and **float**.
    <!-- end id16 -->

    <!-- npu="310p" id17 -->
    For the AI Core of Atlas inference products, this parameter is not supported.
    <!-- end id17 -->

    <!-- npu="310b" id18 -->
    For Atlas 200I/500 A2 inference products, this parameter is not supported.
    <!-- end id18 -->

<!-- end id24 -->

<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/adv_api/cube_compute/Matmul_Kernel/SetTensorA_res.md#id2 -->

## Examples

```cpp
REGIST_MATMUL_OBJ(&pipe, GetSysWorkSpacePtr(), mm, &tiling);
// Example 1: The left cube is in Global Memory.
mm.SetTensorA(gm_a, isTransposeA);
mm.SetTensorB(gm_b);
if (tiling.isBias) {
    mm.SetBias(gmBias);
}
mm.IterateAll(gm_c);
mm.End();
// Example 2: The left cube is in Local Memory.
mm.SetTensorA(local_a, isTransposeA);
// Example 3: Set scalar data.
mm.SetTensorA(scalar_a, isTransposeA);
```
