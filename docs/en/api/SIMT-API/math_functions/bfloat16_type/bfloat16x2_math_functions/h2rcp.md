# h2rcp

<!-- md-trans-meta sourceCommit=8704bf33599696bdb27ca34120f85d1eb6530f0d translatedAt=2026-12-09T03:02:54.592Z pushedAt=2026-12-28T11:35:01.089Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMT-API/math_functions/bfloat16_type/bfloat16x2_math_functions/h2rcp_res.md#id1 -->

## Description

The header file path is: `"simt_api/asc_bf16.h"`.

Obtains the reciprocal of each element of the input data **x**.

![](../../../../figures/formulaimage_0000002545900886.png)

## Prototype

```cpp
inline bfloat16x2_t h2rcp(bfloat16x2_t x)
```

## Parameters

**Table 1**  Parameters

| Name | Input/Output | Description |
| --- | --- | --- |
| x | Input | Source operand, input data. |

## Return Value

Returns the reciprocal of each element of the input data. This API is affected by the global saturation mode. The special values are as follows:

| Input | Return Value in Non-saturation Mode | Return Value in Saturation Mode |
|---|---|---|
| 0 | inf | ASCRT_MAX_NORMAL_BF16 |
| -0 | -inf | -ASCRT_MAX_NORMAL_BF16 |
| nan | nan | 0 |
| inf | 0 | 0 |
| -inf | -0 | -0 |

## Constraints

<!-- npu="950" id7 -->
- For Ascend 950PR&950DT products, this API does not support the Subnormal scenario: the internal implementation of this API uses the division operator, which does not support the Subnormal scenario. When the input x is Subnormal data, the final result of this API is ±inf.
<!-- end id7 -->

- The saturation behavior of this API is determined by the global saturation mode. The SIMT programming scenario does not support setting the CTRL register, so this API is executed in non-saturation mode. To set the saturation mode, set it in the SIMD and SIMT hybrid programming scenario. For details, see [Saturation Mode Setting](../../common_constraints.md#saturation-mode-setting).

## Examples

- SIMT programming scenario:

    ```cpp
    #include "simt_api/asc_bf16.h"

    __global__ __launch_bounds__(1024) void kernel_rcp(bfloat16x2_t* dst, bfloat16x2_t* x, uint32_t total_length)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        if (idx >= total_length) {
            return;
        }
        dst[idx] = h2rcp(x[idx]);
    }
    ```

- SIMD and SIMT mixed programming scenario:

    ```cpp
    #include "simt_api/asc_bf16.h"

    __simt_vf__ __launch_bounds__(1024) inline void kernel_rcp(__gm__ bfloat16x2_t* dst, __gm__ bfloat16x2_t* x, uint32_t total_length)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        if (idx >= total_length) {
            return;
        }
        dst[idx] = h2rcp(x[idx]);
    }
    ```

The input and output examples are as follows:

```text
x: (-1.25, 0.5), (2.5, -3.75), (-2, 1.25), (0.75, -0.25)
result: (-0.800781, 2), (0.400391, -0.267578), (-0.5, 0.800781), (1.33594, -4)
```
