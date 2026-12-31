# Overall Cube Move-Out Description

<!-- md-trans-meta sourceCommit=8a541c62b3bdf9eeebb6afd47576ccea3b784ef6 translatedAt=2026-12-28T14:52:14.474Z pushedAt=2026-12-29T08:12:46.100Z nl=2 -->

Cube computation offload is a core category of APIs in the Ascend C programming framework for data movement. It mainly transfers data from the L0C Buffer to Global Memory and the L1 Buffer. This API series provides multiple data movement modes to meet the data movement requirements in cube computation, and is typically used together with the asc_mmad API.

The cube computation offload APIs support multiple real-time offload scenarios, including **real-time quantization, real-time ReLU, real-time format conversion (Nz2ND and Nz2DN), real-time channel split, and real-time channel merge**. By configuring API parameters and auxiliary registers, you can precisely control key information such as the data movement path, start position, movement length, and real-time offload capabilities, fully leveraging the hardware data movement capability to maximize the overall execution performance of the operator.

<!-- npu="950,A3,910b" id1 -->
The overall cube computation offload process is shown in the following figure:
<!-- end id1 -->

<!-- npu="A3,910b" id2 -->
**Figure 1** Overall cube computation offload process ([NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

![](../../../../figures/fixpipe_execution_flow_a2a3.png)
<!-- end id2 -->

<!-- npu="950" id3 -->
**Figure 2** Overall cube computation offload process ([NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

![](../../../../figures/fixpipe_execution_flow_950.png)
<!-- end id3 -->

The memory layouts of the Fixpipe Buffer under different quantization modes are as follows:

**Figure 3** Fixpipe Buffer memory layout

![](../../../../figures/fixpipe_buffer.png)

For the move-out APIs and their architecture versions, see [L0C to GM](asc_copy_l0c2gm.md) and [L0C to L1](asc_copy_l0c2l1.md). For the output layout, see [Nz2Nz](../cube_store_key_features/NZ2NZ.md) and [Nz2ND](../cube_store_key_features/NZ2ND.md). For numerical processing, see [Accompanying Quantization](../cube_store_key_features/accompanying_quantization.md), [Accompanying ReLU](../cube_store_key_features/accompanying_relu.md), and [Scenario Combination](../cube_store_key_features/accompanying_quantization_and_relu_scenario_combination.md). For quantization/activation parameter loading, see [asc_copy_l12fb](../cube_compute_load/asc_copy_l12fb.md). For auxiliary register configuration, see [Cube Move-out Auxiliary Configuration API](../cube_store_aux_config/cube_store_aux_config.md).
<!-- npu="950" id4 -->
Ascend 950PR&950DT products also support [L0C to UB](asc_copy_l0c2ub.md) move-out. For the L0C to GM output layout, [Nz2DN](../cube_store_key_features/NZ2DN.md) is also available.
<!-- end id4 -->
