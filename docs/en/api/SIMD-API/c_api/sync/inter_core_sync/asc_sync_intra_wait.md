# asc_sync_intra_wait

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:13:27.704Z pushedAt=2026-12-28T11:33:30.979Z nl=2 -->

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

The header file path is `"c_api/sync/sync.h"`.

This API is used in pairs with [asc_sync_intra_arrive](asc_sync_intra_arrive.md) to implement synchronization between the AIC and a single AIV within a single AI Core (mode 4 of the [four inter-core synchronization modes](../overview.md#fig_sync_control_mode)). The principle of inter-core synchronization is as follows:

- Scenario where a single AIV waits for the AIC:
  - After the AIC within a single AI Core executes `asc_sync_intra_arrive`, it sends a notification to the scheduling module. Then the scheduling module increments the counter of the `sync_id` corresponding to the single AIV within the AI Core by 1.
  - The `asc_sync_intra_wait` paired on the single AIV detects that the counter of the corresponding `sync_id` is non-zero, releases the blocking, and decrements the counter by 1.
- Scenario where the AIC waits for a single AIV:
  - After the single AIV within a single AI Core executes `asc_sync_intra_arrive`, it sends a notification to the scheduling module. Then the scheduling module increments the counter of the `sync_id` corresponding to the AIC by 1.
  - The `asc_sync_intra_wait` paired on the AIC detects that the counter of the corresponding `sync_id` is non-zero, releases the blocking, and decrements the counter by 1.

For the specific execution principle of this synchronization mode, see the code snippet and the accompanying timing diagram in [Synchronization Between the AIC and a Single AIV Within a Single AI Core (Mode 4)](key_features.md#single_ai_core_aic_single_aiv_sync).

## Prototype

```c
__aicore__ inline void asc_sync_intra_wait(pipe_t pipe,
                                           uint64_t sync_id)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :---  | :--- | :--- |
| pipe | Input | Identifies which pipeline's subsequent instructions are blocked until the counter of the corresponding `sync_id` is non-zero.<br>The parameter type is the `pipe_t` enum. For the meaning of each enum value, see [Hardware Pipeline Type](../overview.md#hardware-pipeline-type).<br>For the `pipe` values supported by the AIC and AIV, see [Constraints](#supported_pipe_combinations). |
| sync_id | Input | Marker for inter-core synchronization, used to identify the same group of synchronization signals. Each `sync_id` has its own independent 4-bit counter. An AI Core consists of one AIC and two AIVs. The AIC side has 32 `sync_id` values (0 to 31), and each AIV side has 16 `sync_id` values (0 to 15).<br>For the `sync_id` correspondence between `asc_sync_intra_arrive` and `asc_sync_intra_wait` during synchronization, see [Constraints](#constraints). |

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- The kernel function that calls this API cannot use the `__cube__` or `__vector__` [function execution space qualifier](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#function-execution-space-qualifiers). When these two function execution space qualifiers are used, the hardware does not enable the scheduling module, and inter-core synchronization cannot be performed normally. For the `asc_sync_intra_arrive` and `asc_sync_intra_wait` API pair, the supported function execution space qualifier is `__mix__(1, 2)`.
- For the `asc_sync_intra_arrive` API, the passed-in `pipe` parameter **takes effect**. The `pipe` values supported by the AIC and AIV are shown in [Table 2](#aic_aiv_supported_pipe).<a id="supported_pipe_combinations"></a>

  **Table 2** `pipe` values supported by the AIC and AIV<a id="aic_aiv_supported_pipe"></a>

  | Core Type | Supported pipe Value |
  | :--- | :--- |
  | AIC | `PIPE_S`, `PIPE_M`, `PIPE_MTE1`, `PIPE_MTE2`, `PIPE_FIX` |
  | AIV | `PIPE_S`, `PIPE_MTE2`, `PIPE_MTE3`, `PIPE_V` |

- Unlike other inter-core synchronization modes, when this API is used in pairs with `asc_sync_intra_arrive`, it is **not required** that the `sync_id` passed to `arrive` and `wait` be the same. Instead, the two must conform to the following cross-core ID mapping relationship; otherwise, undefined behavior occurs.<a id="sync_id_mapping"></a>
  - The `sync_id` value of the `asc_sync_intra_arrive` API called in AIV0 ranges from 0 to 15, corresponding to the `sync_id` values 0 to 15 of the `asc_sync_intra_wait` API called in the AIC, respectively.
  - The `sync_id` value of the `asc_sync_intra_arrive` API called in AIV1 ranges from 0 to 15, corresponding to the `sync_id` values 16 to 31 of the `asc_sync_intra_wait` API called in the AIC, respectively.
  - The `sync_id` value of the `asc_sync_intra_arrive` API called in the AIC ranges from 0 to 15, corresponding to the `sync_id` values 0 to 15 of the `asc_sync_intra_wait` API called in AIV0, respectively.
  - The `sync_id` value of the `asc_sync_intra_arrive` API called in the AIC ranges from 16 to 31, corresponding to the `sync_id` values 0 to 15 of the `asc_sync_intra_wait` API called in AIV1, respectively.
- Each counter can be incremented up to 15 consecutive times (at which point the counter value is 15). The counter value must not exceed 15; otherwise, an exception is triggered.
- This API blocks the subsequent instructions in the `pipe` pipeline. When the counter of the corresponding `sync_id` is non-zero, the blocking is released and the counter is decremented by 1.
- The `sync_id` value range of the AIC is [0, 31]. Out-of-range values are truncated to the low 5 bits according to the bit width (for example, when syncId is 32, the value after truncation is 0; when syncId is 33, the value after truncation is 1).
- The `sync_id` value range of the AIV is [0, 15]. Out-of-range values are truncated to the low 4 bits according to the bit width (for example, when syncId is 16, the value after truncation is 0; when syncId is 17, the value after truncation is 1).

## Examples

`asc_sync_intra_wait` must be used in pairs with `asc_sync_intra_arrive`. For a specific example, see [asc_sync_intra_arrive Examples](asc_sync_intra_arrive.md#examples).
