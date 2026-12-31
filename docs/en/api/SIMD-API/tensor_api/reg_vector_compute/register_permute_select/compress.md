# compress

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T02:14:18.820Z pushedAt=2026-12-28T11:35:01.022Z nl=2 -->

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

The header file path is `"tensor_api/experimental/arch/vector/compute/register_permute_select.h"`, and the namespace is `asc::te::experimental`.

Filters the elements in the source register based on `src.mask`, arranges the selected elements consecutively in their original order in the low-order bits of the result register, and sets the remaining elements to 0. For example, if the first four elements of the source data are `{10, 20, 30, 40}` and `src.mask` selects the 0th, 2nd, and 3rd elements while not selecting the rest, the result is `{10, 30, 40, 0, ...}`.

This API takes effect only on the AIV.

## Prototype

```cpp
template <typename T>
__simd_callee__ inline reg_tensor<T> compress(reg_tensor<T> src);
```

## Parameters

**Table 1** Template parameters

| Parameter | Description |
| --- | --- |
| T | Element type of the source register and the returned result. For supported types, see [Data Type](#data-type). |

**Table 2** Function parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| src | Input | Source operand, of type [reg_tensor&lt;T&gt;](../register_tensor/reg_tensor.md). `src.mask` is the filter condition, using the bits corresponding to the element bit width of T, where 1 indicates that the corresponding source element is selected and 0 indicates that it is not selected. |

## Data Type

T supports: int8_t, uint8_t, hifloat8_t, fp8_e8m0_t, fp8_e5m2_t, fp8_e4m3fn_t, int16_t, uint16_t, half, bfloat16_t, int32_t, uint32_t, float.

## Return Value

Returns `reg_tensor<T>`, where `reg` stores the compressed result and `mask` directly copies `src.mask`. The number of selected elements is not returned.

## Constraints

- `src.mask` must be constructed and initialized according to the element bit width of T, and the selected source elements must be initialized. The filter mask can be bound through [with_mask](../register_tensor/reg_tensor.md#with_mask).
- The `mask` of the returned object directly inherits `src.mask`. If subsequent computation or data movement only needs to process the selected elements, the mask of the low-order consecutive valid elements of the result must be rebound through [with_mask](../register_tensor/reg_tensor.md#with_mask) first, rather than directly reusing the original filter mask.

## Examples

The following code snippet is called in VF. `src.reg` and `src.mask` are initialized, where `src.mask` is the filter mask. `output_mask.reg` is constructed according to the element bit width of T and selects only the low-order consecutive valid elements, whose number of valid elements equals the number of elements selected in `src.mask`.

```cpp
template <typename T>
__simd_callee__ inline asc::te::experimental::reg_tensor<T> compress_example(
    asc::te::experimental::reg_tensor<T> src,
    const asc::te::experimental::reg_tensor<bool>& output_mask)
{
    auto result = asc::te::experimental::compress(src).with_mask(output_mask);
    return result;
}
```
