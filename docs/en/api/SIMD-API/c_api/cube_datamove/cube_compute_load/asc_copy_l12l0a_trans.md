# asc_copy_l12l0a_trans

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:17:44.256Z pushedAt=2026-12-28T11:33:30.563Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Not supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Supported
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

The header file path is `"c_api/cube_datamove/cube_datamove.h"`.

This API loads 2D data with transposition from the L1 Buffer to the L0A Buffer.

The following examples explain the API functions and key parameters. In the figures below, an N shape or a Z shape represents a fractal.

- For the uint8_t/int8_t data type, each iteration processes 32 × 32 × 1B data and can process 2 fractals (a fractal is 512B). In each iteration, 2 consecutive 16 × 32 fractals in the source operand are merged into one 32 × 32 cube, transposed based on the cube, and then split into 2 16 × 32 fractals after transposition. Different arrangements are possible based on parameters such as the fractal interval of the destination operand.

The following figure shows an example:

- A total of 3072B of data is processed. Each iteration processes 32 × 32 × 1B data, so 3 iterations can complete the operation, and repeat_time = 3.
- src_stride = 1, which indicates that between adjacent iterations, the interval between the start address of the cube before the source operand and the start address of the cube after it is 1 (unit: 32 × 32 × 1B). The unit here is actually the size of the concatenated cube.
- dst_gap = 1, which indicates that between adjacent iterations, the interval from the end address of the first fractal of the previous iteration of the destination operand to the start address of the first fractal of the next iteration is 1 (unit: 512B).
- dst_frac_gap = 0, which indicates that within each iteration, the interval between the end address of the previous fractal and the start address of the next fractal of the destination operand is 0 (unit: 512B).

![](../../../../figures/asc_copy_l12l0_trans_b8_example1.png)

The following figure shows an example:

- The explanations of repeat_time and src_stride are the same as in the example above.
- dst_gap = 0, which indicates that between adjacent iterations, there is no interval between the end address of the first fractal of the previous iteration of the destination operand and the start address of the first fractal of the next iteration.
- dst_frac_gap = 2, which indicates that within each iteration, the interval between the end address of the previous fractal and the start address of the next fractal of the destination operand is 2 (unit: 512B).

![](../../../../figures/asc_copy_l12l0_trans_b8_example2.png)

- For the half/bfloat16_t data type, each iteration processes 16 × 16 × 2B data and can process 1 fractal (a fractal is 512B). In each iteration, one 16 × 16 fractal in the source operand is transposed.
  - Because each iteration processes 16 × 16 × 2B data, 3 iterations can complete the operation, and repeat_time = 3.
  - src_stride = 1, which indicates that between adjacent iterations, the interval between the start address of the cube before the source operand and the start address of the cube after it is 1 (unit: 16 × 16 × 2B).
  - dst_gap = 0, which indicates that between adjacent iterations, there is no interval between the end address of the first fractal of the previous iteration of the destination operand and the start address of the first fractal of the next iteration.
  - In this scenario, because the fractal is the cube itself and each iteration processes one fractal, there is no interval between fractals within the iteration, so this parameter setting is invalid.

![](../../../../figures/asc_copy_l12l0_trans_b16_example.png)

- For the float/int32_t/uint32_t data type, each iteration processes 16 × 16 × 4B data and can process 2 fractals (a fractal is 512B). In each iteration, 2 consecutive 16 × 8 fractals in the source operand are merged into one 16 × 16 cube, transposed based on the cube, and then split into 2 16 × 8 fractals after transposition. Different arrangements are possible based on parameters such as the fractal interval of the destination operand.
The following figure shows an example:
  - Because each iteration processes 16 × 16 × 4B data, 3 iterations can complete the operation, and repeat_time = 3.
  - src_stride = 1, which indicates that between adjacent iterations, the interval between the start address of the cube before the source operand and the start address of the cube after it is 1 (unit: 16 × 16 × 4B). The unit here is actually the size of the concatenated cube.
  - dst_gap = 1, which indicates that between adjacent iterations, the interval from the end address of the first fractal of the previous iteration of the destination operand to the start address of the first fractal of the next iteration is 1 (unit: 512B).
  - dst_frac_gap = 0, which indicates that within each iteration, the interval between the end address of the previous fractal and the start address of the next fractal of the destination operand is 0 (unit: 512B).

![](../../../../figures/asc_copy_l12l0_trans_b32_example1.png)

The following figure shows an example:

- The explanations of repeat_time and src_stride are the same as in the example above.
- dst_gap = 0, which indicates that between adjacent iterations, there is no interval between the end address of the first fractal of the previous iteration of the destination operand and the start address of the first fractal of the next iteration.
- dst_frac_gap = 2, which indicates that within each iteration, the interval between the end address of the previous fractal and the start address of the next fractal of the destination operand is 2 (unit: 512B).

![](../../../../figures/asc_copy_l12l0_trans_b32_example2.png)

For the data arrangement before the move, see [Key Fractal Format Details](../../cube_compute/cube_compute_fractal_intro/key_fractal_format_details.md). For address alignment and move granularity requirements, see [Cube Compute Input Move Constraints](cube_compute_input_move_constraint.md), and use them together with the parameters and constraint descriptions of this API.

## Prototype

- High-dimensional split move

    ```cpp
    __aicore__ inline void asc_copy_l12l0a_trans(__ca__ uint8_t* dst, __cbuf__ uint8_t* src, uint16_t index_id, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap, bool enable_addr_decrement, uint16_t dst_frac_gap)
    __aicore__ inline void asc_copy_l12l0a_trans(__ca__ int8_t* dst, __cbuf__ int8_t* src, uint16_t index_id, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap, bool enable_addr_decrement, uint16_t dst_frac_gap)
    __aicore__ inline void asc_copy_l12l0a_trans(__ca__ half* dst, __cbuf__ half* src, uint16_t index_id, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap, bool enable_addr_decrement, uint16_t dst_frac_gap)
    __aicore__ inline void asc_copy_l12l0a_trans(__ca__ bfloat16_t* dst, __cbuf__ bfloat16_t* src, uint16_t index_id, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap, bool enable_addr_decrement, uint16_t dst_frac_gap)
    __aicore__ inline void asc_copy_l12l0a_trans(__ca__ uint32_t* dst, __cbuf__ uint32_t* src, uint16_t index_id, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap, bool enable_addr_decrement, uint16_t dst_frac_gap)
    __aicore__ inline void asc_copy_l12l0a_trans(__ca__ int32_t* dst, __cbuf__ int32_t* src, uint16_t index_id, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap, bool enable_addr_decrement, uint16_t dst_frac_gap)
    __aicore__ inline void asc_copy_l12l0a_trans(__ca__ float* dst, __cbuf__ float* src, uint16_t index_id, uint8_t repeat, uint16_t src_stride, uint16_t dst_gap, bool enable_addr_decrement, uint16_t dst_frac_gap)
    ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --------- | ----- | ---------------- |
| dst       | Output    | Destination operand.            |
| src | Input    | Source operand.            |
| index_id |Input |ID of the cube. The move start position is the index of the cube in the source operand (0 indicates the first cube in the source operand). Value range: index_id∈[0, 65535].|
| repeat |Input |Number of iteration repetitions. repeat∈[0, 255].<br> For the uint8_t/int8_t data type, each iteration processes 32 × 32 × 1B data.<br> For the half/bfloat16_t data type, each iteration processes 16 × 16 × 2B data.<br> For the float/int32_t/uint32_t data type, each iteration processes 16 × 16 × 4B data.|
| src_stride | Input|Indicates the interval between the start address of the cube before the source operand and the start address of the cube after it between adjacent iterations, unit: (1024B). Value range: src_stride∈[0, 65535].<br> For the uint8_t/int8_t data type, the unit is 32 × 32 × 1B. <br> For the half/bfloat16_t data type, the unit is 16 × 16 × 2B.<br> For the float/int32_t/uint32_t data type, the unit is 16 × 16 × 4B. <br> For the int4b_t data type, each iteration processes 16 × 64 × 0.5B data.|
| dst_gap | Input|Indicates the interval between the end address of the first fractal of the previous iteration of the destination operand and the start address of the first fractal of the next iteration between adjacent iterations. Value range: dst_gap∈[0, 65535]. |
| enable_addr_decrement | Input| Controls the address update mode.<br>false: Increment. In each iteration, src_stride is added to the previous address.<br>true: Decrement. In each iteration, src_stride is subtracted from the previous address. |
| dst_frac_gap | Input  | Interval between the end address of the previous fractal and the start address of the next fractal of the destination operand within each iteration, in units of 512B. This parameter is valid only when the data type is float/int32_t/uint32_t/uint8_t/int8_t.|

## Return Value

None

## Pipeline Type

PIPE_MTE1

## Constraints

- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../../general_description_and_constraints.md#storage-unit-description).
- repeat=0 indicates that no move operation is performed.
- You must ensure that the fractals of the destination operand do not overlap after transposition.

## Examples

```cpp
// Set the source operand and destination operand. total_length indicates the data length involved in the computation.
constexpr uint64_t total_length = 512;
__cbuf__ int32_t src[total_length];
__ca__ int32_t dst[total_length];

// Set the configuration for the move process.
uint8_t n = 64;
uint8_t nBlockSize = 32;
uint8_t repeat = n / nBlockSize;
uint16_t index_id = 0;
uint16_t src_stride = 1;
uint16_t dst_gap = 1;
bool enable_addr_decrement = false;
uint16_t dst_frac_gap = 0;

// Move process.
asc_copy_l12l0a_trans(dst, src, index_id, repeat, src_stride, dst_gap, enable_addr_decrement, dst_frac_gap);
```
