# reduce_min

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T02:23:51.601Z pushedAt=2026-12-28T11:35:01.031Z nl=2 -->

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

This API performs a reduce minimum operation on the source operand according to the mask carried by the input [reg_tensor](../register_tensor/reg_tensor.md), and returns the computation result. The reduction range is selected through the template parameter `scope`, which supports computing the minimum over all valid elements and computing the minimum over valid elements within each `DataBlock` (32B).

When `scope` is `reduce_scope::element`, the computation formula is as follows:

$$
\begin{aligned}
dst_0 &= \min\{src_i \mid mask_i = 1\} \\
dst_1 &= \operatorname{argmin}\{src_i \mid mask_i = 1\}
\end{aligned}
$$

When `scope` is `reduce_scope::datablock`, the computation formula is as follows:

$$
dst_k = \min\{src_i \mid kB \le i < (k + 1)B,\ mask_i = 1\}
$$

where $k$ represents the index of the `DataBlock`, and $B$ is the number of elements within a `DataBlock`.

## Prototype

```cpp
template <reduce_scope scope = reduce_scope::element, typename DataType>
__simd_callee__ inline reg_tensor<DataType> reduce_min(const reg_tensor<DataType>& src)
```

## Parameters

**Table 1** Template parameters

| Parameter | Description |
| --- | --- |
| scope | Reduction range, with the type `reduce_scope` and the default value `reduce_scope::element`. When the value is `reduce_scope::element`, the minimum is computed over all valid elements; when the value is `reduce_scope::datablock`, the minimum is computed over valid elements within each `DataBlock`. |
| DataType | Element type of the data register in the source operand and the return values, automatically deduced from the function arguments. For supported data types, see [Data Type](#data-type). |

**Table 2**  Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| src | Input | Source operand, with the type [reg_tensor](../register_tensor/reg_tensor.md)&lt;DataType&gt;. `src.reg` saves the vector data, and `src.mask` controls whether each element participates in the reduction. When the bit corresponding to an element in `src.mask` is 1, the element participates in the reduction; when it is 0, the element does not participate in the reduction. |

## Data Type

The data types supported by `DataType` are: `int16_t`, `uint16_t`, `half`, `int32_t`, `uint32_t`, and `float`.

## Return Value

Returns the reduce minimum value result, with the type `reg_tensor<DataType>`. The `mask` of the returns remains consistent with `src.mask`.

- When `scope` is `reduce_scope::element`, the minimum value is saved in the 0th element of `reg`, the original bit pattern of the index of the minimum value in `src` is saved in the 1st element of `reg`, and other elements are set to 0. If multiple minimum values exist, the smallest index is retained.
- When `scope` is `reduce_scope::datablock`, the minimum value within each `DataBlock` is saved consecutively in the first 8 elements of `reg`, and other elements are set to 0. In this mode, only the minimum value is output, and the index is not output.

## Constraints

- `src.mask` must be set in advance through the `with_mask` API. If it is not set, the content of the mask is undefined, which may cause incorrect positions of the elements participating in the reduction.
- Elements not selected by `src.mask` are treated as the maximum value of the corresponding data type. For floating-point types, the maximum value is `+inf`.
- When `scope` is `reduce_scope::element`, if `src.mask` is all 0, the maximum value of the corresponding data type is written to the 0th element of the returns `reg`, and the remaining elements are set to 0.
- When `scope` is `reduce_scope::datablock`, if all elements within a `DataBlock` do not participate in the computation, the maximum value of the corresponding data type is written to the corresponding position of the returns `reg`.
- During comparison, $min(-0, +0) = -0$ is followed.
- When `scope` is `reduce_scope::element`, if nan exists in the input data, nan is written to the 0th element of the returns `reg`, and the index of the first nan is written to the 1st element of the returns `reg`.
- The `mask` of the returns remains consistent with `src.mask`. If only the valid reduction results need to be moved out, call `with_mask` again to bind a new mask according to the result layout before calling `store`.
- When `scope` is `reduce_scope::element`, the API returns both the minimum value and the index. The index is stored in the 1st element of the returns `reg` according to the bit pattern of `DataType`. When reading the index, convert it to an integer type according to the bit width corresponding to `DataType`. For example, when `DataType` is `half`, the original bit pattern of the index can be read as `uint16_t`; when `DataType` is `float`, the original bit pattern of the index can be read as `uint32_t`.

## Examples

```cpp
#include "tensor_api/experimental/vector_ops.h"

template <typename InputTensor, typename OutputTensor>
__simd_vf__ inline void reduce_min_example(InputTensor input, OutputTensor output)
{
    auto mask = asc::te::experimental::all_mask<float>();
    auto src = asc::te::experimental::load(input, asc::te::make_coord(0)).with_mask(mask);

    auto elemMin = asc::te::experimental::reduce_min(src);
    elemMin.with_mask(
        asc::te::experimental::make_mask<asc::te::experimental::mask_pattern::vl2, float>());
    asc::te::experimental::store(output, asc::te::make_coord(0), elemMin);

    auto blockMin = asc::te::experimental::reduce_min<asc::te::experimental::reduce_scope::datablock>(src);
    blockMin.with_mask(
        asc::te::experimental::make_mask<asc::te::experimental::mask_pattern::vl8, float>());
    asc::te::experimental::store(output, asc::te::make_coord(8), blockMin);
}
```
