# SetFixpipeEltAntiq<a name="ZH-CN_TOPIC_0000002738071290"></a>

<!-- md-trans-meta sourceCommit=faa0f0ef1409510e77086e1c6c64219aba73ee71 translatedAt=2026-12-09T04:33:12.523Z pushedAt=2026-12-28T11:34:27.281Z nl=2 -->

## Applicable Products<a name="section18204144912492"></a>

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Not supported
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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/cube_compute_ISASI/cube_store_aux_config/SetFixpipeEltAntiq_res.md#id1 -->

## Description<a name="section618mcpsimp"></a>

The header file path is `"basic_api/kernel_operator_macro_intf.h"`.

During MacroCube computation (for example, [MmadFix](../mmad_compute/MmadFix.md) and ConvFix), when the eltwise dequantization (EltAntiq) post-processing function is enabled, call this API to set the eltwise dequantization parameters.

## Prototype<a name="section620mcpsimp"></a>

```cpp
__aicore__ inline void SetFixpipeEltAntiq(uint64_t config)
```

## Parameters<a name="section622mcpsimp"></a>

**Table 1** Parameter description

| Parameter | Input/Output | Meaning |
| ---------- | ---------- | ---------- |
| config | Input | Parameters used in the eltwise dequantization process. |

## Data Type

The data type of the parameter is uint64\_t.

## Return Value<a name="section640mcpsimp"></a>

None

## Constraints<a name="section633mcpsimp"></a>

- This API must be used together with MacroCube series computation APIs (for example, [MmadFix](../mmad_compute/MmadFix.md) and ConvFix), and must be called before the MacroCube computation API.
- When the eltwise dequantization function is enabled, set eltwiseAntiqEnable to true in MmadFixParams.
- The registers involved in this section maintain their state within the same kernel function until they are manually changed, and do not inherit the previous state across different kernel functions (Kernel).

## Examples<a name="section6461234123118"></a>

```cpp
uint64_t eltAntiqConfig = 0x1;  // eltwise dequantization parameters.
AscendC::SetFixpipeEltAntiq(eltAntiqConfig);  // Set the eltwise dequantization parameters.
AscendC::PipeBarrier<PIPE_FIX>();
```
