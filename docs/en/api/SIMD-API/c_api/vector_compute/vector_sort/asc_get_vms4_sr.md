# asc_get_vms4_sr

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:41:51.630Z pushedAt=2026-12-28T11:33:31.068Z nl=2 -->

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

The header file path is `"c_api/vector_compute/compute/vector_sort.h"`.

The asc_get_vms4_sr API must be used together with the [asc_mrgsort4](asc_mrgsort4.md) API. When the `if_exhausted_suspension` parameter in the asc_mrgsort4 API is set to `true`, asc_mrgsort4 stops execution if the data in an input queue is exhausted. In this case, call the asc_get_vms4_sr API to obtain the number of [Region Proposals](../../../basic_api/memory_vector_compute/sort_and_merge_ISASI/overview.md) already processed in the four queues, and store them sequentially in `sorted_num[0]` to `sorted_num[3]`.

## Prototype

```cpp
__aicore__ inline void asc_get_vms4_sr(uint16_t sorted_num[4])
```

## Parameters

**Table 1** Parameter description

|Parameter|Input/Output|Description|
|---|---|---|
| sorted_num | Output | A uint16_t array of length 4, which stores the number of Region Proposals already processed in the four queues sequentially.<br>`sorted_num[0]` to `sorted_num[3]` correspond to the `src[0]` to `src[3]` queues of asc_mrgsort4, respectively. |

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- It must be used together with the [asc_mrgsort4](asc_mrgsort4.md) operation, and the `if_exhausted_suspension` parameter in asc_mrgsort4 must be configured as `true`.
- A synchronization operation is required to ensure that this API is called to obtain the result only after the execution of [asc_mrgsort4](asc_mrgsort4.md) is complete. [asc_sync_notify](../../sync/intra_core_sync/asc_sync_notify.md) and [asc_sync_wait](../../sync/intra_core_sync/asc_sync_wait.md) can be used for PIPE_V-to-PIPE_S synchronization (see [Examples](#examples)).

## Examples

```cpp
// Four queues, each containing 32 Region Proposals, with each Region Proposal occupying 8 bytes.
constexpr uint16_t element_length = 32;
constexpr uint16_t array_length = element_length * 2;
__ubuf__ float src_workspace[array_length * ASC_C_API_MRGSORT_ELEMENT_LEN];
__ubuf__ float* src[ASC_C_API_MRGSORT_ELEMENT_LEN];
__ubuf__ float dst[array_length * ASC_C_API_MRGSORT_ELEMENT_LEN];

src[0] = &src_workspace[0];
src[1] = &src_workspace[1 * array_length];
src[2] = &src_workspace[2 * array_length];
src[3] = &src_workspace[3 * array_length];

// if_exhausted_suspension is configured as true. After a queue is exhausted, asc_mrgsort4 stops execution.
asc_mrgsort4(dst, src, 1, element_length, element_length, element_length, element_length, true, 0b1111);
// Wait until the execution of asc_mrgsort4 is complete before reading the result.
asc_sync_notify(PIPE_V, PIPE_S, EVENT_ID0);
asc_sync_wait(PIPE_V, PIPE_S, EVENT_ID0);

uint16_t sorted_num[ASC_C_API_MRGSORT_ELEMENT_LEN];
asc_get_vms4_sr(sorted_num);
// sorted_num[0] to sorted_num[3] are the numbers of Region Proposals already processed in queues 0 to 3, respectively.
```
