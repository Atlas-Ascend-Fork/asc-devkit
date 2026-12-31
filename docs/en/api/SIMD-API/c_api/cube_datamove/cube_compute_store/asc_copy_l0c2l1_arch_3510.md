# asc_copy_l0c2l1 (NPU Architecture Version 3510)

<!-- md-trans-meta sourceCommit=8a541c62b3bdf9eeebb6afd47576ccea3b784ef6 translatedAt=2026-12-28T14:51:25.333Z pushedAt=2026-12-29T08:12:46.098Z nl=2 -->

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

The header file path is `"c_api/cube_datamove/cube_datamove.h"`.

Copies the cube calculation result from the L0C Buffer to the L1 Buffer. During the copy, real-time quantization, ReLU, Nz2ND format conversion, and channel split can be combined. The supported dtype combinations and parameters are subject to the function prototype.

The following figure shows the valid combinations, intermediate data types, and data paths of real-time quantization, real-time ReLU, real-time format conversion, real-time channel split, and real-time channel merge. The supported scenario combinations are distinguished by the line colors. In the figure, F32-\>F16 and F32-\>BF16 are Cast, and the rest are real-time scalar/tensor quantization modes.

**Figure 1** asc_copy_l0c2l1 real-time function combination

![](../../../../figures/C_API_L0C2L1_Function_Combination_950.png)

This API supports the combination of multiple real-time capabilities. The quantization parameters, activation parameters, channel parameters, and other registers must be preconfigured through the supporting APIs before this API is called to complete the copy.

- In Nz2ND format conversion scenarios, format conversion parameters must be preconfigured through [asc_set_l0c_copy_nz_para](../cube_store_aux_config/asc_set_l0c_copy_nz_para.md), and this must be combined with the `enable_nz2nd` parameter of this API.
- In Nz2DN format conversion scenarios, format conversion parameters must be preconfigured through [asc_set_l0c_copy_nz_para](../cube_store_aux_config/asc_set_l0c_copy_nz_para.md) and [asc_set_l0c_copy_channel_para](../cube_store_aux_config/asc_set_l0c_copy_channel_para.md), and this must be combined with the `enable_nz2dn` parameter of this API.
- In real-time scalar quantization mode, real-time scalar quantization parameters must be set through [asc_set_l0c_copy_prequant](../cube_store_aux_config/asc_set_l0c_copy_prequant.md), and this must be combined with the `quant_pre_mode` parameter of this API.
- In real-time tensor quantization mode, the start address of the tensor used for real-time tensor quantization must be set through [asc_set_l0c_copy_config](../cube_store_aux_config/asc_set_l0c_copy_config.md), where each element of the quantization tensor represents a quantization parameter, and this must be combined with the `quant_pre_mode` parameter of this API.
- In real-time activation mode, ReLU/Leaky ReLU activation parameters must be preconfigured through [asc_set_l0c_copy_relu_alpha](../cube_store_aux_config/asc_set_l0c_copy_relu_alpha.md) and [asc_set_l0c_copy_lrelu_alpha](../cube_store_aux_config/asc_set_l0c_copy_lrelu_alpha.md), and this must be combined with the `enable_clip_relu_pre` and `relu_pre_mode` parameters of this API.

The enumeration values supported by the quant_pre_mode quantization mode parameter are as follows:

- NoQuant: quantization is not enabled
- DEQF16: int32_t quantized into half, scalar quantization
- VDEQF16: int32_t quantized into half, tensor quantization
- REQ4: int32_t quantized into int4b_t, scalar quantization
- VREQ4: int32_t quantized into int4b_t, tensor quantization
- REQ8: int32_t quantized into int8_t/uint8_t, scalar quantization
- VREQ8: int32_t quantized into int8_t/uint8_t, tensor quantization
- QS322BF16_PRE: int32_t quantized into bfloat16_t, scalar quantization
- VQS322BF16_PRE: int32_t quantized into bfloat16_t, tensor quantization
- QF322F16_PRE: float quantized into half, scalar quantization
- VQF322F16_PRE: float quantized into half, tensor quantization
- QF322BF16_PRE: float quantized into bfloat16_t, scalar quantization
- VQF322BF16_PRE: float quantized into bfloat16_t, tensor quantization
- F322F16: float cast into half, cast mode is CAST_RINT
- F322BF16: float cast into bfloat16_t, cast mode is CAST_RINT
- QF322S4_PRE: float quantized into int4b_t, scalar quantization
- VQF322S4_PRE: float quantized into int4b_t, tensor quantization
- QF322B8_PRE: float quantized into int8_t/uint8_t, scalar quantization
- VQF322B8_PRE: float quantized into int8_t/uint8_t, tensor quantization
- QF322FP8_PRE: float quantized into fp8_e4m3fn_t, scalar quantization
- VQF322FP8_PRE: float quantized into fp8_e4m3fn_t, tensor quantization
- QF322HIF8_PRE: float quantized into hifloat8_t (Half to Away Round), scalar quantization
- VQF322HIF8_PRE: float quantized into hifloat8_t (Half to Away Round), tensor quantization
- QF322HIF8_PRE_HYBRID: float quantized into hifloat8_t (Hybrid Round), scalar quantization
- VQF322HIF8_PRE_HYBRID: float quantized into hifloat8_t (Hybrid Round), tensor quantization
- QF322F32_PRE: float quantized into float, scalar quantization. The precision can reach two thousandths but cannot reach two ten-thousandths.
- VQF322F32_PRE: float quantized into float, tensor quantization. The precision can reach two thousandths but cannot reach two ten-thousandths. Two ten-thousandths means that the error between each actual data and the true data does not exceed one ten-thousandth, and the total amount of data whose error exceeds one ten-thousandth does not exceed one ten-thousandth of the total data amount.

This API is only valid when executed on the AIC.

For the mode selection, coefficient preparation, and limitations of real-time processing, see [Real-time Quantization](../cube_store_key_features/accompanying_quantization.md), [Real-time ReLU](../cube_store_key_features/accompanying_relu.md), and [Scenario Combination](../cube_store_key_features/accompanying_quantization_and_relu_scenario_combination.md). Whether each feature can be combined is subject to the data types, modes, and constraints supported by this API.

## Prototype

```c
// Placeholder form
__aicore__ inline void asc_copy_l0c2l1(__cbuf__ <dst_dtype>* dst,
                                       __cc__ <src_dtype>* src,
                                       uint16_t n_size,
                                       uint16_t m_size,
                                       uint32_t dst_stride,
                                       uint16_t src_stride,
                                       asc_unit_flag_mode unit_flag_mode,
                                       asc_quant_mode quant_pre_mode,
                                       asc_relu_pre_mode relu_pre_mode,
                                       bool enable_channel_split,
                                       bool enable_nz2nd,
                                       bool enable_nz2dn,
                                       bool enable_clip_relu_pre)
```

### dtype Supported Data Types

src dtype and dst dtype support the following combinations:

- When `src_dtype` is `int32_t`, `dst_dtype` supports `int4b_t`, `int8_t`, `uint8_t`, `half`, `bfloat16_t`, and `int32_t`.
- When `src_dtype` is `float`, `dst_dtype` supports `int4b_t`, `int8_t`, `uint8_t`, `fp8_e4m3fn_t`, `hifloat8_t`, `half`, `bfloat16_t`, and `float`.

### Typical Function Prototype Example

```c
// Example: copy of int8_t type
__aicore__ inline void asc_copy_l0c2l1(__cbuf__ int8_t* dst,
                                       __cc__ int32_t* src,
                                       uint16_t n_size,
                                       uint16_t m_size,
                                       uint32_t dst_stride,
                                       uint16_t src_stride,
                                       asc_unit_flag_mode unit_flag_mode,
                                       asc_quant_mode quant_pre_mode,
                                       asc_relu_pre_mode relu_pre_mode,
                                       bool enable_channel_split,
                                       bool enable_nz2nd,
                                       bool enable_nz2dn,
                                       bool enable_clip_relu_pre)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|:-----------------|:------|:-----------------------------------|
| dst | Output | Destination operand, stored in the L1 Buffer. The data format is Nz, ND, or DN, and the start address must be 32-byte aligned. |
| src | Input | Source operand, stored in the L0C Buffer. The data format is Nz, and the start address must be 64-byte aligned. |
| n_size | Input | Size of the source Nz cube in the N direction. Value range: [1, 4095].<br>For Nz output scenarios:<br>&nbsp;&nbsp;&bull; If `enable_channel_split` is set to `true` to enable Channel Split, `n_size` must be a multiple of 8.<br>&nbsp;&nbsp;&bull; If Channel Split is not enabled, `n_size` must be a multiple of 16.<br>For ND output scenarios:<br>&nbsp;&nbsp;&bull; $n\_size\times\operatorname{sizeof}(dst\_dtype)$ must be a multiple of 32; if `dst_dtype` is set to `int4b_t`, `n_size` must be a multiple of 64.<br> |
| m_size | Input | Size of the source Nz cube in the M direction.<br>&nbsp;&nbsp;&bull; If Nz2ND is not enabled, value range: [1, 65535];<br>&nbsp;&nbsp;&bull; If Nz2ND is enabled, value range: [1, 8192].<br>&nbsp;&nbsp;&bull; For DN output scenarios: $m\_size\times\operatorname{sizeof}(dst\_dtype)$ must be a multiple of 32; if `dst_dtype` is set to `int4b_t`, `m_size` must be a multiple of 64.<br>  |
| dst_stride | Input | &nbsp;&nbsp;&bull; If Nz2ND is not enabled, dst_stride indicates the start address offset between adjacent Z layouts in the destination Nz cube. The value must not be 0. Unit: element.<br>&nbsp;&nbsp;&bull; If Nz2ND/Nz2DN is enabled, dst_stride indicates the number of elements in each row of the destination ND cube. The value must not be 0. Unit: element. The alignment constraints for different `dst_dtype` are as follows: `int4b_t` output must be a multiple of 64, 8-bit output must be a multiple of 32, 16-bit output must be a multiple of 16, and 32-bit output must be a multiple of 8.<br> |
| src_stride | Input | Start address offset between adjacent Z layouts in the source Nz cube. Value range: [0, 65535], in units of 64 bytes, that is, $16\times\operatorname{sizeof}(src\_dtype)$. |
| unit_flag_mode | Input | unit_flag is a fine-grained parallel feature of mmad instructions and cube move-out instructions. When this feature is enabled, the hardware moves out the calculation result each time a fractal is computed. The values are described as follows:<br>&nbsp;&nbsp;&bull; `asc_unit_flag_mode::DISABLE`: unit_flag is not enabled;<br>&nbsp;&nbsp;&bull; `asc_unit_flag_mode::ENABLE_KEEP`: unit_flag is enabled, and the hardware does not reset the unit flag bit after executing the instruction;<br>&nbsp;&nbsp;&bull; `asc_unit_flag_mode::ENABLE_UPDATE`: unitFlag is enabled, and the hardware resets the unit flag bit after executing the instruction.<br>When this feature is enabled, the unit_flag value of the mmad instruction and the cube move-out instruction must be set to `asc_unit_flag_mode::ENABLE_KEEP` or `asc_unit_flag_mode::ENABLE_UPDATE`.<br>For how to combine with compute instructions, see [UnitFlag](../../cube_compute/mmad_compute_key_features/UnitFlag.md). |
| quant_pre_mode | Input | Quantization parameter in the preprocessing stage. For values, see [Description](#description).<br>For the coefficient meaning and configuration steps, see [Real-time Quantization](../cube_store_key_features/accompanying_quantization.md). |
| relu_pre_mode | Input | ReLU mode control in the preprocessing stage. The values are as follows:<br>&nbsp;&nbsp;&bull; `asc_relu_pre_mode::NONE`: ReLU is not enabled;<br>&nbsp;&nbsp;&bull; `asc_relu_pre_mode::NORMAL`: Normal ReLU is enabled;<br>&nbsp;&nbsp;&bull; `asc_relu_pre_mode::SCALAR`: Scalar ReLU is enabled;<br>&nbsp;&nbsp;&bull; `asc_relu_pre_mode::VECTOR`: Vector ReLU is enabled.<br>For modes and configuration APIs, see [Real-time ReLU](../cube_store_key_features/accompanying_relu.md). |
| enable_channel_split | Input | Whether to enable channel split. Channel Split can be enabled only when both src and dst are float, and Channel Split and Nz2ND cannot be enabled simultaneously.<br>&nbsp;&nbsp;&bull; false: not enabled;<br>&nbsp;&nbsp;&bull; true: enabled.<br>For the feature and supported paths, see [F32 Channel Split](../cube_store_key_features/F32-Channel-Split.md). |
| enable_nz2nd | Input | Whether to enable Nz2ND.<br>&nbsp;&nbsp;&bull; false: not enabled;<br>&nbsp;&nbsp;&bull; true: enabled.<br>For the layout and stride examples, see [Nz2ND](../cube_store_key_features/NZ2ND.md); when format conversion is disabled, see [Nz2Nz](../cube_store_key_features/NZ2NZ.md). |
| enable_nz2dn | Input | Whether to enable Nz2DN.<br>&nbsp;&nbsp;&bull; false: not enabled;<br>&nbsp;&nbsp;&bull; true: enabled.<br>For the layout and configuration method, see [Nz2DN](../cube_store_key_features/NZ2DN.md). |
| enable_clip_relu_pre | Input | Whether to enable Clip ReLU. It must be used together with Normal ReLU, and quantization must be enabled. The values are as follows:<br>&nbsp;&nbsp;&bull; `false`: Clip ReLU is not enabled;<br>&nbsp;&nbsp;&bull; `true`: Clip ReLU is enabled (scalar mode). |

## Return Value

None

## Pipeline Type

PIPE_FIX

## Constraints

### General Constraints

- This API takes effect only on the AIC. Calls from non-AIC return directly.
- The `dst` start address must be 32-byte aligned (L1 Buffer alignment requirement); otherwise, the copy will be abnormal.
- The `src` start address must be 64-byte aligned (L0C Buffer alignment requirement, when `src` is `int32_t` or `float`); otherwise, the copy will be abnormal.
- If this instruction has data dependencies with other instructions, a [synchronization instruction](../../sync/overview.md#synchronization-control-overview) must be inserted to ensure that multiple instructions are serialized and to prevent abnormal data.
- L0C Buffer capacity upper limit: the total capacity of the L0C Buffer is 256 KB. The `src` offset plus the copy size must not exceed the boundary; otherwise, an exception is triggered.
- L1 Buffer capacity upper limit: the total capacity of the L1 Buffer is 512 KB. The `dst` offset plus the copy size must not exceed the boundary; otherwise, an exception is triggered.

### Real-time Conversion Constraints

- `n_size`, `m_size`, and `dst_stride` must be determined based on the dtype and function mode for the alignment constraint. For details, see the parameter description. Failure to meet the alignment constraint will cause the copy result to be inconsistent with expectations.
- The src and dst dtype combination must match the `quant_pre_mode` quantization mode; otherwise, the copy result will be inconsistent with expectations.
- `enable_channel_split` can be set to true only when the output dtype is `float` and the output is in Nz format.
- The quantization coefficients used in the quantization and activation modes must not be INF/NAN or denormalized numbers; otherwise, the quantization and activation results will be incorrect.
- When Nz2DN conversion is enabled, the source cube stride must be preconfigured through [asc_set_l0c_copy_channel_para](../cube_store_aux_config/asc_set_l0c_copy_channel_para.md), and the source cube stride must not be 0; otherwise, the copy will be abnormal.
- When Nz2DN conversion is enabled, UnitFlag can be enabled simultaneously only when the source cube stride configured through [asc_set_l0c_copy_channel_para](../cube_store_aux_config/asc_set_l0c_copy_channel_para.md) is 1.
- When `enable_clip_relu_pre` is set to Clip ReLU (scalar mode), it must be combined with `relu_pre_mode` and the quantization function.

## Examples

For the complete project example, see [data_copy_l0c2l1 example](../../../../../../../examples/02_simd_c_api/03_c_api/00_data_movement/data_copy_l0c2l1).

After saving the code as `examples.asc`, it can be compiled and run through the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

This example fixes `M=N=K=128`, generates the L0C Buffer result through MMAD, calls this API to convert it to ND format and copy it to the L1 Buffer, and then returns it to GM through UB to compare with the Golden result on the host side.

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng examples.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```cpp
#include <cstdint>
#include <cstdio>
#include <vector>
#include "acl/acl.h"
#include "c_api/asc_simd.h"

namespace {
constexpr uint32_t M = 128, N = 128, K = 128;
constexpr uint32_t ELEMENTS = M * N;
constexpr int64_t READY_FLAG = 11;

__global__ __mix__(1, 2) void CopyL0c2l1Kernel(
    __gm__ int8_t* a, __gm__ int8_t* b, __gm__ int32_t* output)
{
    asc_init();
    __cbuf__ int8_t a_l1[M * K], b_l1[N * K];
    __cbuf__ int32_t output_l1[ELEMENTS];
    __ca__ int8_t a_l0[M * K];
    __cb__ int8_t b_l0[K * N];
    __cc__ int32_t c_l0[ELEMENTS];
    __ubuf__ int32_t* output_ub = reinterpret_cast<__ubuf__ int32_t*>(0);
    if ASC_IS_AIC {
        asc_set_gm2l1_nz_para(1, 1, M, 0);
        asc_copy_gm2l1_nd2nz(a_l1, a, K, asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, M, K, 0, false);
        asc_set_gm2l1_nz_para(1, 1, K, 0);
        asc_copy_gm2l1_nd2nz(b_l1, b, K, asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, N, K, 0, false);
        asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
        asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
        asc_copy_l12l0a(a_l0, a_l1, 0, 0, M / 16, K / 32, M / 16, M / 16);
        asc_copy_l12l0b(b_l0, b_l1, 0, 0, N / 16, K / 32, N / 16, N / 16);
        asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
        asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);
        asc_mmad(c_l0, a_l0, b_l0, M, K, N, asc_unit_flag_mode::DISABLE, true, false, true);
        asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
        asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);
        asc_set_l0c_copy_nz_para(1, 0, 0);
        asc_copy_l0c2l1(output_l1, c_l0, N, M, N, M, asc_unit_flag_mode::DISABLE,
            asc_quant_mode::NoQuant, asc_relu_pre_mode::NONE, false, true, false, false);
        asc_sync_notify(PIPE_FIX, PIPE_MTE1, EVENT_ID0);
        asc_sync_wait(PIPE_FIX, PIPE_MTE1, EVENT_ID0);
        asc_copy_l12ub(output_ub, output_l1, 0, 1, ELEMENTS * sizeof(int32_t) / 32, 0, 0);
        asc_sync_pipe(PIPE_MTE1);
        asc_sync_block_arrive(PIPE_MTE1, READY_FLAG);
    }
    if ASC_IS_AIV {
        asc_sync_block_wait(PIPE_MTE3, READY_FLAG);
        if (asc_get_sub_block_id() == 0)
            asc_copy_ub2gm_align(output, output_ub, ELEMENTS * sizeof(int32_t));
    }
    asc_sync();
}
} // namespace

int main()
{
    std::vector<int8_t> a(M * K), b(N * K);
    std::vector<int32_t> output(ELEMENTS), golden(ELEMENTS);
    for (uint32_t r = 0; r < M; ++r) for (uint32_t k = 0; k < K; ++k)
        a[r * K + k] = static_cast<int8_t>(static_cast<int32_t>((r + 2 * k) % 5) - 2);
    for (uint32_t c = 0; c < N; ++c) for (uint32_t k = 0; k < K; ++k)
        b[c * K + k] = static_cast<int8_t>(static_cast<int32_t>((3 * c + k) % 5) - 2);
    for (uint32_t r = 0; r < M; ++r) for (uint32_t c = 0; c < N; ++c)
        for (uint32_t k = 0; k < K; ++k) golden[r * N + c] += a[r * K + k] * b[c * K + k];
    aclInit(nullptr); aclrtSetDevice(0);
    int8_t *ad = nullptr, *bd = nullptr; int32_t* od = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&ad), a.size(), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&bd), b.size(), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&od), output.size() * sizeof(int32_t), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(ad, a.size(), a.data(), a.size(), ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(bd, b.size(), b.data(), b.size(), ACL_MEMCPY_HOST_TO_DEVICE);
    CopyL0c2l1Kernel<<<1, 0>>>(ad, bd, od);
    const aclError ret = aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(int32_t), od,
        output.size() * sizeof(int32_t), ACL_MEMCPY_DEVICE_TO_HOST);
    const bool passed = ret == ACL_SUCCESS && output == golden;
    std::printf("M=%u N=%u K=%u asc_copy_l0c2l1=%s\n", M, N, K, passed ? "PASS" : "FAIL");
    aclrtFree(ad); aclrtFree(bd); aclrtFree(od); aclrtResetDevice(0); aclFinalize();
    return passed ? 0 : 1;
}
```
