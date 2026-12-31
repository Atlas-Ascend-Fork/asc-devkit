# asc_set_store_atomic_config_v2 (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:17:55.058Z pushedAt=2026-12-28T11:33:30.783Z nl=2 -->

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

The header file path is `"c_api/atomic/scalar_atomic.h"`.

**This API is deprecated. Use [asc_atomic_add](../atomic/scalar_atomic/asc_atomic_add.md) for atomic addition operations.**

Sets the atomic operation enable bit and the atomic operation type.

## Prototype

```c
[[deprecated("NOTICE: asc_set_store_atomic_config_v2 is deprecated."
             "Please use asc_atomic_add instead for atomic add operation.")]]
__aicore__ inline void asc_set_store_atomic_config_v2(uint16_t type, uint16_t op)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :----- | :------- | :------- |
| type | Input | Atomic operation enable bit.<br>1: Enables atomic operations, with int32_t as the data type for atomic operations.<br>4: Enables atomic operations, with half as the data type for atomic operations.<br>5: Enables atomic operations, with float as the data type for atomic operations.<br>7: Enables atomic operations, with bfloat16_t as the data type for atomic operations.<br>9: Enables atomic operations, with int16_t as the data type for atomic operations.<br>10: Enables atomic operations, with int8_t as the data type for atomic operations.<br>Other values have no specific meaning. |
| op | Input | Atomic operation type.<br>2: Sum operation.<br>Other values have no specific meaning. |

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

None

## Examples

```c
uint16_t type = 1;
uint16_t op = 2;
asc_set_store_atomic_config_v2(type, op);
```
