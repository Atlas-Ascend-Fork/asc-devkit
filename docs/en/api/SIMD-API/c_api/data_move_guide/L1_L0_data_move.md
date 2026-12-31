# L1 and L0 Data Movement

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:45:14.278Z pushedAt=2026-12-28T11:33:30.613Z nl=2 -->

L1 to L0A/L0B is used to load the left and right cubes for Cube cube computation, performed by PIPE_MTE1. The cube computation result resides in L0C and can be moved to L1 by PIPE_FIX. The paths of NPU architecture version 3510 are directional and do not provide general-purpose copy from L0A/L0B to L1 or from L1 to L0C.

## Overview

| Direction | Movement Mode | API |
| --- | --- | --- |
| L1 to L0A | 2D fractal movement | [asc_copy_l12l0a](../cube_datamove/cube_compute_load/asc_copy_l12l0a_2d_arch_3510.md) |
| L1 to L0A | 2D fractal movement with transpose | [asc_copy_l12l0a_transpose](../cube_datamove/cube_compute_load/asc_copy_l12l0a_2d_arch_3510.md) |
| L1 to L0A | 3D img2col movement | [asc_copy_l12l0a](../cube_datamove/cube_compute_load/asc_copy_l12l0a_3d_arch_3510.md) |
| L1 to L0A_MX | MX left cube quantize coefficient movement | [asc_copy_l12l0a_mx](../cube_datamove/cube_compute_load/asc_copy_l12l0a_mx.md) |
| L1 to L0B | 2D fractal movement | [asc_copy_l12l0b](../cube_datamove/cube_compute_load/asc_copy_l12l0b_2d_arch_3510.md) |
| L1 to L0B | 2D fractal movement with transpose | [asc_copy_l12l0b_transpose](../cube_datamove/cube_compute_load/asc_copy_l12l0b_2d_arch_3510.md) |
| L1 to L0B | 3D img2col movement | [asc_copy_l12l0b](../cube_datamove/cube_compute_load/asc_copy_l12l0b_3d_arch_3510.md) |
| L1 to L0B | 2D fractal transpose by Repeat and fractal interval | [asc_copy_l12l0b_trans](../cube_datamove/cube_compute_load/asc_copy_l12l0b_trans_arch_3510.md) |
| L1 to L0B_MX | MX right cube quantize coefficient movement | [asc_copy_l12l0b_mx](../cube_datamove/cube_compute_load/asc_copy_l12l0b_mx.md) |
| L0C to L1 | Move out the cube result, combinable with quantize, activation, and format conversion | [asc_copy_l0c2l1](../cube_datamove/cube_compute_store/asc_copy_l0c2l1_arch_3510.md) |

## L1 to L0A 2D Fractal Cube Movement

[asc_copy_l12l0a](../cube_datamove/cube_compute_load/asc_copy_l12l0a_2d_arch_3510.md) loads the 2D cube in L1 to L0A according to the source cube row and column start positions, the number of movement fractals, and the source/destination fractal strides. `asc_copy_l12l0a_transpose` uses the same parameter form and performs transpose on the fractal cube during movement.

```c
__aicore__ inline void asc_copy_l12l0a(__ca__ <dtype>* dst,
                                       __cbuf__ <dtype>* src,
                                       uint16_t m_start_position,
                                       uint16_t k_start_position,
                                       uint8_t m_step,
                                       uint8_t k_step,
                                       int16_t src_stride,
                                       uint16_t dst_stride)
```

- `src` requires 32-byte alignment, and `dst` requires 512-byte alignment.
- `m_start_position` and `m_step` use 16 elements as unit; `k_start_position` uses 32 bytes as unit.
- `src_stride` and `dst_stride` both use 512-byte fractal as unit.
- The L0A fractal shapes of different data bit widths differ: b4 is 16×64, b8 is 16×32, b16 is 16×16, and b32 is 16×8; each fractal occupies 512 bytes.
- When `m_step` or `k_step` is 0, no movement is performed. The transpose mode must also satisfy the stride multiple constraints corresponding to different data bit widths.

## L1 to L0B 2D Fractal Cube Movement

[asc_copy_l12l0b](../cube_datamove/cube_compute_load/asc_copy_l12l0b_2d_arch_3510.md) and `asc_copy_l12l0b_transpose` have the same parameter semantics as the L0A 2D movement, but the destination is L0B. The L0B fractal shapes of different data bit widths are: 64×16 for b4, 32×16 for b8, 16×16 for b16, and 8×16 for b32.

The minimum granularity of 2D movement is one complete 512-byte fractal. When the cube boundary is less than one fractal, a complete fractal must be prepared in L1 and invalid elements must be padded according to the cube computation requirements. The L0B destination range must not exceed 64 KB.

## L1 to L0A 3D img2col Movement

The L0A 3D mode performs Image to Column expansion on the NC1HWC0 Feature Map in L1, and selects fractals to write to L0A according to the destination cube start point and range. The main parameters include:

- `k_extension`, `m_extension`: transfer length in the width and height directions of the destination cube.
- `k_start_pt`, `m_start_pt`: start point in the width and height directions of the destination cube.
- `stride_w`, `stride_h`: convolution kernel sliding stride.
- `filter_w`, `filter_h` and dilation coefficient: describe the convolution window.
- `channel_size`: channel count of the source Feature Map.

The following configuration must be completed before calling the main API:

| Configuration Content | API |
| --- | --- |
| Feature Map width, height, and surrounding padding | [asc_set_l13d_fmatrix](../cube_datamove/cube_load_aux_config/asc_set_l13d_fmatrix.md) |
| Padding value and padding mode | [asc_set_l12l0a_3d_padding](../cube_datamove/cube_load_aux_config/asc_set_l12l0a_3d_padding.md) |
| Destination stride, Repeat direction, count, and stride | [asc_set_l13d_rpt](../cube_datamove/cube_load_aux_config/asc_set_l13d_rpt.md) |

The valid range of `stride_w` and `stride_h` is [1, 63]. For the conditions under which the transfer length, convolution kernel size, or channel count makes the API a no-op, as well as the channel remainder constraints of each data bit width, refer to the API documentation.

## L1 to L0B 3D img2col Movement

The L0B 3D mode also performs img2col expansion, but the hardware automatically transposes when writing to L0B, and the `transpose` parameter in the main API does not change this behavior. Before calling, configure the register group corresponding to the right cube through the following APIs respectively:

- [asc_set_l13d_fmatrix_b](../cube_datamove/cube_load_aux_config/asc_set_l13d_fmatrix_b.md): Feature Map attributes.
- [asc_set_l12l0b_3d_padding](../cube_datamove/cube_load_aux_config/asc_set_l12l0b_3d_padding.md): Padding value and mode.
- [asc_set_l13d_rpt_b](../cube_datamove/cube_load_aux_config/asc_set_l13d_rpt_b.md): Destination stride and Repeat parameters.

The L0A and L0B 3D APIs can also be used for ordinary 2D cube load, but the address, transfer range, and configuration registers should still be calculated according to the 3D API rules.

## L1 to L0B 2D Fractal Transpose Movement

[asc_copy_l12l0b_trans](../cube_datamove/cube_compute_load/asc_copy_l12l0b_trans_arch_3510.md) processes one or more 512-byte fractals according to the `repeat` count, and controls the fractal layout between Repeats and within the same Repeat through `src_stride`, `dst_gap`, `src_frac_gap`, and `dst_frac_gap`.

```c
__aicore__ inline void asc_copy_l12l0b_trans(__cb__ <dtype>* dst,
                                             __cbuf__ <dtype>* src,
                                             uint16_t index_id,
                                             uint8_t repeat,
                                             uint16_t src_stride,
                                             uint16_t dst_gap,
                                             uint16_t dst_frac_gap,
                                             uint16_t src_frac_gap)
```

- `src` requires 32-byte alignment, and `dst` requires 512-byte alignment.
- All stride and interval parameters use 512-byte fractal as unit; the hardware effective stride of `dst_gap`, `dst_frac_gap`, and `src_frac_gap` is the passed value plus 1.
- `index_id` specifies the start fractal sequence number of the source cube; the number of fractals processed per Repeat and the square cube shape vary with the data bit width, and should be calculated for the corresponding data type according to the API documentation.
- Destination fractals must not overlap, and no movement is performed when `repeat` is 0.

## MX Quantization Coefficient Movement

MX cube computation requires loading the main cube and the corresponding quantize coefficients to L0A/L0A_MX or L0B/L0B_MX respectively. The quantize coefficient movement APIs include:

- [asc_copy_l12l0a_mx](../cube_datamove/cube_compute_load/asc_copy_l12l0a_mx.md): The quantize coefficient fractal is fixed at 16×2, corresponding to the address mapping of one 16×32 data fractal in L0A.
- [asc_copy_l12l0b_mx](../cube_datamove/cube_compute_load/asc_copy_l12l0b_mx.md): The quantize coefficient fractal is fixed at 2×16, corresponding to the address mapping of one 32×16 data fractal in L0B.

The source L1 and destination MX Buffer addresses of both APIs require 32-byte alignment, and the minimum movement granularity is one 32-byte quantize coefficient fractal. The capacity of L0A_MX and L0B_MX is 4 KB each. When `x_step` or `y_step` is 0, the API is a no-op; the destination address and stride must establish a correct mapping with the main cube fractal.

## asc_copy_l0c2l1 (L0C to L1 Inline Processing Movement)

This API moves out the `int32_t` or `float` cube result from L0C, and can combine type conversion, scalar/tensor quantize, ReLU or Leaky ReLU, Nz2ND/Nz2DN, channel split, and UnitFlag when writing to L1.

Before enabling the corresponding capability, configure the state through the following APIs:

| Function | Configuration API |
| --- | --- |
| Nz2ND/Nz2DN | [asc_set_l0c_copy_nz_para](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_nz_para.md) |
| Nz2DN channel parameters | [asc_set_l0c_copy_channel_para](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_channel_para.md) |
| Scalar quantize | [asc_set_l0c_copy_prequant](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_prequant.md) |
| Tensor quantize parameter address | [asc_set_l0c_copy_config](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_config.md) |
| ReLU/Leaky ReLU parameters | [asc_set_l0c_copy_relu_alpha](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_relu_alpha.md), [asc_set_l0c_copy_lrelu_alpha](../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_lrelu_alpha.md) |

`src` requires 64-byte alignment, and `dst` requires 32-byte alignment. The alignment of `n_size`, `m_size`, and `dst_stride` is jointly determined by the destination data bit width and the output format, and the source and destination data types must match `quant_pre_mode`.

## Synchronization and Boundary Check

- After L1 is written by PIPE_MTE2 or another pipeline, a dependency must be established before PIPE_MTE1 reads it; after L0A/L0B is written, a dependency must also be established before PIPE_M initiates cube computation.
- After PIPE_M writes L0C, synchronization is required before PIPE_FIX moves out the result, or UnitFlag can be used to establish fractal-granularity parallelism when the API constraints are satisfied.
- The L1 capacity upper limit is 512 KB, L0A/L0B is 64 KB each, and L0C is 256 KB; both 2D and 3D modes must include the complete boundary fractal in the access range.
- The Feature Map, Padding, Repeat, quantize, and format conversion states set by the configuration APIs affect subsequent movement, and should be re-verified according to the current task before reuse.
