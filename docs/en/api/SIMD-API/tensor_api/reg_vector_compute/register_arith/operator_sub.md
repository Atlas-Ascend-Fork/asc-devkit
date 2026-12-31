# operator-

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T01:34:50.408Z pushedAt=2026-12-28T11:35:00.990Z nl=2 -->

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

This API performs element-wise subtraction on the two source operands based on the mask carried by the input reg_tensor, and returns the calculation result. It supports three operand combinations: reg_tensor with reg_tensor, reg_tensor with scalar, and scalar with reg_tensor. The calculation formula is as follows:

$$
dst_i = src0_i - src1_i
$$

## Prototype

- reg_tensor with reg_tensor

    ```cpp
    template <typename T>
    __simd_callee__ inline reg_tensor<T> operator-(
        const reg_tensor<T>& src0, const reg_tensor<T>& src1)
    ```

- reg_tensor with scalar

    ```cpp
    template <typename T>
    __simd_callee__ inline reg_tensor<T> operator-(
        const reg_tensor<T>& src, const T& scalar)

    template <typename T>
    __simd_callee__ inline reg_tensor<T> operator-(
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
| src0 | Input | Minuend in the reg_tensor with reg_tensor form, of type reg_tensor&lt;T&gt;. src0.reg stores the vector data, and src0.mask is used to control whether each element participates in the calculation. When the bit in src0.mask corresponding to an element is 1, the element participates in the calculation; when it is 0, the element does not participate. |
| src1 | Input | Subtrahend in the reg_tensor with reg_tensor form, of type reg_tensor&lt;T&gt;. src1.mask does not participate in this calculation. |
| src | Input | reg_tensor operand in the reg_tensor with scalar form, of type reg_tensor&lt;T&gt;. src.reg stores the vector data, and src.mask is used to control whether each element participates in the calculation. When the bit in src.mask corresponding to an element is 1, the element participates in the calculation; when it is 0, the element does not participate. |
| scalar | Input | Source operand, of type scalar T. |

## Data Type

The data types of the source operands and the return value are consistent. The supported data types are: int8_t, uint8_t, int16_t, uint16_t, half, bfloat16_t, int32_t, uint32_t, and float.

## Return Value

Returns the element-wise subtraction result, of type reg_tensor&lt;T&gt;. For the reg_tensor with reg_tensor form, the mask of the return value is the same as src0.mask; for the forms that include a scalar, it is the same as src.mask. When the bit at the corresponding position in the input mask is 0, the corresponding element of the return value is set to zero.

## Constraints

- The mask used to control the calculation must be set in advance through the `with_mask` API. If it is not set, the content of the mask is undefined, which may cause incorrect element positions to participate in the calculation.
- When integer data subtraction overflows, it is handled according to the wrapping strategy. For signed types, subtracting 1 from the minimum value yields the maximum value of the type, and adding 1 to the maximum value yields the minimum value of the type. For unsigned types, subtracting 1 from 0 yields the maximum value of the type.
- The half, bfloat16_t, and float types are calculated according to the IEEE 754 floating-point subtraction rules. Overflow and the handling of special values such as nan and inf follow the floating-point operation rules.
- When the scalar is on the left, the calculation is performed in the order of scalar minus the corresponding element in src.

## Examples

```cpp
#include "tensor_api/experimental/vector_ops.h"

template <typename InputTensor, typename OutputTensor>
__simd_vf__ inline void sub_example(InputTensor input0, InputTensor input1, OutputTensor output)
{
    using asc::te::experimental::operator-;
    auto mask = asc::te::experimental::all_mask<float>();
    auto src0 = asc::te::experimental::load(input0, asc::te::make_coord(0)).with_mask(mask);
    auto src1 = asc::te::experimental::load(input1, asc::te::make_coord(0)).with_mask(mask);
    auto dst = src0 - src1;
    asc::te::experimental::store(output, asc::te::make_coord(0), dst);
}
```
