# asc_load_image_to_cbuf

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:29:54.742Z pushedAt=2026-12-28T11:33:30.581Z nl=2 -->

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

Copies image data from Global Memory to the L1 Buffer.

For the position of image loading in the convolution computation flow, see [Matrix Computation Flow](../../cube_compute/overview.md#conv2d-forward-propagation-flow).
<!-- npu="A3,910b" id8 -->
For the subsequent 3D copy from L1 to L0, see [asc_copy_l12l0a (Atlas A3 products and Atlas A2 products)](../cube_compute_load/asc_copy_l12l0a_arch_2201.md) and [asc_copy_l12l0b (Atlas A3 products and Atlas A2 products)](../cube_compute_load/asc_copy_l12l0b_arch_2201.md).
<!-- end id8 -->

## Prototype

- Regular copy

    ```cpp
    __aicore__ inline void asc_load_image_to_cbuf(__cbuf__ int8_t* dst, uint16_t hor_size, uint16_t ver_size, uint16_t hor_start_pos, uint16_t ver_start_pos, uint16_t src_hor_size, uint8_t top_pad_size, uint8_t bot_pad_size, uint16_t left_pad_size, uint16_t right_pad_size)
    __aicore__ inline void asc_load_image_to_cbuf(__cbuf__ half* dst, uint16_t hor_size, uint16_t ver_size, uint16_t hor_start_pos, uint16_t ver_start_pos, uint16_t src_hor_size, uint8_t top_pad_size, uint8_t bot_pad_size, uint16_t left_pad_size, uint16_t right_pad_size)
    ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :----- | :------- | :------- |
| dst | Output | Start address of the destination operand (vector). |
| hor_size | Input | Horizontal width of the image loaded from the source image, in pixels. Value range: [2, 4094]. |
| ver_size | Input | Vertical height of the image loaded from the source image, in pixels. Value range: [2, 4094]. |
| hor_start_pos | Input | Horizontal start address of the loaded image on the source image, in pixels. Value range: [0, 4095]. |
| ver_start_pos | Input | Vertical start address of the loaded image on the source image, in pixels. Value range: [0, 4095]. |
| src_hor_size | Input | Source image horizontal width, in pixels. Value range: [2, 4094]. |
| top_pad_size | Input | Number of pixels padded at the top of the destination image. Value range: [0, 32]. |
| bot_pad_size | Input | Number of pixels padded at the bottom of the destination image. Value range: [0, 32]. |
| left_pad_size | Input | Number of pixels padded on the left of the destination image. Value range: [0, 32]. |
| right_pad_size | Input | Number of pixels padded on the right of the destination image. Value range: [0, 32]. |

## Return Value

None

## Pipeline Type

PIPE_MTE2

## Constraints

- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../../general_description_and_constraints.md#storage-unit-description).
- For operand address overlap constraints, see [General Address Overlap Constraints](../../general_description_and_constraints.md#general-address-overlap-constraints).

## Examples

```cpp
constexpr uint64_t total_length = 128;    // total_length indicates the total length of the data to be copied.
__cbuf__ half dst[total_length];
// The height and width of the loaded image are both 1, the start address is (0,0), the source image horizontal width is 1, and no padding is applied.
asc_load_image_to_cbuf(dst, 1, 1, 0, 0, 1, 0, 0, 0, 0);
```
