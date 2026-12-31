# asc_get_icache_preload_status

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T06:50:43.149Z pushedAt=2026-12-28T11:33:30.523Z nl=2 -->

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

The header file path is `"c_api/cache_ctrl/cache_ctrl.h"`.

This API is a debug API. It is called after [asc_icache_preload](./asc_icache_preload.md) to get the ICache PreLoad status:

- When the return value is 0, the ICache PreLoad is completed.
- When the return value is 1, the ICache PreLoad is not complete.

## Prototype

```c
__aicore__ inline int64_t asc_get_icache_preload_status()
```

## Parameters

None

## Return Value

Returns the ICache prefetch status value of the `int64_t` type. Only the valid bits take the following values:

- Returns `0`: ICache prefetch idle, and the last prefetch completed.
- Returns `1`: ICache prefetch in progress, and not yet completed.

## Pipeline Type

PIPE_S

## Constraints

This API is used only for status query in debug and performance analysis scenarios, and it does not affect the execution flow of the prefetch itself.

## Examples

This API must be used after calling [asc_icache_preload](./asc_icache_preload.md). For a complete example, see [Examples of asc_icache_preload](./asc_icache_preload.md#examples).
