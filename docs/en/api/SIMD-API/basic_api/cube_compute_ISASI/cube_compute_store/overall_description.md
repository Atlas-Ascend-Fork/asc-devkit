# Overview<a name="ZH-CN_TOPIC_0000002538231192"></a>

<!-- md-trans-meta sourceCommit=276d821514c636612961a54674849428e40df4fb translatedAt=2026-12-09T04:25:59.641Z pushedAt=2026-12-28T11:34:27.272Z nl=2 -->

The copy-out of matrix computation is a core category of APIs used for data movement in the Ascend C programming framework. It mainly implements efficient data transfer between the L0C Buffer and Global Memory, L1 Buffer, and Unified Buffer (UB). This API family provides multiple data movement modes to meet the data movement requirements of matrix computation, and is typically used together with the Mmad API.

The copy-out APIs of cube computation support multiple accompanying data movement scenarios, including **[accompanying quantization](../cube_store_key_features/accompanying_quantization.md), [accompanying ReLU](../cube_store_key_features/accompanying_relu.md), accompanying format conversion ([NZ2ND](../cube_store_key_features/NZ2ND.md), [NZ2DN](../cube_store_key_features/NZ2DN.md)), accompanying channel split (Channel Split), accompanying channel merge (Channel Merge), and UB dual-destination mode**. By flexibly configuring different parameter structures, you can precisely control key information such as the data movement path, start position, movement length, and accompanying data movement capabilities, fully leveraging the hardware data movement capability to maximize the overall execution performance of the operator.

<!-- npu="950,A3,910b" id1 -->
The overall flow of the copy-out of matrix computation is shown in the following figure:
<!-- end id1 -->

<!-- npu="A3,910b" id2 -->
**Figure 1** Overall flow of the copy-out of matrix computation ([NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

![](../../../../figures/fixpipe_execution_flow_a2a3.png)
<!-- end id2 -->

<!-- npu="950" id3 -->
**Figure 2** Overall flow of the copy-out of matrix computation ([NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

![](../../../../figures/fixpipe_execution_flow_950.png)
<!-- end id3 -->

The memory layout of the Fixpipe Buffer under different quantization modes is as follows:

**Figure 3** Fixpipe Buffer memory layout

![](../../../../figures/fixpipe_buffer.png)
