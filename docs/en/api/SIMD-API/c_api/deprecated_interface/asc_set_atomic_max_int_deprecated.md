# asc_set_atomic_max_int (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:14:21.388Z pushedAt=2026-12-28T11:33:30.775Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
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

The header file path is `"c_api/atomic/datamove_atomic.h"`.

**This API is deprecated. Use [asc_set_atomic_max_int32](../atomic/datamove_atomic/asc_set_atomic_max.md) instead.**

Sets the computation result to be transferred to GM in an atomic comparison manner. Before the copy, the int32_t data to be transferred is compared element by element with the existing data in GM, and the maximum value is written to GM.

## Prototype

```c
[[deprecated("NOTICE: asc_set_atomic_max_int is deprecated. Please use asc_set_atomic_max_int32 instead.")]]
__aicore__ inline void asc_set_atomic_max_int()
```

## Parameters

None

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

After use, it is recommended to disable the atomic maximum operation through [asc_disable_dma_atomic](../atomic/datamove_atomic/asc_disable_dma_atomic.md) to avoid affecting the functions of subsequent related instructions.

## Examples

See the example in [asc_set_atomic_max](../atomic/datamove_atomic/asc_set_atomic_max.md).
