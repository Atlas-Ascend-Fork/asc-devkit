# asc_copy_l0c2l1_sync (NPU Architecture Version 3510, Deprecated)

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T15:04:52.769Z pushedAt=2026-12-29T08:12:46.130Z nl=2 -->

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

**The `asc_copy_l0c2l1_sync` API is deprecated. Use the [corresponding asynchronous API](../cube_datamove/cube_compute_store/asc_copy_l0c2l1_arch_3510.md) and the synchronous API [asc_sync](../sync/intra_core_sync/asc_sync.md) instead.**

This API is used to move the result of cube computation from the L0C Buffer to the L1 Buffer. During the move, it can be combined with other APIs to configure multiple inline capabilities. (Currently, support for quantize modes is incomplete. For the specific support status, refer to the APIs included in [Prototype](#prototype).)

The following figure shows the valid combinations, intermediate data types, and data paths of real-time quantization, inline ReLU, inline format conversion, inline channel split, and inline channel merge. In the figure, F32-\>F16 and F32-\>BF16 are Cast, and the rest are inline scalar/tensor quantize modes.

**Figure 1** asc_copy_l0c2l1 inline function combinations

![](../../../figures/C_API_L0C2L1_Function_Combination_950.png)

The supported enumeration values of the quant_pre_mode quantize mode parameter are as follows:

- NoQuant: quantization disabled
- DEQF16: int32_t quantized to half, scalar quantization
- VDEQF16: int32_t quantized to half, tensor quantization
- REQ4: int32_t quantized to int4b_t, scalar quantization
- VREQ4: int32_t quantized to int4b_t, tensor quantization
- REQ8: int32_t quantized to int8_t/uint8_t, scalar quantization
- VREQ8: int32_t quantized to int8_t/uint8_t, tensor quantization
- QS322BF16_PRE: int32_t quantized to bfloat16_t, scalar quantization
- VQS322BF16_PRE: int32_t quantized to bfloat16_t, tensor quantization
- QF322F16_PRE: float quantized to half, scalar quantization
- VQF322F16_PRE: float quantized to half, tensor quantization
- QF322BF16_PRE: float quantized to bfloat16_t, scalar quantization
- VQF322BF16_PRE: float quantized to bfloat16_t, tensor quantization
- F322F16: float cast to half, cast mode is CAST_RINT
- F322BF16: float cast to bfloat16_t, cast mode is CAST_RINT
- QF322S4_PRE: float quantized to int4b_t, scalar quantization
- VQF322S4_PRE: float quantized to int4b_t, tensor quantization
- QF322B8_PRE: float quantized to int8_t/uint8_t, scalar quantization
- VQF322B8_PRE: float quantized to int8_t/uint8_t, tensor quantization
- QF322FP8_PRE: float quantized to fp8_e4m3fn_t, scalar quantization
- VQF322FP8_PRE: float quantized to fp8_e4m3fn_t, tensor quantization
- QF322HIF8_PRE: float quantized to hifloat8_t (Half to Away Round), scalar quantization
- VQF322HIF8_PRE: float quantized to hifloat8_t (Half to Away Round), tensor quantization
- QF322HIF8_PRE_HYBRID: float quantized to hifloat8_t (Hybrid Round), scalar quantization
- VQF322HIF8_PRE_HYBRID: float quantized to hifloat8_t (Hybrid Round), tensor quantization
- QF322F32_PRE: float quantized to float, scalar quantization. The precision can reach 1/2000 but cannot reach 1/20000. If 1/20000 precision is required, use the [AscendDequant](../../adv_api/quantization/AscendDequant.md) high-order API.
- VQF322F32_PRE: float quantized to float, tensor quantization. The precision can reach 1/2000 but cannot reach 1/20000. If 1/20000 precision is required, use the [AscendDequant](../../adv_api/quantization/AscendDequant.md) high-order API.

## Prototype

```c
// Placeholder form
__aicore__ inline void asc_copy_l0c2l1_sync(__cbuf__ int4b_t* dst,
                                            __cc__ <src_dtype>* src,
                                            uint16_t n_size,
                                            uint16_t m_size,
                                            uint32_t dst_stride,
                                            uint16_t src_stride,
                                            uint8_t l2_cache_mode,
                                            uint8_t enable_clip_relu_pre,
                                            uint8_t unit_flag_mode,
                                            uint64_t quant_pre_mode,
                                            uint8_t relu_pre_mode,
                                            bool enable_channel_split,
                                            bool enable_nz2nd,
                                            uint64_t quant_post,
                                            uint8_t relu_post,
                                            bool clip_relu_post,
                                            uint8_t eltwise_op,
                                            bool eltwise_antq_en,
                                            bool c0_pad_en,
                                            bool broadcast_en,
                                            bool enable_nz2dn)
```

### dtype Supported Data Types

`src_dtype` supports `int32_t` and `float`.

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|:-----------------|:------|:-----------------------------------|
| dst | Output | Start address of the destination operand. The data format is NZ, ND, or DN, and the address must be 32-byte aligned. |
| src | Input | Start address of the source operand. The data format is NZ, and the address must be 64-byte aligned. |
| n_size | Input | Size of the source NZ cube in the N direction. Value range: [1, 4095]. |
| m_size | Input | Size of the source NZ cube in the M direction.<br>&nbsp;&nbsp;&bull; When NZ2ND is disabled, value range: [1, 65535];<br>&nbsp;&nbsp;&bull; When NZ2ND is enabled, value range: [1, 8192]. |
| dst_stride | Input | &nbsp;&nbsp;&bull; When NZ2ND is disabled, dst_stride indicates the start address offset between adjacent Z layouts in the destination NZ cube. The value is non-zero, in elements.<br>&nbsp;&nbsp;&bull; When NZ2ND/NZ2DN is enabled, dst_stride indicates the number of elements in each row of the destination ND cube. The value is non-zero, in elements. |
| src_stride | Input | Start address offset between adjacent Z layouts in the source NZ cube. Value range: [0, 65535], in C0_Size (16*sizeof(T), where T is the data type of src). |
| l2_cache_mode | Input | Invalid parameter. You do not need to care about it. Pass in 0. |
| enable_clip_relu_pre | Input | Whether to enable Clip ReLU. It must be used together with Normal ReLU, and quantization must be enabled. Values:<br>&nbsp;&nbsp;&bull; 0: Clip ReLU disabled;<br>&nbsp;&nbsp;&bull; 1: Clip ReLU enabled (scalar mode). |
| unit_flag_mode | Input | unit_flag is a fine-grained parallel function of mmad instructions and cube move-out instructions. When enabled, the hardware moves out the computation result each time it finishes computing one fractal. Value description:<br>&nbsp;&nbsp;&bull; 0: unit_flag disabled;<br>&nbsp;&nbsp;&bull; 2: unit_flag enabled. After the hardware finishes executing the instruction, the unit flag bit is not reset;<br>&nbsp;&nbsp;&bull; 3: unitFlag enabled. After the hardware finishes executing the instruction, the unit flag bit is reset.<br>When this function is enabled, set the unit_flag value of both mmad instructions and cube move-out instructions to 2 or 3. |
| quant_pre_mode | Input | Quantization parameter in the preprocessing stage. For values, see [Description](#description). |
| relu_pre_mode | Input | ReLU mode control in the preprocessing stage. Values:<br>&nbsp;&nbsp;&bull; 0: ReLU disabled;<br>&nbsp;&nbsp;&bull; 1: Normal ReLU enabled;<br>&nbsp;&nbsp;&bull; 2: Scalar ReLU enabled;<br>&nbsp;&nbsp;&bull; 3: Vector ReLU enabled. |
| enable_channel_split | Input | Whether to enable channel split. Channel Split can be enabled only when both src and dst are float, and Channel Split and NZ2ND cannot be enabled at the same time.<br>&nbsp;&nbsp;&bull; false: disabled;<br>&nbsp;&nbsp;&bull; true: enabled. |
| enable_nz2nd | Input | Whether to enable NZ2ND.<br>&nbsp;&nbsp;&bull; false: disabled;<br>&nbsp;&nbsp;&bull; true: enabled. |
| quant_post | Input | Invalid parameter. You do not need to care about it. Pass in 0. |
| relu_post | Input | Invalid parameter. You do not need to care about it. Pass in 0. |
| clip_relu_post | Input | Invalid parameter. You do not need to care about it. Pass in false. |
| eltwise_op | Input | Invalid parameter. You do not need to care about it. Pass in 0. |
| eltwise_antq_en | Input | Invalid parameter. You do not need to care about it. Pass in false or 0. |
| c0_pad_en | Input | Invalid parameter. You do not need to care about it. Pass in false. |
| broadcast_en | Input | Invalid parameter. You do not need to care about it. Pass in false. |
| enable_nz2dn | Input | Whether to enable NZ2DN.<br>&nbsp;&nbsp;&bull; false: disabled;<br>&nbsp;&nbsp;&bull; true: enabled. |

## Return Value

None

## Pipeline Type

PIPE_FIX

## Constraints

- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../general_description_and_constraints.md#storage-unit-description).

## Examples

```cpp
// dst and src correspond to the output address of the destination operand and the input address of the source operand, respectively.
constexpr uint64_t total_length = 128 * 64;
__cbuf__ int32_t dst[total_length];
__cc__ int32_t src[total_length];
// The remaining input parameters are passed in with default values.
uint16_t n_size = 64;
uint16_t m_size = 128;
uint32_t dst_stride = 2048;
uint16_t src_stride = 128;
uint8_t enable_clip_relu_pre = 0;
uint8_t unit_flag_mode = 0;
uint64_t quant_pre_mode = QuantMode_t::NoQuant;
uint8_t relu_pre_mode = 0;
bool enable_channel_split = false;
bool enable_nz2nd = false;
uint64_t quant_post = 0;  // Invalid parameter
uint8_t relu_post = 0;  // Invalid parameter
bool clip_relu_post = false;  // Invalid parameter
uint8_t eltwise_op = 0;  // Invalid parameter
uint8_t eltwise_antq_en = 0;  // Invalid parameter
bool c0_pad_en = false;  // Invalid parameter
asc_copy_l0c2l1_sync(
    dst, src, n_size, m_size, dst_stride, src_stride, enable_clip_relu_pre, unit_flag_mode,
    quant_pre_mode, relu_pre_mode, enable_channel_split, enable_nz2nd, quant_post, relu_post,
    clip_relu_post, eltwise_op, eltwise_antq_en, c0_pad_en);
```
