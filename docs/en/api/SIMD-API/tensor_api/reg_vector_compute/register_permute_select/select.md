# select

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T02:20:10.332Z pushedAt=2026-12-28T11:35:01.027Z nl=2 -->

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

Header file path: `"tensor_api/experimental/arch/vector/compute/register_permute_select.h"`.

Given two source operands src0 and src1, this API selects elements according to the bit values of condition to obtain the destination operand. When a bit of condition is 1, the element at the corresponding position is selected from src0; when the bit is 0, the element is selected from src1.

## Prototype

```cpp
template <typename T>
__simd_callee__ inline reg_tensor<T> select(
    const reg_tensor<bool>& condition, const reg_tensor<T>& src0, const reg_tensor<T>& src1)
```

## Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| condition | Input | Selection condition, of type `reg_tensor<bool>`. Each element determines whether `src0` or `src1` is selected at the corresponding position. |
| src0 | Input | Source operand selected when the condition is `true`, of type `reg_tensor<T>`. |
| src1 | Input | Source operand selected when the condition is `false`, of type `reg_tensor<T>`. |

## Return Value

Returns `reg_tensor<T>`, whose `reg` stores the result selected element by element according to `condition.reg`, and whose `mask` copies `src0.mask` as is. This `mask` does not represent the write range of this selection calculation; it is only used by subsequent mask-dependent calculations or move-out operations.

## Data Type

Supported data types: bool, int8_t, uint8_t, fp8_e4m3fn_t, hifloat8_t, fp8_e5m2_t, int16_t, uint16_t, half, bfloat16_t, int32_t, uint32_t, float.

## Constraints

- This selection calculation uses only `condition.reg` and does not use `condition.mask`, `src0.mask`, or `src1.mask` to mask calculation positions. Each position selects the corresponding source data according to `condition.reg`, and you must ensure the selected source data has been initialized.
- `src0.mask` is only copied to the returned object, and this member must be initialized before the call. Positions where it is 0 still undergo selection, but the selected source data is not guaranteed to have valid business values. When processing tail blocks, do not expand the mask of the return value merely because this API performed selection; expand the valid range through `with_mask` only when you confirm that the source data selected at the newly added positions has been initialized and meets the requirements of subsequent calculations.

## Examples

```cpp
template <typename T, typename U, typename V>
__simd_vf__ inline void select_vf(T x_tensor, U y_tensor, V z_tensor,
    uint32_t repeat_times, uint32_t one_repeat_size)
{
    uint32_t count = total_length;
    using data_type = typename T::data_type;
    auto condition = asc::te::experimental::make_mask<asc::te::experimental::mask_pattern::vl8, data_type>();
    for (uint16_t i = 0; i < repeat_times; ++i) {
        auto mask = asc::te::experimental::update_mask<data_type>(count);
        uint32_t offset = i * one_repeat_size;
        const auto coord = asc::te::make_coord(offset);
        auto x_reg = asc::te::experimental::load(x_tensor, coord).with_mask(mask);
        auto y_reg = asc::te::experimental::load(y_tensor, coord);
        auto z_reg = asc::te::experimental::select(condition, x_reg, y_reg);
        asc::te::experimental::store(z_tensor, coord, z_reg);
    }
}
```
