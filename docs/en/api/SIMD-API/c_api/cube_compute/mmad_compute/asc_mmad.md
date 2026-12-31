# asc_mmad

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T14:42:05.218Z pushedAt=2026-12-29T08:12:46.081Z nl=2 -->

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

The header file path is `"c_api/cube_compute/cube_compute.h"`.

This API is the core matrix multiply-accumulate (Mmad) computation API of Ascend C for Ascend AI chips. It is designed for high-performance operator development, encapsulates the matrix multiply-accumulate computation capability of Ascend NPU hardware, and is widely used in the development of neural network layers (such as fully connected layers and convolution layers) and numerical computation operators. Its computation formula is as follows:

$$
C_{M \times N} = A_{M \times K} \times B_{K \times N} + C_{M \times N}
$$

Here, A, B, and C are the left, right, and result cubes, respectively. Cube C can be initialized, by configuring the parameters of this API, to an all-zero cube, the cube in the L0C Buffer, or the Bias cube. For the information description of each cube, see the following table:

<!-- npu="950" id8 -->
**Table** Cube information description ([NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

| Cube | Storage Location | Shape (rows × columns) | Data Format | Fractal size (rows × columns) |
| --- | --- | --- | --- | --- |
| A | L0A Buffer | M×K | Nz | 16×K0 |
| B | L0B Buffer | K×N | Zn | K0×16 |
| C | L0C Buffer | M×N | Nz | 16×16 |
| Bias (used for C cube initialization) | BiasTable Buffer | 1×N; when used, M rows are copied via broadcast to initialize cube C | ND | - |

In the table, the value of K0 is `32B / sizeof(dtype)`, where `dtype` is the data type of the cube.
<!-- end id8 -->

<!-- npu="A3,910b" id9 -->
**Table** Cube information description ([NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

| Cube | Storage Location | Shape | Data Format | Fractal size |
| --- | --- | --- | --- | --- |
| A | L0A Buffer | M×K | Zz | 16×K0 |
| B | L0B Buffer | K×N | Zn | K0×16 |
| C | L0C Buffer | M×N | Nz | 16×16 |
| Bias (used for C cube initialization) | BiasTable Buffer | 1×N; when used, M rows are copied via broadcast to initialize cube C | ND | - |

In the table, the value of K0 is `32B / sizeof(dtype)`, where `dtype` is the data type of the cube. In particular, when the data type is `int4b_t`, `K0 = 64`.
<!-- end id9 -->

This API is a cube computation API and takes effect only on the AIC.

For the layouts of the input cube and the Bias cube, see [Key fractal format details](../cube_compute_fractal_intro/key_fractal_format_details.md) and [Auxiliary cube fractal format details](../cube_compute_fractal_intro/aux_cube_fractal_format_details.md), respectively. For the connection between data preparation, computation, and result move-out, see [Cube computation process](../overview.md#regular-cube-computation-flow).

For the computation mode and precision of FP32 input, see [HF32](../mmad_compute_key_features/HF32.md). The switch is controlled through [asc_enable_hf32](../mmad_compute_aux_config/asc_enable_hf32.md) and [asc_disable_hf32](../mmad_compute_aux_config/asc_disable_hf32.md).

## Prototype

<!-- npu="950" id12 -->
### Prototype ([NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

```c
// Do not explicitly pass in the Bias start address. Control the C cube initialization method through parameters (placeholder form).
__aicore__ inline void asc_mmad(__cc__ <c_dtype>* c_matrix,
                                __ca__ <a_dtype>* a_matrix,
                                __cb__ <b_dtype>* b_matrix,
                                uint16_t m,
                                uint16_t k,
                                uint16_t n,
                                asc_unit_flag_mode unit_flag_mode,
                                bool disable_gemv,
                                bool c_matrix_source,
                                bool c_matrix_init_val)

// Explicitly pass in the Bias start address. The C cube is initialized with the Bias cube (placeholder form).
__aicore__ inline void asc_mmad(__cc__ <c_dtype>* c_matrix,
                                __ca__ <a_dtype>* a_matrix,
                                __cb__ <b_dtype>* b_matrix,
                                uint64_t bias,
                                uint16_t m,
                                uint16_t k,
                                uint16_t n,
                                asc_unit_flag_mode unit_flag_mode,
                                bool disable_gemv)
```

#### Supported Data Types for dtype

The value combinations of `c_dtype`, `a_dtype`, and `b_dtype` are shown in the following table:

**Table** Supported data type combinations ([NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))<a id="asc_mmad_data_type"></a>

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

#### Typical Example of Function Prototype

```c
// Do not explicitly pass in the Bias start address.
__aicore__ inline void asc_mmad(__cc__ float* c_matrix,
                                __ca__ bfloat16_t* a_matrix,
                                __cb__ bfloat16_t* b_matrix,
                                uint16_t m,
                                uint16_t k,
                                uint16_t n,
                                asc_unit_flag_mode unit_flag_mode,
                                bool disable_gemv,
                                bool c_matrix_source,
                                bool c_matrix_init_val)

// Explicitly pass in the Bias start address.
__aicore__ inline void asc_mmad(__cc__ float* c_matrix,
                                __ca__ bfloat16_t* a_matrix,
                                __cb__ bfloat16_t* b_matrix,
                                uint64_t bias,
                                uint16_t m,
                                uint16_t k,
                                uint16_t n,
                                asc_unit_flag_mode unit_flag_mode,
                                bool disable_gemv)
```
<!-- end id12 -->

<!-- npu="A3,910b" id13 -->
### Prototype ([NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

- asc_mmad API:

  ```c
  // Placeholder form.
  __aicore__ inline void asc_mmad(__cc__ <c_dtype>* c_matrix,
                                  __ca__ <a_dtype>* a_matrix,
                                  __cb__ <b_dtype>* b_matrix,
                                  uint16_t m,
                                  uint16_t k,
                                  uint16_t n,
                                  asc_unit_flag_mode unit_flag_mode,
                                  bool k_direction_align,
                                  bool c_matrix_source,
                                  bool c_matrix_init_val)
  ```

#### Supported Data Types for dtype

The value combinations of `c_dtype`, `a_dtype`, and `b_dtype` are shown in the following table:

**Table** Supported data type combinations ([NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

| a_dtype | b_dtype | c_dtype | Bias data type |
| --- | --- | --- | --- |
| `int8_t` | `int8_t` | `int32_t` | `int32_t` |
| `half` | `half` | `float` | `float` |
| `bfloat16_t` | `bfloat16_t` | `float` | `float` |
| `float` | `float` | `float` | `float` |

- asc_mmad_s4 API, called when the input cube data type is `int4b_t`:

  ```c
  __aicore__ inline void asc_mmad_s4(__cc__ int32_t* c_matrix,
                                     __ca__ int4b_t* a_matrix,
                                     __cb__ int4b_t* b_matrix,
                                     uint16_t m,
                                     uint16_t k,
                                     uint16_t n,
                                     asc_unit_flag_mode unit_flag_mode,
                                     bool k_direction_align,
                                     bool c_matrix_source,
                                     bool c_matrix_init_val)
  ```

#### Typical Example of Function Prototype

```c
__aicore__ inline void asc_mmad(__cc__ float* c_matrix,
                                __ca__ bfloat16_t* a_matrix,
                                __cb__ bfloat16_t* b_matrix,
                                uint16_t m,
                                uint16_t k,
                                uint16_t n,
                                asc_unit_flag_mode unit_flag_mode,
                                bool k_direction_align,
                                bool c_matrix_source,
                                bool c_matrix_init_val)
```
<!-- end id13 -->

## Parameters

<!-- npu="950" id14 -->
**Table** Parameters ([NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))<a id="asc_mmad_param_table"></a>

| Parameter | Input/Output | Description |
| --- | --- | --- |
| c_matrix | Output | Destination operand, the start address of result cube C in the L0C Buffer, which must follow 1024-byte alignment. The data type is determined by the API overload. For details, see [Supported data type combinations](#asc_mmad_data_type). |
| a_matrix | Input | Source operand, the start address of left cube A in the L0A Buffer, which must follow 512-byte alignment. The data type is determined by the API overload. For details, see [Supported data type combinations](#asc_mmad_data_type). |
| b_matrix | Input | Source operand, the start address of right cube B in the L0B Buffer, which must follow 512-byte alignment. The data type is determined by the API overload. For details, see [Supported data type combinations](#asc_mmad_data_type). |
| bias | Input | Start address of the Bias cube in the BiasTable Buffer, which must follow 64-byte alignment and can be a non-zero address. Only the API overload that explicitly passes in the Bias start address includes this parameter.<br>The data type of Bias must remain consistent with the data type of cube C. Before calling this API, move the Bias data to this address through the [asc_copy_l12bt](../../cube_datamove/cube_compute_load/asc_copy_l12bt_arch_3510.md) API. The occupied length of Bias is `n * sizeof(c_dtype)` padded up to 64 bytes. |
| m | Input | M dimension size of left cube A and result cube C, in elements, with a value range of [0, 4095]. |
| k | Input | K dimension size of left cube A and right cube B, in elements, with a value range of [0, 4095]. |
| n | Input | N dimension size of right cube B and result cube C, in elements, with a value range of [0, 4095]. |
| unit_flag_mode | Input | Controls fine-grained parallelism between the cube multiply-accumulate instruction and the cube move-out instruction. After UnitFlag is enabled, each time the hardware completes computing a fractal, the computation result is moved out. The value description is as follows:<br>&nbsp;&nbsp;&bull; `asc_unit_flag_mode::DISABLE`: UnitFlag is not enabled.<br>&nbsp;&nbsp;&bull; `asc_unit_flag_mode::ENABLE_KEEP`: UnitFlag is enabled, and the hardware does not change the unit flag after executing the instruction.<br>&nbsp;&nbsp;&bull; `asc_unit_flag_mode::ENABLE_UPDATE`: UnitFlag is enabled, and the hardware changes the unit flag after executing the instruction.<br>The cube multiply-accumulate instruction and the corresponding cube move-out instruction must both enable or both disable UnitFlag. After enabling, no synchronization instructions need to be inserted between instructions.<br>For the synchronization mechanism and iteration scenarios, see [UnitFlag](../mmad_compute_key_features/UnitFlag.md). |
| disable_gemv | Input | When M is 1, configures whether to disable GEMV mode.<br>&nbsp;&nbsp;&bull; false: GEMV mode is enabled.<br>&nbsp;&nbsp;&bull; true: GEMV mode is disabled.<br>When M is not 1, this parameter has no effect.<br>For the vector layout and usage scenarios, see [GEMV](../mmad_compute_key_features/GEMV.md). |
| c_matrix_source | Input | Only the overload that does not explicitly pass in the Bias start address includes this parameter. When the parameter `c_matrix_init_val` is false, configures the source of the initial value of cube C.<br>&nbsp;&nbsp;&bull; false: The initial value of cube C comes from the L0C Buffer.<br>&nbsp;&nbsp;&bull; true: The initial value of cube C comes from the BiasTable Buffer and is always read starting from address 0. |
| c_matrix_init_val | Input | Only the overload that does not explicitly pass in the Bias start address includes this parameter. Configures whether to set the initial value of cube C to 0.<br>&nbsp;&nbsp;&bull; true: The initial value of cube C is set to 0, and the parameter `c_matrix_source` has no effect.<br>&nbsp;&nbsp;&bull; false: No clear operation is performed, and the initial value of cube C is configured by the parameter `c_matrix_source`. |

<!-- end id14 -->

<!-- npu="A3,910b" id15 -->
**Table** Parameters ([NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

| Parameter | Input/Output | Description |
| --- | --- | --- |
| c_matrix | Output | Destination operand, the start address of result cube C in the L0C Buffer, which must follow 1024-byte alignment. |
| a_matrix | Input | Source operand, the start address of left cube A in the L0A Buffer, which must follow 512-byte alignment. |
| b_matrix | Input | Source operand, the start address of right cube B in the L0B Buffer, which must follow 512-byte alignment. |
| m | Input | M dimension size of left cube A and result cube C, in elements, with a value range of [0, 4095]. |
| k | Input | K dimension size of left cube A and right cube B, in elements, with a value range of [0, 4095]. |
| n | Input | N dimension size of right cube B and result cube C, in elements, with a value range of [0, 4095]. |
| unit_flag_mode | Input | Controls fine-grained parallelism between the cube multiply-accumulate instruction and the cube move-out instruction. After UnitFlag is enabled, each time the hardware completes computing a fractal, the computation result is moved out. The value description is as follows:<br>&nbsp;&nbsp;&bull; `asc_unit_flag_mode::DISABLE`: UnitFlag is not enabled.<br>&nbsp;&nbsp;&bull; `asc_unit_flag_mode::ENABLE_KEEP`: UnitFlag is enabled, and the hardware does not change the unit flag after executing the instruction.<br>&nbsp;&nbsp;&bull; `asc_unit_flag_mode::ENABLE_UPDATE`: UnitFlag is enabled, and the hardware changes the unit flag after executing the instruction.<br>The cube multiply-accumulate instruction and the corresponding cube move-out instruction must both enable or both disable UnitFlag. After enabling, no synchronization instructions need to be inserted between instructions.<br>For the synchronization mechanism and iteration scenarios, see [UnitFlag](../mmad_compute_key_features/UnitFlag.md). |
| k_direction_align | Input | The core function of K-direction alignment is to control, through the `k_direction_align` parameter, the alignment of the L0A Buffer and L0B Buffer cubes in the K direction when the float data type is used.<br>The value description is as follows:<br>&nbsp;&nbsp;&bull; false: The K direction is aligned to `ceil(k / 8) * 8`.<br>&nbsp;&nbsp;&bull; true: The K direction is aligned to `ceil(k / 16) * 16`.<br>For the transposed input scenario, see [K-direction alignment constraint](../mmad_compute_key_features/k_direction_alignment_constraint.md). |
| c_matrix_source | Input | When the parameter `c_matrix_init_val` is false, configures the source of the initial value of cube C.<br>&nbsp;&nbsp;&bull; false: The initial value of cube C comes from the L0C Buffer.<br>&nbsp;&nbsp;&bull; true: The initial value of cube C comes from the BiasTable Buffer. |
| c_matrix_init_val | Input | Configures whether to set the initial value of cube C to 0.<br>&nbsp;&nbsp;&bull; true: The initial value of cube C is set to 0, and the parameter `c_matrix_source` has no effect.<br>&nbsp;&nbsp;&bull; false: No clear operation is performed, and the initial value of cube C is configured by the parameter `c_matrix_source`. |

<!-- end id15 -->

## Return Value

None

## Pipeline Type

PIPE_M

## Constraints

- This API takes effect only on the AIC. Calling it on the AIV returns directly.
- When any of `m`, `k`, and `n` is 0, the API is treated as a NOP (no operation).

- Memory usage constraints:
  <!-- npu="950" id10 -->
  - For Ascend 950PR&950DT products:

    - The L0C Buffer size is 256KB, and the L0A Buffer and L0B Buffer sizes are both 64KB. The BiasTable Buffer size is 4KB. The start address and occupied space of the cube must not exceed the range of the corresponding Buffer.
    - The start address of each cube must meet the alignment requirements in [Parameters](#asc_mmad_param_table). For other address constraints of operands, see [Storage unit description](../../general_description_and_constraints.md#storage-unit-description).
    - When applying for cube storage space, use the values padded according to the fractal size: M and N are respectively padded up to multiples of 16, and K is padded up to a multiple of K0, where the value of K0 is `32B / sizeof(dtype)` and `dtype` is the data type of the cube. `m`, `k`, and `n` still pass in the valid M, K, and N values of the cube. The padded part is invalid data and does not participate in the computation of the valid region of the result cube.
    - When M is 1 and `disable_gemv` is false, GEMV mode is enabled. In this case, cube A is read from the L0A Buffer in ND format, cube A must be laid out in ND format, and the start address must still follow 512-byte alignment.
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

- Synchronization constraints:

  For the scenario where the input cube is computed in blocks along the K axis and the results are accumulated into the same L0C Buffer, when `(m / 16) * (n / 16) < 10`, call [asc_sync_pipe](../../sync/intra_core_sync/asc_sync_pipe.md) between two adjacent cube multiply-accumulate instructions and set the input parameter `pipe` to `PIPE_M`.

- UnitFlag constraints:

  - When UnitFlag is enabled, the cube multiply-accumulate instruction and the corresponding cube move-out instruction must both enable UnitFlag. When the same L0C Buffer memory space needs to be continuously operated only by multiple cube multiply-accumulate instructions or multiple cube move-out instructions, all instructions except the last one must set `unit_flag_mode` to `asc_unit_flag_mode::ENABLE_KEEP` to maintain the continuous occupied state of the operated memory space, and the last instruction must be set to `asc_unit_flag_mode::ENABLE_UPDATE` to release the occupied state.
  - When UnitFlag is enabled, the cube computation direction must remain consistent with the read order of the cube move-out. When the cube move-out instruction enables Nz2ND in-path format conversion, or when no in-path format conversion is performed but B8/B4 quantization is enabled and the Channel Merge function is triggered, call [asc_set_mmad_direction_n](../mmad_compute_aux_config/asc_set_mmad_direction_n.md); in other scenarios, call [asc_set_mmad_direction_m](../mmad_compute_aux_config/asc_set_mmad_direction_m.md).
  - When UnitFlag is enabled, it is recommended that the computation data volume of the cube multiply-accumulate remain consistent with the data volume of the cube move-out. Inconsistency between the two may cause execution exceptions. When the residual state generated by UnitFlag needs to be cleared, call [asc_set_l0c_copy_config](../../cube_datamove/cube_store_aux_config/asc_set_l0c_copy_config.md) and set `enable_unit_flag` to true to set the unit flags of all memory blocks in the L0C Buffer to 0 and disable UnitFlag.

- Special value/boundary value constraints:

  When the floating-point input or output contains inf/nan, the mode during computation can be controlled by configuring the CTRL\[48\] bit of the CTRL register through the [asc_set_ctrl](../../spr/asc_set_ctrl.md) API:

  - When set to 0, saturation mode is used: inf output is saturated to ±MAX, and nan output is saturated to 0;
  - When set to 1, non-saturation mode is used: inf/nan keep the original output.

  Note that nan input should be avoided; otherwise, an execution error may occur. Integer types support only saturation mode.

## Examples

After saving the code as `example.asc`, it can be compiled and run through the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture according to the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id18 -->
Taking Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run commands are as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id18 -->

The following usage example code is supported only by Ascend 950PR&950DT products.

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "acl/acl.h"

namespace {
constexpr uint32_t M = 48;
constexpr uint32_t K = 96;
constexpr uint32_t N = 80;
constexpr uint32_t CUBE_M = 16;
constexpr uint32_t CUBE_K = 32;

__global__ __cube__ void asc_mmad_kernel(__gm__ int8_t* a, __gm__ int8_t* b, __gm__ int32_t* output)
{
    asc_init();
    __cbuf__ int8_t a_l1[M * K];
    __cbuf__ int8_t b_l1[N * K];
    __ca__ int8_t a_l0[M * K];
    __cb__ int8_t b_l0[N * K];
    __cc__ int32_t c_l0[M * N];

    asc_set_gm2l1_nz_para(1, 1, M, 0);
    asc_copy_gm2l1_nd2nz(
        a_l1, a, K, asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, M, K, 0, false);
    asc_set_gm2l1_nz_para(1, 1, N, 0);
    asc_copy_gm2l1_nd2nz(
        b_l1, b, K, asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM, N, K, 0, false);
    asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_copy_l12l0a(a_l0, a_l1, 0, 0, M / CUBE_M, K / CUBE_K, M / CUBE_M, M / CUBE_M);
    asc_copy_l12l0b(b_l0, b_l1, 0, 0, N / CUBE_M, K / CUBE_K, N / CUBE_M, N / CUBE_M);
    asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
    asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);
    asc_mmad(c_l0, a_l0, b_l0, M, K, N, asc_unit_flag_mode::DISABLE, true, false, true);
    asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
    asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);
    asc_set_l0c_copy_nz_para(1, 0, 0);
    asc_copy_l0c2gm(output, c_l0, N, M, N, M, asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM,
        asc_unit_flag_mode::DISABLE, asc_quant_mode::NoQuant, asc_relu_pre_mode::NONE, false, true, false, false);
    asc_sync();
}

template <typename T>
void print_row(const char* label, const std::vector<T>& data)
{
    std::cout << label << ':';
    for (uint32_t i = 0; i < 8; ++i) std::cout << ' ' << +data[i];
    std::cout << " ..." << std::endl;
}
} // namespace

int main()
{
    // B is stored in GM as N x K. After being moved into L0B, it forms the K x N cube required by MMAD.
    std::vector<int8_t> a(M * K), b(N * K);
    std::vector<int32_t> output(M * N), golden(M * N);
    for (uint32_t row = 0; row < M; ++row) {
        for (uint32_t k = 0; k < K; ++k) {
            a[row * K + k] = static_cast<int8_t>(static_cast<int32_t>((row + 2 * k) % 5) - 2);
        }
    }
    for (uint32_t col = 0; col < N; ++col) {
        for (uint32_t k = 0; k < K; ++k) {
            b[col * K + k] = static_cast<int8_t>(static_cast<int32_t>((3 * col + k) % 7) - 3);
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
    aclrtMalloc(reinterpret_cast<void**>(&output_device), output.size() * sizeof(int32_t), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(a_device, a.size(), a.data(), a.size(), ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(b_device, b.size(), b.data(), b.size(), ACL_MEMCPY_HOST_TO_DEVICE);
    asc_mmad_kernel<<<1, 0>>>(a_device, b_device, output_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(int32_t), output_device, output.size() * sizeof(int32_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_row("Input A row 0", a);
    print_row("Input B row 0", b);
    print_row("Output row 0", output);
    print_row("Golden row 0", golden);
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_mmad passed." : "[Failed] asc_mmad failed.") << std::endl;
    aclrtFree(a_device);
    aclrtFree(b_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```

For more usage examples in other scenarios, see [asc_mmad examples](../../../../../../../examples/02_simd_c_api/03_c_api/03_matrix_compute/mmad).
