# \_\_fmaf\_ieee\_rn

<!-- md-trans-meta sourceCommit=8704bf33599696bdb27ca34120f85d1eb6530f0d translatedAt=2026-12-09T03:06:41.101Z pushedAt=2026-12-28T11:35:01.096Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMT-API/math_functions/float_math_functions/__fmaf_ieee_rn_res.md#id1 -->

## Description

The header file path is `"simt_api/math_functions.h"`.

Following the CAST_RINT mode, computes the result of multiplying x by y and adding z for the input data x, y, and z.

![](../../../figures/formulaimage_0000002531284496.png)

## Prototype

```cpp
inline float __fmaf_ieee_rn(float x, float y, float z)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| x | Input | Source operand |
| y | Input | Source operand |
| z | Input | Source operand |

## Return Value

Returns the single-precision multiply-add result of x * y + z.

- If x is ±inf and y is ±0, returns nan.
- If x is ±0 and y is ±inf, returns nan.
- If x*y is inf and z is -inf, returns nan.
- If x*y is -inf and z is inf, returns nan.
- If x*y+z exceeds the maximum value of the float range, returns inf.
- If x*y+z is less than the minimum value of the float range, returns -inf.
- If any of x, y, or z is nan, returns nan.

## Constraints

None

## Examples

- SIMT programming scenario:

    ```cpp
    #include "simt_api/math_functions.h"

    __global__ __launch_bounds__(256) void kernel_fmaf_ieee_rn(
        float* result, const float* x, const float* y, const float* z)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        result[idx] = __fmaf_ieee_rn(x[idx], y[idx], z[idx]);
    }
    ```

- SIMD and SIMT hybrid programming scenario:

    ```cpp
    #include "simt_api/math_functions.h"

    __simt_vf__ __launch_bounds__(256) inline void kernel_fmaf_ieee_rn(
        __gm__ float* result, __gm__ const float* x, __gm__ const float* y,
        __gm__ const float* z)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        result[idx] = __fmaf_ieee_rn(x[idx], y[idx], z[idx]);
    }
    ```

The input and output examples are as follows:

```text
x: 0.25, 0.75, -3.0
y: 1.5, 2.5, 4.0
z: -0.5, 0.5, 7.0
result: -0.125, 2.375, -5.0
```
