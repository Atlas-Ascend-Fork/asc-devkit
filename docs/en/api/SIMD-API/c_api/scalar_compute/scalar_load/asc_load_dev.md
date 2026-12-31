# asc_load_dev

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:08:54.985Z pushedAt=2026-12-28T11:33:30.969Z nl=2 -->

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
<!-- npu="910" id4 -->
- Atlas training products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="310b" id7 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id7 -->

## Description

The header file path is `"c_api/scalar_compute/scalar_load.h"`.

Reads integer data directly from a GM address without going through the DCache. When multiple cores operate on a GM address and the data cannot be aligned to a Cache Line, reads and writes through the DCache may introduce data overwrites at the Cache Line granularity. In this case, this API can be used to read GM data by bypassing the DCache.

## Prototype

```cpp
__aicore__ inline int8_t asc_load_dev(__gm__ int8_t* addr)

__aicore__ inline uint8_t asc_load_dev(__gm__ uint8_t* addr)

__aicore__ inline int16_t asc_load_dev(__gm__ int16_t* addr)

__aicore__ inline uint16_t asc_load_dev(__gm__ uint16_t* addr)

__aicore__ inline int32_t asc_load_dev(__gm__ int32_t* addr)

__aicore__ inline uint32_t asc_load_dev(__gm__ uint32_t* addr)

__aicore__ inline int64_t asc_load_dev(__gm__ int64_t* addr)

__aicore__ inline uint64_t asc_load_dev(__gm__ uint64_t* addr)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| addr | Input | Source GM address. Supported data types are `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `int32_t`, `uint32_t`, `int64_t`, `uint64_t`. |

## Return Value

Returns the data read from GM. The data type of the return value is the same as the data type pointed to by `addr`.

## Pipeline Type

PIPE_S

## Constraints

Only integer data is supported. Floating-point types are not supported.

## Examples

For a specific example, see [asc_sync_data_barrier example](../../sync/intra_core_sync/asc_sync_data_barrier.md).
