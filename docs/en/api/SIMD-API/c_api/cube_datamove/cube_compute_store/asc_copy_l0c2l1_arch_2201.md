# asc_copy_l0c2l1 (NPU Architecture Version 2201)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:24:25.029Z pushedAt=2026-12-28T11:33:30.573Z nl=2 -->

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

After cube computation is complete, the result is quantized, and then the processed result is moved to the L1 Buffer. The quantization modes are divided into nine types, which are as follows:

- NoQuant: Quantization is not enabled.
- DEQF16: int32_t quantized to half. The quantization result does not support the INF_NAN mode.
- F322BF16: float quantized to bfloat16_t. The quantization result does not support the INF_NAN mode.
- F322F16: float quantized to half. The quantization result does not support the INF_NAN mode.
- QF322B8_PRE: float quantized to uint8_t/int8_t. Scalar quantization.
- REQ8: int32_t quantized to uint8_t/int8_t. Scalar quantization.
- VDEQF16: int32_t quantized to half. The quantization result does not support the INF_NAN mode.
- VQF322B8_PRE: float quantized to uint8_t/int8_t. Vector quantization.
- VREQ8: int32_t quantized to uint8_t/int8_t. Vector quantization.

In addition, this move instruction also supports quantization of the int4b_t type. The related quantization types are divided into two types: int32_t quantized to int4b_t, and float quantized to int4b_t.

For the mode selection, coefficient preparation, and restrictions of real-time processing, see [real-time quantization](../cube_store_key_features/accompanying_quantization.md), [real-time ReLU](../cube_store_key_features/accompanying_relu.md), and [scenario combination](../cube_store_key_features/accompanying_quantization_and_relu_scenario_combination.md). Whether the features can be used in combination is subject to the data types, modes, and constraints supported by this API.

Scalar quantization parameters are set through [asc_set_l0c_copy_prequant(uint64_t config)](../cube_store_aux_config/asc_set_l0c_copy_prequant.md). Vector quantization parameters are moved in through [asc_copy_l12fb (Atlas A3 products and Atlas A2 products)](../cube_compute_load/asc_copy_l12fb_arch_2201.md) and configured with the start address index by [asc_set_l0c_copy_config](../cube_store_aux_config/asc_set_l0c_copy_config.md). The number of Nz2ND cubes and the cube interval are configured through [asc_set_l0c_copy_params](../cube_store_aux_config/asc_set_l0c_copy_params.md).

## Prototype

- Conventional move

    ```cpp
    __aicore__ inline void asc_copy_l0c2l1(__cbuf__ half* dst, __cc__ float* src, uint16_t n_size,uint16_t m_size, uint32_t dst_stride, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool enable_channel_split, bool enable_nz2nd)
    __aicore__ inline void asc_copy_l0c2l1(__cbuf__ bfloat16_t* dst, __cc__ float* src, uint16_t n_size,uint16_t m_size, uint32_t dst_stride, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool enable_channel_split, bool enable_nz2nd)
    __aicore__ inline void asc_copy_l0c2l1(__cbuf__ int8_t* dst, __cc__ float* src, uint16_t n_size,uint16_t m_size, uint32_t dst_stride, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool enable_channel_split, bool enable_nz2nd)
    __aicore__ inline void asc_copy_l0c2l1(__cbuf__ half* dst, __cc__ int32_t* src, uint16_t n_size,uint16_t m_size, uint32_t dst_stride, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool enable_channel_split, bool enable_nz2nd)
    __aicore__ inline void asc_copy_l0c2l1(__cbuf__ int16_t* dst, __cc__ int32_t* src, uint16_t n_size,uint16_t m_size, uint32_t dst_stride, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool enable_channel_split, bool enable_nz2nd)
    __aicore__ inline void asc_copy_l0c2l1(__cbuf__ int8_t* dst, __cc__ int32_t* src, uint16_t n_size,uint16_t m_size, uint32_t dst_stride, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool enable_channel_split, bool enable_nz2nd)
    __aicore__ inline void asc_copy_l0c2l1(__cbuf__ uint8_t* dst, __cc__ int32_t* src, uint16_t n_size,uint16_t m_size, uint32_t dst_stride, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool enable_channel_split, bool enable_nz2nd)
    __aicore__ inline void asc_copy_l0c2l1(__cbuf__ void* dst, __cc__ float* src, uint16_t n_size,uint16_t m_size, uint32_t dst_stride, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool enable_channel_split, bool enable_nz2nd)
    __aicore__ inline void asc_copy_l0c2l1(__cbuf__ void* dst, __cc__ int32_t* src, uint16_t n_size,uint16_t m_size, uint32_t dst_stride, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool enable_channel_split, bool enable_nz2nd)
    ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|:---------------------|:------|:---------------------------------------------------------------------------------------------------------------------------------|
| dst | Output | Start address of the destination operand (vector). |
| src | Input | Start address of the source operand. |
| n_size | Input | Size of the source NZ cube in the N direction.<br/>&bull; When the NZ2ND function is not enabled, the value range is [1, 4095].<br/>&bull; When the NZ2ND function is enabled, the value range is [1, 4095]. |
| m_size | Input | Size of the source NZ cube in the M direction.<br/>&bull; When the NZ2ND function is not enabled, the value range is [1, 65535].<br/>&bull; When the NZ2ND function is enabled, the value range is [1, 8192]. |
| dst_stride | Input | &bull; When the NZ2ND function is not enabled, the start address offset between adjacent Z layouts in the destination NZ cube. The value is not 0, and the unit is 32 bytes.<br/>&bull; When the NZ2ND function is enabled, the number of elements in each row of the destination ND cube. The value is not 0, and the unit is element. |
| src_stride | Input | Start address offset between adjacent Z layouts in the source NZ cube. The value range is [0, 65535], and the unit is C0_Size (16*sizeof(T), where T is the data type of src). |
| unit_flag_mode | Input | Related to the unit_flag parameter. The values are as follows:<br/>&bull; 0: reserved value.<br/>&bull; 2: unit_flag is enabled. After the hardware finishes executing the instruction, the register is not set.<br/>&bull; 3: unit_flag is enabled. After the hardware finishes executing the instruction, unit_flag is turned off.<br>For how to coordinate with compute instructions, see [UnitFlag](../../cube_compute/mmad_compute_key_features/UnitFlag.md). |
| quant_pre | Input | Quantization parameter. For the values, see [Description](asc_copy_l0c2l1_arch_2201.md#description).<br>For the coefficient meaning and configuration steps, see [real-time quantization](../cube_store_key_features/accompanying_quantization.md). |
| relu_pre | Input | Enables relu.<br>For the modes and configuration APIs, see [real-time ReLU](../cube_store_key_features/accompanying_relu.md). |
| enable_channel_split | Input | Whether to enable channel split, defaulting to false, which means the function is not enabled. Channel split can be enabled only when both src and dst are float, and channel_split and NZ2ND cannot be enabled at the same time.<br>For the feature and supported paths, see [F32 Channel Split](../cube_store_key_features/F32-Channel-Split.md). |
| enable_nz2nd | Input | Enables the NZ2ND switch.<br/>&bull; false: not enabled.<br/>&bull; true: enabled.<br>For the layout and stride examples, see [NZ2ND](../cube_store_key_features/NZ2ND.md). When format conversion is disabled, see [NZ2NZ](../cube_store_key_features/NZ2NZ.md). |

## Return Value

None

## Pipeline Type

PIPE_FIX

## Constraints

- The quantization parameters cannot be inf/nan or denormalized numbers.
- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../../general_description_and_constraints.md#storage-unit-description).
- If this instruction has data dependencies with other instructions, insert a [synchronization instruction](../../sync/overview.md#synchronization-control-overview) to serialize multiple instructions and prevent abnormal data.
- The quantization coefficients used in quantization and activation modes cannot be INF/NAN or denormalized numbers; otherwise, the quantization and activation results will be incorrect.

## Examples

```cpp
// dst and src correspond to the output address of the destination operand and the input address of the source operand, respectively.
constexpr uint64_t total_length = 256;
__cbuf__ int32_t dst[total_length];
__cc__ int32_t src[total_length];
// The remaining input parameters are passed with default values.
uint16_t n_size = 16;
uint16_t m_size = 16;
uint32_t dst_stride = 8;
uint16_t src_stride = 8;
uint8_t unit_flag_mode = 0;
uint64_t quant_pre = QuantMode_t::NoQuant;
uint8_t relu_pre = 0;
bool channel_split = false;
bool enable_nz2nd = false;
asc_copy_l0c2l1(dst, src, n_size, m_size, dst_stride, src_stride, unit_flag_mode, quant_pre, relu_pre, enable_channel_split, enable_nz2nd);
```
