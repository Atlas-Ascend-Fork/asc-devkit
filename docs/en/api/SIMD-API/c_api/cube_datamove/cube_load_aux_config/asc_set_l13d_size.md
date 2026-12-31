# asc_set_l13d_size

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:33:58.137Z pushedAt=2026-12-28T11:33:30.590Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Not supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Supported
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

The header file path is `"c_api/cube_datamove/cube_datamove.h"`.

Sets the boundary value of the 3D format transfer API of [asc_copy_l12l0a](../cube_compute_load/asc_copy_l12l0a_arch_2201.md)/[asc_copy_l12l0b](../cube_compute_load/asc_copy_l12l0b_arch_2201.md) in the L1 Buffer.

## Prototype

```cpp
__aicore__ inline void asc_set_l13d_size(uint64_t value)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :----- | :------- | :------- |
| value | Input | Sets the boundary value of the 3D format transfer API of asc_copy_l12l0a/asc_copy_l12l0b in the L1 Buffer, in bytes. For non-zero scenarios, the boundary value cannot be less than 1024.<br>If value is set to 0, no boundary is applied, and the asc_copy_l12l0a/asc_copy_l12l0b API can use the entire L1 Buffer. |

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- Must be used together with the 3D format transfer API of asc_copy_l12l0a/asc_copy_l12l0b.
- If a boundary value is set using the asc_set_l13d_size API, the L1 Buffer start address of the 3D format transfer API of asc_copy_l12l0a/asc_copy_l12l0b must be within the set boundary (value).
- If the address of the source operand of the 3D format transfer API of asc_copy_l12l0a/asc_copy_l12l0b in the L1 Buffer exceeds the set boundary value (value), data is read from the L1 Buffer start address.
- For operand address alignment constraints, see [Storage Unit Description](../../general_description_and_constraints.md#storage-unit-description).

## Examples

```cpp
uint64_t value = 1024;
asc_set_l13d_size(value);    // Set the L1 Buffer boundary value to 1024 (in bytes).
```
