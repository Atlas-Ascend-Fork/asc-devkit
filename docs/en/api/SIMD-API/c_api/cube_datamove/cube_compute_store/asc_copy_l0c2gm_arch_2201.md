# asc_copy_l0c2gm (NPU Architecture Version 2201)

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T14:49:52.486Z pushedAt=2026-12-29T08:12:46.096Z nl=2 -->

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

After cube computation is complete, the result is quantized, and then the processed result is moved to GM. There are nine quantization modes in total:

- NoQuant: The quantization function is not enabled.
- F322F16: float is quantized into half. The quantization result does not support the INF_NAN mode.
- F322BF16: float is quantized into bfloat16_t. The quantization result does not support the INF_NAN mode.
- DEQF16: int32_t is quantized into half. The quantization result does not support the INF_NAN mode.
- VDEQF16: int32_t is quantized into half. The quantization result does not support the INF_NAN mode.
- QF322B8_PRE: float is quantized into uint8_t/int8_t. Scalar quantization.
- VQF322B8_PRE: float is quantized into uint8_t/int8_t. Vector quantization.
- REQ8: int32_t is quantized into uint8_t/int8_t. Scalar quantization.
- VREQ8: int32_t is quantized into uint8_t/int8_t. Vector quantization.

For mode selection, coefficient preparation, and restrictions of real-time processing, see [Real-time Quantization](../cube_store_key_features/accompanying_quantization.md), [Real-time ReLU](../cube_store_key_features/accompanying_relu.md), and [Scenario Combination](../cube_store_key_features/accompanying_quantization_and_relu_scenario_combination.md). Whether the features can be used in combination is subject to the data types, modes, and constraints supported by this API.

Scalar quantization parameters are set through [asc_set_l0c_copy_prequant(uint64_t config)](../cube_store_aux_config/asc_set_l0c_copy_prequant.md). Vector quantization parameters are moved in through [asc_copy_l12fb (Atlas A3 products and Atlas A2 products)](../cube_compute_load/asc_copy_l12fb_arch_2201.md), and the start address index is configured through [asc_set_l0c_copy_config](../cube_store_aux_config/asc_set_l0c_copy_config.md). The number of cubes and the cube interval of NZ2ND are configured through [asc_set_l0c_copy_params](../cube_store_aux_config/asc_set_l0c_copy_params.md).

## Prototype

- Regular move

    ```cpp
    __aicore__ inline void asc_copy_l0c2gm(__gm__ half* dst, __cc__ float* src, uint16_t n_size, uint16_t m_size, uint32_t dst_stride_dst_d, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool channel_split, bool nz2nd_en)
    __aicore__ inline void asc_copy_l0c2gm(__gm__ bfloat16_t* dst, __cc__ float* src, uint16_t n_size, uint16_t m_size, uint32_t dst_stride_dst_d, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool channel_split, bool nz2nd_en)
    __aicore__ inline void asc_copy_l0c2gm(__gm__ int8_t* dst, __cc__ float* src, uint16_t n_size, uint16_t m_size, uint32_t dst_stride_dst_d, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool channel_split, bool nz2nd_en)
    __aicore__ inline void asc_copy_l0c2gm(__gm__ uint8_t* dst, __cc__ float* src, uint16_t n_size, uint16_t m_size, uint32_t dst_stride_dst_d, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool channel_split, bool nz2nd_en)
    __aicore__ inline void asc_copy_l0c2gm(__gm__ float* dst, __cc__ float* src, uint16_t n_size, uint16_t m_size, uint32_t dst_stride_dst_d, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool channel_split, bool nz2nd_en)
    __aicore__ inline void asc_copy_l0c2gm(__gm__ half* dst, __cc__ int32_t* src, uint16_t n_size, uint16_t m_size, uint32_t dst_stride_dst_d, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool channel_split, bool nz2nd_en)
    __aicore__ inline void asc_copy_l0c2gm(__gm__ int16_t* dst, __cc__ int32_t* src, uint16_t n_size, uint16_t m_size, uint32_t dst_stride_dst_d, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool channel_split, bool nz2nd_en)
    __aicore__ inline void asc_copy_l0c2gm(__gm__ int8_t* dst, __cc__ int32_t* src, uint16_t n_size, uint16_t m_size, uint32_t dst_stride_dst_d, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool channel_split, bool nz2nd_en)
    __aicore__ inline void asc_copy_l0c2gm(__gm__ int32_t* dst, __cc__ int32_t* src, uint16_t n_size, uint16_t m_size, uint32_t dst_stride_dst_d, uint16_t src_stride, uint8_t unit_flag_mode, uint64_t quant_pre, uint8_t relu_pre, bool channel_split, bool nz2nd_en)
    ```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :----- | :------- | :------- |
| dst | Output | Start address of the destination operand (vector). |
| src | Input | Start address of the source operand (vector). |
| n_size | Input | Size of the source NZ cube in the N direction.<br> - When NZ2ND is not enabled: if channel_split is enabled, n_size must be a multiple of 8, with a value range of [1, 4095]. If channel_split is not enabled, n_size must be a multiple of 16, with a value range of [1, 4095].<br>- When NZ2ND is enabled: the value range of n_size is [1, 4095]. |
| m_size | Input | Size of the source NZ cube in the M direction.<br> - When NZ2ND is not enabled: the value range is [1, 65535].<br> - When NZ2ND is enabled: the value range of m_size is [1, 8192]. |
| dst_stride_dst_d | Input | <br> - When NZ2ND is not enabled: start address offset between adjacent Z layouts in the destination NZ cube. The value cannot be 0. Unit: 32 bytes.<br> - When NZ2ND is enabled: number of elements in each row of the destination ND cube. The value cannot be 0. Unit: element.|
| src_stride | Input | Start address offset between adjacent Z layouts in the source NZ cube. Value range: [0, 65535]. Unit: C0_Size (16*sizeof(T), where T is the data type of src). |
| unit_flag_mode | Input | Related to the unit_flag parameter. Values are as follows:<br>0: reserved value;<br>2: unit_flag is enabled. After the hardware finishes executing the instruction, the register is not set;<br>3: unit_flag is enabled. After the hardware finishes executing the instruction, unit_flag is disabled.<br>For how it works with compute instructions, see [UnitFlag](../../cube_compute/mmad_compute_key_features/UnitFlag.md). |
| quant_pre |Input|Quantization parameter. For values, see [Description](asc_copy_l0c2gm_arch_2201.md#description).<br>For coefficient meanings and configuration steps, see [Real-time Quantization](../cube_store_key_features/accompanying_quantization.md). |
| relu_pre | Input | Enables ReLU.<br>For modes and configuration APIs, see [Real-time ReLU](../cube_store_key_features/accompanying_relu.md). |
| channel_split | Input | Whether to enable channel splitting. The default value is false, which means the function is not enabled. Channel splitting can be enabled only when both src and dst are float, and channel_split and NZ2ND cannot be enabled at the same time.<br>For features and supported paths, see [F32 Channel Split](../cube_store_key_features/F32-Channel-Split.md). |
| nz2nd_en | Input |Enables the NZ2ND switch. false: not enabled; true: enabled.<br>For layout and stride examples, see [NZ2ND](../cube_store_key_features/NZ2ND.md); when format conversion is disabled, see [NZ2NZ](../cube_store_key_features/NZ2NZ.md). |

## Return Value

None

## Pipeline Type

PIPE_FIX

## Constraints

- The quantization parameters cannot be inf/nan or denormalized numbers.
- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../../general_description_and_constraints.md#storage-unit-description).
- For operand address overlap constraints, see [General Address Overlap Constraints](../../general_description_and_constraints.md#general-address-overlap-constraints).
- The quantization coefficients used in quantization and activation modes cannot be INF/NAN or denormalized numbers. Otherwise, the quantization and activation result will be incorrect.

## Examples

```cpp
// total_length indicates the total length of the data to be moved.
constexpr uint64_t total_length = 128;
// dst and src correspond to the output address of the destination operand and the input address of the source operand respectively. dst is an externally input int32_t GM address.
__cc__ int32_t src[total_length];
// Pass all other input parameters with their default values.
uint16_t n_size = 16;
uint16_t m_size = 16;
uint32_t dst_stride_dst_d = 32;
uint16_t src_stride = 1;
uint8_t unit_flag_mode = 0;
uint64_t quant_pre = QuantMode_t::NoQuant;
uint8_t relu_pre = 0;
bool channel_split = false;
bool nz2nd_en = false;
// Function call.
asc_copy_l0c2gm(dst, src, n_size, m_size, dst_stride_dst_d, src_stride, unit_flag_mode, quant_pre, relu_pre, channel_split, nz2nd_en);
asc_sync();
```
