# h2sin

<!-- md-trans-meta sourceCommit=8704bf33599696bdb27ca34120f85d1eb6530f0d translatedAt=2026-12-09T03:03:42.715Z pushedAt=2026-12-28T11:35:01.090Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMT-API/math_functions/bfloat16_type/bfloat16x2_math_functions/h2sin_res.md#id1 -->

## Description

The header file path is: `"simt_api/asc_bf16.h"`.

Obtains the sine value of each element of the input data.

![](../../../../figures/formulaimage_0000002576421067.png)

## Prototype

```cpp
inline bfloat16x2_t h2sin(bfloat16x2_t x)
```

## Parameters

**Table 1**  Parameters

| Name | Input/Output | Description |
| --- | --- | --- |
| x | Input | Source operand. |

## Return Value

Returns the trigonometric sine of each element of the input data. This API is affected by the global saturation mode. The special values are as follows:

| Input | Return Value in Non-saturation Mode  | Return Value in Saturation Mode |
|---|---|---|
| 0 | 0 | 0 |
| -0 | -0 | -0 |
| inf | nan | 0 |
| -inf | nan | 0 |
| nan | nan | 0 |

## Constraints

The saturation behavior of this API is determined by the global saturation mode. The SIMT programming scenario does not support setting the CTRL register, so this API runs in non-saturation mode. To set the saturation mode, configure it in the SIMD and SIMT hybrid programming scenario. For details, see [Saturation Mode Setting](../../common_constraints.md#saturation-mode-setting).

## Examples

- SIMT programming scenario:

    ```cpp
    #include "simt_api/asc_bf16.h"

    __global__ __launch_bounds__(1024) void KernelSin(bfloat16x2_t* dst, bfloat16x2_t* x)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        dst[idx] = h2sin(x[idx]); // Take the trigonometric sine value of the idx-th element of the source address x.
    }
    ```

- SIMD and SIMT mixed programming scenario:

    ```cpp
    #include "simt_api/asc_bf16.h"

    __simt_vf__ __launch_bounds__(1024) inline void KernelSin(__gm__ bfloat16x2_t* dst, __gm__ bfloat16x2_t* x)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        dst[idx] = h2sin(x[idx]); // Take the trigonometric sine value of the idx-th element of the source address x.
    }
    ```

The input and output examples are as follows:

```text
x: (-1.25, 0.5), (2.5, -3.75), (-2, 1.25), (0.75, -0.25)
result: (-0.949219, 0.478516), (0.597656, 0.570313), (-0.910156, 0.949219), (0.679688, -0.24707)
```
