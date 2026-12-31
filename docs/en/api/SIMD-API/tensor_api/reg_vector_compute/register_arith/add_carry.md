# add_carry

<!-- md-trans-meta sourceCommit=f6259b3363dcccaf0810ce22252d27cfe29c75ad translatedAt=2026-12-09T01:21:50.549Z pushedAt=2026-12-28T11:35:00.980Z nl=2 -->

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

This API performs element-wise addition on the input elements according to src0.mask and returns the low-order result and the carry. The two overloads are without input carry and with input carry, respectively. The calculation formulas are as follows:

$$
\{second_i, first_i\} = \{0, src0_i\} + \{0, src1_i\}
$$

$$
\{second_i, first_i\} = \{0, src0_i\} + \{0, src1_i\} + carry\_src_i
$$

## Prototype

```cpp
template <typename T>
__simd_callee__ inline reg_pair<T, bool> add_carry(
    const reg_tensor<T>& src0, const reg_tensor<T>& src1)

template <typename T>
__simd_callee__ inline reg_pair<T, bool> add_carry(
    const reg_tensor<T>& src0, const reg_tensor<T>& src1, const reg_tensor<bool>& carry_src)
```

## Parameters

**Table 1** Template parameters

| Parameter | Description |
| --- | --- |
| T | Operand data type. For supported data types, see [Data Type](#data-type). |

**Table 2** Parameters

| Parameter | Input/Output | Description |
| --- | --- | --- |
| src0 | Input | Source operand, of type reg_tensor&lt;T&gt;. src0.reg stores the vector data, and src0.mask controls whether each element participates in the calculation. When the bit in src0.mask corresponding to an element is 1, the element participates in the calculation; when it is 0, the element does not participate. |
| src1 | Input | Source operand, of type reg_tensor&lt;T&gt;. src1.mask does not participate in this calculation. |
| carry_src | Input | Carry input, of type reg_tensor&lt;bool&gt;. When the corresponding element is 1, 1 is added. This parameter is used only by the second overload. carry_src.mask does not participate in this calculation. |

## Return Value

The return type is `reg_pair<T, bool>`: `first` saves the low 32 bits of the addition result, and `second` saves the carry. The `mask` of both members is set to `src0.mask`.

## Data Type

**Table 3** Data type combinations

| src0 | src1 | carry_src | first | second |
| --- | --- | --- | --- | --- |
| int32_t | int32_t | bool | int32_t | bool |
| uint32_t | uint32_t | bool | uint32_t | bool |

## Constraints

- src0.mask must be set in advance through the `with_mask` API. If it is not set, the content of mask is undefined, which may cause incorrect element positions to participate in the computation.
- carry_src.reg must be initialized.

## Examples

### Without Input Carry

```cpp
#include "tensor_api/experimental/vector_ops.h"

template <typename InputTensor, typename OutputTensor>
__simd_vf__ inline void add_carry_vf(
    const InputTensor input0, const InputTensor input1, OutputTensor output, uint16_t repeat_times,
    uint32_t total, uint32_t one_repeat_size)
{
    using data_type = typename InputTensor::data_type;
    uint32_t remain = total;
    for (uint16_t i = 0; i < repeat_times; ++i) {
        const uint32_t offset = i * one_repeat_size;
        const auto coord = asc::te::make_coord(offset);
        auto mask = asc::te::experimental::update_mask<data_type>(remain);
        auto src0_reg = asc::te::experimental::load(input0, coord).with_mask(mask);
        auto src1_reg = asc::te::experimental::load(input1, coord);
        auto result = asc::te::experimental::add_carry(src0_reg, src1_reg);
        asc::te::experimental::store(output, coord, result.first);
    }
}
```

### With Input Carry

```cpp
#include "tensor_api/experimental/vector_ops.h"

template <typename InputTensor, typename OutputTensor>
__simd_vf__ inline void add_carry_with_carry_vf(
    const InputTensor input0, const InputTensor input1, OutputTensor output, uint16_t repeat_times,
    uint32_t total, uint32_t one_repeat_size)
{
    using data_type = typename InputTensor::data_type;
    uint32_t remain = total;
    for (uint16_t i = 0; i < repeat_times; ++i) {
        const uint32_t offset = i * one_repeat_size;
        const auto coord = asc::te::make_coord(offset);
        auto mask = asc::te::experimental::update_mask<data_type>(remain);
        auto src0_reg = asc::te::experimental::load(input0, coord).with_mask(mask);
        auto src1_reg = asc::te::experimental::load(input1, coord);
        auto carry_src = asc::te::experimental::none_mask<data_type>();
        auto result = asc::te::experimental::add_carry(src0_reg, src1_reg, carry_src);
        asc::te::experimental::store(output, coord, result.first);
    }
}
```
