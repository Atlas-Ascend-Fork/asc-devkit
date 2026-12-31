# \_\_hfma

<!-- md-trans-meta sourceCommit=fd9411aa6a86d5c0cc5842f288d30423f6db5ffa translatedAt=2026-12-09T03:15:19.287Z pushedAt=2026-12-28T11:35:01.112Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMT-API/math_functions/half_type/half_arithmetic_functions/__hfma_res.md#id1 -->

## Description

The header file path is: `"simt_api/asc_fp16.h"`.

For the input data x, y, and z, this function computes the result of x multiplied by y plus z, and rounds the result following the CAST\_RINT mode.

![](../../../../figures/formulaimage_0000002562204473.png)

## Prototype

```cpp
inline half __hfma(half x, half y, half z)
```

## Parameters

**Table 1**  Parameters

| Name | Input/Output | Description |
| --- | --- | --- |
| x | Input | Source operand. |
| y | Input | Source operand. |
| z | Input | Source operand. |

## Return Value

The value of x \* y + z. This API is affected by the global saturation mode. The special values are as follows:

<table>
  <tr>
    <th>x value</th>
    <th>y value</th>
    <th>z value</th>
    <th>Return Value in Non-saturation Mode</th>
    <th>Return Value in Saturation Mode</th>
  </tr>
  <tr>
    <td>±inf</td>
    <td>±0</td>
    <td>—</td>
    <td>nan</td>
    <td>0</td>
  </tr>
  <tr>
    <td>±0</td>
    <td>±inf</td>
    <td>—</td>
    <td>nan</td>
    <td>0</td>
  </tr>
  <tr>
    <td colspan="2">x*y = inf</td>
    <td>-inf</td>
    <td>nan</td>
    <td>0</td>
  </tr>
  <tr>
    <td colspan="2">x*y = -inf</td>
    <td>inf</td>
    <td>nan</td>
    <td>0</td>
  </tr>
  <tr>
    <td colspan="3">x*y+z exceeds ASCRT_MAX_NORMAL_FP16</td>
    <td>inf</td>
    <td>ASCRT_MAX_NORMAL_FP16</td>
  </tr>
  <tr>
    <td colspan="3">x*y+z is less than -ASCRT_MAX_NORMAL_FP16</td>
    <td>-inf</td>
    <td>-ASCRT_MAX_NORMAL_FP16</td>
  </tr>
  <tr>
    <td colspan="3">Any of x, y, and z is nan</td>
    <td>nan</td>
    <td>0</td>
  </tr>
</table>

## Constraints

The saturation behavior of this API is determined by the global saturation mode. In the SIMT programming scenario, setting the CTRL register is not supported, so this API runs in non-saturation mode. To set the saturation mode, configure it in the SIMD and SIMT hybrid programming scenario. For details, see [Saturation Mode Setting](../../common_constraints.md#saturation-mode-setting).

## Examples

- SIMT programming scenario:

    ```cpp
    #include "simt_api/asc_fp16.h"

    __global__ __launch_bounds__(1024) void kernel_fma(half* dst, half* x, half* y, half* z, uint32_t total_length){
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        if (idx >= total_length) {
            return;
        }
        dst[idx] = __hfma(x[idx], y[idx], z[idx]);
    }
    ```

- SIMD and SIMT mixed programming scenario:

    ```cpp
    #include "simt_api/asc_fp16.h"

    __simt_vf__ __launch_bounds__(1024) inline void kernel_fma(__gm__ half* dst, __gm__ half* x, __gm__ half* y, __gm__ half* z, uint32_t total_length){
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        if (idx >= total_length) {
            return;
        }
        dst[idx] = __hfma(x[idx], y[idx], z[idx]);
    }
    ```

The input and output examples are as follows:

```text
x: -1.25, 0.5, 2.5, -3.75
y: -0.5, 0.5, 1.25, 2.0
z: 1.0, -1.0, 0.5, 2.5
result: 1.625, -0.75, 3.625, -5
```
