# asc_copy_l12l0b_sparse

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:18:02.753Z pushedAt=2026-12-28T11:33:30.564Z nl=2 -->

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

Moves a dense weight cube of 512B stored in the L1 Buffer to the L0B Buffer, and simultaneously reads an index cube of 128B to sparsify the dense cube.

The index cube is laid out in reverse order within an int8_t address. For example, for the index cube 1 2 0 1 0 2 1 0, the layout in the address is 1 0 2 1 0 1 2 0, where 1 0 2 1 (corresponding to the first four digits 1 2 0 1 of the index cube) is combined into one int8_t data, and 0 1 2 0 (corresponding to the last four digits 0 2 1 0 of the index cube) is combined into another int8_t data.

For the data layout before the move, see [Key Fractal Format Details](../../cube_compute/cube_compute_fractal_intro/key_fractal_format_details.md). For address alignment and move granularity requirements, see [Cube Compute Input Move Constraints](cube_compute_input_move_constraint.md), and use them together with the parameter and constraint descriptions of this API.

For how the compressed weight and the index cube work together, see [Auxiliary Cube Fractal Format Details](../../cube_compute/cube_compute_fractal_intro/aux_cube_fractal_format_details.md). For the subsequent sparse cube multiply-accumulate, see [asc_mmad_sparse](../../cube_compute/mmad_compute/asc_mmad_sparse.md).

## Prototype

- High-dimensional split move

  ```cpp
  __aicore__ inline void asc_copy_l12l0b_sparse(__cb__ int8_t* dst, __cbuf__ int8_t* src, __cbuf__ int8_t* index, uint16_t start_index, uint8_t repeat)
  ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :--- | :--- | :--- |
| dst | Output | Start address of the destination operand in the L0B Buffer. |
| src | Input | Start address of the source operand in the L1 Buffer. |
| index | Input | Start address of the index cube in the L1 Buffer. |
| start_index | Input | Fractal cube ID, indicating the move start position as the ordinal number of the fractal in the source operand (0 indicates the first fractal cube in the source operand). Value range: [0, 65535]. Unit: 512B. |
| repeat | Input | Number of iterations, where each iteration processes 512B of data. Value range: [1, 255]. |

## Return Value

None

## Pipeline Type

PIPE_MTE1

## Constraints

- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../../general_description_and_constraints.md#storage-unit-description).
- For operand address overlap constraints, see [General Address Overlap Constraints](../../general_description_and_constraints.md#general-address-overlap-constraints).
- When repeat is 0, no operation is performed.
- start_index cannot be less than 0.
- Transposition is not supported.

## Examples

```cpp
__cb__ int8_t dst[256];
__cbuf__ int8_t src[256];
__cbuf__ int8_t index[64];
uint16_t start_index = 1;
uint8_t repeat = 8;
asc_copy_l12l0b_sparse(dst, src, index, start_index, repeat);
```
