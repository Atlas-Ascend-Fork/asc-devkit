# asc_sync_inter_wait

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:17:37.108Z pushedAt=2026-12-28T11:33:30.988Z nl=2 -->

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
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products AI Core: Not supported
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas inference products Vector Core: Not supported
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas training products: Not supported
<!-- end id8 -->

## Description

The header file path is `"c_api/sync/sync.h"`.

This API is used in pairs with [asc_sync_inter_arrive](asc_sync_inter_arrive.md) to synchronize all AICs or all AIVs across different AI Cores (mode 0 of the [four inter-core synchronization modes](../overview.md#fig_sync_control_mode)). The principle of inter-core synchronization is as follows:

- Synchronization scenario between all AICs:
  - After all AICs participating in synchronization execute `asc_sync_inter_arrive`, they send a notification to the scheduling module, which then increments the counter corresponding to each AIC's `flag_id` by 1.
  - The `asc_sync_inter_wait` paired on each AIC detects that the corresponding `flag_id` counter is non-zero, then unblocks and decrements the counter by 1.
- Synchronization scenario between all AIVs:
  - After all AIVs participating in synchronization execute `asc_sync_inter_arrive`, they send a notification to the scheduling module, which then increments the counter corresponding to each AIV's `flag_id` by 1.
  - The `asc_sync_inter_wait` paired on each AIV detects that the corresponding `flag_id` counter is non-zero, then unblocks and decrements the counter by 1.

For the specific execution principle of this synchronization mode, see the code snippet and the matching timing diagram in [Full synchronization of AICs or AIVs across multiple AI Cores (mode 0)](key_features.md#multi_ai_core_aic_aiv_full_sync).

## Prototype

```c
__aicore__ inline void asc_sync_inter_wait(pipe_t pipe,
                                           int64_t flag_id)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :---  | :--- | :--- |
| pipe | Input | Identifies which pipeline's subsequent instructions are blocked until the corresponding `flag_id` counter is non-zero.<br>The parameter type is the `pipe_t` enum. For the meaning of each enum value, see [hardware pipeline type](../overview.md#hardware-pipeline-type).<br>Whether the `pipe` parameter takes effect for this API depends on the NPU architecture. For details, see [Constraints](#constraints). |
| flag_id | Input | Inter-core synchronization flag, used to identify the same group of synchronization signals. The value range is [0, 15]. Each `flag_id` has its own independent 4-bit counter. |

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- The kernel function (Kernel) that calls this API cannot use the `__cube__` or `__vector__` [function execution space qualifier](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#function-execution-space-qualifiers). When these two function execution space qualifiers are used, the hardware does not enable the scheduling module, so inter-core synchronization cannot be performed normally. For the `asc_sync_inter_arrive` and `asc_sync_inter_wait` API pair, the supported function execution space qualifiers are `__mix__(0, 1)`, `__mix__(1, 0)`, `__mix__(1, 1)`, and `__mix__(1, 2)`.
- For the `asc_sync_inter_arrive` API, the `pipe` parameter passed in **takes effect** on all NPU architectures. For the `asc_sync_inter_wait` API, **whether the `pipe` parameter takes effect depends on the NPU architecture**. The specific cases are as follows:
  <!-- npu="950" id9 -->
  - For [NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md), the hardware supports configuring the inter-core synchronization mode and pipeline type, and the input parameter `pipe` **takes effect**. In this case, `asc_sync_inter_wait` blocks the subsequent instructions of the **specified pipeline**. The `pipe` values supported by AICs and AIVs are shown in [Table 2](#aic_aiv_supported_pipe_3510).

      **Table 2** `pipe` values supported by AICs and AIVs on NPU architecture 3510<a id="aic_aiv_supported_pipe_3510"></a>

      | Core type | Supported pipe values |
      | :--- | :--- |
      | AIC | `PIPE_S`, `PIPE_M`, `PIPE_MTE1`, `PIPE_MTE2`, `PIPE_FIX` |
      | AIV | `PIPE_S`, `PIPE_MTE2`, `PIPE_MTE3`, `PIPE_V` |
  <!-- end id9 -->
  <!-- npu="A3,910b" id10 -->
  - For [NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md), the hardware does not support configuring the inter-core synchronization mode and pipeline type, and the input parameter `pipe` **does not take effect**. In this case, `asc_sync_inter_wait` blocks the subsequent instructions of **all pipelines**.
  <!-- end id10 -->
- You must ensure that `asc_sync_inter_arrive` and `asc_sync_inter_wait` are used in matching pairs (the `flag_id` values must be exactly the same); otherwise, undefined behavior occurs.
- Each counter can be incremented up to 15 times consecutively (in this case, the counter value is 15). You must ensure that the counter value does not exceed 15; otherwise, an exception is triggered.
- The value range of `flag_id` is [0, 15]. Values outside this range are truncated to the lower 4 bits (for example, when flagId=16, the truncated value is 0; when flagId=17, the truncated value is 1).

## Examples

`asc_sync_inter_wait` must be used in pairs with `asc_sync_inter_arrive`. For a specific example, see [asc_sync_inter_arrive Examples](asc_sync_inter_arrive.md#examples).
