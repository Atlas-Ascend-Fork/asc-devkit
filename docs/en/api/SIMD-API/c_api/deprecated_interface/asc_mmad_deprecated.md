# asc_mmad (Deprecated)

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T15:12:12.541Z pushedAt=2026-12-29T08:12:46.144Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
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

The header file paths are `"c_api/cube_compute/cube_compute.h"` and `"c_api/composite/cube_compute_composite.h"`.

**The `asc_mmad` API whose input parameter `unit_flag` is of type `uint8_t` and the `asc_mmad_sync` API are deprecated. Use the [asc_mmad](../cube_compute/mmad_compute/asc_mmad.md) API whose input parameter `unit_flag_mode` is of type `asc_unit_flag_mode` instead. For the original synchronization function, use the new API together with `asc_sync()`. For details, see [asc_sync](../sync/intra_core_sync/asc_sync.md).**

<!-- npu="A3,910b" id18 -->
For the following product models:

<!-- npu="A3" id22 -->
Atlas A3 products
<!-- end id22 -->
<!-- npu="910b" id23 -->
Atlas A2 products
<!-- end id23 -->
**The `asc_mmad` and `asc_mmad_s4` APIs with the `feat_offset` input parameter, and all `asc_mmad_sync` and `asc_mmad_s4_sync` APIs, are deprecated. For APIs with the `feat_offset` parameter, use the corresponding APIs that do not have this parameter and use `asc_unit_flag_mode` instead.**
<!-- end id18 -->

This API is the core matrix multiply-accumulate (Mmad) computation API of Ascend C for Ascend AI chips. It is designed for high-performance operator development, encapsulates the matrix multiply-accumulate computation capability of Ascend NPU hardware, and is widely used in the development of neural network layers (such as fully connected layers and convolution layers) and numerical computation operators. Its computation formula is as follows:

$$
C_{M \times N} = A_{M \times K} \times B_{K \times N} + C_{M \times N}
$$

Here, A, B, and C are the left, right, and result cubes, respectively. The C cube can be initialized to an all-zero cube, the cube in the L0C Buffer, or the Bias cube by configuring the parameters of this API. The information of each cube is described in the following table:

<!-- npu="950" id8 -->
**Table** Cube information description ([NPU architecture version 3510](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

| Cube | Storage Location | Shape (rows × columns) | Data Format | Fractal size (rows × columns) |
| --- | --- | --- | --- | --- |
| A | L0A Buffer | M×K | Nz | 16×K0 |
| B | L0B Buffer | K×N | Zn | K0×16 |
| C | L0C Buffer | M×N | Nz | 16×16 |
| Bias (used for C cube initialization) | BiasTable Buffer | 1×N, broadcast copy is used during use to replicate M rows to initialize the C cube | ND | - |

In the table, the value of K0 is `32B / sizeof(dtype)`, where `dtype` is the data type of the cube.
<!-- end id8 -->

<!-- npu="A3,910b" id19 -->
**Table** Cube information description ([NPU architecture version 2201](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

| Cube | Storage Location | Shape | Data Format | Fractal size |
| --- | --- | --- | --- | --- |
| A | L0A Buffer | M×K | Zz | 16×K0 |
| B | L0B Buffer | K×N | Zn | K0×16 |
| C | L0C Buffer | M×N | Nz | 16×16 |
| Bias (used for C cube initialization) | BiasTable Buffer | 1×N, broadcast copy is used during use to replicate M rows to initialize the C cube | ND | - |

The value of K0 is `32B / sizeof(dtype)`, where `dtype` is the data type of the cube. When the data type is `int4b_t`, `K0 = 64`.
<!-- end id19 -->

This API is a cube computation API and takes effect only on the AIC.

## Prototype

<!-- npu="950" id12 -->

### Prototype ([NPU architecture version 3510](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

```c
// Placeholder form
__aicore__ inline void asc_mmad(__cc__ <c_dtype>* c_matrix,
                                __ca__ <a_dtype>* a_matrix,
                                __cb__ <b_dtype>* b_matrix,
                                uint16_t left_height,
                                uint16_t n_dim,
                                uint16_t right_width,
                                uint8_t unit_flag,
                                bool disable_gemv,
                                bool c_matrix_source,
                                bool c_matrix_init_val)

__aicore__ inline void asc_mmad_sync(__cc__ <c_dtype>* c_matrix,
                                     __ca__ <a_dtype>* a_matrix,
                                     __cb__ <b_dtype>* b_matrix,
                                     uint16_t left_height,
                                     uint16_t n_dim,
                                     uint16_t right_width,
                                     uint8_t unit_flag,
                                     bool disable_gemv,
                                     bool c_matrix_source,
                                     bool c_matrix_init_val)
```

#### Supported data types for dtype

The value combinations of `c_dtype`, `a_dtype`, and `b_dtype` are shown in the following table:

**Table** Supported data type combinations ([NPU architecture version 3510](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))<a id="asc_mmad_data_type"></a>

| a_dtype | b_dtype | c_dtype | Bias data type |
| --- | --- | --- | --- |
| `int8_t` | `int8_t` | `int32_t` | `int32_t` |
| `hifloat8_t` | `hifloat8_t` | `float` | `float` |
| `fp8_e5m2_t` | `fp8_e5m2_t` | `float` | `float` |
| `fp8_e5m2_t` | `fp8_e4m3fn_t` | `float` | `float` |
| `fp8_e4m3fn_t` | `fp8_e5m2_t` | `float` | `float` |
| `fp8_e4m3fn_t` | `fp8_e4m3fn_t` | `float` | `float` |
| `half` | `half` | `float` | `float` |
| `bfloat16_t` | `bfloat16_t` | `float` | `float` |
| `float` | `float` | `float` | `float` |

#### Typical function prototype example

```c
__aicore__ inline void asc_mmad(__cc__ float* c_matrix,
                                __ca__ bfloat16_t* a_matrix,
                                __cb__ bfloat16_t* b_matrix,
                                uint16_t left_height,
                                uint16_t n_dim,
                                uint16_t right_width,
                                uint8_t unit_flag,
                                bool disable_gemv,
                                bool c_matrix_source,
                                bool c_matrix_init_val)
```
<!-- end id12 -->

<!-- npu="A3,910b" id20 -->

### Prototype ([NPU architecture version 2201](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

- `asc_mmad` and `asc_mmad_sync`:

  ```c
  // Placeholder form
  __aicore__ inline void asc_mmad(__cc__ <c_dtype>* c_matrix,
                                  __ca__ <a_dtype>* a_matrix,
                                  __cb__ <b_dtype>* b_matrix,
                                  uint16_t left_height,
                                  uint16_t n_dim,
                                  uint16_t right_width,
                                  uint8_t unit_flag,
                                  bool k_direction_align,
                                  bool c_matrix_source,
                                  bool c_matrix_init_val)

  __aicore__ inline void asc_mmad(__cc__ <c_dtype>* c_matrix,
                                  __ca__ <a_dtype>* a_matrix,
                                  __cb__ <b_dtype>* b_matrix,
                                  uint16_t left_height,
                                  uint16_t n_dim,
                                  uint16_t right_width,
                                  uint8_t feat_offset,
                                  uint8_t smask_offset,
                                  uint8_t unit_flag,
                                  bool k_direction_align,
                                  bool is_weight_offset,
                                  bool c_matrix_source,
                                  bool c_matrix_init_val)

  __aicore__ inline void asc_mmad_sync(__cc__ <c_dtype>* c_matrix,
                                       __ca__ <a_dtype>* a_matrix,
                                       __cb__ <b_dtype>* b_matrix,
                                       uint16_t left_height,
                                       uint16_t n_dim,
                                       uint16_t right_width,
                                       uint8_t unit_flag,
                                       bool k_direction_align,
                                       bool c_matrix_source,
                                       bool c_matrix_init_val)

  __aicore__ inline void asc_mmad_sync(__cc__ <c_dtype>* c_matrix,
                                       __ca__ <a_dtype>* a_matrix,
                                       __cb__ <b_dtype>* b_matrix,
                                       uint16_t left_height,
                                       uint16_t n_dim,
                                       uint16_t right_width,
                                       uint8_t feat_offset,
                                       uint8_t smask_offset,
                                       uint8_t unit_flag,
                                       bool k_direction_align,
                                       bool is_weight_offset,
                                       bool c_matrix_source,
                                       bool c_matrix_init_val)
  ```

#### Supported data types for dtype

`c_dtype`, `a_dtype`, and `b_dtype` support the following combinations: `float/bfloat16_t/bfloat16_t`, `float/half/half`, `float/float/float`, and `int32_t/int8_t/int8_t`.

- `asc_mmad_s4` and `asc_mmad_s4_sync`:

  ```c
  __aicore__ inline void asc_mmad_s4(__cc__ int32_t* c_matrix,
                                     __ca__ int4b_t* a_matrix,
                                     __cb__ int4b_t* b_matrix,
                                     uint16_t left_height,
                                     uint16_t n_dim,
                                     uint16_t right_width,
                                     uint8_t unit_flag,
                                     bool k_direction_align,
                                     bool c_matrix_source,
                                     bool c_matrix_init_val)

  __aicore__ inline void asc_mmad_s4(__cc__ int32_t* c_matrix,
                                     __ca__ int4b_t* a_matrix,
                                     __cb__ int4b_t* b_matrix,
                                     uint16_t left_height,
                                     uint16_t n_dim,
                                     uint16_t right_width,
                                     uint8_t feat_offset,
                                     uint8_t smask_offset,
                                     uint8_t unit_flag,
                                     bool k_direction_align,
                                     bool is_weight_offset,
                                     bool c_matrix_source,
                                     bool c_matrix_init_val)

  __aicore__ inline void asc_mmad_s4_sync(__cc__ int32_t* c_matrix,
                                          __ca__ int4b_t* a_matrix,
                                          __cb__ int4b_t* b_matrix,
                                          uint16_t left_height,
                                          uint16_t n_dim,
                                          uint16_t right_width,
                                          uint8_t unit_flag,
                                          bool k_direction_align,
                                          bool c_matrix_source,
                                          bool c_matrix_init_val)

  __aicore__ inline void asc_mmad_s4_sync(__cc__ int32_t* c_matrix,
                                          __ca__ int4b_t* a_matrix,
                                          __cb__ int4b_t* b_matrix,
                                          uint16_t left_height,
                                          uint16_t n_dim,
                                          uint16_t right_width,
                                          uint8_t feat_offset,
                                          uint8_t smask_offset,
                                          uint8_t unit_flag,
                                          bool k_direction_align,
                                          bool is_weight_offset,
                                          bool c_matrix_source,
                                          bool c_matrix_init_val)
  ```

#### Typical function prototype example

```c
__aicore__ inline void asc_mmad(__cc__ float* c_matrix,
                                __ca__ bfloat16_t* a_matrix,
                                __cb__ bfloat16_t* b_matrix,
                                uint16_t left_height,
                                uint16_t n_dim,
                                uint16_t right_width,
                                uint8_t unit_flag,
                                bool k_direction_align,
                                bool c_matrix_source,
                                bool c_matrix_init_val)

__aicore__ inline void asc_mmad(__cc__ float* c_matrix,
                                __ca__ bfloat16_t* a_matrix,
                                __cb__ bfloat16_t* b_matrix,
                                uint16_t left_height,
                                uint16_t n_dim,
                                uint16_t right_width,
                                uint8_t feat_offset,
                                uint8_t smask_offset,
                                uint8_t unit_flag,
                                bool k_direction_align,
                                bool is_weight_offset,
                                bool c_matrix_source,
                                bool c_matrix_init_val)

__aicore__ inline void asc_mmad_sync(__cc__ float* c_matrix,
                                     __ca__ bfloat16_t* a_matrix,
                                     __cb__ bfloat16_t* b_matrix,
                                     uint16_t left_height,
                                     uint16_t n_dim,
                                     uint16_t right_width,
                                     uint8_t unit_flag,
                                     bool k_direction_align,
                                     bool c_matrix_source,
                                     bool c_matrix_init_val)

__aicore__ inline void asc_mmad_sync(__cc__ float* c_matrix,
                                     __ca__ bfloat16_t* a_matrix,
                                     __cb__ bfloat16_t* b_matrix,
                                     uint16_t left_height,
                                     uint16_t n_dim,
                                     uint16_t right_width,
                                     uint8_t feat_offset,
                                     uint8_t smask_offset,
                                     uint8_t unit_flag,
                                     bool k_direction_align,
                                     bool is_weight_offset,
                                     bool c_matrix_source,
                                     bool c_matrix_init_val)
```
<!-- end id20 -->

## Parameters

<!-- npu="950" id14 -->
**Table** Parameter description ([NPU architecture version 3510](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))<a id="asc_mmad_param_table"></a>

| Parameter | Input/Output | Description |
| --- | --- | --- |
| c_matrix | Output | Destination operand, the start address of the result cube C in the L0C Buffer, which must be aligned to 1024 bytes. The data type is determined by the API overload. For details, see [Supported data type combinations](#asc_mmad_data_type). |
| a_matrix | Input | Source operand, the start address of the left cube A in the L0A Buffer, which must be aligned to 512 bytes. The data type is determined by the API overload. For details, see [Supported data type combinations](#asc_mmad_data_type). |
| b_matrix | Input | Source operand, the start address of the right cube B in the L0B Buffer, which must be aligned to 512 bytes. The data type is determined by the API overload. For details, see [Supported data type combinations](#asc_mmad_data_type). |
| left_height | Input | M dimension size of the left cube A and the result cube C, in elements, with a value range of [0, 4095]. |
| n_dim | Input | K dimension size of the left cube A and the right cube B, in elements, with a value range of [0, 4095]. |
| right_width | Input | N dimension size of the right cube B and the result cube C, in elements, with a value range of [0, 4095]. |
| unit_flag | Input | Controls fine-grained parallelism between the cube multiply-accumulate instruction and the cube move-out instruction. When UnitFlag is enabled, the hardware moves out the computation result each time it finishes computing one fractal. The value description is as follows:<br>&nbsp;&nbsp;&bull; 0: UnitFlag is disabled.<br>&nbsp;&nbsp;&bull; 2: UnitFlag is enabled, and the hardware does not change the unit flag after executing the instruction.<br>&nbsp;&nbsp;&bull; 3: UnitFlag is enabled, and the hardware changes the unit flag after executing the instruction.<br>The cube multiply-accumulate instruction and the corresponding cube move-out instruction must both enable or both disable UnitFlag. When UnitFlag is enabled, no synchronization instruction needs to be inserted between the instructions. |
| disable_gemv | Input | When M is 1, configures whether to disable GEMV mode.<br>&nbsp;&nbsp;&bull; false: GEMV mode is enabled.<br>&nbsp;&nbsp;&bull; true: GEMV mode is disabled.<br>When M is not 1, this parameter does not take effect. |
| c_matrix_source | Input | When the parameter `c_matrix_init_val` is false, configures the source of the initial value of cube C.<br>&nbsp;&nbsp;&bull; false: The initial value of cube C comes from the L0C Buffer.<br>&nbsp;&nbsp;&bull; true: The initial value of cube C comes from the BiasTable Buffer. |
| c_matrix_init_val | Input | Configures whether to set the initial value of cube C to 0.<br>&nbsp;&nbsp;&bull; true: The initial value of cube C is set to 0, and the parameter `c_matrix_source` does not take effect.<br>&nbsp;&nbsp;&bull; false: The zero-clearing operation is not performed, and the initial value of cube C is configured by the parameter `c_matrix_source`. |

<!-- end id14 -->

<!-- npu="A3,910b" id21 -->
**Table** Parameter description ([NPU architecture version 2201](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

| Parameter | Input/Output | Description |
| --- | --- | --- |
| c_matrix | Output | Start address of the result cube C in the L0C Buffer, which must be aligned to 1024 bytes. |
| a_matrix | Input | Start address of the left cube A in the L0A Buffer, which must be aligned to 512 bytes. |
| b_matrix | Input | Start address of the right cube B in the L0B Buffer, which must be aligned to 512 bytes. |
| left_height | Input | M dimension size of the left cube A and the result cube C, with a value range of [0, 4095]. |
| n_dim | Input | K dimension size of the left cube A and the right cube B, with a value range of [0, 4095]. |
| right_width | Input | N dimension size of the right cube B and the result cube C, with a value range of [0, 4095]. |
| feat_offset | Input | Invalid parameter. No need to pay attention to it. Pass in 0. |
| smask_offset | Input | Invalid parameter. No need to pay attention to it. Pass in 0. |
| unit_flag | Input | UnitFlag control parameter. 0 indicates disabled; 2 indicates enabled and the unit flag is kept after execution; 3 indicates enabled and the unit flag is updated after execution. |
| k_direction_align | Input | Controls the alignment of the K direction when the float data type is used. false indicates alignment to `ceil(n_dim / 8) * 8`, and true indicates alignment to `ceil(n_dim / 16) * 16`. |
| is_weight_offset | Input | Invalid parameter. No need to pay attention to it. Pass in false. |
| c_matrix_source | Input | When `c_matrix_init_val` is false, configures whether the initial value of cube C comes from the BiasTable Buffer. |
| c_matrix_init_val | Input | Configures whether to set the initial value of cube C to 0. |

<!-- end id21 -->

## Return Value

None

## Pipeline Type

PIPE_M

## Constraints

- This API takes effect only on the AIC. When called on the AIV, it returns directly.
- When any one of `left_height`, `n_dim`, and `right_width` is 0, the API is treated as a NOP (no operation).

- Memory usage constraint description:
  <!-- npu="950" id10 -->
  - For Ascend 950PR&950DT products:

    - The L0C Buffer size is 256KB, and the L0A Buffer and L0B Buffer sizes are both 64KB. The BiasTable Buffer size is 4KB. The start address and occupied space of the cube must not exceed the range of the corresponding Buffer.
    - The start address of each cube must meet the alignment requirements in [Parameter description](#asc_mmad_param_table). For other address constraints of the operands, see [Storage unit description](../general_description_and_constraints.md#storage-unit-description).
    - When applying for cube storage space, use the values padded according to the fractal size: M and N are padded upward to multiples of 16, and K is padded upward to a multiple of K0, where the value of K0 is `32B / sizeof(dtype)` and `dtype` is the data type of the cube. `left_height`, `n_dim`, and `right_width` still pass in the valid M, K, and N values of the cube. The padded part is invalid data and does not participate in the computation of the valid region of the result cube.
    - When M is 1 and `disable_gemv` is false, GEMV mode is enabled. In this case, cube A is read from the L0A Buffer in ND format, cube A must be arranged in ND format, and the start address must still be aligned to 512 bytes.
  <!-- end id10 -->

  <!-- npu="A3,910b" id11 -->
  - For the following product models:

    <!-- npu="A3" id16 -->
    Atlas A3 products
    <!-- end id16 -->
    <!-- npu="910b" id17 -->
    Atlas A2 products
    <!-- end id17 -->
    The L0C Buffer size is 128KB, and the L0A Buffer and L0B Buffer sizes are both 64KB. The BiasTable Buffer size is 1KB. The start address and occupied space of the cube must not exceed the range of the corresponding Buffer.
  <!-- end id11 -->

- Synchronization constraint description:

  For the scenario where the input cube is computed in blocks along the K axis and the results are accumulated into the same L0C Buffer block, when `(left_height / 16) * (right_width / 16) < 10`, call [asc_sync_pipe](../sync/intra_core_sync/asc_sync_pipe.md) between two adjacent cube multiply-accumulate instructions and set the input parameter `pipe` to `PIPE_M`.

- UnitFlag constraint description:

  - When UnitFlag is enabled, the cube multiply-accumulate instruction and the corresponding cube move-out instruction must both enable UnitFlag. When the same L0C Buffer memory space needs to be continuously operated only by multiple cube multiply-accumulate instructions or multiple cube move-out instructions, set the unitFlag value of the first n-1 instructions to 2 to keep the operated memory space continuously occupied, and set the last instruction to 3 to release the occupied state.
  - When UnitFlag is enabled, the cube computation direction must remain consistent with the cube move-out read order. When the cube move-out instruction enables Nz2ND in-path format conversion, or does not perform in-path format conversion but enables B8/B4 quantization and triggers the Channel Merge function, call [asc_set_mmad_direction_n](../cube_compute/mmad_compute_aux_config/asc_set_mmad_direction_n.md); in other scenarios, call [asc_set_mmad_direction_m](../cube_compute/mmad_compute_aux_config/asc_set_mmad_direction_m.md).
  - When UnitFlag is enabled, it is recommended that the computation data volume of the cube multiply-accumulate remain consistent with the data volume of the cube move-out. Inconsistency between the two may cause execution exceptions. To clear the residual state generated by UnitFlag, call [asc_set_l0c2gm_config (Deprecated)](asc_set_l0c2gm_config_deprecated.md) and set `enable_unit_flag` to true to set the unit flags of all memory blocks in the L0C Buffer to 0 and disable UnitFlag.

- Special value/boundary value constraint description:

  When the floating-point input or output contains inf/nan, call the [asc_set_ctrl](../spr/asc_set_ctrl.md) API to configure the CTRL\[48\] bit of the CTRL register to control the mode during computation:

  - When set to 0, saturation mode is used, where inf output is saturated to ±MAX and nan output is saturated to 0.
  - When set to 1, non-saturation mode is used, where inf/nan keeps the original output.

  Note that nan input should be avoided, otherwise execution errors may be generated. Integer types support only saturation mode.
