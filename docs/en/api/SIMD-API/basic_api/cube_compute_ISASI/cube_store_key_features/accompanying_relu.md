# In-line ReLU<a name="ZH-CN_TOPIC_0000002538231206"></a>

<!-- md-trans-meta sourceCommit=30378eb7a1050bcbaa328020afe15227e4cbf9cb translatedAt=2026-12-09T04:34:47.799Z pushedAt=2026-12-28T11:34:27.286Z nl=2 -->

## Description

The matrix computation move-out process supports the accompanying ReLU capability. The following accompanying ReLU capabilities are currently supported: In the **DataCopyCO12DstParams** structure parameter definition, **reluPre** can be set to 1 to enable Normal ReLU, and combined with **clipReluPre**, the ClipReLU capability can be further enabled.

- When the parameter is set to 0, the accompanying ReLU capability is disabled.

- When the parameter is set to 1, Normal ReLU is enabled. No additional register configuration is required, and the activation operation `y = max(0, x)` is performed on the output data.

- When Normal ReLU is enabled (reluPre=1) and clipReluPre=1 is configured at the same time, and the [SetFixPipeClipRelu](../cube_store_aux_config/SetFixPipeClipRelu.md) API is called, Normal ReLU + ClipReLU is enabled. In this case, `y = max(0, x)` is executed first, and then `y = min(clipReluMaxVal, y)` is executed, where clipReluMaxVal is set through the SetFixPipeClipRelu API.

For details about combined use with accompanying quantization, see [On-the-Fly Quantization and On-the-Fly ReLU Scenario Combination](accompanying_quantization_and_relu_scenario_combination.md).
