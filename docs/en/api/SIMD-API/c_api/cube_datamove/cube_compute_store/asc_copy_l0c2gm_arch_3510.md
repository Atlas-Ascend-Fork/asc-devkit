# asc_copy_l0c2gm (NPU Architecture Version 3510)

<!-- md-trans-meta sourceCommit=f005694a7036197d0376f802915216f4deefb348 translatedAt=2026-12-28T14:50:57.119Z pushedAt=2026-12-29T08:12:46.099Z nl=2 -->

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

Transfers the cube computation result from the L0C Buffer to Global Memory. During the transfer, it can simultaneously support combinations of capabilities such as real-time quantization, real-time activation, and real-time format conversion (Nz2ND/Nz2DN).

The following figure shows the valid combinations, intermediate data types, and data paths of real-time quantization, real-time ReLU, real-time format conversion, real-time channel split, and real-time channel merge. The supported scenario combinations are distinguished by the colors of the connecting lines. In the figure, F32-\>F16 and F32-\>BF16 are Cast, and the rest are real-time scalar/tensor quantize modes.

**Figure 1** asc_copy_l0c2gm real-time function combination

![](../../../../figures/C_API_L0C2GM_Function_Combination_950.png)

This API supports combinations of multiple real-time capabilities. The quantize parameters, activation parameters, channel parameters, and other registers must be preconfigured through the companion APIs before calling this API to complete the transfer.

- In Nz2ND format conversion scenarios, format conversion parameters must be preconfigured through [asc_set_l0c_copy_nz_para](../cube_store_aux_config/asc_set_l0c_copy_nz_para.md), and this API's `enable_nz2nd` must be used together;
- In Nz2DN format conversion scenarios, format conversion parameters must be preconfigured through [asc_set_l0c_copy_nz_para](../cube_store_aux_config/asc_set_l0c_copy_nz_para.md) and [asc_set_l0c_copy_channel_para](../cube_store_aux_config/asc_set_l0c_copy_channel_para.md), and this API's `enable_nz2dn` must be used together;
- In real-time scalar quantize mode, real-time scalar quantize parameters must be set through [asc_set_l0c_copy_prequant](../cube_store_aux_config/asc_set_l0c_copy_prequant.md), and this API's `quant_pre_mode` must be used together;
- In real-time tensor quantize mode, the start address of the tensor used for real-time tensor quantization must be set through [asc_set_l0c_copy_config](../cube_store_aux_config/asc_set_l0c_copy_config.md), where each element of the quantize tensor represents a quantize parameter, and this API's `quant_pre_mode` must be used together;
- In real-time activation mode, ReLU/Leaky ReLU activation parameters must be preconfigured through [asc_set_l0c_copy_relu_alpha](../cube_store_aux_config/asc_set_l0c_copy_relu_alpha.md) and [asc_set_l0c_copy_lrelu_alpha](../cube_store_aux_config/asc_set_l0c_copy_lrelu_alpha.md), and this API's `enable_clip_relu_pre` and `relu_pre_mode` must be used together;

The enum values supported by the `quant_pre_mode` quantize mode parameter are as follows:

- NoQuant: quantize function disabled.
- DEQF16: int32_t quantized to half, scalar quantization.
- VDEQF16: int32_t quantized to half, tensor quantization.
- REQ4: int32_t quantized to int4b_t, scalar quantization.
- VREQ4: int32_t quantized to int4b_t, tensor quantization.
- REQ8: int32_t quantized to int8_t/uint8_t, scalar quantization.
- VREQ8: int32_t quantized to int8_t/uint8_t, tensor quantization.
- QS322BF16_PRE: int32_t quantized to bfloat16_t, scalar quantization.
- VQS322BF16_PRE: int32_t quantized to bfloat16_t, tensor quantization.
- QF322F16_PRE: float quantized to half, scalar quantization.
- VQF322F16_PRE: float quantized to half, tensor quantization.
- QF322BF16_PRE: float quantized to bfloat16_t, scalar quantization.
- VQF322BF16_PRE: float quantized to bfloat16_t, tensor quantization.
- F322F16: float cast to half, with cast mode CAST_RINT.
- F322BF16: float cast to bfloat16_t, with cast mode CAST_RINT.
- QF322S4_PRE: float quantized to int4b_t, scalar quantization.
- VQF322S4_PRE: float quantized to int4b_t, tensor quantization.
- QF322B8_PRE: float quantized to int8_t/uint8_t, scalar quantization.
- VQF322B8_PRE: float quantized to int8_t/uint8_t, tensor quantization.
- QF322FP8_PRE: float quantized to fp8_e4m3fn_t, scalar quantization.
- VQF322FP8_PRE: float quantized to fp8_e4m3fn_t, tensor quantization.
- QF322HIF8_PRE: float quantized to hifloat8_t (Half to Away Round), scalar quantization.
- VQF322HIF8_PRE: float quantized to hifloat8_t (Half to Away Round), tensor quantization.
- QF322HIF8_PRE_HYBRID: float quantized to hifloat8_t (Hybrid Round), scalar quantization.
- VQF322HIF8_PRE_HYBRID: float quantized to hifloat8_t (Hybrid Round), tensor quantization.
- QF322F32_PRE: float quantized to float, scalar quantization. The precision can reach two-thousandths but cannot reach two ten-thousandths.
- VQF322F32_PRE: float quantized to float, tensor quantization. The precision can reach two-thousandths but cannot reach two ten-thousandths.

This API is valid only when executed on the AIC.

For mode selection, coefficient preparation, and limitations of real-time processing, see [real-time quantization](../cube_store_key_features/accompanying_quantization.md), [real-time ReLU](../cube_store_key_features/accompanying_relu.md), and [scenario combination](../cube_store_key_features/accompanying_quantization_and_relu_scenario_combination.md). Whether features can be combined depends on the data types, modes, and constraints supported by this API.

## Prototype

```c
__aicore__ inline void asc_copy_l0c2gm(__gm__ <dst_dtype>* dst,
                                       __cc__ <src_dtype>* src,
                                       uint16_t n_size,
                                       uint16_t m_size,
                                       uint32_t dst_stride,
                                       uint16_t src_stride,
                                       asc_store_l2_cache_mode l2_cache_mode,
                                       asc_unit_flag_mode unit_flag_mode,
                                       asc_quant_mode quant_pre_mode,
                                       asc_relu_pre_mode relu_pre_mode,
                                       bool enable_channel_split,
                                       bool enable_nz2nd,
                                       bool enable_nz2dn,
                                       bool enable_clip_relu_pre)
```

### Supported Data Types for dtype

src dtype and dst dtype support the following combinations:

- When `src_dtype` is `int32_t`, `dst_dtype` supports `int4b_t`, `int8_t`, `uint8_t`, `half`, `bfloat16_t`, and `int32_t`.
- When `src_dtype` is `float`, `dst_dtype` supports `int4b_t`, `int8_t`, `uint8_t`, `hifloat8_t`, `fp8_e4m3fn_t`, `half`, `bfloat16_t`, and `float`.

### Typical Prototype Example

```c
// Example: Convert float data to bfloat16_t and then transfer it.
__aicore__ inline void asc_copy_l0c2gm(__gm__ bfloat16_t* dst,
                                       __cc__ float* src,
                                       uint16_t n_size,
                                       uint16_t m_size,
                                       uint32_t dst_stride,
                                       uint16_t src_stride,
                                       asc_store_l2_cache_mode l2_cache_mode,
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

| Parameter | Input/Output | Meaning |
|---|---|---|
| dst | Output | Destination operand, stored in GM. The start address must be 1-byte aligned. |
| src | Input | Source operand, stored in the L0C Buffer. The start address must be 64-byte aligned. |
| n_size | Input | Size of the source Nz cube in the N direction, ranging from $[1, 2^{12}-1]$.<br>For Nz output scenarios:<br>&nbsp;&nbsp;&bull; If `enable_channel_split` is set to `true` to enable Channel Split, `n_size` must be a multiple of 8.<br>&nbsp;&nbsp;&bull; If Channel Split is disabled, `n_size` must be a multiple of 16.<br>For ND output scenarios:<br>&nbsp;&nbsp;&bull; If `dst_dtype` is set to `int4b_t`, `n_size` must be a multiple of 2.<br> |
| m_size | Input | Size of the source Nz cube in the M direction, ranging from $[1, 2^{16}-1]$.<br>For DN output scenarios:<br>&nbsp;&nbsp;&bull; If `dst_dtype` is set to `int4b_t`, `m_size` must be a multiple of 2.<br> |
| dst_stride | Input | Destination cube stride, ranging from $[1, 2^{32}-1]$.<br>&nbsp;&nbsp;&bull; If Nz2ND is disabled, `dst_stride` indicates the start address offset between adjacent Z layouts in the destination Nz cube, in elements.<br>&nbsp;&nbsp;&bull; If Nz2ND/Nz2DN is enabled, `dst_stride` indicates the number of elements in each row of the destination ND/DN cube, in elements.<br>For output scenarios where `dst_dtype` is set to `int4b_t`, `dst_stride` must be a multiple of 2. |
| src_stride | Input | Start address offset between adjacent Z layouts in the source Nz cube, in units of 64 bytes, that is, $16\times\operatorname{sizeof}(T)$, where $T$ is the data type of `src`. Ranging from $[0, 2^{16}-1]$. |
| l2_cache_mode | Input | Configures the management policy for output GM data in the L2 Cache. Only `asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM`, `asc_store_l2_cache_mode::NORMAL_LAST_VICTIM`, `asc_store_l2_cache_mode::NORMAL_PERSISTENT`, and `asc_store_l2_cache_mode::NOTALLOC_CLEAN` are supported. |
| unit_flag_mode | Input | UnitFlag is a fine-grained parallel feature for MMAD instructions and cube transfer-out instructions. When enabled, the computation result is transferred out as soon as the hardware finishes computing each fractal. The values are described as follows:<br>&nbsp;&nbsp;&bull; `asc_unit_flag_mode::DISABLE`: UnitFlag is disabled.<br>&nbsp;&nbsp;&bull; `asc_unit_flag_mode::ENABLE_KEEP`: UnitFlag is enabled. After the hardware finishes executing the instruction, the unit flag bit is not reset.<br>&nbsp;&nbsp;&bull; `asc_unit_flag_mode::ENABLE_UPDATE`: UnitFlag is enabled. After the hardware finishes executing the instruction, the unit flag bit is reset.<br>When this feature is enabled, the UnitFlag value of MMAD instructions and cube transfer-out instructions must be set to `asc_unit_flag_mode::ENABLE_KEEP` or `asc_unit_flag_mode::ENABLE_UPDATE`.<br>For how to use it with compute instructions, see [UnitFlag](../../cube_compute/mmad_compute_key_features/UnitFlag.md). |
| quant_pre_mode | Input | Quantize mode in the preprocessing stage. For values, see [Description](#description).<br>For coefficient meanings and configuration steps, see [real-time quantization](../cube_store_key_features/accompanying_quantization.md). |
| relu_pre_mode | Input | ReLU mode control in the preprocessing stage. The values are as follows:<br>&nbsp;&nbsp;&bull; `asc_relu_pre_mode::NONE`: ReLU is disabled.<br>&nbsp;&nbsp;&bull; `asc_relu_pre_mode::NORMAL`: Normal ReLU is enabled.<br>&nbsp;&nbsp;&bull; `asc_relu_pre_mode::SCALAR`: Scalar ReLU is enabled.<br>&nbsp;&nbsp;&bull; `asc_relu_pre_mode::VECTOR`: Vector ReLU is enabled.<br><br>For modes and configuration APIs, see [real-time ReLU](../cube_store_key_features/accompanying_relu.md). |
| enable_channel_split | Input | Whether to enable channel split. It can be enabled only when both `src_dtype` and `dst_dtype` are `float` and the output is in Nz format.<br>&nbsp;&nbsp;&bull; `false`: Disabled.<br>&nbsp;&nbsp;&bull; `true`: Enabled.<br><br>For the feature and supported paths, see [F32 Channel Split](../cube_store_key_features/F32-Channel-Split.md). |
| enable_nz2nd | Input | Nz2ND format conversion enable.<br>&nbsp;&nbsp;&bull; `false`: Disables Nz2ND conversion.<br>&nbsp;&nbsp;&bull; `true`: Enables Nz2ND conversion.<br><br>For the layout and stride examples, see [Nz2ND](../cube_store_key_features/NZ2ND.md); when format conversion is disabled, see [Nz2Nz](../cube_store_key_features/NZ2NZ.md). |
| enable_nz2dn | Input | Nz2DN format conversion enable.<br>&nbsp;&nbsp;&bull; `false`: Disables Nz2DN conversion.<br>&nbsp;&nbsp;&bull; `true`: Enables Nz2DN conversion.<br><br>For the layout and configuration method, see [Nz2DN](../cube_store_key_features/NZ2DN.md). |
| enable_clip_relu_pre | Input | Whether to enable Clip ReLU. It must be used with Normal ReLU and requires the quantize function to be enabled. The values are as follows:<br>&nbsp;&nbsp;&bull; `false`: Clip ReLU is disabled.<br>&nbsp;&nbsp;&bull; `true`: Clip ReLU is enabled (scalar mode).<br> |

## Return Value

None

## Pipeline Type

PIPE_FIX

## Constraints

### General Constraints

- If this API is not called on the AIC, it returns directly.
- The `src` start address must be 64-byte aligned; otherwise, a transfer exception will occur.
- The `dst` start address must be 1-byte aligned; otherwise, a transfer exception will occur.
- If this instruction has data dependencies with other instructions, insert a [synchronization instruction](../../sync/overview.md#synchronization-control-overview) to ensure that multiple instructions are serialized and prevent abnormal data.
- L0C Buffer capacity limit: The total L0C Buffer capacity is 256 KB. The sum of the src offset and the transfer size must not exceed the L0C Buffer capacity; otherwise, a source address out-of-bounds exception is triggered.
- An Nz cube uses 16×16 elements as a basic fractal. In boundary fractals, data beyond the range specified by `n_size` or `m_size` is not part of the valid transfer result.

<!-- npu="950" id9 -->
- For Ascend 950PR&950DT products, this API does not support accessing host memory through PCIe (Peripheral Component Interconnect Express).
<!-- end id9 -->

### Real-time Conversion Constraints

- The alignment constraints for `n_size`, `m_size`, and `dst_stride` must be determined based on the dtype and function mode. For details, see Parameters. Failing to meet the alignment constraints will cause the transfer result to be unexpected.
- The src and dst dtype combination must match the `quant_pre_mode` quantize mode; otherwise, the transfer result will be unexpected.
- `enable_channel_split` can be set to true only when the output dtype is `float` and the output is in Nz format.
- The quantize coefficients used in quantize and activation modes must not be INF/NAN or denormalized numbers; otherwise, the quantize and activation results will be incorrect.
- When Nz2DN conversion is enabled, the source cube stride must be preconfigured through [asc_set_l0c_copy_channel_para](../cube_store_aux_config/asc_set_l0c_copy_channel_para.md), and the source cube stride must not be 0; otherwise, a transfer exception will occur.
- When Nz2DN conversion is enabled, UnitFlag can be enabled simultaneously only when the source cube stride is configured to 1 through [asc_set_l0c_copy_channel_para](../cube_store_aux_config/asc_set_l0c_copy_channel_para.md).
- When `enable_clip_relu_pre` is set to Clip ReLU (scalar mode), it must be used with `relu_pre_mode` and the quantize function.

## Examples

For the complete project example, see [data_copy_l0c2gm example](../../../../../../../examples/02_simd_c_api/03_c_api/00_data_movement/data_copy_l0c2gm).

After saving the code as `examples.asc`, it can be compiled and run through the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

This example occupies 32 KB L1 Buffer, 16 KB L0A Buffer, 16 KB L0B Buffer, and 64 KB L0C Buffer, and uses `EVENT_ID0` for pipeline synchronization.

<!-- npu="950" id8 -->
Taking Ascend 950PR&950DT products (corresponding to NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng examples.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "acl/acl.h"

namespace {
constexpr uint32_t M = 128;
constexpr uint32_t K = 128;
constexpr uint32_t N = 128;
constexpr uint32_t ELEMENTS = M * N;
constexpr uint32_t CUBE_M = 16;
constexpr uint32_t CUBE_K = 32;

__global__ __cube__ void AscCopyL0c2gmKernel(__gm__ int8_t* a, __gm__ int8_t* b,
    __gm__ int32_t* output)
{
    asc_init();
    __cbuf__ int8_t a_l1[M * K], b_l1[N * K];
    __ca__ int8_t a_l0[M * K];
    __cb__ int8_t b_l0[K * N];
    __cc__ int32_t c_l0[ELEMENTS];

    // Convert the two 128x128 ND inputs to the Nz layout required by MMAD.
    asc_set_gm2l1_nz_para(1, 1, 128, 0);
    asc_copy_gm2l1_nd2nz(a_l1, a, K, asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, M, K, 0, false);
    asc_set_gm2l1_nz_para(1, 1, 128, 0);
    asc_copy_gm2l1_nd2nz(b_l1, b, K, asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, N, K, 0, false);
    asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);

    // Transfer matrices A and B from the L1 Buffer to the L0A Buffer and L0B Buffer.
    asc_copy_l12l0a(a_l0, a_l1, 0, 0, M / CUBE_M, K / CUBE_K, M / CUBE_M, M / CUBE_M);
    asc_copy_l12l0b(b_l0, b_l1, 0, 0, N / CUBE_M, K / CUBE_K, N / CUBE_M, N / CUBE_M);
    asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
    asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);

    // Execute the 128x128x128 cube multiplication and write the result to the L0C Buffer.
    asc_mmad(c_l0, a_l0, b_l0, M, K, N, asc_unit_flag_mode::DISABLE, true, false, true);
    asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
    asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);

    // Convert the Nz result in the L0C Buffer to the contiguous ND format and transfer it out to GM.
    asc_set_l0c_copy_nz_para(1, 0, 0);
    asc_copy_l0c2gm(output, c_l0, N, M, N, M, asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM,
        asc_unit_flag_mode::DISABLE, asc_quant_mode::NoQuant, asc_relu_pre_mode::NONE,
        false, true, false, false);
    asc_sync_pipe(PIPE_FIX);
}

template <typename T>
void PrintRow(const char* label, const std::vector<T>& data)
{
    std::cout << label << ':';
    for (uint32_t i = 0; i < 8; ++i) {
        std::cout << ' ' << +data[i];
    }
    std::cout << " ..." << std::endl;
}
} // namespace

int main()
{
    std::vector<int8_t> a(M * K), b(N * K);
    std::vector<int32_t> output(ELEMENTS), golden(ELEMENTS);
    // Construct asymmetric inputs and compute the golden result on the host side.
    for (uint32_t row = 0; row < M; ++row) {
        for (uint32_t k = 0; k < K; ++k) {
            a[row * K + k] = static_cast<int8_t>(static_cast<int32_t>((row + 2 * k) % 5) - 2);
        }
    }
    for (uint32_t col = 0; col < N; ++col) {
        for (uint32_t k = 0; k < K; ++k) {
            b[col * K + k] = static_cast<int8_t>(static_cast<int32_t>((3 * col + k) % 5) - 2);
        }
    }
    for (uint32_t row = 0; row < M; ++row) {
        for (uint32_t col = 0; col < N; ++col) {
            for (uint32_t k = 0; k < K; ++k) {
                golden[row * N + col] += a[row * K + k] * b[col * K + k];
            }
        }
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    int8_t *a_device = nullptr, *b_device = nullptr;
    int32_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&a_device), a.size(), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&b_device), b.size(), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), output.size() * sizeof(int32_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(a_device, a.size(), a.data(), a.size(), ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(b_device, b.size(), b.data(), b.size(), ACL_MEMCPY_HOST_TO_DEVICE);
    AscCopyL0c2gmKernel<<<1, 0>>>(a_device, b_device, output_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(int32_t), output_device,
        output.size() * sizeof(int32_t), ACL_MEMCPY_DEVICE_TO_HOST);

    PrintRow("Output row 0", output);
    PrintRow("Golden row 0", golden);
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_copy_l0c2gm result is correct."
                         : "[Failed] asc_copy_l0c2gm result mismatch.") << std::endl;

    aclrtFree(a_device);
    aclrtFree(b_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
