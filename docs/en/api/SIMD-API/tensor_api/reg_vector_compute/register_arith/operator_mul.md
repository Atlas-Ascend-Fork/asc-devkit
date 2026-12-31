# operator*

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T01:33:38.938Z pushedAt=2026-12-28T11:35:00.989Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Not supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->

## Description

Header file path: `"tensor_api/experimental/arch/vector/compute/register_arith.h"`.

This API performs element-wise multiplication on two source operands based on the mask carried by the input reg_tensor, and returns the calculation result. It supports three operand combinations: reg_tensor with reg_tensor, reg_tensor with scalar, and scalar with reg_tensor. The calculation formula is as follows:

$$
dst_i = src0_i \times src1_i
$$

## Prototype

- reg_tensor with reg_tensor

    ```cpp
    template <typename T>
    __simd_callee__ inline reg_tensor<T> operator*(
        const reg_tensor<T>& src0, const reg_tensor<T>& src1)
    ```

- reg_tensor with scalar

    ```cpp
    template <typename T>
    __simd_callee__ inline reg_tensor<T> operator*(
        const reg_tensor<T>& src, const T& scalar)

    template <typename T>
    __simd_callee__ inline reg_tensor<T> operator*(
        const T& scalar, const reg_tensor<T>& src)
    ```

## Parameters

**Table 1** Template parameter description

| Parameter | Description |
| --- | --- |
| T | Operand data type. For supported data types, see [Data Type](#data-type). |

**Table 2** Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| src0 | Input | Source operand in the reg_tensor with reg_tensor form, of type `reg_tensor<T>`. `src0.reg` stores the vector data, and `src0.mask` is used to control whether each element participates in the calculation. When the bit in `src0.mask` corresponding to an element is 1, the element participates in the calculation; when it is 0, the element does not participate. |
| src1 | Input | Source operand in the reg_tensor with reg_tensor form, of type `reg_tensor<T>`. `src1.mask` does not participate in this calculation. |
| src | Input | Source operand in the reg_tensor with scalar form, of type `reg_tensor<T>`. `src.reg` stores the vector data, and `src.mask` is used to control whether each element participates in the calculation. When the bit in `src.mask` corresponding to an element is 1, the element participates in the calculation; when it is 0, the element does not participate. |
| scalar | Input | Source operand, of type scalar T. |

## Data Type

- The data types supported by the reg_tensor with reg_tensor form are: int16_t, uint16_t, half, bfloat16_t, int32_t, uint32_t, and float.
- The data types supported by the reg_tensor with scalar form are: int16_t, uint16_t, half, int32_t, uint32_t, and float.

## Return Value

Returns the element-wise multiplication result, of type `reg_tensor<T>`. For the reg_tensor with reg_tensor form, the mask of the return value is the same as `src0.mask`; for the forms involving a scalar, it is the same as `src.mask`. When the corresponding position of the input mask is 0, the corresponding element of the return value is set to zero.

## Constraints

- The mask used to control the calculation must be set in advance through the `with_mask` API. If it is not set, the content of the mask is undefined, which may cause incorrect element positions to participate in the calculation.
- The output result is in non-saturating mode.

## Examples

```cpp
#include "tensor_api/experimental/vector_ops.h"

template <typename InputTensor, typename OutputTensor>
__simd_vf__ inline void mul_example(InputTensor input, OutputTensor output)
{
    using asc::te::experimental::operator*;
    auto src = asc::te::experimental::load(input, asc::te::make_coord(0))
                   .with_mask(asc::te::experimental::all_mask<float>());
    auto dst = src * 2.0f;
    asc::te::experimental::store(output, asc::te::make_coord(0), dst);
}
```
