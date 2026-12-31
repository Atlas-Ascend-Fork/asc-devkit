# asc_copy_gm2l1 (NPU Architecture Version 3510, 2D Cube Movement Mode, Deprecated)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T08:05:56.834Z pushedAt=2026-12-28T11:33:30.649Z nl=2 -->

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

**The legacy overload of `asc_copy_gm2l1` that uses `uint8_t decomp_mode` and `uint8_t l2_cache_ctl`, and its `asc_copy_gm2l1_sync` API, are deprecated. Use the [asc_copy_gm2l1 (NPU Architecture Version 3510, 2D Cube Copy Mode)](../cube_datamove/cube_compute_load/asc_copy_gm2l1_2d_arch_3510.md) API with the `asc_load_l2_cache_mode l2_cache_mode` parameter instead.**

The header file paths are `"c_api/cube_datamove/cube_datamove.h"` and `"c_api/composite/cube_datamove_composite.h"`.

Copies data from Global Memory to the L1 Buffer. Using a 512-byte fractal as the unit, it extracts multiple fractal cubes from GM based on the start positions and strides in the row and column directions and copies them to the L1 Buffer. Fractal format conversion is not supported during the copy. This API is used to load 2D-format data required for cube computation.

This API is valid only when executed on the AIC.

## Prototype

```cpp
// Placeholder form.
__aicore__ inline void asc_copy_gm2l1(__cbuf__ <dtype>* dst,
                                      __gm__ <dtype>* src,
                                      uint32_t m_start_position,
                                      uint32_t k_start_position,
                                      uint16_t dst_stride,
                                      uint16_t m_step,
                                      uint16_t k_step,
                                      uint8_t decomp_mode,
                                      uint8_t l2_cache_ctl)
__aicore__ inline void asc_copy_gm2l1_sync(__cbuf__ <dtype>* dst,
                                           __gm__ <dtype>* src,
                                           uint32_t m_start_position,
                                           uint32_t k_start_position,
                                           uint16_t dst_stride,
                                           uint16_t m_step,
                                           uint16_t k_step,
                                           uint8_t decomp_mode,
                                           uint8_t l2_cache_ctl)
```

### dtype Supported Data Types

The value of `dtype` can be `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, or `void`.

### Typical Function Prototype Example

```cpp
// Example: 2D cube copy of the bfloat16_t type.
__aicore__ inline void asc_copy_gm2l1(__cbuf__ bfloat16_t* dst,
                                      __gm__ bfloat16_t* src,
                                      uint32_t m_start_position,
                                      uint32_t k_start_position,
                                      uint16_t dst_stride,
                                      uint16_t m_step,
                                      uint16_t k_step,
                                      uint8_t decomp_mode,
                                      uint8_t l2_cache_ctl)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Destination operand, stored in the L1 Buffer. The destination address must be 32-byte aligned. |
| src | Input | Source operand, stored in GM. The source address must be 1-byte aligned. |
| m_start_position | Input | Start position of the first fractal in the source cube in the row direction, in units of 16 elements. Value range: $[0, 2^{32}-1]$. |
| k_start_position | Input | Start position of the first fractal in the source cube in the column direction, in units of 32 bytes. Value range: $[0, 2^{32}-1]$. |
| dst_stride | Input | Interval between the start address of the previous fractal and the start address of the next fractal in the column direction of the destination cube, in units of 512 bytes. Value range: [0, 4095]. |
| m_step | Input | Fractal stride in the row direction of the source cube, that is, the number of fractal rows to copy, in units of 16 elements. Value range: [1, 4095]. |
| k_step | Input | Fractal stride in the column direction of the source cube, that is, the number of fractal columns to copy, in units of 32 bytes. Value range: [1, 4095]. |
| decomp_mode | Input | Reserved parameter. It must be set to 0. |
| l2_cache_ctl | Input | Configures the data management policy in the L2 Cache. For the value description, see [Table 2](#table2). |

**Table 2** l2_cache_ctl value description <a id="table2"></a>

| Value | Mode | Meaning |
|------|------|------|
| 0 | Normal mode | Enables the L2 Cache and marks the allocated Cache Lines with high replacement priority. |
| 1 | Last mode | &bull; Enables the L2 Cache and marks the allocated Cache Lines with low replacement priority.<br>&bull; **The Last mode is not supported.**|
| 2 | Persistent mode | &bull; Enables the L2 Cache. Data already stored in the L2 Cache may be replaced. To ensure that data of specific GM always remains in the L2 Cache, use the resident mode.<br>&bull; Cache Lines marked as resident mode can be replaced only by other Cache Lines also marked as resident mode.<br>&bull; **The Persistent mode is not supported.**|
| 4 | Disable mode | Does not enable the L2 Cache. Each read is directly from GM, and the state of existing Cache Lines remains unchanged. |

## Return Value

None

## Pipeline Type

PIPE_MTE2

## Constraints

### General Constraints

- If this API is not called on the AIC, it returns directly.
- The dst start address must be 32-byte aligned (L1 Buffer alignment requirement). Otherwise, the copy may be abnormal.
- The src start address must be 1-byte aligned (Global Memory alignment requirement). Otherwise, the copy may be abnormal.
- If the destination address of this instruction overlaps with that of other instructions, insert synchronization instructions ([asc_sync_notify](../sync/intra_core_sync/asc_sync_notify.md) and [asc_sync_wait](../sync/intra_core_sync/asc_sync_wait.md)) to serialize multiple instructions and prevent abnormal data.
- L1 Buffer capacity limit: The total L1 Buffer capacity is 512 KB. The sum of the dst offset and the copy size must not exceed the boundary. Otherwise, an exception is triggered.

### 2D Cube Copy Mode Constraints

- When m_step or k_step is 0, no copy is executed, and this API is treated as a NOP (no operation).
- The API uses a complete 512-byte fractal as the minimum copy granularity. It does not support copying only part of the elements within a fractal, and it does not support padding.
- The value range of dst_stride is [0, 4095]. Values outside the value range are truncated, which may cause the copy result to be unexpected.
- The value range of m_step is [1, 4095]. Values outside the value range are truncated, which may cause the copy result to be unexpected.
- The value range of k_step is [1, 4095]. Values outside the value range are truncated, which may cause the copy result to be unexpected.

## Examples

After saving the code as `examples.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [`__NPU_ARCH__`](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run commands are as follows:

```bash
bisheng examples.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

In the example, the shapes of matrices A, B, and C are all [128,128], and the data format is Nz. A and B are stored in GM in the Nz format. They are copied to the L1 Buffer by repeatedly calling the 2D cube copy overload of this API in units of 8 fractal columns, copying one fractal column each time. Then A is copied to the L0A Buffer through [asc_copy_l12l0a](../cube_datamove/cube_compute_load/asc_copy_l12l0a_2d_arch_3510.md), and B is copied to the L0B Buffer through [asc_copy_l12l0b_transpose](../cube_datamove/cube_compute_load/asc_copy_l12l0b_2d_arch_3510.md). [asc_mmad](../cube_compute/mmad_compute/asc_mmad.md) is called to complete the computation. When C is copied out from the L0C Buffer to GM, Nz2ND and Nz2DN are disabled to keep the Nz format. In the example, a single core occupies 64 KB of L1 Buffer, 32 KB of L0A Buffer, 32 KB of L0B Buffer, and 64 KB of L0C Buffer. The example reuses `EVENT_ID0` in sequence to complete the synchronization from MTE2 to MTE1, from MTE1 to M, and from M to FIX.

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
constexpr uint32_t CUBE = 16;
constexpr uint16_t HALF_ONE = 0x3c00;
constexpr uint16_t HALF_NEG_ONE = 0xbc00;
constexpr uint16_t M_FRACTALS = M / CUBE;
constexpr uint16_t K_FRACTALS = K / CUBE;
constexpr uint16_t N_FRACTALS = N / CUBE;

__global__ __cube__ void AscCopyGm2l1TwoDimNzKernel(
    __gm__ half* a, __gm__ half* b, __gm__ float* output)
{
    asc_init();
    __cbuf__ half a_l1[M * K], b_l1[K * N];
    __ca__ half a_l0[M * K];
    __cb__ half b_l0[K * N];
    __cc__ float c_l0[ELEMENTS];

    // A and B are already arranged in the Nz format in GM. No format conversion is performed during the 2D copy.
    for (uint16_t k_block = 0; k_block < K_FRACTALS; ++k_block) {
        const uint32_t offset = k_block * M * CUBE;
        asc_copy_gm2l1(a_l1 + offset, a + offset, 0, 0, M_FRACTALS, M_FRACTALS, 1, 0, 0);
    }
    for (uint16_t n_block = 0; n_block < N_FRACTALS; ++n_block) {
        const uint32_t offset = n_block * K * CUBE;
        asc_copy_gm2l1(b_l1 + offset, b + offset, 0, 0, K_FRACTALS, K_FRACTALS, 1, 0, 0);
    }
    asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);

    // A is converted from Nz to the Zz arrangement required by the L0A Buffer, and B is converted from Nz to the Zn arrangement required by the L0B Buffer.
    asc_copy_l12l0a(a_l0, a_l1, 0, 0, M_FRACTALS, K_FRACTALS, M_FRACTALS, M_FRACTALS);
    asc_copy_l12l0b_transpose(
        b_l0, b_l1, 0, 0, K_FRACTALS, N_FRACTALS, K_FRACTALS, N_FRACTALS);
    asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
    asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);

    asc_mmad(c_l0, a_l0, b_l0, M, K, N, 0, true, false, true);
    asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
    asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);

    // Disable Nz2ND and Nz2DN to keep the Nz arrangement in the L0C Buffer and copy it out directly to GM.
    asc_copy_l0c2gm(output, c_l0, N, M, M * CUBE, M, 0, 0, 0,
        static_cast<uint64_t>(QuantMode_t::NoQuant), 0, false, false,
        static_cast<uint64_t>(QuantMode_post::NoConv), 0, false, 0, false, false, false, false);
    asc_sync();
}

uint16_t ToHalfBits(int32_t value)
{
    return value > 0 ? HALF_ONE : (value < 0 ? HALF_NEG_ONE : 0);
}

size_t NzIndex(uint32_t row, uint32_t col, uint32_t rows)
{
    return static_cast<size_t>(col / CUBE) * rows * CUBE + row * CUBE + col % CUBE;
}

void PrintNzBlock(const char* label, const std::vector<float>& data)
{
    std::cout << label << ':';
    for (uint32_t i = 0; i < 8; ++i) {
        std::cout << ' ' << data[i];
    }
    std::cout << " ..." << std::endl;
}
} // namespace

int main()
{
    std::vector<uint16_t> a(ELEMENTS), b(ELEMENTS);
    std::vector<float> output(ELEMENTS), golden(ELEMENTS);
    for (uint32_t row = 0; row < M; ++row) {
        for (uint32_t k = 0; k < K; ++k) {
            const int32_t value = static_cast<int32_t>((row + 2 * k) % 3) - 1;
            a[NzIndex(row, k, M)] = ToHalfBits(value);
        }
    }
    for (uint32_t k = 0; k < K; ++k) {
        for (uint32_t col = 0; col < N; ++col) {
            const int32_t value = static_cast<int32_t>((2 * k + col) % 3) - 1;
            b[NzIndex(k, col, K)] = ToHalfBits(value);
        }
    }
    for (uint32_t row = 0; row < M; ++row) {
        for (uint32_t col = 0; col < N; ++col) {
            int32_t sum = 0;
            for (uint32_t k = 0; k < K; ++k) {
                const int32_t a_value = static_cast<int32_t>((row + 2 * k) % 3) - 1;
                const int32_t b_value = static_cast<int32_t>((2 * k + col) % 3) - 1;
                sum += a_value * b_value;
            }
            golden[NzIndex(row, col, M)] = static_cast<float>(sum);
        }
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    half *a_device = nullptr, *b_device = nullptr;
    float* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&a_device), a.size() * sizeof(uint16_t), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&b_device), b.size() * sizeof(uint16_t), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), output.size() * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(a_device, a.size() * sizeof(uint16_t), a.data(), a.size() * sizeof(uint16_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(b_device, b.size() * sizeof(uint16_t), b.data(), b.size() * sizeof(uint16_t),
        ACL_MEMCPY_HOST_TO_DEVICE);

    AscCopyGm2l1TwoDimNzKernel<<<1, 0>>>(a_device, b_device, output_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(float), output_device,
        output.size() * sizeof(float), ACL_MEMCPY_DEVICE_TO_HOST);

    PrintNzBlock("Output Nz first block", output);
    PrintNzBlock("Golden Nz first block", golden);
    bool passed = true;
    for (size_t i = 0; i < output.size(); ++i) {
        if (output[i] != golden[i]) {
            std::cerr << "Mismatch at Nz offset " << i << ": output=" << output[i]
                      << ", golden=" << golden[i] << std::endl;
            passed = false;
            break;
        }
    }

    aclrtFree(output_device);
    aclrtFree(b_device);
    aclrtFree(a_device);
    aclrtResetDevice(0);
    aclFinalize();
    if (!passed) {
        return 1;
    }
    std::cout << "[Success] asc_copy_gm2l1 2D Nz matrix multiplication passed." << std::endl;
    return 0;
}
```
