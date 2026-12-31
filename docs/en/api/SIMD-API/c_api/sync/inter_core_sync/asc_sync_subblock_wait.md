# asc_sync_subblock_wait

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:13:44.929Z pushedAt=2026-12-28T11:33:30.979Z nl=2 -->

## Applicable Products

<!-- npu="950" id13 -->
- Ascend 950PR&950DT products: Supported
<!-- end id13 -->
<!-- npu="A3" id14 -->
- Atlas A3 products: Supported
<!-- end id14 -->
<!-- npu="910b" id15 -->
- Atlas A2 products: Supported
<!-- end id15 -->
<!-- npu="310b" id16 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id16 -->
<!-- npu="310p" id17 -->
- Atlas inference products AI Core: Not supported
<!-- end id17 -->
<!-- npu="310p" id18 -->
- Atlas inference products Vector Core: Not supported
<!-- end id18 -->
<!-- npu="910" id19 -->
- Atlas training products: Not supported
<!-- end id19 -->

## Description

The header file path is `"c_api/sync/sync.h"`.

This API is used in pairs with [asc_sync_subblock_arrive](asc_sync_subblock_arrive.md) to implement synchronization among all AIVs ([subblock](../overview.md#fig_block_subblock_relationship)) in the same AI Core (mode 1 of the [four inter-core synchronization modes](../overview.md#fig_sync_control_mode)). The principle of inter-core synchronization is as follows:

- After all AIVs (subblocks) in the same AI Core execute `asc_sync_subblock_arrive`, a notification is sent to the scheduling module, which then increments the counter of the corresponding `flag_id` of each AIV (subblock) by 1.
- The paired `asc_sync_subblock_wait` on each AIV (subblock) detects that the counter of the corresponding `flag_id` is non-zero, releases the blocking, and decrements the counter by 1.

For the specific execution principle of this synchronization mode, see the code snippet and the matching timing diagram in [Full Synchronization of All AIVs in a Single AI Core (Mode 1)](key_features.md#single_ai_core_aiv_full_sync).

## Prototype

```c
__aicore__ inline void asc_sync_subblock_wait(pipe_t pipe,
                                              int64_t flag_id)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :---  | :--- | :--- |
| pipe | Input | Identifies which pipeline's subsequent instructions are blocked until the counter of the corresponding `flag_id` is non-zero.<br>The parameter type is the `pipe_t` enumeration. For the meaning of each enumeration value, see [Hardware Pipeline Type](../overview.md#hardware-pipeline-type).<br>Whether the `pipe` parameter of this API takes effect is related to the NPU architecture. For details, see [Constraints](#constraints). |
| flag_id | Input | Marker for inter-core synchronization, used to identify the same group of synchronization signals. The value range is [0, 15]. Each `flag_id` has its own independent 4-bit counter. |

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- The kernel function that calls this API cannot use the `__cube__` or `__vector__` [function execution space qualifier](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#function-execution-space-qualifiers). When these two function execution space qualifiers are used, the hardware does not enable the scheduling module, and inter-core synchronization cannot be performed normally. For the `asc_sync_subblock_arrive` and `asc_sync_subblock_wait` API pair, the supported function execution space qualifiers are `__mix__(1, 1)` and `__mix__(1, 2)`.
- For the `asc_sync_subblock_arrive` API, the passed `pipe` parameter **takes effect** on all NPU architectures. For the `asc_sync_subblock_wait` API, **whether the passed `pipe` parameter takes effect is related to the NPU architecture**. The specific cases are as follows:
  <!-- npu="950" id8 -->
  - For [NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md), the hardware supports configuring the inter-core synchronization mode and the pipeline type, and the input parameter `pipe` **takes effect**. At this time, `asc_sync_subblock_wait` blocks the subsequent instructions of the **specified pipeline**.

      This API supports only AIV calls. The `pipe` values supported by AIV are as follows: `PIPE_S`, `PIPE_MTE2`, `PIPE_MTE3`, and `PIPE_V`.
  <!-- end id8 -->
  <!-- npu="A3,910b" id9 -->
  - For [NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md), the hardware does not support configuring the inter-core synchronization mode and the pipeline type, and the input parameter `pipe` **does not take effect**. At this time, `asc_sync_subblock_wait` blocks the subsequent instructions of **all pipelines**.
  <!-- end id9 -->
- You must ensure that `asc_sync_subblock_arrive` and `asc_sync_subblock_wait` are used in pairs (the `flag_id` values must be exactly the same). Otherwise, undefined behavior occurs.
- Each counter can be incremented consecutively at most 15 times (at this time the counter value is 15). You must ensure that the counter value does not exceed 15. Otherwise, an exception is triggered.
- The value range of `flag_id` is [0, 15]. A value out of this range is truncated by bit width to the lower 4 bits (for example, when flagId=16, the truncated value is 0; when flagId=17, the truncated value is 1).

## Examples

`asc_sync_subblock_wait` must be used in pairs with `asc_sync_subblock_arrive`. For the specific call example, see [asc_sync_subblock_arrive Examples](asc_sync_subblock_arrive.md#examples).
