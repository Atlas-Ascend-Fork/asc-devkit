# hrcp

<!-- md-trans-meta sourceCommit=8704bf33599696bdb27ca34120f85d1eb6530f0d translatedAt=2026-12-09T02:48:28.308Z pushedAt=2026-12-28T11:35:01.063Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMT-API/math_functions/bfloat16_type/bfloat16_math_functions/hrcp_res.md#id1 -->

## Description

The header file path is: `"simt_api/asc_bf16.h"`.

Obtains the reciprocal of the input data x.

![](../../../../figures/formulaimage_0000002545900870.png)

## Prototype

```cpp
inline bfloat16_t hrcp(bfloat16_t x)
```

## Parameters

**Table 1**  Parameters

| Name | Input/Output | Description |
| --- | --- | --- |
| x | Input | Source operand, input data. |

## Return Value

Returns the reciprocal of the input data. This API is affected by the global saturation mode. The special values are as follows:

| x Value | Return Value in Non-saturation Mode  | Return Value in Saturation Mode |
| --- | --- | --- |
| 0 | inf | ASCRT_MAX_NORMAL_BF16 |
| -0 | -inf | -ASCRT_MAX_NORMAL_BF16 |
| inf | 0 | 0 |
| -inf | -0 | -0 |
| nan | nan | 0 |

## Constraints

<!-- npu="950" id7 -->
- For Ascend 950PR&950DT products, this API does not support the Subnormal scenario: the internal implementation of this API uses the division operator, which does not support the Subnormal scenario. When the input x is Subnormal data, the final result of this API is ±inf; when the computation result falls within the Subnormal range (for example, when x is a large normal number), the output is flushed to 0 with the sign preserved.
<!-- end id7 -->

- The saturation behavior of this API is determined by the global saturation mode. In the SIMT programming scenario, setting the CTRL register is not supported, so this API executes in non-saturation mode. To set the saturation mode, set it in the SIMD and SIMT hybrid programming scenario. For details, see [Saturation Mode Setting](../../common_constraints.md#saturation-mode-setting).

## Examples

- SIMT programming scenario:

    ```cpp
    #include "simt_api/asc_bf16.h"

    __global__ __launch_bounds__(1024) void kernel_rcp(bfloat16_t* dst, bfloat16_t* x, uint32_t total_length)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        if (idx >= total_length) {
            return;
        }
        dst[idx] = hrcp(x[idx]);
    }
    ```

- SIMD and SIMT mixed programming scenario:

    ```cpp
    #include "simt_api/asc_bf16.h"

    __simt_vf__ __launch_bounds__(1024) inline void kernel_rcp(__gm__ bfloat16_t* dst, __gm__ bfloat16_t* x, uint32_t total_length)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        if (idx >= total_length) {
            return;
        }
        dst[idx] = hrcp(x[idx]);
    }
    ```

The input and output examples are as follows:

```text
x: -4.0, -2.0, -1.0, -0.5, 0.5, 1.0, 2.0, 4.0
result: -0.25, -0.5, -1.0, -2.0, 2.0, 1.0, 0.5, 0.25
```
