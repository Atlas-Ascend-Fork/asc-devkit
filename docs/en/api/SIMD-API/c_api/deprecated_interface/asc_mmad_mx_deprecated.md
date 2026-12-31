# asc_mmad_mx (Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:06:27.141Z pushedAt=2026-12-28T11:33:30.759Z nl=2 -->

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

The header file paths are `"c_api/cube_compute/cube_compute.h"` and `"c_api/composite/cube_compute_composite.h"`.

**The `asc_mmad_mx` API and `asc_mmad_mx_sync` API with the input parameter `unit_flag` of type `uint8_t` are deprecated. Use the [asc_mmad_mx](../cube_compute/mmad_compute/asc_mmad_mx.md) API with the input parameter `unit_flag_mode` of type `asc_unit_flag_mode` instead. The synchronization function of the original `asc_mmad_mx_sync` API can be implemented through the new `asc_mmad_mx` API and `asc_sync()`. For details, see [asc_sync](../sync/intra_core_sync/asc_sync.md).**

This API is used to perform matrix multiplication and addition computation with quantization coefficients (MmadMx). That is, both the left cube A and the right cube B have corresponding quantization coefficient cubes, namely the left quantization coefficient cube ScaleA and the right quantization coefficient cube ScaleB. In the MmadMx scenario, the left quantization coefficient cube is multiplied by the left cube, the right quantization coefficient cube is multiplied by the right cube, and then matrix multiplication is performed on the two products. The computation formula is as follows:

$$
C_{M \times N} = \left(ScaleA_{M \times (K/32)} \otimes A_{M \times K}\right) \times \left(ScaleB_{(K/32) \times N} \otimes B_{K \times N}\right) + C_{M \times N}
$$

where $\otimes$ denotes broadcast multiplication. Cubes A and B share one quantization coefficient in the corresponding quantization coefficient cubes ScaleA and ScaleB for every 32 consecutive elements along the K dimension. Cube C can be initialized to an all-zero cube, the cube in the L0C Buffer, or the Bias cube by configuring the parameters of this API.

This API does not pass in the Scale cube address separately. Instead, it reads the corresponding Scale cubes from the L0A_MX Buffer and L0B_MX Buffer according to the start addresses of cubes A and B and a fixed address mapping relationship. The information of each cube is described in the following table:

**Table 1** Cube information description

| Cube | Storage Location | Shape (Rows × Columns) | Data Format | Fractal Size (Rows × Columns) |
| --- | --- | --- | --- | --- |
| A | L0A Buffer | M×K | Nz | 16×K0 |
| ScaleA | L0A_MX Buffer | M×(K / 32) | Zz | 16×2 |
| B | L0B Buffer | K×N | Zn | K0×16 |
| ScaleB | L0B_MX Buffer | (K / 32)×N | Nn | 2×16 |
| C | L0C Buffer | M×N | Nz | 16×16 |
| Bias (used for cube C initialization) | BiasTable Buffer | 1×N, used to initialize cube C by broadcasting and replicating M rows | ND | - |

When the cube data type is `fp8_e5m2_t` or `fp8_e4m3fn_t`, `K0 = 32`. When the cube data type is `fp4x2_e2m1_t` or `fp4x2_e1m2_t`, `K0 = 64`.

This API is a cube computation API and takes effect only on the AIC.

## Prototype

```c
// Placeholder form.
__aicore__ inline void asc_mmad_mx(__cc__ float* c_matrix,
                                   __ca__ <a_dtype>* a_matrix,
                                   __cb__ <b_dtype>* b_matrix,
                                   uint16_t left_height,
                                   uint16_t n_dim,
                                   uint16_t right_width,
                                   uint8_t unit_flag,
                                   bool disable_gemv,
                                   bool c_matrix_source,
                                   bool c_matrix_init_val)

__aicore__ inline void asc_mmad_mx_sync(__cc__ float* c_matrix,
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

### Supported Data Types for dtype

The value combinations of `a_dtype` and `b_dtype` are shown in the following table:

**Table 2** Supported data type combinations<a id="asc_mmad_mx_data_type"></a>

| a_dtype | b_dtype | ScaleA/ScaleB Data Type | Result Cube C Data Type | Bias Data Type |
| --- | --- | --- | --- | --- |
| `fp4x2_e1m2_t` | `fp4x2_e1m2_t` | `fp8_e8m0_t` | `float` | `float` |
| `fp4x2_e1m2_t` | `fp4x2_e2m1_t` | `fp8_e8m0_t` | `float` | `float` |
| `fp4x2_e2m1_t` | `fp4x2_e1m2_t` | `fp8_e8m0_t` | `float` | `float` |
| `fp4x2_e2m1_t` | `fp4x2_e2m1_t` | `fp8_e8m0_t` | `float` | `float` |
| `fp8_e4m3fn_t` | `fp8_e4m3fn_t` | `fp8_e8m0_t` | `float` | `float` |
| `fp8_e4m3fn_t` | `fp8_e5m2_t` | `fp8_e8m0_t` | `float` | `float` |
| `fp8_e5m2_t` | `fp8_e4m3fn_t` | `fp8_e8m0_t` | `float` | `float` |
| `fp8_e5m2_t` | `fp8_e5m2_t` | `fp8_e8m0_t` | `float` | `float` |

### Typical Prototype Example

```c
__aicore__ inline void asc_mmad_mx(__cc__ float* c_matrix,
                                   __ca__ fp4x2_e1m2_t* a_matrix,
                                   __cb__ fp4x2_e2m1_t* b_matrix,
                                   uint16_t left_height,
                                   uint16_t n_dim,
                                   uint16_t right_width,
                                   uint8_t unit_flag,
                                   bool disable_gemv,
                                   bool c_matrix_source,
                                   bool c_matrix_init_val)
```

## Parameters

**Table 3** Parameters<a id="asc_mmad_mx_param_table"></a>

| Parameter | Input/Output | Description |
| --- | --- | --- |
| c_matrix | Output | Destination operand, the start address of result cube C in the L0C Buffer. The data type is `float`, and the address must be aligned to 1024 bytes. |
| a_matrix | Input | Source operand, the start address of left cube A in the L0A Buffer. The data type is determined by the API overload. For details, see [Table 2](#asc_mmad_mx_data_type).<br>When the cube data type is `fp4x2_e2m1_t` or `fp4x2_e1m2_t`, the address must be aligned to 512 bytes. When the cube data type is `fp8_e5m2_t` or `fp8_e4m3fn_t`, the address must be aligned to 1024 bytes.<br>The start address of the ScaleA cube in the L0A_MX Buffer is the start address of `a_matrix` divided by 16. |
| b_matrix | Input | Source operand, the start address of right cube B in the L0B Buffer. The data type is determined by the API overload. For details, see [Table 2](#asc_mmad_mx_data_type).<br>When the cube data type is `fp4x2_e2m1_t` or `fp4x2_e1m2_t`, the address must be aligned to 512 bytes. When the cube data type is `fp8_e5m2_t` or `fp8_e4m3fn_t`, the address must be aligned to 1024 bytes.<br>The start address of the ScaleB cube in the L0B_MX Buffer is the start address of `b_matrix` divided by 16. |
| left_height | Input | M dimension size of left cube A and result cube C, in elements, with a value range of [0, 4095]. |
| n_dim | Input | K dimension size of left cube A and right cube B, in elements, with a value range of [0, 4095], and must be a multiple of 64. |
| right_width | Input | N dimension size of right cube B and result cube C, in elements, with a value range of [0, 4095]. |
| unit_flag | Input | Used to control fine-grained parallelism between the matrix multiplication and addition instruction and the cube move-out instruction. When UnitFlag is enabled, the computation result is moved out each time the hardware finishes computing one fractal. The value description is as follows:<br>&nbsp;&nbsp;&bull; 0: UnitFlag is disabled.<br>&nbsp;&nbsp;&bull; 2: UnitFlag is enabled, and the hardware does not change the unit flag bit after executing the instruction.<br>&nbsp;&nbsp;&bull; 3: UnitFlag is enabled, and the hardware changes the unit flag bit after executing the instruction.<br>The matrix multiplication and addition instruction and the corresponding cube move-out instruction must both enable or both disable UnitFlag. After UnitFlag is enabled, no synchronization instruction needs to be inserted between the instructions. |
| disable_gemv | Input | When M is 1, configures whether to disable GEMV mode.<br>&nbsp;&nbsp;&bull; false: GEMV mode is enabled.<br>&nbsp;&nbsp;&bull; true: GEMV mode is disabled.<br>When M is not 1, this parameter does not take effect. |
| c_matrix_source | Input | When the parameter `c_matrix_init_val` is false, configures the source of the initial value of cube C.<br>&nbsp;&nbsp;&bull; false: The initial value of cube C comes from the L0C Buffer.<br>&nbsp;&nbsp;&bull; true: The initial value of cube C comes from the BiasTable Buffer. |
| c_matrix_init_val | Input | Configures whether to set the initial value of cube C to 0.<br>&nbsp;&nbsp;&bull; true: The initial value of cube C is set to 0, and the parameter `c_matrix_source` does not take effect.<br>&nbsp;&nbsp;&bull; false: The zeroing operation is not performed, and the initial value of cube C is configured by the parameter `c_matrix_source`. |

## Return Value

None

## Pipeline Type

PIPE_M

## Constraints

- This API takes effect only on the AIC. Calling it on the AIV returns directly.
- When any of `left_height`, `n_dim`, and `right_width` is 0, the API is treated as a NOP (no operation).
- Before calling this API, use APIs such as [asc_copy_l12l0a_mx](../cube_datamove/cube_compute_load/asc_copy_l12l0a_mx.md) and [asc_copy_l12l0b_mx](../cube_datamove/cube_compute_load/asc_copy_l12l0b_mx.md) to move the ScaleA and ScaleB cubes into the L0A_MX Buffer and L0B_MX Buffer, respectively. The data type of the ScaleA and ScaleB cubes must be `fp8_e8m0_t`, and each Scale element in the K direction corresponds to 32 input cube elements.

- Memory usage constraints:

  - The L0C Buffer size is 256 KB, the L0A Buffer and L0B Buffer sizes are both 64 KB, the L0A_MX Buffer and L0B_MX Buffer sizes are both 4 KB, and the BiasTable Buffer size is 4 KB. The start address and occupied space of a cube must not exceed the range of the corresponding buffer.
  - The start address of each cube must satisfy the alignment requirements in [Table 3](#asc_mmad_mx_param_table). For other address constraints of operands, see [Storage Unit Description](../general_description_and_constraints.md#storage-unit-description).
  - The start address of the ScaleA cube in the L0A_MX Buffer is the start address of `a_matrix` divided by 16, and the start address of the ScaleB cube in the L0B_MX Buffer is the start address of `b_matrix` divided by 16. When moving in the Scale cubes, use destination addresses that match cubes A and B.
  - `n_dim` must be a multiple of 64. When the original K is not a multiple of 64, K must be padded up to a multiple of 64, and the data of cubes A and B in the padded region must be set to 0. The `n_dim` passed to the API, the cube storage space, and the K dimension size of the Scale cubes must all be calculated based on the padded K.
  - The M and N dimensions of the cube storage space must be padded up to multiples of 16, respectively, while `left_height` and `right_width` still pass in the valid M and N values of the cube. The padded part is invalid data and does not participate in the computation of the valid region of the result cube.
  - The Scale cubes must cover all data required for this matrix multiplication and addition. The M dimension of ScaleA must be padded up to a multiple of 16, and its K dimension size is K / 32. The K dimension size of ScaleB is K / 32, and its N dimension must be padded up to a multiple of 16. The corresponding start addresses and occupied space must not exceed the range of the MX buffers.
  - When M is 1 and `disable_gemv` is false, GEMV mode is enabled by default. In this case, cube A is read from the L0A Buffer in ND format, cube A must be arranged in ND format, and the start address must still satisfy the alignment requirements in [Table 3](#asc_mmad_mx_param_table).

- Synchronization constraints:

  For the scenario where the input cube is computed in blocks along the K axis and the results are accumulated into the same L0C Buffer block, when `(left_height / 16) * (right_width / 16) < 10`, call [asc_sync_pipe](../sync/intra_core_sync/asc_sync_pipe.md) between two adjacent matrix multiplication and addition instructions and set the input parameter `pipe` to `PIPE_M`.

- UnitFlag constraints:

  - When UnitFlag is enabled, the matrix multiplication and addition instruction and the corresponding cube move-out instruction must enable UnitFlag simultaneously. When the same L0C Buffer memory space needs to be continuously operated only by multiple matrix multiplication and addition instructions or multiple cube move-out instructions, set the unitFlag value of the first n-1 instructions to 2 to keep the operated memory space continuously occupied, and set the last instruction to 3 to release the occupied state.
  - When UnitFlag is enabled, the cube computation direction must remain consistent with the read order of cube move-out. When the cube move-out instruction enables Nz2ND in-line format conversion, or when no in-line format conversion is performed but B8/B4 quantization is enabled and the Channel Merge function is triggered, call [asc_set_mmad_direction_n](../cube_compute/mmad_compute_aux_config/asc_set_mmad_direction_n.md). In other scenarios, call [asc_set_mmad_direction_m](../cube_compute/mmad_compute_aux_config/asc_set_mmad_direction_m.md).
  - When UnitFlag is enabled, it is recommended that the computation data volume of matrix multiplication and addition remain consistent with the data volume of cube move-out. Inconsistency between the two may cause execution exceptions. To clear the residual state generated by UnitFlag, call [asc_set_l0c2gm_config (Deprecated)](asc_set_l0c2gm_config_deprecated.md) and set `enable_unit_flag` to true to set the unit flag bits of all memory blocks in the L0C Buffer to 0 and disable UnitFlag.

- Special value/boundary value constraints:

  When the floating-point input or output contains inf/nan, the mode during computation can be controlled by configuring the CTRL\[48\] bit of the CTRL register through the [asc_set_ctrl](../spr/asc_set_ctrl.md) API:

  - When set to 0, saturation mode is used, where inf output is saturated to ±MAX and nan output is saturated to 0.
  - When set to 1, non-saturation mode is used, where inf/nan keep the original output.

  Note that nan input should be avoided; otherwise, an execution error may occur.
