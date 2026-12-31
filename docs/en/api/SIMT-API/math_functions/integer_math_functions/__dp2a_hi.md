# \_\_dp2a\_hi

<!-- md-trans-meta sourceCommit=3863cdbe3f38e8d5b27ccdc21af38b67d8958f7f translatedAt=2026-12-09T03:43:38.431Z pushedAt=2026-12-28T11:35:01.162Z nl=2 -->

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMT-API/math_functions/integer_math_functions/__dp2a_hi_res.md#id1 -->

## Description

The header file path is `"simt_api/math_functions.h"`.

Splits the input data `src_a` into two 16-bit components, splits the upper 16 bits of the input data `src_b` into two 8-bit components, and then multiplies the corresponding components and accumulates the results onto the 32-bit input data `c`.

## Prototype

```cpp
inline int __dp2a_hi(int src_a, int src_b, int c)
```

```cpp
inline unsigned int __dp2a_hi(unsigned int src_a, unsigned int src_b, unsigned int c)
```

```cpp
inline int __dp2a_hi(short2 src_a, char4 src_b, int c)
```

```cpp
inline unsigned int __dp2a_hi(ushort2 src_a, uchar4 src_b, unsigned int c)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| src_a | Input | Source operand |
| src_b | Input | Source operand |
| c | Input | 32-bit accumulation initial value |

## Return Value

```text
src_a:  31          16 15           0
        +------------+------------+
        |     a1     |     a0     |
        +------------+------------+

src_b:  31      24 23      16 15    0
        +--------+---------+-------+
        |   b1   |   b0    | Not involved |
        +--------+---------+-------+
```

Returns the 32-bit dot product result of `c + a0 * b0 + a1 * b1`.

## Constraints

None

## Examples

- SIMT Programming Scenario:

    ```cpp
    #include "simt_api/math_functions.h"

    __global__ __launch_bounds__(1024) void kernel_dp2a_hi_int(
        int* dst, int* src_a, int* src_b, int* c)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        dst[idx] = __dp2a_hi(src_a[idx], src_b[idx], c[idx]);
    }
    ```

- SIMD and SIMT Hybrid Programming Scenario:

    ```cpp
    #include "simt_api/math_functions.h"

    __simt_vf__ __launch_bounds__(1024) inline void kernel_dp2a_hi_int(
        __gm__ int* dst, __gm__ int* src_a, __gm__ int* src_b, __gm__ int* c)
    {
        int idx = threadIdx.x + blockIdx.x * blockDim.x;
        dst[idx] = __dp2a_hi(src_a[idx], src_b[idx], c[idx]);
    }
    ```

The input and output examples are as follows:

```text
src_a: 0x00020001
src_b: 0x03020100
c: 0
result: 8
```
