# Key Feature Description<a id="inter_core_sync_key_features"></a>

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T15:33:52.414Z pushedAt=2026-12-29T08:12:46.185Z nl=2 -->

As shown in Figure 1, this chapter describes the implementation principles of the four synchronization control modes supported by the four pairs of inter-core synchronization APIs, with the aid of timing diagrams.

- Mode 0: Synchronization control between AI Cores. For the AIC all-core scenario, all AIC cores are synchronized. Only when all AIC cores have executed `asc_sync_inter_arrive` will the instructions in all pipelines subsequent to `asc_sync_inter_wait`, or in the pipeline specified by the `pipe` parameter (related to the NPU architecture), execute. For the AIV all-core scenario, all AIV cores are synchronized. Only when all AIV cores have executed `asc_sync_inter_arrive` will the instructions in all pipelines subsequent to `asc_sync_inter_wait`, or in the pipeline specified by the `pipe` parameter (related to the NPU architecture), execute.
- Mode 1: Synchronization control between AIV cores within an AI Core. If both AIV cores have executed `asc_sync_subblock_arrive`, the instructions in all pipelines subsequent to `asc_sync_subblock_wait`, or in the pipeline specified by the `pipe` parameter (related to the NPU architecture), will execute.
- Mode 2: Synchronization control between the AIC and AIVs within an AI Core. After the AIC core executes `asc_sync_block_arrive`, the instructions in all pipelines subsequent to `asc_sync_block_wait` on the two AIVs, or in the pipeline specified by the `pipe` parameter (related to the NPU architecture), will continue to execute. After both AIVs execute `asc_sync_block_arrive`, the instructions in all pipelines subsequent to `asc_sync_block_wait` on the AIC, or in the pipeline specified by the `pipe` parameter (related to the NPU architecture), can execute.
- Mode 4: Synchronization control between the AIC and a single AIV within an AI Core. After the AIC core executes `asc_sync_intra_arrive`, the instructions in the pipeline specified by the `pipe` parameter subsequent to `asc_sync_intra_wait` on the single AIV will continue to execute. After the single AIV executes `asc_sync_intra_arrive`, the instructions in the pipeline specified by the `pipe` parameter subsequent to `asc_sync_intra_wait` on the AIC can execute. This mode is supported only on [NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md).

> [!NOTE] Note
> The pipeline types blocked by the `asc_sync_inter_wait`, `asc_sync_subblock_wait`, and `asc_sync_block_wait` APIs vary by NPU architecture:
>
> - On [NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md), the `pipe` parameter passed in via these APIs is invalid. Regardless of its value, subsequent instructions in all pipelines are blocked.
> - On [NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md), the `pipe` parameter passed in via these APIs takes effect, blocking subsequent instructions in the pipeline specified by the `pipe` parameter.

**Figure 1**  Synchronization control mode diagram<a id="sync_control_mode_diagram"></a>    
![](../../../../figures/3510_sync_control_mode_diagram.png "Synchronization control mode diagram")

The following synchronization features use the following scenario configuration as an example: the kernel function is modified with `__mix__(1, 2)`, meaning each AI Core contains 1 AIC and 2 AIVs, and the logical core count `numBlocks=2` is set, meaning 2 AI Cores are started in total, resulting in 2 AICs and 4 AIVs. For ease of description, the 2 AICs are numbered AIC0 and AIC1 respectively; the 2 AIVs in AI Core0 are numbered AIV0-0 and AIV0-1 respectively, and the 2 AIVs in AI Core1 are numbered AIV1-0 and AIV1-1 respectively. **The initial value of the counter corresponding to `flag_id` or `sync_id` in each core is 0.**

Mode 0, Mode 1, and Mode 2 are supported on both NPU architecture versions 2201 and 3510. The synchronization flows in the following sections apply to both architectures. The architectural difference lies only in whether the `pipe` parameter passed in to the `wait` API takes effect and in the range of blocked pipelines, as specified in the description of each section.

<!-- npu="950" id1 -->

> [!NOTE] Note
> The following description of Mode 0 is effective only on [NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md). The `pipe` parameter must be explicitly passed in when calling the relevant API. The `pipe` parameters passed in to both the `arrive` and `wait` APIs take effect, and the `wait` API blocks subsequent instructions in the pipeline specified by the `pipe` parameter.

## AIC or AIV All-Core Synchronization Across Multiple AI Cores (Mode 0)<a id="multi_ai_core_aic_aiv_full_sync"></a>

AIC or AIV all-core synchronization across multiple AI Cores requires the use of the [asc_sync_inter_arrive](asc_sync_inter_arrive.md) and [asc_sync_inter_wait](asc_sync_inter_wait.md) APIs of Mode 0. This scenario can be further divided into two types:

- The 2 AICs in the 2 AI Cores perform all-core synchronization.

    When both AICs have finished executing `asc_sync_inter_arrive`, the counter corresponding to `flag_id` of each AIC increases by 1. If the counter of that `flag_id` of the AIC is non-zero, the instructions in the specified pipeline blocked by `asc_sync_inter_wait` will execute, and the counter of that `flag_id` decreases by 1.

    For each AIC, `asc_sync_inter_arrive` and `asc_sync_inter_wait` must be used in pairs.

- The 4 AIVs in the 2 AI Cores perform all-core synchronization.

    When all 4 AIVs have finished executing `asc_sync_inter_arrive`, the counter corresponding to `flag_id` of each AIV core increases by 1. If the counter of that `flag_id` of the AIV is non-zero, the instructions in the specified pipeline blocked by `asc_sync_inter_wait` will execute, and the counter of that `flag_id` decreases by 1.

    For each AIV, `asc_sync_inter_arrive` and `asc_sync_inter_wait` must be used in pairs.

Using Figure 2 as an example, the following demonstrates all-core synchronization of the 2 AICs (AIC0 and AIC1) in the 2 AI Cores. The code snippet is as follows:

```cpp
// When performing inter-core synchronization, the kernel function must not be modified with __cube__ even if only AICs participate in synchronization. For details, see the constraints of asc_sync_inter_arrive.
if ASC_IS_AIC {
    // Each core should have paired calls to asc_sync_inter_arrive and asc_sync_inter_wait similar to the following.
    // The flag_id of the two APIs must be consistent. Both APIs must explicitly pass in pipe. asc_sync_inter_wait blocks the pipeline specified by the pipe parameter.
    asc_sync_inter_arrive(PIPE_M, 0);  // After the preceding PIPE_M pipeline task completes, notify the scheduling module.
    asc_sync_inter_wait(PIPE_FIX, 0);  // Until all AICs complete the preceding PIPE_M pipeline and the scheduling module updates the counter of flag_id=0, release the blocking of subsequent instructions in the PIPE_FIX pipeline.
}
```

After AIC0 executes `asc_sync_inter_wait`, the counter of `flag_id=0` of AIC0 is 0 at this point, and the subsequent instructions in the PIPE_FIX pipeline are blocked. It needs to wait until both AIC cores have finished executing `asc_sync_inter_arrive`.

After AIC1 finishes executing `asc_sync_inter_arrive`, the scheduling module detects that both AICs have finished executing `asc_sync_inter_arrive` at this point. Therefore, the counter value of `flag_id=0` of each AIC increases to 1. AIC0 and AIC1 detect that their corresponding counter of `flag_id=0` becomes 1, both release the blocking of subsequent instructions in the PIPE_FIX pipeline, continue executing subsequent instructions, and decrease the counter value by 1.

**Figure 2**  Mode 0: All-core synchronization of AICs across multiple AI Cores<a id="multi_ai_core_aic_full_sync"></a>    
![](../../../../figures/inter_core_aic_all_sync_c_api.png "All-core synchronization of AICs across multiple AI Cores")
<!-- end id1 -->

<!-- npu="A3,910b" id2 -->

> [!NOTE] Note
> The following description of Mode 1 is effective only on [NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md). The `pipe` parameter must be explicitly passed in when calling the relevant API. The `pipe` parameter passed in to the `arrive` API takes effect, while the `pipe` parameter passed in to the `wait` API is not effective. The `wait` API blocks subsequent instructions in all pipelines.

## AIV All-Core Synchronization Within a Single AI Core (Mode 1)<a id="single_ai_core_aiv_full_sync"></a>

This scenario requires the use of the [asc_sync_subblock_arrive](asc_sync_subblock_arrive.md) and [asc_sync_subblock_wait](asc_sync_subblock_wait.md) APIs of Mode 1.

The 2 AIVs in 1 AI Core perform all-core synchronization. When both AIVs have finished executing `asc_sync_subblock_arrive`, the counter corresponding to `flag_id` of each AIV increases by 1. If the counter of that `flag_id` of the AIV is non-zero, the instructions in all pipelines blocked by `asc_sync_subblock_wait` will execute, and the counter of that `flag_id` decreases by 1. For each AIV, `asc_sync_subblock_arrive` and `asc_sync_subblock_wait` must be used in pairs.

> [!CAUTION]Caution
> In this mode, AIV cores of different AI Cores do not affect each other's synchronization.

Using Figure 3 as an example, the following demonstrates all-core synchronization of the 2 AIVs (AIV0-0 and AIV0-1) in AI Core 0. The code snippet is as follows:

```cpp
// When performing inter-core synchronization, the kernel function must not be modified with __vector__ even if only AIVs participate in synchronization. For details, see the constraints of asc_sync_subblock_arrive.
if ASC_IS_AIV {
    if (block_idx == 0) {
        // The 2 AIVs participating in synchronization belong to AI Core 0.
        // Each AIV should have paired calls to asc_sync_subblock_arrive and asc_sync_subblock_wait similar to the following.
        // The flag_id of the two APIs must be consistent. Both APIs must explicitly pass in pipe. The pipe parameter of asc_sync_subblock_wait is not effective on the 2201 architecture.
        asc_sync_subblock_arrive(PIPE_MTE3, 0);  // After the preceding PIPE_MTE3 pipeline task completes, notify the scheduling module.
        asc_sync_subblock_wait(PIPE_MTE2, 0);    // Until all AIVs in this AI Core complete the preceding PIPE_MTE3 pipeline and the scheduling module updates the counter of flag_id=0, release the blocking of subsequent instructions in all pipelines.
    }
}
```

After AIV0-0 executes `asc_sync_subblock_wait`, the counter of `flag_id=0` of AIV0-0 is 0 at this point, and all subsequent instructions in all pipelines are blocked. It needs to wait until both AIVs have finished executing `asc_sync_subblock_arrive`.

After AIV0-1 finishes executing `asc_sync_subblock_arrive`, the scheduling module detects that both AIVs have finished executing `asc_sync_subblock_arrive` at this point. Therefore, the counter value of `flag_id=0` of AIV0-0 and AIV0-1 respectively increases to 1. AIV0-0 and AIV0-1 detect that their corresponding counter of `flag_id=0` becomes 1, both release the blocking of subsequent instructions in all pipelines, continue executing subsequent instructions, and decrease the counter value by 1.

**Figure 3**  Mode 1: All-core synchronization of AIVs within a single AI Core<a id="single_ai_core_aiv_full_sync_diagram"></a>    
![](../../../../figures/single_core_aiv_all_sync_c_api.png "All-core synchronization of AIVs within a single AI Core")
<!-- end id2 -->

<!-- npu="950" id3 -->

> [!NOTE] Note
> The following description of Mode 2 is effective only on [NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md). The `pipe` parameter must be explicitly passed in when calling the relevant API. The `pipe` parameters passed in to both the `arrive` and `wait` APIs take effect, and the `wait` API blocks subsequent instructions in the pipeline specified by the `pipe` parameter.

## AIC and AIV All-Core Synchronization Within a Single AI Core (Mode 2)<a id="single_ai_core_aic_aiv_full_sync"></a>

AIC and AIV all-core synchronization within a single AI Core requires the use of the [asc_sync_block_arrive](asc_sync_block_arrive.md) and [asc_sync_block_wait](asc_sync_block_wait.md) APIs of Mode 2. This scenario can be further divided into two types:

- The AIC in 1 AI Core executes `asc_sync_block_arrive`, and the corresponding 2 AIVs both execute `asc_sync_block_wait`.

    When the AIC finishes executing `asc_sync_block_arrive`, the counter corresponding to `flag_id` of the 2 AIVs increases by 1. If the counter of that `flag_id` of the AIV is non-zero, the blocking of subsequent instructions in the pipeline specified by the `pipe` parameter of the AIV is released, the instructions after `asc_sync_block_wait` continue to be issued, and the counter of that `flag_id` decreases by 1.

    In total, 1 call to `asc_sync_block_arrive` by the AIC corresponds to 1 `asc_sync_block_wait` by each of the 2 AIVs, which can be considered used in pairs.

- The 2 AIVs in 1 AI Core both execute `asc_sync_block_arrive`, and the corresponding AIC executes `asc_sync_block_wait`.

    When both AIVs have finished executing `asc_sync_block_arrive`, the counter corresponding to `flag_id` of the AIC increases by 1. If the counter of that `flag_id` of the AIC is non-zero, the blocking of subsequent instructions in the pipeline specified by the `pipe` parameter of the AIC is released, the instructions after `asc_sync_block_wait` continue to be issued, and the counter of that `flag_id` decreases by 1.

    In total, 1 `asc_sync_block_arrive` by each of the 2 AIVs corresponds to 1 call to `asc_sync_block_wait` by the AIC, which can be considered used in pairs.

Using Figure 4 as an example, the following demonstrates synchronization between AIC0 and AIV0-0 and AIV0-1 in AI Core 0 (the AIVs initiate `asc_sync_block_arrive`). The code snippet is as follows:

```cpp
// Both the AIC and AIVs participate in inter-core synchronization. The code segment must be wrapped with the corresponding macro respectively. For details, see the constraints of asc_sync_block_arrive.
if ASC_IS_AIV {
    if (block_idx == 0) {
        // The AIVs participating in synchronization belong to AI Core 0.
        // Each AIV should have an asc_sync_block_arrive call similar to the following, and the flag_id must be consistent.
        asc_sync_block_arrive(PIPE_MTE3, 0);  // After the preceding PIPE_MTE3 pipeline task completes, notify the scheduling module. Must be executed by all AIVs.
    }
}
if ASC_IS_AIC {
    if (block_idx == 0) {
        // The AIC participating in synchronization belongs to AI Core 0.
        // asc_sync_block_wait must explicitly pass in pipe and blocks the pipeline specified by the pipe parameter.
        asc_sync_block_wait(PIPE_MTE2, 0);  // Until all AIVs in this AI Core complete the preceding PIPE_MTE3 pipeline and the scheduling module updates the counter of flag_id=0, the AIC releases the blocking of subsequent instructions in the PIPE_MTE2 pipeline.
    }
}
```

After AIC0 executes `asc_sync_block_wait`, the counter of `flag_id=0` of AIC0 is 0 at this point, and the subsequent instructions in the PIPE_MTE2 pipeline are blocked. It needs to wait until both AIVs have finished executing `asc_sync_block_arrive`.

When `asc_sync_block_arrive` of AIV0-1 finishes executing after Vector instruction 1, all preceding PIPE\_V instructions are complete, and `asc_sync_block_arrive` finishes executing. However, AIV0-0 has not executed `asc_sync_block_arrive` at this point. Therefore, the counter of `flag_id=0` of AIC0 is still 0, and the instructions in the PIPE_MTE2 pipeline of the AIC remain blocked.

After Vector instructions 1 and 2 of AIV0-0 have all finished executing, all preceding PIPE\_V instructions are complete, and `asc_sync_block_arrive` takes effect. At this point, the scheduling module detects that both AIVs have finished executing `asc_sync_block_arrive`, and therefore increments the counter value of AIC0 `flag_id=0` to 1. When AIC0 detects that the counter corresponding to `flag_id=0` has changed to 1, the AIC0 core releases the blocking of subsequent instructions in the PIPE_MTE2 pipeline, continues executing subsequent Matrix instruction 2, and decrements the counter value by 1.

**Figure 4**  Mode 2: All-core synchronization between the AIC and AIVs within a single AI Core (AIVs performing asc_sync_block_arrive)<a id="single_ai_core_aic_aiv_full_sync_diagram"></a>    
![](../../../../figures/single_core_aic_aiv_sync_aiv_setflag_c_api.png "All-core synchronization between the AIC and AIVs within a single AI Core (AIVs performing asc_sync_block_arrive)")
<!-- end id3 -->

<!-- npu="950" id4 -->
> [!NOTE] Note
> Mode 4 is supported only on [NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md). The `pipe` parameter passed in to `asc_sync_intra_wait` takes effect, blocking subsequent instructions in the pipeline specified by the `pipe` parameter.

## AIC and Single AIV Synchronization Within a Single AI Core (Mode 4)<a id="single_ai_core_aic_single_aiv_sync"></a>

AIC and single AIV synchronization within a single AI Core requires the use of the [asc_sync_intra_arrive](asc_sync_intra_arrive.md) and [asc_sync_intra_wait](asc_sync_intra_wait.md) APIs of Mode 4. This scenario can be further divided into two types:

- The AIC in 1 AI Core executes `asc_sync_intra_arrive`, and the corresponding AIV executes `asc_sync_intra_wait`.

    When the AIC finishes executing `asc_sync_intra_arrive`, the counter corresponding to `sync_id` of the AIV increases by 1. If the counter of that `sync_id` of the AIV is non-zero, the blocking of the pipeline specified by the `pipe` parameter of the AIV is released, the instructions after `asc_sync_intra_wait` continue to be issued, and the counter of that `sync_id` decreases by 1.

    In total, 1 call to `asc_sync_intra_arrive` by the AIC corresponds to 1 `asc_sync_intra_wait` completed by the single AIV, which can be considered used in pairs.

- 1 AIV in 1 AI Core executes `asc_sync_intra_arrive`, and the corresponding AIC executes `asc_sync_intra_wait`.

    When the AIV finishes executing `asc_sync_intra_arrive`, the counter corresponding to `sync_id` of the AIC increases by 1. If the counter of that `sync_id` of the AIC is non-zero, the blocking of the pipeline specified by the `pipe` parameter of the AIC is released, the instructions after `asc_sync_intra_wait` continue to be issued, and the counter of that `sync_id` decreases by 1.

    In total, 1 `asc_sync_intra_arrive` by the single AIV corresponds to 1 call to `asc_sync_intra_wait` by the AIC, which can be considered used in pairs.

Using Figure 5 as an example, the following demonstrates synchronization between AIV0-1 and AIC0 in AI Core 0 (AIV0-1 initiates `asc_sync_intra_arrive`). The code snippet is as follows:

```cpp
// Both the AIC and AIVs participate in inter-core synchronization. The code segment must be wrapped with the corresponding macro respectively. For details, see the constraints of asc_sync_intra_arrive.
if ASC_IS_AIV {
    if ((block_idx == 0) && (asc_get_sub_block_id() == 1)) {
        // sync_id 0 to 15 on AIV0-1 correspond to sync_id 16 to 31 on AIC0.
        asc_sync_intra_arrive(PIPE_MTE3, 0);  // After the preceding PIPE_MTE3 pipeline task on AIV0-1 completes, notify the scheduling module.
    }
}
if ASC_IS_AIC {
    if (block_idx == 0) {
        // The pipe parameter of asc_sync_intra_wait takes effect. Here it blocks the PIPE_FIX pipeline.
        asc_sync_intra_wait(PIPE_FIX, 16);  // Until AIV0-1 in this AI Core completes the preceding PIPE_MTE3 pipeline and the scheduling module updates the counter of sync_id=16, AIC0 releases the blocking.
    }
}
```

After AIC0 executes `asc_sync_intra_wait`, the counter of `sync_id=16` of AIC0 is 0 at this point, and all subsequent instructions in the pipeline specified by the `pipe` parameter (PIPE_FIX here) are blocked. It needs to wait until 1 AIV has finished executing `asc_sync_intra_arrive`.

- AIV0-0 does not need to execute `asc_sync_intra_arrive`, nor does it need to participate in synchronization.
- After all PIPE_MTE3 instructions of AIV0-1 have finished executing, `asc_sync_intra_arrive` takes effect. At this point, the scheduling module detects that 1 AIV has finished executing `asc_sync_intra_arrive`. Therefore, the counter value of `sync_id=16` of AIC0 increases to 1. AIC0 detects that the corresponding counter of `sync_id=16` becomes 1, so the AIC0 core releases the blocking of subsequent instructions in the pipeline specified by the `pipe` parameter, continues executing the subsequent PIPE_FIX instructions, and decreases the counter value by 1.

**Figure 5**  Mode 4: Synchronization between the AIC and a single AIV within a single AI Core (AIV performing asc_sync_intra_arrive)<a id="single_ai_core_aic_single_aiv_sync_diagram"></a>    
![](../../../../figures/single_ai_core_aic_single_aiv_sync_c_api.png "Synchronization between the AIC and a single AIV within a single AI Core (AIV performing asc_sync_intra_arrive)")
<!-- end id4 -->
