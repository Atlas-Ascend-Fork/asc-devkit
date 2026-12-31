# __asc\_bswap32

<!-- md-trans-meta sourceCommit=09883cdf32b744188ec809e530700f26e5f38855 translatedAt=2026-12-09T03:41:57.554Z pushedAt=2026-12-28T11:35:01.161Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMT-API/math_functions/integer_math_functions/__asc_bswap32_res.md#id1 -->

## Description

The header file path is: `"simt_api/device_functions.h"`.

Rearranges the four bytes of the input data x in reverse order and returns the 32-bit result with the byte order reversed.

## Prototype

```cpp
inline unsigned int __asc_bswap32(unsigned int x)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| x | Input | Source operand. |

## Return Value

Returns the unsigned int result with the byte order reversed.

## Constraints

None

## Examples

- SIMT Programming Scenario:

    ```cpp
    #include "simt_api/device_functions.h"

    __global__ __launch_bounds__(1024) void kernel___asc_bswap32(unsigned int* dst, const unsigned int* x)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        dst[idx] = __asc_bswap32(x[idx]);
    }
    ```

- SIMD and SIMT Hybrid Programming Scenario:

    ```cpp
    #include "simt_api/device_functions.h"

    __simt_vf__ __launch_bounds__(1024) inline void kernel___asc_bswap32(
        __gm__ unsigned int* dst, __gm__ const unsigned int* x)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        dst[idx] = __asc_bswap32(x[idx]);
    }
    ```

The input and output example is as follows:

```text
x: 0b00010010 00110100 01010110 01111000
result: 0b01111000 01010110 00110100 00010010
```
