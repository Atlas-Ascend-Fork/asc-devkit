# asc_disable_dma_atomic

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T06:43:19.541Z pushedAt=2026-12-28T11:33:30.507Z nl=2 -->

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

Used together with the [asc_set_atomic_add](asc_set_atomic_add.md), [asc_set_atomic_max](asc_set_atomic_max.md), and [asc_set_atomic_min](asc_set_atomic_min.md) APIs to disable atomic operations after they are complete, avoiding affecting subsequent data copy.

## Prototype

```c
__aicore__ inline void asc_disable_dma_atomic()
```

## Parameters

None

## Return Value

None

## Pipeline Type

`PIPE_S`

## Constraints

None

## Examples

asc_disable_dma_atomic is used with atomic operation APIs such as [asc_set_atomic_add](asc_set_atomic_add.md). For an example, see [Examples of asc_set_atomic_add](asc_set_atomic_add.md#examples).
