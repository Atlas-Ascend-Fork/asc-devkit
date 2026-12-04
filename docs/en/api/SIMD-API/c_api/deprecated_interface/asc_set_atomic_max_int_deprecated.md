# asc_set_atomic_max_int (Deprecated)

<!-- md-trans-meta sourceCommit=54f1d966cfcc22290ddc2c6312bbe4c6ac2a9232 translatedAt=2026-11-16T14:44:52.075Z pushedAt=2026-11-18T03:12:16.653Z nl=2 -->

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

The header file path is: `"c_api/atomic/datamove_atomic.h"`.

**This API is deprecated. Use [asc_set_atomic_max_int32](../atomic/datamove_atomic/asc_set_atomic_max.md) instead.**

Sets the computation result to be transferred to GM in an atomic compare manner. Before copying, compares the int32_t data to be transferred with the existing data in GM element by element, and writes the maximum value to GM.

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

After use, call [asc_disable_dma_atomic](../atomic/datamove_atomic/asc_disable_dma_atomic.md) to disable the atomic maximum operation, so as not to affect the subsequent related instructions.

## Examples

Refer to the calling example of [asc_set_atomic_max](../atomic/datamove_atomic/asc_set_atomic_max.md).
