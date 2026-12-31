# not

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T02:04:19.496Z pushedAt=2026-12-28T11:35:01.015Z nl=2 -->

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

Header file path: `"tensor_api/experimental/arch/vector/compute/register_logic.h"`.

Namespace: `asc::te::experimental`.

Performs bitwise NOT on the elements involved in the calculation in the input register. `reg_tensor<bool>` performs logical NOT on the Boolean register data, and other types perform bitwise NOT on the binary encoding of the elements.

$$
dst_i = \mathord{\sim}src_i
$$

## Prototype

```cpp
template <typename T>
__simd_callee__ inline reg_tensor<T> operator!(const reg_tensor<T>& src)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| T | Template Parameter | Element type of the input and the return value. Supports `bool`, `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `half`, `int32_t`, `uint32_t`, and `float`. |
| src | Input | Source operand of type `reg_tensor<T>`. `src.mask` marks the elements involved in the calculation. A value of `1` at the corresponding position indicates participation, and `0` indicates no participation. |

## Return Value

Returns `reg_tensor<T>`. `reg` stores the element-wise bitwise NOT result; when the corresponding position in `src.mask` is `0`, the corresponding position in `reg` is set to zero. The `mask` of the return value is the same as `src.mask`.

## Constraints

- This API is not a numerical zero-value check. For non-`bool` types, the result is data of the same type obtained by applying bitwise NOT to the binary encoding of the input.
- `src.mask` must be set in advance through the `with_mask` API. If it is not set, the content of the mask is undefined, which may cause incorrect element positions to participate in the computation.
- The number of elements involved in the calculation is determined by the vector length (VL): `VL / sizeof(T)` when `T` is not `bool`, and `VL` bits when `T` is `bool`.
- Positions not selected by `src.mask` are not involved in the calculation, and the corresponding positions in the return value are set to zero.

## Examples

The following example shows a typical way to call the API in an AIV calculation function.

```cpp
#include "tensor_api/tensor.h"
#include "tensor_api/experimental/vector_ops.h"

template <typename InputTensor, typename OutputTensor>
__simd_vf__ inline void not_example(InputTensor input, OutputTensor output)
{
    using asc::te::experimental::operator!;

    auto mask = asc::te::experimental::all_mask<int32_t>();
    auto src = asc::te::experimental::load(input, asc::te::make_coord(0)).with_mask(mask);
    auto result = !src;
    asc::te::experimental::store(output, asc::te::make_coord(0), result);
}
```
