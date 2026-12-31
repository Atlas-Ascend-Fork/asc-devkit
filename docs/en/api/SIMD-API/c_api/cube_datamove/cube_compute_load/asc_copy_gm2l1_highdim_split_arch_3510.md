# asc_copy_gm2l1 (NPU Architecture Version 3510, High-Dimensional Sharding Data Movement)

<!-- md-trans-meta sourceCommit=f005694a7036197d0376f802915216f4deefb348 translatedAt=2026-12-28T14:44:14.887Z pushedAt=2026-12-29T08:12:46.086Z nl=2 -->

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
<!-- npu="910" id4 -->
- Atlas training products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="310b" id7 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id7 -->

## Description

The header file path is `"c_api/cube_datamove/cube_datamove.h"`.

Moves data from Global Memory to L1 Buffer, keeping the format and content unchanged during data movement. High-dimensional split means that non-contiguous movement can be achieved by configuring movement parameters such as the number of data blocks, the length of a single data block, and address offsets. In addition, this API supports inserting or removing padding at 32-byte granularity in channel padding mode during the movement. The padding value must be set through [asc_set_gm2l1_padding](../cube_load_aux_config/asc_set_gm2l1_padding.md).

This API takes effect only when executed on the AIC.

For the data layout before movement, see [Key Fractal Format Details](../../cube_compute/cube_compute_fractal_intro/key_fractal_format_details.md). For address alignment and movement granularity requirements, see [Cube Compute Input Movement Constraints](cube_compute_input_move_constraint.md), and use them together with the parameters and constraint description of this API.

## Prototype

### High-Dimensional Split Data Movement

```c
__aicore__ inline void asc_copy_gm2l1(__cbuf__ void* dst, __gm__ void* src, uint32_t n_burst,
                                      uint32_t len_burst, asc_channel_pad_mode pad_mode, uint64_t src_stride,
                                      uint32_t dst_stride)
```

## Parameters

### High-Dimensional Split Data Movement

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Destination operand, stored in L1 Buffer. The destination address must be 32-byte aligned. |
| src | Input | Source operand, stored in GM. The start address must be 1-byte aligned. |
| n_burst | Input | Number of data blocks to move. Value range: [1, $2^{17}-1$]. |
| len_burst | Input | Length of each data block to move, in 32-byte units. Value range: [1, $2^{17}-1$]. |
| pad_mode | Input | Channel padding mode indicated by the [asc_channel_pad_mode](../../defs/enum/asc_channel_pad_mode.md) enumeration value. |
| src_stride | Input | Interval between adjacent data blocks of the source operand (that is, the difference between the start address of the previous data block and the start address of the next data block). Value range: [0, $2^{36}-1$], in 32-byte units.<br>&nbsp;&nbsp;&bull; When n_burst = 1, `src_stride` is meaningless. Setting it to 0 is sufficient. |
| dst_stride | Input | Interval between adjacent data blocks of the destination operand (that is, the difference between the start address of the previous data block and the start address of the next data block). Value range: [0, $2^{17}-1$], in 32-byte units.<br>&nbsp;&nbsp;&bull; When n_burst = 1, `dst_stride` is meaningless. Setting it to 0 is sufficient. |

- For the scenario where `pad_func_mode` is set to the padding data mode:
  - In padding mode, the length of each data block to move, `len_burst`, must be set to `1`. After padding in each padding mode, the length of each data block is 32 bytes.
  - In padding mode, moving one data block reads only 1/2/4/8/16 bytes of data from the source operand GM, corresponding in sequence to the five padding modes.
  - Each data block movement reads contiguously from the source operand GM. Setting `src_stride` to `0` is sufficient.
- For the scenario where `pad_func_mode` is set to the delete data mode:
  - For one data block movement from the source operand, the data read is `len_burst * 32` bytes, and the actual data written to the destination operand is `len_burst * 4/8/16` bytes, corresponding in sequence to the three delete modes.
  - Each data block movement writes contiguously to the destination operand L1 Buffer. Setting `dst_stride` to `0` is sufficient.

## Return Value

None

## Pipeline Type

PIPE_MTE2

## Constraints

### General Constraints

- This API takes effect only on the AIC. Calls from non-AIC return directly.
- The `dst` start address must be 32-byte aligned (L1 Buffer alignment requirement). Otherwise, data movement exceptions occur.
- The `src` start address must be 1-byte aligned (Global Memory alignment requirement). Otherwise, data movement exceptions occur.
- If this instruction has data dependencies with other instructions, insert a [synchronization instruction](../../sync/overview.md#synchronization-control-overview) to serialize multiple instructions and prevent abnormal data.
- L1 Buffer capacity limit: The total L1 Buffer capacity is 512 KB. The sum of the dst offset and the movement size must not exceed the boundary. Otherwise, an exception is triggered.

<!-- npu="950" id9 -->
- For Ascend 950PR&950DT products, this API does not support accessing host memory through PCIe (Peripheral Component Interconnect Express).
<!-- end id9 -->

### High-Dimensional Split Data Movement Constraints

- The value range of `n_burst` is [1, $2^{17}-1$]. Values outside the value range are truncated, causing unexpected data movement results.
- The value range of `len_burst` is [1, $2^{17}-1$]. Values outside the value range are truncated, causing unexpected data movement results.
- The value range of `src_stride` is [0, $2^{36}-1$]. Values outside the value range are truncated, causing unexpected data movement results.
- The value range of `dst_stride` is [0, $2^{17}-1$]. Values outside the value range are truncated, causing unexpected data movement results.

## Examples

After saving the code as `examples.asc`, compile and run it with the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng examples.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

In the sample, the shapes of matrices A, B, and C are all [128,128], and the shape of the Bias matrix is [1,128]. Bias is moved from GM to L1 Buffer as two 256-byte blocks through the high-dimensional split movement API, and then moved to the BiasTable Buffer by calling [asc_copy_l12bt](asc_copy_l12bt_arch_3510.md). Finally, MMAD completes the `A × B + Bias` computation. The sample occupies 64.5 KB of L1 Buffer, 32 KB of L0A Buffer, 32 KB of L0B Buffer, 64 KB of L0C Buffer, and 512 bytes of BiasTable Buffer on a single core. The sample reuses `EVENT_ID0` in sequence to complete the synchronization from MTE2 to MTE1, MTE1 to M, and M to FIX.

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
constexpr uint32_t A_ELEMENTS = M * K;
constexpr uint32_t B_ELEMENTS = N * K;
constexpr uint32_t C_ELEMENTS = M * N;
constexpr uint32_t BIAS_ELEMENTS = N;
constexpr uint32_t CUBE = 16;
constexpr uint16_t HALF_ONE = 0x3c00;
constexpr uint16_t HALF_NEG_ONE = 0xbc00;
constexpr uint32_t BIAS_BLOCK_BYTES = 256;
constexpr uint32_t BIAS_BLOCKS = 2;
constexpr uint32_t BIAS_BLOCK_LEN = BIAS_BLOCK_BYTES / 32;

__global__ __cube__ void AscCopyGm2l1HighdimBiasKernel(
    __gm__ uint16_t* a, __gm__ uint16_t* b, __gm__ float* bias, __gm__ float* output)
{
    asc_init();
    __cbuf__ half a_l1[A_ELEMENTS], b_l1[B_ELEMENTS];
    __cbuf__ float bias_l1[BIAS_ELEMENTS];
    __ca__ half a_l0[A_ELEMENTS];
    __cb__ half b_l0[B_ELEMENTS];
    __cc__ float c_l0[C_ELEMENTS];

    asc_set_gm2l1_nz_para(1, 1, 128, 0);
    asc_copy_gm2l1_nd2nz(a_l1, reinterpret_cast<__gm__ half*>(a), K * sizeof(half), asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, M, K, 0, false);
    asc_set_gm2l1_nz_para(1, 1, 128, 0);
    asc_copy_gm2l1_nd2nz(b_l1, reinterpret_cast<__gm__ half*>(b), K * sizeof(half), asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, N, K, 0, false);

    // The 1 x 128 data of Bias is split into two 256-byte blocks and moved from GM to L1 Buffer. Alternatively, a 512-byte block can be moved contiguously in one operation.
    asc_copy_gm2l1(reinterpret_cast<__cbuf__ void*>(bias_l1), reinterpret_cast<__gm__ void*>(bias), BIAS_BLOCKS,
        BIAS_BLOCK_LEN, asc_channel_pad_mode::NONE, BIAS_BLOCK_LEN, BIAS_BLOCK_LEN);
    asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);

    asc_copy_l12l0a(a_l0, a_l1, 0, 0, M / CUBE, K / CUBE, M / CUBE, M / CUBE);
    asc_copy_l12l0b(b_l0, b_l1, 0, 0, N / CUBE, K / CUBE, N / CUBE, N / CUBE);
    asc_copy_l12bt(0, bias_l1, BIAS_ELEMENTS * sizeof(float));
    asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
    asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);

    // Read Bias from the BiasTable Buffer to initialize matrix C, and then execute the A x B + Bias computation.
    asc_mmad(c_l0, a_l0, b_l0, M, K, N, asc_unit_flag_mode::DISABLE, false, true, false);
    asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
    asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);
    asc_set_l0c_copy_nz_para(1, 0, 0);
    asc_copy_l0c2gm(output, c_l0, N, M, N, M, asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM,
        asc_unit_flag_mode::DISABLE, QuantMode_t::NoQuant, asc_relu_pre_mode::NONE, false, true, false, false);
    asc_sync();
}

uint16_t ToHalfBits(int32_t value)
{
    return value > 0 ? HALF_ONE : (value < 0 ? HALF_NEG_ONE : 0);
}

void PrintRow(const char* label, const std::vector<float>& data)
{
    std::cout << label << ':';
    for (uint32_t i = 0; i < 8; ++i) std::cout << ' ' << data[i];
    std::cout << " ..." << std::endl;
}
} // namespace

int main()
{
    std::vector<uint16_t> a(A_ELEMENTS), b(B_ELEMENTS);
    std::vector<float> bias(BIAS_ELEMENTS), output(C_ELEMENTS), golden(C_ELEMENTS);
    for (uint32_t row = 0; row < M; ++row) {
        for (uint32_t k = 0; k < K; ++k) {
            const int32_t value = static_cast<int32_t>((row + 2 * k) % 3) - 1;
            a[row * K + k] = ToHalfBits(value);
        }
    }
    for (uint32_t col = 0; col < N; ++col) {
        for (uint32_t k = 0; k < K; ++k) {
            const int32_t value = static_cast<int32_t>((2 * k + col) % 3) - 1;
            b[col * K + k] = ToHalfBits(value);
        }
        bias[col] = static_cast<float>(static_cast<int32_t>(col % 5) - 2);
    }
    for (uint32_t row = 0; row < M; ++row) {
        for (uint32_t col = 0; col < N; ++col) {
            int32_t sum = 0;
            for (uint32_t k = 0; k < K; ++k) {
                const int32_t a_value = static_cast<int32_t>((row + 2 * k) % 3) - 1;
                const int32_t b_value = static_cast<int32_t>((2 * k + col) % 3) - 1;
                sum += a_value * b_value;
            }
            golden[row * N + col] = static_cast<float>(sum) + bias[col];
        }
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    uint16_t *a_device = nullptr, *b_device = nullptr;
    float *bias_device = nullptr, *output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&a_device), a.size() * sizeof(uint16_t), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&b_device), b.size() * sizeof(uint16_t), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&bias_device), bias.size() * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), output.size() * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(a_device, a.size() * sizeof(uint16_t), a.data(), a.size() * sizeof(uint16_t), ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(b_device, b.size() * sizeof(uint16_t), b.data(), b.size() * sizeof(uint16_t), ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(bias_device, bias.size() * sizeof(float), bias.data(), bias.size() * sizeof(float), ACL_MEMCPY_HOST_TO_DEVICE);
    AscCopyGm2l1HighdimBiasKernel<<<1, 0>>>(a_device, b_device, bias_device, output_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(float), output_device, output.size() * sizeof(float),
        ACL_MEMCPY_DEVICE_TO_HOST);

    PrintRow("Bias", bias);
    PrintRow("Output row 0", output);
    PrintRow("Golden row 0", golden);
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_copy_gm2l1 high-dimensional bias copy passed."
                         : "[Failed] asc_copy_gm2l1 high-dimensional bias copy mismatch.") << std::endl;

    aclrtFree(a_device);
    aclrtFree(b_device);
    aclrtFree(bias_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
