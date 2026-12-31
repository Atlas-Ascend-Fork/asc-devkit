# interleave

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T02:16:38.269Z pushedAt=2026-12-28T11:35:01.025Z nl=2 -->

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

### Vector Data Register Interleave Mode

Given the source operand registers src0 and src1, interleave the elements in src0 and src1 and store them into the destination operands dst0 and dst1. The interleaving arrangement is shown in the following figure, where each cell represents an element:

![Interleave diagram](../../../../figures/reg_reginterleave.png)

### Mask Register Interleave Mode

Interleaves the reg of two `reg_tensor<bool>` registers by the element width corresponding to `DataType`, and stores the low half and high half of the interleave result in `first` and `second` of the return value, respectively.

For the b8, b16, and b32 data types, the API interleaves in groups of 1 bit, 2 bit, and 4 bit, respectively. The groups in the first half of `src0` and `src1` are alternately written to `first.reg`, and the groups in the second half are alternately written to `second.reg`.

## Prototype

### Vector Data Register Interleave Mode

```cpp
template <typename T>
__simd_callee__ inline reg_pair<T> interleave(reg_tensor<T> src0, reg_tensor<T> src1);
```

### Mask Register Interleave Mode

```cpp
template <typename DataType>
__simd_callee__ inline reg_pair<bool> interleave(
    reg_tensor<bool> src0, reg_tensor<bool> src1);
```

## Parameters

### Vector Data Register Interleave Mode

**Table 1** Template parameters (operand is a vector data register)

| Parameter | Description |
| --- | --- |
| T | Data type of the destination operands and source operands. For supported data types, see [Data Type](#data-type). |

**Table 2** Function parameters (operand is a vector data register)

| Parameter | Input/Output | Description |
| --- | --- | --- |
| src0<br>src1 | Input | Source operand.<br>The type is [reg_tensor](../register_tensor/reg_tensor.md). |

### Mask Register Interleave Mode

**Table 3** Function parameter description (operand is a mask register)

| Parameter | Input/Output | Description |
| --- | --- | --- |
| DataType | Input | Template parameter that determines the element grouping width of the mask. Supports the b8, b16, and b32 data types. |
| src0 | Input | First source mask register, of type `reg_tensor<bool>`. Its `reg` member must be initialized. |
| src1 | Input | Second source mask register, of type `reg_tensor<bool>`. Its `reg` member must be initialized. |

## Data Type

Supported data types: int8_t, uint8_t, fp8_e4m3fn_t, fp8_e8m0_t, fp8_e5m2_t, hifloat8_t, int16_t, uint16_t, half, bfloat16_t, int32_t, uint32_t, float.

## Return Value

### Vector Data Register Interleave Mode

Returns `reg_pair<T>`, consisting of two `reg_tensor<T>` that store the interleaved result values respectively. The `mask` of the return value is a full mask related to data type T.

### Mask Register Interleave Mode

Returns `reg_pair<bool>`:

- `first.reg` stores the low half of the interleave result.
- `second.reg` stores the high half of the interleave result.

Both `first.mask` and `second.mask` are full masks related to data type DataType.

## Constraints

### Vector Data Register Interleave Mode

- The data types of src0 and src1 must be consistent.
- src0 and src1 can be the same reg_tensor.

### Mask Register Interleave Mode

- `src0` and `src1` can be the same `reg_tensor<bool>` object.
- This API must be called within a Vector Function (a function marked with `__simd_vf__`).
- The maximum number of mask registers is 8. Register data exceeding this limit is written to the reserved 8K UB memory, which may cause performance degradation.

## Examples

### Vector Data Register Interleave Mode

```cpp
template <typename Src0TensorType, typename Src1TensorType, typename Dst0TensorType, typename Dst1TensorType>
__simd_vf__ inline void data_interleave_vf(
    Src0TensorType src0_tensor, Src1TensorType src1_tensor, Dst0TensorType dst0_tensor, Dst1TensorType dst1_tensor,
    uint32_t repeat_times, uint32_t one_repeat_size)
{
    for (uint16_t i = 0; i < repeat_times; ++i) {
        uint32_t offset = i * one_repeat_size;
        const auto coord = asc::te::make_coord(offset);
        auto src0_reg = asc::te::experimental::load(src0_tensor, coord);
        auto src1_reg = asc::te::experimental::load(src1_tensor, coord);
        auto result = asc::te::experimental::interleave(src0_reg, src1_reg);
        asc::te::experimental::store(dst0_tensor, coord, result.first);
        asc::te::experimental::store(dst1_tensor, coord, result.second);
    }
}
```

### Mask Register Interleave Mode

```cpp
auto mask0 = asc::te::experimental::make_mask<
    asc::te::experimental::mask_pattern::every3, float>();
auto mask1 = asc::te::experimental::make_mask<
    asc::te::experimental::mask_pattern::every4, float>();

auto result = asc::te::experimental::interleave<float>(mask0, mask1);
asc::te::experimental::reg_tensor<bool> lowMask = result.first;
asc::te::experimental::reg_tensor<bool> highMask = result.second;
```
