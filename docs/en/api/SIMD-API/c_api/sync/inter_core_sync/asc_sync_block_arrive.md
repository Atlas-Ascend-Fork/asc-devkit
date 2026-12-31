# asc_sync_block_arrive

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:11:35.546Z pushedAt=2026-12-28T11:33:30.975Z nl=2 -->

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

The header file path is `"c_api/sync/sync.h"`.

This API is used in pairing with [asc_sync_block_wait](asc_sync_block_wait.md) to implement synchronization between the AIC and all AIVs within a single AI Core (mode 2 of the [four inter-core synchronization modes](../overview.md#fig_sync_control_mode)). The principle of inter-core synchronization is as follows:

- Scenario where all AIVs wait for a single AIC:
  - After the AIC within a single AI Core executes `asc_sync_block_arrive`, it sends a notification to the scheduling module, which then increments the counter of the `flag_id` corresponding to each of the M AIVs within the AI Core by 1.
  - The `asc_sync_block_wait` paired on each AIV detects that the counter of the corresponding `flag_id` is non-zero, releases the blocking, and decrements the counter by 1.
- Scenario where a single AIC waits for all AIVs:
  - After all M AIVs within a single AI Core execute `asc_sync_block_arrive`, they send notifications to the scheduling module, which then increments the counter of the `flag_id` corresponding to the AIC by 1.
  - The `asc_sync_block_wait` paired on the AIC detects that the counter of the corresponding `flag_id` is non-zero, releases the blocking, and decrements the counter by 1.

For the specific execution principle of this synchronization mode, see the code snippet and the supporting timing diagram in [Full synchronization between AIC and AIVs within a single AI Core (mode 2)](key_features.md#single_ai_core_aic_aiv_full_sync).

For the specific usage of inter-core synchronization, see [Examples](#examples).

## Prototype

```c
__aicore__ inline void asc_sync_block_arrive(pipe_t pipe,
                                             int64_t flag_id)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :---  | :--- | :--- |
| pipe | Input | Identifies the pipeline on which the preceding instruction must complete before a notification is allowed to be sent to the scheduling module.<br>The parameter type is the `pipe_t` enumeration. For the meaning of each enumeration value, see [Hardware pipeline type](../overview.md#hardware-pipeline-type).<br>The supported `pipe` values for the AIC and AIV differ across NPU architectures. For details, see [Constraints](#supported_pipe_combinations). |
| flag_id | Input | Marker for inter-core synchronization, used to identify the same group of synchronization signals. The value range is [0, 15], and each `flag_id` has its own independent 4-bit counter. |

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- The kernel function that calls this API cannot use the `__cube__` or `__vector__` [function execution space qualifier](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#function-execution-space-qualifiers). When these two function execution space qualifiers are used, the hardware does not enable the scheduling module, and inter-core synchronization cannot be performed normally. For the `asc_sync_block_arrive` and `asc_sync_block_wait` API pair, the supported function execution space qualifiers are `__mix__(1, 1)` and `__mix__(1, 2)`.
- For the `asc_sync_block_arrive` API, the `pipe` parameter passed in **takes effect** across different NPU architectures. For the `asc_sync_block_wait` API, whether the `pipe` parameter passed in **takes effect depends on the NPU architecture**. For details, see the constraints of [asc_sync_block_wait](asc_sync_block_wait.md#constraints).
- The supported `pipe` values for the AIC and AIV differ across NPU architectures. The specific cases are as follows:<a id="supported_pipe_combinations"></a>
  <!-- npu="950" id9 -->
  - For [NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md), the supported `pipe` values for the AIC and AIV are as shown in [Table 2](#aic_aiv_supported_pipe_3510).

      **Table 2** Supported `pipe` values for the AIC and AIV in NPU architecture 3510<a id="aic_aiv_supported_pipe_3510"></a>

      | Core Type | Supported pipe Values |
      | :--- | :--- |
      | AIC | `PIPE_M`, `PIPE_MTE1`, `PIPE_MTE2`, `PIPE_FIX` |
      | AIV | `PIPE_MTE2`, `PIPE_MTE3`, `PIPE_V` |
  <!-- end id9 -->

  <!-- npu="A3,910b" id10 -->
  - For [NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md), the supported `pipe` values for the AIC and AIV are as shown in [Table 3](#aic_aiv_supported_pipe_2201).

      **Table 3** Supported `pipe` values for the AIC and AIV in NPU architecture 2201<a id="aic_aiv_supported_pipe_2201"></a>

      | Core Type | Supported pipe Values |
      | :--- | :--- |
      | AIC | `PIPE_M`, `PIPE_MTE1`, `PIPE_MTE2`, `PIPE_MTE3`, `PIPE_FIX` |
      | AIV | `PIPE_MTE2`, `PIPE_MTE3`, `PIPE_V` |
  <!-- end id10 -->
- You must ensure that `asc_sync_block_arrive` and `asc_sync_block_wait` are used in pairing (the `flag_id` values must be exactly the same); otherwise, undefined behavior occurs.
- Each counter can be incremented consecutively at most 15 times (at which point the counter value is 15). You must ensure that the counter value does not exceed 15; otherwise, an exception is triggered.
- This API does not block subsequent instructions in the `pipe` pipeline.
- The value range of `flag_id` is [0, 15]. Values outside this range are truncated to the lower 4 bits by bit width (for example, when flagId=16, the truncated value is 0; when flagId=17, the truncated value is 1).

## Examples

This example demonstrates that the AIC can only start execution after both AIVs complete the data move.

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "acl/acl.h"

namespace {

constexpr uint32_t MATRIX_DIM = 16;
constexpr uint32_t MATRIX_ELEMENTS = MATRIX_DIM * MATRIX_DIM;
constexpr uint32_t MATRIX_BYTES = MATRIX_ELEMENTS * sizeof(half);
constexpr uint32_t OUTPUT_BYTES = MATRIX_ELEMENTS * sizeof(float);
constexpr int64_t FLAG_ID = 8;

/*
 * Description of this example:
 * - Use __mix__(1, 2) to identify the kernel function, where a single AI Core contains one AIC and two AIVs.
 * - AIV0 and AIV1 move the cube from GM to UB respectively, and use asc_get_sub_block_id to distinguish different AIVs.
 * - Only after the operation of moving the cube from UB to L1 Buffer (PIPE_MTE3) by the two AIVs completes can asc_sync_block_arrive be executed to send a notification to the scheduling module.
 * - In the AIC, the operation of moving data from L1 Buffer to L0A Buffer and L0B Buffer (PIPE_MTE1) is blocked by asc_sync_block_wait, and can only execute after both AIVs have executed asc_sync_block_arrive.
 */
__global__ __mix__(1, 2) void asc_sync_block_kernel(__gm__ half* input, __gm__ float* output)
{
    asc_init();
    __cbuf__ half matrix_a_l1[MATRIX_ELEMENTS], matrix_b_l1[MATRIX_ELEMENTS];
    __ubuf__ half input_ub[MATRIX_ELEMENTS];
    __ca__ half matrix_a_l0[MATRIX_ELEMENTS];
    __cb__ half matrix_b_l0[MATRIX_ELEMENTS];
    __cc__ float output_l0[MATRIX_ELEMENTS];

    if ASC_IS_AIV {
        asc_copy_gm2ub_align(input_ub, input, MATRIX_BYTES);
        asc_sync_notify(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
        asc_sync_wait(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
        if (asc_get_sub_block_id() == 0) {
            asc_copy_ub2l1(matrix_a_l1, input_ub, MATRIX_BYTES);
        } else {
            asc_copy_ub2l1(matrix_b_l1, input_ub, MATRIX_BYTES);
        }
        asc_sync_block_arrive(PIPE_MTE3, FLAG_ID);
    }

    if ASC_IS_AIC {
        asc_sync_block_wait(PIPE_MTE1, FLAG_ID);
        asc_copy_l12l0a(matrix_a_l0, matrix_a_l1, 0, 0, 1, 1, 1, 1);
        asc_copy_l12l0b_transpose(matrix_b_l0, matrix_b_l1, 0, 0, 1, 1, 1, 1);
        asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
        asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);
        asc_mmad(output_l0, matrix_a_l0, matrix_b_l0, MATRIX_DIM, MATRIX_DIM, MATRIX_DIM, asc_unit_flag_mode::DISABLE, false, false, true);
        asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
        asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);
        asc_set_l0c_copy_nz_para(1, 2, MATRIX_ELEMENTS);
        asc_copy_l0c2gm(output, output_l0, MATRIX_DIM, MATRIX_DIM, MATRIX_DIM, MATRIX_DIM,
                        asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM, asc_unit_flag_mode::DISABLE,
                        asc_quant_mode::NoQuant, asc_relu_pre_mode::NONE, false, true, false, false);
    }
    asc_sync();
}

} // namespace

int main()
{
    uint32_t numBlocks = 1;
    std::vector<half> input(MATRIX_ELEMENTS, static_cast<half>(1.0f));
    std::vector<float> output(MATRIX_ELEMENTS, 0.0f);
    half* input_device = nullptr;
    float* output_device = nullptr;

    aclInit(nullptr);
    aclrtSetDevice(0);
    aclrtMalloc(reinterpret_cast<void**>(&input_device), MATRIX_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, MATRIX_BYTES, input.data(), MATRIX_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_sync_block_kernel<<<numBlocks, 0>>>(input_device, output_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    bool passed = true;
    for (float value : output) {
        passed = passed && (value == static_cast<float>(MATRIX_DIM));
    }
    std::cout << (passed ? "[Success] asc_sync_block_arrive passed."
                          : "[Failed] asc_sync_block_arrive failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
