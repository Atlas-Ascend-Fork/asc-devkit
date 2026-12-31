# asc_copy_l12l0a (NPU Architecture Version 3510, 2D Cube Move)

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T14:46:02.707Z pushedAt=2026-12-29T08:12:46.090Z nl=2 -->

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

The header file path is: `"c_api/cube_datamove/cube_datamove.h"`.

This API transfers 2D-format data required for cube computation. The transfer granularity is a data fractal of 512 bytes. It supports data transfer of both non-transpose and transpose cubes from the L1 Buffer to the L0A Buffer.

For different data types, the corresponding fractal cubes are as follows:

- For the b4 data type, each data fractal is a 16×64 cube in the L0A Buffer.
- For the b8 data type, each data fractal is a 16×32 cube in the L0A Buffer.
- For the b16 data type, each data fractal is a 16×16 cube.
- For the b32 data type, each data fractal is a 16×8 cube in the L0A Buffer.

This API is valid only when executed on the AIC.

For the data layout before move-in, see [Key Fractal Format Details](../../cube_compute/cube_compute_fractal_intro/key_fractal_format_details.md). For address alignment and move granularity requirements, see [Cube Computation Input Move Constraints](cube_compute_input_move_constraint.md), and use them together with the parameter and constraint descriptions of this API.

### A Cube Input Layout and API Selection

The "non-transpose move" and "transpose move" of this API describe the data movement method from the L1 Buffer to the L0A Buffer, and do not directly indicate whether the left cube in the cube multiplication expression is transposed.

Taking the target computation `C = A × B` as an example, where A has a shape of `M×K` and B has a shape of `K×N`. When the input in GM uses the ND format and is converted to the Nz format in the L1 Buffer through `asc_copy_gm2l1_nd2nz`, the A-side API selection is as follows:

| Data stored in GM | GM input shape | L1-to-L0A move API | Target computation |
| --- | --- | --- | --- |
| A | `M×K` | `asc_copy_l12l0a` | `C = A × B` |
| Aᵀ, that is, pre-transposed A | `K×M` | `asc_copy_l12l0a_transpose` | `C = A × B` |

The L0A Buffer uses the Nz fractal layout. Select the API based on the actual layout of the source cube, and do not determine the final multiplication direction solely from the `transpose` in the API name. The B side must also select the corresponding L1 Buffer-to-L0B Buffer move API based on the actual input layout. Transpose moves must still satisfy the fractal, alignment, and space requirements in the parameter description and constraint description on this page.

## Prototype

### 2D Move Mode

```cpp
__aicore__ inline void asc_copy_l12l0a(__ca__ <dtype>* dst,
                                       __cbuf__ <dtype>* src,
                                       uint16_t m_start_position,
                                       uint16_t k_start_position,
                                       uint8_t m_step,
                                       uint8_t k_step,
                                       int16_t src_stride,
                                       uint16_t dst_stride)
```

#### dtype Supported Data Types

`dtype` takes a value of: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`.

### Typical Function Prototype Example

```cpp
// Example: 2D move of the half type.
__aicore__ inline void asc_copy_l12l0a(__ca__ half* dst,
                                       __cbuf__ half* src,
                                       uint16_t m_start_position,
                                       uint16_t k_start_position,
                                       uint8_t m_step,
                                       uint8_t k_step,
                                       int16_t src_stride,
                                       uint16_t dst_stride)
```

### 2D Transpose Move Mode

```cpp
__aicore__ inline void asc_copy_l12l0a_transpose(__ca__ <dtype>* dst,
                                                 __cbuf__ <dtype>* src,
                                                 uint16_t m_start_position,
                                                 uint16_t k_start_position,
                                                 uint8_t m_step,
                                                 uint8_t k_step,
                                                 int16_t src_stride,
                                                 uint16_t dst_stride)
```

#### dtype Supported Data Types

`dtype` takes a value of: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`.

### Typical Function Prototype Example

```cpp
// Example: 2D move of the half type.
__aicore__ inline void asc_copy_l12l0a_transpose(__ca__ half* dst,
                                                 __cbuf__ half* src,
                                                 uint16_t m_start_position,
                                                 uint16_t k_start_position,
                                                 uint8_t m_step,
                                                 uint8_t k_step,
                                                 int16_t src_stride,
                                                 uint16_t dst_stride)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Meaning |
|---|---|---|
| dst | Output | Destination cube, stored in the L0A Buffer. The start address must be 512-byte aligned. |
| src | Input | Source cube, stored in the L1 Buffer. The start address must be 32-byte aligned. |
| m_start_position | Input | Start fractal position in the source cube row direction, in units of 16 elements. Value range: $[0, 2^{16}-1]$. |
| k_start_position | Input | Start fractal position in the source cube column direction, in units of 32 bytes. Value range: $[0, 2^{16}-1]$. |
| m_step | Input | Fractal step in the source cube row direction, that is, the number of fractal rows to move, in units of 16 elements. Value range: $[0, 255]$.<br>In the transpose scenario (calling `asc_copy_l12l0a_transpose`), in addition to the value range, m_step must satisfy the following additional constraints:<br>&nbsp;&nbsp;&bull;For the b4 data type, m_step must be a multiple of 4;<br>&nbsp;&nbsp;&bull;For the b8 data type, m_step must be a multiple of 2;<br>&nbsp;&nbsp;&bull;For the b16 data type, m_step must be a multiple of 1;<br>&nbsp;&nbsp;&bull;For the b32 data type, m_step has no additional constraint.<br>**Note: m_step=0 indicates that no data movement is performed, and this API is considered a NOP (no operation).** |
| k_step | Input | Fractal step in the source cube column direction, that is, the number of fractal columns to move, in units of 32 bytes. Value range: $[0, 255]$.<br>In the transpose scenario (calling `asc_copy_l12l0a_transpose`), in addition to the value range, k_step must satisfy the following additional constraints:<br>&nbsp;&nbsp;&bull;For the b4, b8, or b16 data type, k_step has no additional constraint;<br>&nbsp;&nbsp;&bull;For the b32 data type, k_step must be a multiple of 2.<br>**Note: k_step=0 indicates that no data movement is performed, and this API is considered a NOP (no operation).** |
| src_stride | Input | Interval between the previous fractal start address and the next fractal start address in the source cube column direction, in units of 512 bytes. Value range: $[-2^{15}, 2^{15}-1]$. |
| dst_stride | Input | Interval between the previous fractal start address and the next fractal start address in the destination cube column direction, in units of 512 bytes. Value range: $[1, 2^{16}-1]$. |

Taking the non-transpose scenario as an example, the parameter values and their explanations are shown in Figure 1:

- $m\_start\_position=2$, indicating that the start position in the source cube row direction is the 32nd element, that is, $2 \times 16=32$ elements.
- $k\_start\_position=2$, indicating that the start offset in the source cube column direction is $2 \times 32=64$ bytes.
- $m\_step=2$, indicating that the move length in the source cube row direction is $2 \times 16=32$ elements.
- $k\_step=3$, indicating that the move length in the source cube column direction is $3 \times 32=96$ bytes.
- $src\_stride=5$, indicating that the interval between the start addresses of adjacent fractals in the source cube column direction is $5 \times 512=2560$ bytes.
- $dst\_stride=3$, indicating that the interval between the start addresses of adjacent fractals in the destination cube column direction is $3 \times 512=1536$ bytes.

**Figure 1**  l12l0a_2d data movement parameter example (using the half data type, non-transpose as an example)

![l12l0a_2d data movement parameter example](../../../../figures/loaddata2dparamsv2_half_no_transpose.png)

## Return Value

None

## Pipeline Type

PIPE_MTE1

## Constraints

### General Constraints

- When this API is called outside the AIC, it returns directly.
- The dst start address must be 512-byte aligned (L0A Buffer alignment requirement); otherwise, data movement exceptions may occur.
- The src start address must be 32-byte aligned (L1 Buffer alignment requirement); otherwise, data movement exceptions may occur.
- src is located in the L1 Buffer and dst is located in the L0A Buffer. They belong to different physical storage units, so there is no scenario where the source operand and destination operand addresses overlap.
- If this instruction has data dependencies with other instructions, insert a [synchronization instruction](../../sync/overview.md#synchronization-control-overview) to serialize multiple instructions and prevent abnormal data.
- L0A Buffer capacity upper limit: The total capacity of the L0A Buffer is 64 KB. The sum of the dst offset and the move size must not exceed the boundary; otherwise, an exception is triggered.
- L1 Buffer capacity upper limit: The total capacity of the L1 Buffer is 512 KB. The sum of the src offset and the size occupied by the source cube must not exceed the boundary; otherwise, an exception is triggered.

### 2D Fractal Move Constraints

- When m_step or k_step is 0, no data movement is performed and this API is considered a NOP (no operation). Avoid passing 0 unintentionally; otherwise, no valid data is produced and instruction scheduling overhead increases.
- The API uses a complete 512-byte fractal as the minimum move granularity and does not support moving only part of the elements within a fractal. Invalid elements in a fractal must be filled before the call according to the requirements of subsequent cube computation.
- For cube transpose scenarios, different data types must satisfy different m_step and k_step constraints: for the b4 data type, m_step must be a multiple of 4; for the b8 data type, m_step must be a multiple of 2; for the b16 data type, m_step must be a multiple of 1; for the b32 data type, k_step must be a multiple of 2.
- For cube transpose scenarios, due to the m_step and k_step constraints, ensure that sufficient space is reserved in the L1 Buffer to avoid read out-of-bounds, which would cause undefined behavior during data movement;
- For b8 transpose scenario data movement, that is, calling the `asc_copy_l12l0a_transpose` API, assume the C cube size is (M, N). If $M > 32$ and $M \bmod 32 \le 16$:
  - In this scenario, if the `asc_copy_l12l0a_transpose` copy API is called only once, because the minimum movement unit in the b8 transpose scenario is two fractals, one invalid fractal is moved out in the M direction. During subsequent Mmad computation, this fractal must participate in the computation; otherwise it will cause incorrect computation results. Finally, when the cube is moved out, only the valid region is moved out. In this call method, the size of data computed and the size of data moved out are inconsistent, which makes it impossible to enable the UnitFlag feature when the cube is moved out.
  - If a for loop is adopted to call the `asc_copy_l12l0a_transpose` copy API multiple times, the `dst_stride` parameter must be set properly so that the invalid fractal in the M direction that is read additionally during transpose is skipped when writing to the L0A Buffer. In this case, during Mmad computation, this fractal does not need to participate in the computation, and the size of data computed and the size of data moved out remain consistent. In this scenario, the UnitFlag feature can be enabled when the cube is moved out. However, note that adopting a for loop for multiple movements can easily cause the MTE1 instruction queue to become full, which may cause pipeline blocking in extreme pipeline scenarios. Therefore, whether to use a for loop for multiple movements must be selected properly.

## Key Features

### Non-transpose Scenario Move-in and Move Start Position Calculation

Use m_step and k_step to move data blocks in multiple directions, taking the $[M, K]$ Nz fractal as an example:

- m_start_position is 2, indicating that the move start position in the M direction is at a position $16 \times 2=32$ elements away from the source operand start position along the M axis.
- k_start_position is 2, indicating that the move start position in the K direction is at a position $32 \times 2=64$ bytes away from the source operand start position along the K axis.
- src_stride is 5, indicating that in the source operand, the interval between the previous fractal start address and the next fractal start address in the K direction is 5.
- dst_stride is 3, indicating that in the destination operand, the interval between the previous fractal start address and the next fractal start address in the K direction is 3.

The start address calculation formula is:

$$
startAddr = srcAddr + (k_start_position \times \lvert src_stride \rvert + m_start_position) \times 512B
$$

Therefore, the final move start position is the thirteenth fractal cube (the first fractal cube starts from the source operand start address).

**Figure 2** Move start position diagram

![Move start position diagram](../../../../figures/load2dv2_start_addr_demo.png "Move start position diagram")

### Transpose Scenario Move-in

For cube transpose operations on b4/b8/b16/b32, the m_step and k_step constraints must be satisfied:

- For the b4 data type, m_step must be a multiple of 4.
- For the b8 data type, m_step must be a multiple of 2.
- For the b16 data type, m_step must be a multiple of 1.
- For the b32 data type, k_step must be a multiple of 2.

The transpose layouts of each data type are shown in Figure 3 to Figure 6.

**Figure 3** b4 data type transpose diagram

![b4 data type transpose diagram](../../../../figures/load2dv2_l12l0_trans_b4.png "b4 data type transpose diagram")

**Figure 4** b8 data type transpose diagram

![b8 data type transpose diagram](../../../../figures/load2dv2_l12l0_trans_b8.png "b8 data type transpose diagram")

**Figure 5** b16 data type transpose diagram

![b16 data type transpose diagram](../../../../figures/load2dv2_l12l0_trans_b16.png "b16 data type transpose diagram")

**Figure 6** b32 data type transpose diagram

![b32 data type transpose diagram](../../../../figures/load2dv2_l12l0_trans_b32.png "b32 data type transpose diagram")

## Examples

The following example demonstrates the non-transpose move of `asc_copy_l12l0a`. The example input cube A has a shape of `M×K`, and the input cube B has a shape of `N×K`. The A/B sides use `asc_copy_l12l0a` and `asc_copy_l12l0b` respectively for non-transpose moves. The actual computation is `C = A × Bᵀ`, and the output shape is `M×N`. The Host-side Golden is computed using the same formula.

In this example, B refers to the input cube stored in the code variable `b`; the non-transpose move on the A side does not mean that the entire example computes `C = A × B`.

For a complete project covering A/B cube transpose and non-transpose inputs and the int8_t/half/float data types, see the [load_data_l12l0_950 sample](../../../../../../../examples/02_simd_c_api/03_c_api/03_matrix_compute/load_data_l12l0_950/README.md).

After saving the code as `examples.asc`, compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [`__NPU_ARCH__`](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the `dav-3510` NPU architecture) as an example, the compile and run command is as follows:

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

__global__ __cube__ void AscCopyL12l0aKernel(__gm__ int8_t* a, __gm__ int8_t* b,
    __gm__ int32_t* output)
{
    asc_init();
    __cbuf__ int8_t a_l1[M * K], b_l1[N * K];
    __ca__ int8_t a_l0[M * K];
    __cb__ int8_t b_l0[K * N];
    __cc__ int32_t c_l0[ELEMENTS];

    // Move cube A with a shape of M×K and cube B with a shape of N×K from GM into the L1 Buffer, and convert them to the Nz format.
    asc_set_gm2l1_nz_para(1, 1, 128, 0);
    asc_copy_gm2l1_nd2nz(a_l1, a, K, asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, M, K, 0, false);
    asc_set_gm2l1_nz_para(1, 1, 128, 0);
    asc_copy_gm2l1_nd2nz(b_l1, b, K, asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, N, K, 0, false);
    // Wait until both GM-to-L1 transfers finish before PIPE_MTE1 reads L1 Buffer.
    asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);

    // Move cube A and cube B from the L1 Buffer into the L0A Buffer and L0B Buffer respectively in a non-transpose manner.
    asc_copy_l12l0a(a_l0, a_l1, 0, 0, M / CUBE_M, K / CUBE_K, M / CUBE_M, M / CUBE_M);
    asc_copy_l12l0b(b_l0, b_l1, 0, 0, N / CUBE_M, K / CUBE_K, N / CUBE_M, N / CUBE_M);
    asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
    asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);

    // After PIPE_MTE1 completes the move, perform the cube multiplication C = A × Bᵀ, where M=N=K=128.
    asc_mmad(c_l0, a_l0, b_l0, M, K, N, asc_unit_flag_mode::DISABLE, true, false, true);
    asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
    asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);

    // Convert the Nz result in L0C to the ND format and move it back to GM.
    asc_set_l0c_copy_nz_para(1, 0, 0);
    asc_copy_l0c2gm(output, c_l0, N, M, N, M, asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM,
        asc_unit_flag_mode::DISABLE, QuantMode_t::NoQuant, asc_relu_pre_mode::NONE, false, true, false, false);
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
    // Construct deterministic input cubes, and compute the Golden result on the Host side using C = A × Bᵀ.
    std::vector<int8_t> a(M * K), b(N * K);
    std::vector<int32_t> output(ELEMENTS), golden(ELEMENTS);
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
    AscCopyL12l0aKernel<<<1, 0>>>(a_device, b_device, output_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(int32_t), output_device,
        output.size() * sizeof(int32_t), ACL_MEMCPY_DEVICE_TO_HOST);

    PrintRow("Output row 0", output);
    PrintRow("Golden row 0", golden);
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_copy_l12l0a result is correct."
                         : "[Failed] asc_copy_l12l0a result mismatch.") << std::endl;

    aclrtFree(a_device);
    aclrtFree(b_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
