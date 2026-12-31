# \_\_funnelshift\_rc

<!-- md-trans-meta sourceCommit=09883cdf32b744188ec809e530700f26e5f38855 translatedAt=2026-12-09T03:48:24.355Z pushedAt=2026-12-28T11:35:01.166Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMT-API/math_functions/integer_math_functions/__funnelshift_rc_res.md#id1 -->

## Description

The header file path is `"simt_api/math_functions.h"`.

Concatenates the input data hi:lo into a 64-bit source value, where lo holds the lower 32 bits and hi holds the upper 32 bits; shifts the value right by min(shift, 32) bits and returns the least significant 32 bits of the result after shift.

## Prototype

```cpp
inline unsigned int __funnelshift_rc(unsigned int lo, unsigned int hi, unsigned int shift)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| lo | Input | Lower 32 bits after concatenation |
| hi | Input | Upper 32 bits after concatenation |
| shift | Input | Number of bits to shift |

## Return Value

Returns the least significant 32 bits after concatenation and shift.

## Constraints

None

## Examples

- SIMT programming scenario:

    ```cpp
    #include "simt_api/math_functions.h"

    __global__ __launch_bounds__(1024) void kernel___funnelshift_rc(
        unsigned int* dst, const unsigned int* lo, const unsigned int* hi, const unsigned int* shift)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        dst[idx] = __funnelshift_rc(lo[idx], hi[idx], shift[idx]);
    }
    ```

- SIMD and SIMT hybrid programming scenario:

    ```cpp
    #include "simt_api/math_functions.h"

    __simt_vf__ __launch_bounds__(1024) inline void kernel___funnelshift_rc(
        __gm__ unsigned int* dst, __gm__ const unsigned int* lo, __gm__ const unsigned int* hi,
        __gm__ const unsigned int* shift)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        dst[idx] = __funnelshift_rc(lo[idx], hi[idx], shift[idx]);
    }
    ```

The input and output example is as follows:

```text
lo: 0b00010010 00110100 01010110 01111000
hi: 0b10001001 10101011 11001101 11101111
shift: 8
result: 0b11101111 00010010 00110100 01010110
```
