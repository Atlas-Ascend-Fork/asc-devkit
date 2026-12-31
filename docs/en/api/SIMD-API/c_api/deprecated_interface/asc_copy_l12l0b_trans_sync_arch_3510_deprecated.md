# asc_copy_l12l0b_trans_sync (NPU Architecture Version 3510, Deprecated)

<!-- md-trans-meta sourceCommit=9dad46279782cde44aabe54574f93f905bb8b646 translatedAt=2026-12-28T15:08:30.096Z pushedAt=2026-12-29T08:12:46.136Z nl=2 -->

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
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->

## Description

The header file path is `"c_api/composite/cube_datamove_composite.h"`.

**The `asc_copy_l12l0b_trans_sync` API is deprecated. Use the [corresponding non-synchronous API](../cube_datamove/cube_compute_load/asc_copy_l12l0b_trans_arch_3510.md) and the synchronous API [asc_sync](../sync/intra_core_sync/asc_sync.md) instead.**

This API loads 2D-format data from the L1 Buffer to the L0B Buffer with transpose.

The following examples explain the API functions and key parameters. In the figures below, an N-shape or a Z-shape represents a fractal.

- For the uint8_t/int8_t data type, each iteration processes 32 × 32 × 1B data and can process 2 fractals (a fractal is 512B). In each iteration, 2 consecutive 16 × 32 fractals in the source operand are merged into a 32 × 32 cube, transposed based on the cube, and then split after transpose into 2 16 × 32 fractals, which can have different arrangements based on parameters such as the fractal interval of the destination operand.

As shown in the figure example below:

- A total of 3072B of data is processed. Each iteration processes 32 × 32 × 1B data, so 3 iterations can complete the operation, with repeat_time = 3.
- src_stride = 1 indicates that between adjacent iterations, the interval between the start address of the previous cube and the start address of the next cube in the source operand is 1 (unit: 32 × 32 × 1B). The unit here is actually the size of the concatenated cube.
- dst_gap = 1 indicates that between adjacent iterations, the interval between the end address of the first fractal of the previous iteration and the start address of the first fractal of the next iteration in the destination operand is 1 (unit: 512B).
- dst_frac_gap = 0 indicates that in each iteration, the interval between the end address of the previous fractal and the start address of the next fractal in the destination operand is 0 (unit: 512B).
![](../../../figures/asc_copy_l12l0_trans_b8_example1.png)

As shown in the figure example below:

- The explanation of repeat_time and src_stride is the same as in the example in the figure above.
- dst_gap = 0 indicates that between adjacent iterations, there is no interval between the end address of the first fractal of the previous iteration and the start address of the first fractal of the next iteration in the destination operand.
- dst_frac_gap = 2 indicates that in each iteration, the interval between the end address of the previous fractal and the start address of the next fractal in the destination operand is 2 (unit: 512B).
![](../../../figures/asc_copy_l12l0_trans_b8_example2.png)

- For the half/bfloat16_t data type, each iteration processes 16 × 16 × 2B data and can process 1 fractal (a fractal is 512B). In each iteration, 1 16 × 16 fractal in the source operand is transposed.
  - Because each iteration processes 16 × 16 × 2B data, 3 iterations can complete the operation, with repeat_time = 3.
  - src_stride = 1 indicates that between adjacent iterations, the interval between the start address of the previous cube and the start address of the next cube in the source operand is 1 (unit: 16 × 16 × 2B).
  - dst_gap = 0 indicates that between adjacent iterations, there is no interval between the end address of the first fractal of the previous iteration and the start address of the first fractal of the next iteration in the destination operand.
  - In this scenario, because the fractal is the cube itself and each iteration processes one fractal, there is no interval between fractals in the iteration, so this parameter is ineffective.
![](../../../figures/asc_copy_l12l0_trans_b16_example.png)

- For the float/int32_t/uint32_t data type, each iteration processes 16 × 16 × 4B data and can process 2 fractals (a fractal is 512B). In each iteration, 2 consecutive 16 × 8 fractals in the source operand are merged into a 16 × 16 cube, transposed based on the cube, and then split after transpose into 2 16 × 8 fractals, which can have different arrangements based on parameters such as the fractal interval of the destination operand.
As shown in the figure example below:
  - Because each iteration processes 16 × 16 × 4B data, 3 iterations can complete the operation, with repeat_time = 3.
  - src_stride = 1 indicates that between adjacent iterations, the interval between the start address of the previous cube and the start address of the next cube in the source operand is 1 (unit: 16 × 16 × 4B). The unit here is actually the size of the concatenated cube.
  - dst_gap = 1 indicates that between adjacent iterations, the interval between the end address of the first fractal of the previous iteration and the start address of the first fractal of the next iteration in the destination operand is 1 (unit: 512B).
  - dst_frac_gap = 0 indicates that in each iteration, the interval between the end address of the previous fractal and the start address of the next fractal in the destination operand is 0 (unit: 512B).
![](../../../figures/asc_copy_l12l0_trans_b32_example1.png)

As shown in the figure example below:

- The explanation of repeat_time and src_stride is the same as in the example in the figure above.
- dst_gap = 0 indicates that between adjacent iterations, there is no interval between the end address of the first fractal of the previous iteration and the start address of the first fractal of the next iteration in the destination operand.
- dst_frac_gap = 2 indicates that in each iteration, the interval between the end address of the previous fractal and the start address of the next fractal in the destination operand is 2 (unit: 512B).
![](../../../figures/asc_copy_l12l0_trans_b32_example2.png)

- For the int4b\_t data type, each iteration processes 64\*64\*0.5B data and can process 4 fractals (a fractal is 512B). In each iteration, 4 consecutive 16\*64 fractals in the source operand are merged into a 64\*64 cube, transposed based on the cube, and then split after transpose into 4 16\*64 fractals, which can have different arrangements based on parameters such as the fractal interval of the destination operand.

    The int4b\_t data type requires two numbers to be combined into a int8\_t or uint8\_t number. The combination rules are as follows:

    ![](../../../figures/int4b_example.png)

  As shown in the figure below:
  - A total of 6144B of data needs to be processed. Each iteration processes 64\*64\*0.5B data, so 3 iterations can complete the operation, with repeat_time = 3.
  - src_stride = 1 indicates that between adjacent iterations, the interval between the start address of the previous cube and the start address of the next cube in the source operand is 1 (unit: 64\*64\*0.5B). The unit here is actually the size of the concatenated cube.
  - dst_gap = 1 indicates that between adjacent iterations, the interval between the end address of the first fractal of the previous iteration and the start address of the first fractal of the next iteration in the destination operand is 1 (unit: 512B).
  - dst_frac_gap = 0 indicates that in each iteration, the interval between the end address of the previous fractal and the start address of the next fractal in the destination operand is 0 (unit: 512B).

  ![](../../../figures/asc_copy_l12l0_trans_b4_example1.png)

  As shown in the figure example below:

  - The explanation of repeat_time and src_stride is the same as in the example in the figure above.
  - dst_gap = 0 indicates that between adjacent iterations, there is no interval between the end address of the first fractal of the previous iteration and the start address of the first fractal of the next iteration in the destination operand.
  - dst_frac_gap = 2 indicates that in each iteration, the interval between the end address of the previous fractal and the start address of the next fractal in the destination operand is 2 (unit: 512B).

  ![](../../../figures/asc_copy_l12l0_trans_b4_example2.png)

## Prototype

```c
// Placeholder form
__aicore__ inline void asc_copy_l12l0b_trans_sync(__cb__ <dtype>* dst,
                                                  __cbuf__ <dtype>* src,
                                                  uint16_t index_id,
                                                  uint8_t repeat,
                                                  uint16_t src_stride,
                                                  uint16_t dst_gap,
                                                  uint16_t dst_frac_gap,
                                                  uint16_t src_frac_gap)
```

### dtype Supported Data Types

The value of `dtype` is: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`.

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|:-----------------| :--- |:-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| dst | Output | Destination L0B Buffer address. |
| src | Input | Source L1 Buffer address. |
| index_id | Input | Cube ID, indicating the fractal index in the source operand from which the move starts. Value range: [0, 65535]. |
|repeat | Input | Number of iterations.<br> For a 4-bit data type, each iteration processes 4 fractals, each fractal being 16\*64\*0.5B data;<br> For an 8-bit data type, each iteration processes 2 fractals, each fractal being 16\*32\*1B data;<br>For a 16-bit data type, each iteration processes 1 fractal, each fractal being 16\*16\*2B data; for a 32-bit data type, each iteration processes 2 fractals, each fractal being 16\*8\*4B data. Value range: [1, 255]. |
| src_stride | Input | Interval between the start address of the previous fractal and the start address of the next fractal in the source operand between adjacent iterations. The unit is a single fractal of 512B. Value range: [0, 65535]. |
| dst_gap | Input | Interval between the end address of the previous fractal and the start address of the next fractal in the destination operand between adjacent iterations. The unit is a single fractal of 512B. Value range: [0, 65535]. |
| dst_frac_gap | Input | Interval between adjacent fractals in the transpose result written to the L0B Buffer within the same iteration, in units of 512 bytes. Value range: [0, 65535]. Valid only when the data bit width is 4, 8, or 32. |
| src_frac_gap | Input | Interval between adjacent fractals in the source data read from the L1 Buffer within the same iteration, in units of 512 bytes. Value range: [0, 65535]. Valid only when the data bit width is 4, 8, or 32. |

## Return Value

None

## Pipeline Type

PIPE_MTE1

## Constraints

- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../general_description_and_constraints.md#storage-unit-description).
- repeat=0 indicates that no move operation is performed.
- You must ensure that the fractals after transpose of the destination operand do not overlap.
- For operand address overlap constraints, see [General Address Overlap Constraints](../general_description_and_constraints.md#general-address-overlap-constraints).

## Examples

```cpp
// Set the source operand and destination operand. total_length indicates the length of the data involved in the computation.
constexpr uint64_t total_length = 512;
__cbuf__ int32_t src[total_length];
__cb__ int32_t dst[total_length];

// Set the configuration for the move process.
uint8_t n = 64;
uint8_t nBlockSize = 32;
uint8_t repeat = n / nBlockSize;
uint16_t index_id = 0;
uint16_t src_stride = 1;
uint16_t dst_gap = 1;
uint16_t dst_frac_gap = 15;
uint16_t src_frac_gap = 8;

asc_copy_l12l0b_trans_sync(dst, src, index_id, repeat, src_stride, dst_gap, dst_frac_gap, src_frac_gap);
```
