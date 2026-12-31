# asc_sync_block_wait

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T15:32:22.156Z pushedAt=2026-12-29T08:12:46.183Z nl=2 -->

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

The header file path is `"c_api/sync/sync.h"`.

This API is used in pairs with [asc_sync_block_arrive](asc_sync_block_arrive.md) to implement synchronization between the AIC and all AIVs within a single AI Core (mode 2 of the [four inter-core synchronization modes](../overview.md#fig_sync_control_mode)). The principle of inter-core synchronization is as follows:

- Scenario where all AIVs wait for a single AIC:
  - After the AIC within a single AI Core executes `asc_sync_block_arrive`, it sends a notification to the scheduling module. Then the scheduling module increments the counter corresponding to the `flag_id` of each of the M AIVs within the AI Core by 1.
  - The paired `asc_sync_block_wait` on each AIV detects that the counter corresponding to the `flag_id` is non-zero, releases the blocking, and decrements the counter by 1.
- Scenario where a single AIC waits for all AIVs:
  - After all M AIVs within a single AI Core execute `asc_sync_block_arrive`, they send notifications to the scheduling module. Then the scheduling module increments the counter corresponding to the `flag_id` of the AIC by 1.
  - The paired `asc_sync_block_wait` on the AIC detects that the counter corresponding to the `flag_id` is non-zero, releases the blocking, and decrements the counter by 1.

For the specific execution principle of this synchronization mode, see the code snippet and the matching timing diagram in [Full synchronization between AIC and AIV within a single AI Core (mode 2)](key_features.md#single_ai_core_aic_aiv_full_sync).

## Prototype

```c
__aicore__ inline void asc_sync_block_wait(pipe_t pipe,
                                           int64_t flag_id)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :---  | :--- | :--- |
| pipe | Input | Identifies which pipeline's subsequent instructions are blocked until the corresponding `flag_id` counter is non-zero.<br>The parameter type is the `pipe_t` enum. For the meaning of each enum value, see [hardware pipeline type](../overview.md#hardware-pipeline-types).<br>Whether the `pipe` parameter takes effect for this API depends on the NPU architecture. For details, see [Constraints](#constraints). |
| flag_id | Input | Marker for inter-core synchronization, used to identify the same group of synchronization signals. The value range is [0, 15]. Each `flag_id` has its own independent 4-bit counter. |

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- The kernel function that calls this API cannot use the `__cube__` or `__vector__` [function execution space qualifier](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#function-execution-space-qualifiers). When these two function execution space qualifiers are used, the hardware does not enable the scheduling module, and inter-core synchronization cannot be performed normally. For the `asc_sync_block_arrive` and `asc_sync_block_wait` pair, the supported function execution space qualifiers are `__mix__(1, 1)` and `__mix__(1, 2)`.
- For the `asc_sync_block_arrive` API, the `pipe` parameter passed in **takes effect** on all NPU architectures. For the `asc_sync_block_wait` API, **whether the `pipe` parameter takes effect depends on the NPU architecture**, as follows:
  <!-- npu="950" id8 -->
  - For [NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md), the hardware supports configuring the inter-core synchronization mode and the pipeline type. The input parameter `pipe` **takes effect**. In this case, `asc_sync_block_wait` blocks the subsequent instructions of the **pipeline specified by `pipe`**. The `pipe` values supported by the AIC and AIV are shown in [Table 2](#aic_aiv_supported_pipe_3510).

      **Table 2** `pipe` values supported by the AIC and AIV in NPU architecture 3510<a id="aic_aiv_supported_pipe_3510"></a>

      | Core type | Supported pipe values |
      | :--- | :--- |
      | AIC | `PIPE_S`, `PIPE_M`, `PIPE_MTE1`, `PIPE_MTE2`, `PIPE_FIX` |
      | AIV | `PIPE_S`, `PIPE_MTE2`, `PIPE_MTE3`, `PIPE_V` |
  <!-- end id8 -->
  <!-- npu="A3,910b" id9 -->
  - For [NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md), the hardware does not support configuring the inter-core synchronization mode and the pipeline type. The input parameter `pipe` **does not take effect**. In this case, `asc_sync_block_wait` blocks the subsequent instructions of **all pipelines**.
  <!-- end id9 -->
- You must ensure that `asc_sync_block_arrive` and `asc_sync_block_wait` are used in matching pairs (the `flag_id` must be exactly the same); otherwise, undefined behavior occurs.
- Each counter can be incremented consecutively up to 15 times (in this case, the counter value is 15). You must ensure that the counter value does not exceed 15; otherwise, an exception is triggered.
- The value range of `flag_id` is [0, 15]. Values outside this range are truncated to the lower 4 bits by bit width (for example, when flagId=16, the truncated value is 0; when flagId=17, the truncated value is 1).

## Examples

`asc_sync_block_wait` must be used in pairs with `asc_sync_block_arrive`. For a specific example, see [asc_sync_block_arrive Examples](asc_sync_block_arrive.md#examples).
