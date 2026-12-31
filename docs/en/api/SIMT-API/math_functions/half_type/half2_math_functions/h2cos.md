# h2cos

<!-- md-trans-meta sourceCommit=8704bf33599696bdb27ca34120f85d1eb6530f0d translatedAt=2026-12-09T03:35:28.290Z pushedAt=2026-12-28T11:35:01.151Z nl=2 -->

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
- Atlas inference products Vector Core: Not supported
<!-- end id5 -->
<!-- npu="910" id6 -->
- Atlas training products: Not supported
<!-- end id6 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMT-API/math_functions/half_type/half2_math_functions/h2cos_res.md#id1 -->

## Description

The header file path is: `"simt_api/asc_fp16.h"`.

Obtains the trigonometric cosine value of each input element.

![](../../../../figures/formulaimage_0000002513329620.png)

## Prototype

```cpp
inline half2 h2cos(half2 x)
```

## Parameters

**Table 1**  Parameters

| Name | Input/Output | Description |
| --- | --- | --- |
| x | Input | Source operand. |

## Return Value

Returns the trigonometric cosine value of each element of the input data. This API is affected by the global saturation register. The special values are as follows:

| x Value | Return Value in Non-saturation Mode | Return Value in Saturation Mode |
| --- | --- | --- |
| ±0 | 1 | 1 |
| nan | nan | 0 |
| ±inf | nan | 0 |

## Constraints

The saturation behavior of this API is determined by the global saturation mode. In the SIMT programming scenario, setting the CTRL register is not supported, so this API runs in non-saturation mode. To set the saturation mode, configure it in the hybrid SIMD and SIMT programming scenario. For details, see [Saturation Mode Setting](../../common_constraints.md#saturation-mode-setting).

## Examples

- SIMT programming scenario:

    ```cpp
    #include "simt_api/asc_fp16.h"

    __global__ __launch_bounds__(1024) void KernelCos(half2* dst, half2* x)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        dst[idx] = h2cos(x[idx]); // Compute the trigonometric cosine value of the idx-th element at the source address x.
    }
    ```

- SIMD and SIMT mixed programming scenario:

    ```cpp
    #include "simt_api/asc_fp16.h"

    __simt_vf__ __launch_bounds__(1024) inline void KernelCos(__gm__ half2* dst, __gm__ half2* x)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        dst[idx] = h2cos(x[idx]); // Compute the trigonometric cosine value of the idx-th element at the source address x.
    }
    ```

The input and output examples are as follows:

```text
x: (-1.25, 0.5), (2.5, -3.75), (-2, 1.25), (0.75, -0.25)
result: (0.31543, 0.877441), (-0.80127, -0.820801), (-0.41626, 0.31543), (0.731445, 0.96875)
```
