# asc_set_l0c_copy_params

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T14:55:04.197Z pushedAt=2026-12-29T08:12:46.107Z nl=2 -->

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

When DataCopy moves data from the L0C Buffer to Global Memory or the L1 Buffer and performs on-the-fly format conversion (from NZ format to ND format), this API is called to set the configuration related to the format conversion.

<!-- npu="A3,910b" id8 -->
This API is used for [asc_copy_l0c2gm](../cube_compute_store/asc_copy_l0c2gm_arch_2201.md) and [asc_copy_l0c2l1](../cube_compute_store/asc_copy_l0c2l1_arch_2201.md) on Atlas A3 products and Atlas A2 products. For the illustration of the cube quantity and stride, see [NZ2ND](../cube_store_key_features/NZ2ND.md).
<!-- end id8 -->
<!-- npu="950" id9 -->
Ascend 950PR&950DT products use [asc_set_l0c_copy_nz_para](asc_set_l0c_copy_nz_para.md), and the parameter units are subject to the description of that API.
<!-- end id9 -->

## Prototype

```cpp
__aicore__ inline void asc_set_l0c_copy_params(uint16_t nd_num, uint16_t src_nd_stride, uint16_t dst_nd_stride)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --------- | ----- | ---------------- |
| nd_num | Input | Quantity of ND cubes. Value range: nd_num∈[1, 65535]. |
| src_nd_stride | Input | Source stride in units of fractal size, which is the offset between the start addresses of adjacent source NZ cubes.<br> src_nd_stride∈[1, 512], unit: fractal_size 1024B. |
| dst_nd_stride | Input | Offset between the start addresses of adjacent destination ND cubes, in units of elements. <br> dst_nd_stride∈[1, 65535]. |

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

None

## Examples

```cpp
uint16_t nd_num = 2;
uint16_t src_nd_stride = 2;
uint16_t dst_nd_stride = 1;
asc_set_l0c_copy_params(nd_num, src_nd_stride, dst_nd_stride);
```
