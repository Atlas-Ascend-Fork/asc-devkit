# deinterleave

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T02:14:50.077Z pushedAt=2026-12-28T11:35:01.024Z nl=2 -->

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

### Vector Data Register Deinterleaving Mode

Given the source operand registers src0 and src1, deinterleave the elements in src0 and src1 and store them into the destination operands dst0 and dst1. The deinterleaving arrangement is shown in the following figure, where each cell represents an element:

![DeInterleave diagram](../../../../figures/reg_regdeinterleave.png)

### Mask Register Deinterleaving Mode

The reg of two source `reg_tensor<bool>` registers is deinterleaved by the element width corresponding to `DataType`. The even-index groups in `src0` and `src1` are written to `first.reg` of the return value in sequence, and the odd-index groups are written to `second.reg` in sequence.

For the b8, b16, and b32 data types, the API deinterleaves in groups of 1 bit, 2 bit, and 4 bit, respectively. `src0` produces the first half of the return result, and `src1` produces the second half.

## Prototype

### Vector Data Register Deinterleaving Mode

```cpp
template <typename T>
__simd_callee__ inline reg_pair<T> deinterleave(reg_tensor<T> src0, reg_tensor<T> src1);
```

### Mask Register Deinterleaving Mode

```cpp
template <typename DataType>
__simd_callee__ inline reg_pair<bool> deinterleave(
    reg_tensor<bool> src0, reg_tensor<bool> src1);
```

## Parameters

### Vector Data Register Deinterleaving Mode

**Table 1** Template parameters (operand is a vector data register)

| Parameter | Description |
| --- | --- |
| T | Data type of the destination operands and source operands. For supported data types, see [Data Type](#data-type). |

**Table 2** Function parameters (operand is a vector data register)

| Parameter | Input/Output | Description |
| --- | --- | --- |
| src0<br>src1 | Input | Source operands.<br>Type: [reg_tensor]. |

### Mask Register Deinterleaving Mode

**Table 3** Function parameter description (operand is a mask register)

| Parameter | Input/Output | Description |
| --- | --- | --- |
| DataType | Input | Template parameter that determines the element group width of Mask. Supports the b8, b16, and b32 data types. |
| src0 | Input | First source Mask register, of type `reg_tensor<bool>`. Its `reg` member must be initialized. Its even-index groups are written to the first half of `first.reg`, and its odd-index groups are written to the first half of `second.reg`. |
| src1 | Input | Second source Mask register, of type `reg_tensor<bool>`. Its `reg` member must be initialized. Its even-index groups are written to the second half of `first.reg`, and its odd-index groups are written to the second half of `second.reg`. |

## Data Type

Supported data types: int8_t, uint8_t, fp8_e4m3fn_t, fp8_e8m0_t, fp8_e5m2_t, hifloat8_t, int16_t, uint16_t, half, bfloat16_t, int32_t, uint32_t, float.

## Return Value

### Vector Data Register Deinterleaving Mode

Returns `reg_pair<T>`, consisting of two `reg_tensor<T>` that store the two deinterleaved result values respectively. The `mask` of the return value is a full mask related to data type T.

### Mask Register Deinterleaving Mode

Returns `reg_pair<bool>`:

- `first.reg` stores the even-index groups after deinterleaving.
- `second.reg` stores the odd-index groups after deinterleaving.

`first.mask` and `second.mask` are both full masks related to the DataType data type.

## Constraints

### Vector Data Register Deinterleaving Mode

- The data types of src0 and src1 must be consistent.
- src0 and src1 can be the same reg_tensor.

### Mask Register Deinterleaving Mode

- `src0` and `src1` can be the same `reg_tensor<bool>` object.
- This API must be called within a Vector Function (a function marked with `__simd_vf__`).
- The maximum number of Mask registers is 8. Register data exceeding the limit is written to the reserved 8K Unified Buffer (UB) memory, which may cause performance degradation.

## Examples

### Vector Data Register Deinterleaving Mode

```cpp
template <typename Src0TensorType, typename Src1TensorType, typename Dst0TensorType, typename Dst1TensorType>
__simd_vf__ inline void data_reorder_vf(
    Src0TensorType src0_tensor, Src1TensorType src1_tensor, Dst0TensorType dst0_tensor, Dst1TensorType dst1_tensor,
    uint32_t repeat_times, uint32_t one_repeat_size)
{
    for (uint16_t i = 0; i < repeat_times; ++i) {
        uint32_t offset = i * one_repeat_size;
        const auto coord = asc::te::make_coord(offset);
        auto src0_reg = asc::te::experimental::load(src0_tensor, coord);
        auto src1_reg = asc::te::experimental::load(src1_tensor, coord);
        auto result = asc::te::experimental::deinterleave(src0_reg, src1_reg);
        asc::te::experimental::store(dst0_tensor, coord, result.first);
        asc::te::experimental::store(dst1_tensor, coord, result.second);
    }
}
```

### Mask Register Deinterleaving Mode

```cpp
auto mask0 = asc::te::experimental::make_mask<
    asc::te::experimental::mask_pattern::every3, float>();
auto mask1 = asc::te::experimental::make_mask<
    asc::te::experimental::mask_pattern::every4, float>();

auto restored = asc::te::experimental::deinterleave<float>(
    mask0, mask1);
asc::te::experimental::reg_tensor<bool> restoredMask0 = restored.first;
asc::te::experimental::reg_tensor<bool> restoredMask1 = restored.second;
```
