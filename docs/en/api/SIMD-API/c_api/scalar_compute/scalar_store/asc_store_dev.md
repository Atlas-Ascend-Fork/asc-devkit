# asc_store_dev

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:09:29.462Z pushedAt=2026-12-28T11:33:30.971Z nl=2 -->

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

The header file path is `"c_api/scalar_compute/scalar_store.h"`.

Writes data to a GM address without going through the DCache.

When multiple cores operate on a GM address, if the data cannot be aligned to a Cache Line, the DCache-based approach reads and writes by Cache Line size, which causes the issue of multi-core data random overwrite. In this case, you can read and write the GM address directly without going through DCache to avoid the random overwrite issue.

![Diagram of the multi-core data random overwrite issue](../../../../figures/write_gm_bypass_dcache.png)

## Prototype

```c
__aicore__ inline void asc_store_dev(__gm__ <dtype>* addr,
                                     <dtype> value)
```

### Supported Data Types of dtype

The value of `dtype` can be `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `int32_t`, `uint32_t`, `int64_t`, or `uint64_t`.

### Typical Function Prototype Example

```c
// Example: Write a 32-bit unsigned integer.
__aicore__ inline void asc_store_dev(__gm__ uint32_t* addr,
                                     uint32_t value)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| ------------ | ------------ | ----------- |
| addr | Output | Target GM address. |
| value | Input | Data to be written to the target. |

## Return Value

None

## Constraints

- The start address `addr` must be aligned to the number of bytes of the `dtype` to be written.
- `addr` must fall within the GM-accessible address space.
- This API runs on the scalar pipeline and has a scalar data dependency with subsequent instructions that depend on the write result. If a subsequent instruction reads the same GM address, a synchronization instruction must be used to establish the dependency order, because the sequential execution of the scalar pipeline itself does not guarantee cross-instruction memory access visibility.
- This API bypasses DCache when accessing GM and does not maintain cache coherence. If other cores or other paths access the same GM address through the cache, the caller must use [asc_dcci](../../cache_ctrl/asc_dcci.md) to clean or invalidate the corresponding Cache Line, and use [asc_sync_data_barrier](../../sync/intra_core_sync/asc_sync_data_barrier.md) to guarantee the execution order and data visibility of the related memory access operations. For details, see [Scalar Atomic Operations and DCache Coherence](../../../../../guide/programming_guide/advanced_programming/memory_model/cache_coherence.md#scalar-atomic-operations-and-dcache-coherence).

## Examples

For a specific call example, see [asc_sync_data_barrier call example](../../sync/intra_core_sync/asc_sync_data_barrier.md).
