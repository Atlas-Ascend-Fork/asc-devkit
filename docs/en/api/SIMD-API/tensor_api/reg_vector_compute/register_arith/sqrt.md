# sqrt

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T01:35:54.529Z pushedAt=2026-12-28T11:35:00.991Z nl=2 -->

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

This API calculates the square root of the source operand element-wise according to the mask carried by the input reg_tensor, and returns the calculation result. The calculation formula is as follows:

$$
dst_i = \sqrt{src_i}
$$

## Prototype

```cpp
template <typename T>
__simd_callee__ inline reg_tensor<T> sqrt(const reg_tensor<T>& src)
```

## Parameters

**Table 1** Template parameters

| Parameter | Description |
| --- | --- |
| T | Operand data type. For supported data types, see [Data Type](#data-type). |

**Table 2**  Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| src | Input | Source operand, of type `reg_tensor<T>`. `src.reg` stores the vector data, and `src.mask` controls whether each element participates in the computation. When the bit in `src.mask` corresponding to an element is 1, the element participates in the computation; when it is 0, the element does not participate. |

## Data Type

The source operand and the return value have the same data type. The supported data types are `half` and `float`.

## Return Value

Returns the result of calculating the square root element-wise, of type reg_tensor&lt;T&gt;. The mask of the return value is the same as src.mask; when the corresponding position in src.mask is 0, the corresponding element of the return value is set to zero.

## Constraints

- `src.mask` must be set in advance through the `with_mask` API. If it is not set, the content of the mask is undefined, which may cause incorrect element positions to participate in the computation.
- When the input is a negative number, the result is nan.
- When the input is -0, the result is -0.

## Examples

```cpp
#include "tensor_api/tensor.h"
#include "tensor_api/experimental/vector_ops.h"

template <typename InputTensor, typename OutputTensor>
__simd_vf__ inline void sqrt_example(InputTensor input, OutputTensor output)
{
    auto mask = asc::te::experimental::all_mask<float>();
    auto src = asc::te::experimental::load(input, asc::te::make_coord(0)).with_mask(mask);
    auto dst = asc::te::experimental::sqrt(src);
    asc::te::experimental::store(output, asc::te::make_coord(0), dst);
}
```
