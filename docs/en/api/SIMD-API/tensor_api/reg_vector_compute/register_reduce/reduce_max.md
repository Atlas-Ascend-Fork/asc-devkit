# reduce_max

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T02:21:42.975Z pushedAt=2026-12-28T11:35:01.028Z nl=2 -->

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

Header file path: `"tensor_api/experimental/arch/vector/compute/register_reduce.h"`.

This API performs a reduce maximum value operation on the source operand according to the mask carried by the input [reg_tensor](../register_tensor/reg_tensor.md), and returns the computation result. The reduction range is selected through the template parameter `scope`, which supports computing the maximum of all valid elements and computing the maximum value of valid elements within each `DataBlock` (32B).

When `scope` is `reduce_scope::element`, the computation formula is as follows:

$$
\begin{aligned}
dst_0 &= \max\{src_i \mid mask_i = 1\} \\
dst_1 &= \operatorname{argmax}\{src_i \mid mask_i = 1\}
\end{aligned}
$$

When `scope` is `reduce_scope::datablock`, the computation formula is as follows:

$$
dst_k = \max\{src_i \mid kB \le i < (k + 1)B,\ mask_i = 1\}
$$

where $k$ represents the index of the `DataBlock`, and $B$ is the number of elements within a `DataBlock`.

## Prototype

```cpp
template <reduce_scope scope = reduce_scope::element, typename DataType>
__simd_callee__ inline reg_tensor<DataType> reduce_max(const reg_tensor<DataType>& src)
```

## Parameters

**Table 1** Template parameters

| Parameter | Description |
| --- | --- |
| scope | Reduction range, type is `reduce_scope`, default value is `reduce_scope::element`. When the value is `reduce_scope::element`, the maximum of all valid elements is computed; when the value is `reduce_scope::datablock`, the maximum value of valid elements within each `DataBlock` is computed. |
| DataType | Element type of the data register in the source operand and returns, automatically deduced from the function argument. For supported data types, see [Data Type](#data-type). |

**Table 2**  Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| src | Input | Source operand, type is [reg_tensor](../register_tensor/reg_tensor.md)&lt;DataType&gt;. `src.reg` stores the vector data, and `src.mask` controls whether each element participates in the reduction. When the bit in `src.mask` corresponding to an element is 1, the element participates in the reduction; when it is 0, the element does not participate in the reduction. |

## Data Type

The data types supported by `DataType` are: `int16_t`, `uint16_t`, `half`, `int32_t`, `uint32_t`, `float`.

## Return Value

Returns the reduce maximum value result, type is `reg_tensor<DataType>`, and the `mask` of the returns remains consistent with `src.mask`.

- When `scope` is `reduce_scope::element`, the maximum value is stored in the 0th element of `reg`, the index raw bit pattern of the maximum value in `src` is stored in the 1st element of `reg`, and other elements are set to 0. If multiple maximum values exist, the minimum index is retained.
- When `scope` is `reduce_scope::datablock`, the maximum value within each `DataBlock` is stored consecutively in the first 8 elements of `reg`, and other elements are set to 0; this pattern outputs only the maximum value, not the index.

## Constraints

- `src.mask` must be set in advance through the `with_mask` API. If it is not set, the content of the mask is undefined, which may cause incorrect positions of the elements participating in the reduction.
- Elements not selected by `src.mask` are treated as the minimum value of the corresponding data type, and the minimum value of a floating-point type is `-inf`.
- When `scope` is `reduce_scope::element`, if all bits of `src.mask` are 0, then the minimum value of the corresponding data type is written to the 0th element of the returns `reg`, and the remaining elements are set to 0.
- When `scope` is `reduce_scope::datablock`, if all elements within a `DataBlock` do not participate in the computation, then the minimum value of the corresponding data type is written to the corresponding position of the returns `reg`.
- During comparison, $max(-0, +0) = +0$ is followed.
- When `scope` is `reduce_scope::element`, if nan exists in the input data, then nan is written to the 0th element of the returns `reg`, and the index of the first nan is written to the 1st element of the returns `reg`.
- The `mask` of the returns remains consistent with `src.mask`. If only the valid reduction results need to be moved out, call `with_mask` again to bind a new mask according to the result layout before calling `store`.
- When `scope` is `reduce_scope::element`, the API returns both the maximum value and the index. The index is stored in the 1st element of the returns `reg` according to the bit pattern of `DataType`. When reading the index, it needs to be converted to an integer type according to the bit width corresponding to `DataType`. For example, when `DataType` is `half`, the index raw bit pattern can be read as `uint16_t`; when `DataType` is `float`, the index raw bit pattern can be read as `uint32_t`.

## Examples

```cpp
#include "tensor_api/experimental/vector_ops.h"

template <typename InputTensor, typename OutputTensor>
__simd_vf__ inline void reduce_max_example(InputTensor input, OutputTensor output)
{
    auto mask = asc::te::experimental::all_mask<float>();
    auto src = asc::te::experimental::load(input, asc::te::make_coord(0)).with_mask(mask);

    auto elemMax = asc::te::experimental::reduce_max(src);
    elemMax.with_mask(
        asc::te::experimental::make_mask<asc::te::experimental::mask_pattern::vl2, float>());
    asc::te::experimental::store(output, asc::te::make_coord(0), elemMax);

    auto blockMax = asc::te::experimental::reduce_max<asc::te::experimental::reduce_scope::datablock>(src);
    blockMax.with_mask(
        asc::te::experimental::make_mask<asc::te::experimental::mask_pattern::vl8, float>());
    asc::te::experimental::store(output, asc::te::make_coord(8), blockMax);
}
```
