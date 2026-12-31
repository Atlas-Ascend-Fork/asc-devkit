# asc_sync_intra_arrive

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T15:33:12.345Z pushedAt=2026-12-29T08:12:46.184Z nl=2 -->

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

The header file path is `"c_api/sync/sync.h"`.

This API is used in pairs with [asc_sync_intra_wait](asc_sync_intra_wait.md) to implement synchronization between the AIC and a single AIV within a single AI Core (mode 4 of the [four inter-core synchronization modes](../overview.md#fig_sync_control_mode)). The principle of inter-core synchronization is as follows:

- Scenario where a single AIV waits for the AIC:
  - After the AIC within a single AI Core executes `asc_sync_intra_arrive`, it sends a notification to the scheduling module, and then the scheduling module increases the counter of the `sync_id` corresponding to the single AIV within that AI Core by 1.
  - The `asc_sync_intra_wait` paired on the single AIV detects that the counter of the corresponding `sync_id` is non-zero, releases the blocking, and decreases the counter by 1.
- Scenario where the AIC waits for a single AIV:
  - After the single AIV within a single AI Core executes `asc_sync_intra_arrive`, it sends a notification to the scheduling module, and then the scheduling module increases the counter of the `sync_id` corresponding to the AIC by 1.
  - The `asc_sync_intra_wait` paired on the AIC detects that the counter of the corresponding `sync_id` is non-zero, releases the blocking, and decreases the counter by 1.

Figure 1 is used as an example to demonstrate the synchronization between AIV0 and the AIC in one AI Core (AIV0-1 initiates asc_sync_intra_arrive).

After AIC 0 executes asc_sync_intra_wait, the counter of sync_id=0 in AIC 0 is 0 at this point, and all subsequent instructions are blocked. They can only execute after one AIV finishes executing asc_sync_intra_arrive.

- AIV 0-0 does not need to execute asc_sync_intra_arrive.
- After all PIPE_MTE3 instructions of AIV 0-1 are executed, asc_sync_intra_arrive takes effect. At this point, the scheduling module detects that one AIV has finished executing asc_sync_intra_arrive, so it increases the counter value of sync_id=0 in AIC 0 to 1. AIC 0 detects that the counter of the corresponding sync_id=0 becomes 1, so AIC 0 is released from blocking, continues to execute the subsequent PIPE_FIX instructions, and decreases the counter value by 1.

**Figure 1**  Sequence diagram of intra-block synchronization (AIV performs asc_sync_intra_arrive)
![](../../../../figures/single_ai_core_aic_single_aiv_sync_c_api.png "Sequence diagram of intra-block synchronization (AIV performs asc_sync_intra_arrive)")

For the specific usage of inter-core synchronization, refer to [Examples](#examples).

For the specific execution principle of this synchronization mode, refer to the code snippet and the accompanying sequence diagram in [Synchronization Between the AIC and a Single AIV in a Single AI Core (Mode 4)](key_features.md#single_ai_core_aic_single_aiv_sync).

## Prototype

```c
__aicore__ inline void asc_sync_intra_arrive(pipe_t pipe,
                                             uint64_t sync_id)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :---  | :--- | :--- |
| pipe | Input | Identifies the pipeline whose preceding instructions must be completed before a notification is allowed to be sent to the scheduling module.<br>The parameter type is the `pipe_t` enumeration. For the meaning of each enumeration value, refer to [Hardware Pipeline Types](../overview.md#hardware-pipeline-types).<br>For the `pipe` values supported by the AIC and AIV, refer to [Constraints](#supported_pipe_combinations). |
| sync_id | Input | Marker for inter-core synchronization, used to identify the same group of synchronization signals. Each `sync_id` has its own independent 4-bit counter. One AI Core consists of one AIC and two AIVs. The AIC side has 32 `sync_id` values (0 to 31), and each AIV side has 16 `sync_id` values (0 to 15).<br>For the `sync_id` mapping relationship between `asc_sync_intra_arrive` and `asc_sync_intra_wait` during synchronization, refer to [Constraints](#constraints). |

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- The kernel function that calls this API cannot use the `__cube__` or `__vector__` [function execution space qualifier](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#function-execution-space-qualifiers). When these two function execution space qualifiers are used, the hardware does not enable the scheduling module, and inter-core synchronization cannot be performed normally. For the pair of APIs `asc_sync_intra_arrive` and `asc_sync_intra_wait`, the supported function execution space qualifier is `__mix__(1, 2)`.
- For the `asc_sync_intra_arrive` API, the passed-in `pipe` parameter **takes effect**. The `pipe` values supported by the AIC and AIV are shown in [Table 2](#aic_aiv_supported_pipe).<a id="supported_pipe_combinations"></a>

  **Table 2** `pipe` values supported by the AIC and AIV<a id="aic_aiv_supported_pipe"></a>

  | Core Type | Supported pipe Values |
  | :--- | :--- |
  | AIC | `PIPE_S`, `PIPE_M`, `PIPE_MTE1`, `PIPE_MTE2`, `PIPE_FIX` |
  | AIV | `PIPE_S`, `PIPE_MTE2`, `PIPE_MTE3`, `PIPE_V` |

- Unlike other inter-core synchronization modes, when this API is used in pairs with `asc_sync_intra_wait`, it is **not required** that the `sync_id` passed in by `arrive` and `wait` be the same. Instead, the two must conform to the following cross-core ID mapping relationship; otherwise, undefined behavior occurs.<a id="sync_id_mapping"></a>
  - The `sync_id` value of the `asc_sync_intra_arrive` API called in AIV0 ranges from 0 to 15, corresponding respectively to the `sync_id` values 0 to 15 of the `asc_sync_intra_wait` API called in the AIC.
  - The `sync_id` value of the `asc_sync_intra_arrive` API called in AIV1 ranges from 0 to 15, corresponding respectively to the `sync_id` values 16 to 31 of the `asc_sync_intra_wait` API called in the AIC.
  - The `sync_id` value of the `asc_sync_intra_arrive` API called in the AIC ranges from 0 to 15, corresponding respectively to the `sync_id` values 0 to 15 of the `asc_sync_intra_wait` API called in AIV0.
  - The `sync_id` value of the `asc_sync_intra_arrive` API called in the AIC ranges from 16 to 31, corresponding respectively to the `sync_id` values 0 to 15 of the `asc_sync_intra_wait` API called in AIV1.
- Each counter can be incremented consecutively up to 15 times (at this point the counter value is 15). The counter value must not exceed 15; otherwise, an exception is triggered.
- This API does not block the subsequent instructions in the `pipe` pipeline.
- The `sync_id` value range of the AIC is [0, 31]. Out-of-range values are truncated to the low 5 bits according to the bit width (for example, when syncId=32, the value after truncation is 0; when syncId=33, the value after truncation is 1).
- The `sync_id` value range of the AIV is [0, 15]. Out-of-range values are truncated to the low 4 bits according to the bit width (for example, when syncId=16, the value after truncation is 0; when syncId=17, the value after truncation is 1).

## Examples

This example demonstrates that the AIC can only start executing after AIV0 finishes moving the data.

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping relationship between specific products and NPU architectures, refer to [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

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
constexpr uint64_t SYNC_ID = 8;

/*
 * Description of this example:
 * - Use __mix__(1, 2) to identify the kernel function, which launches one AI Core containing one AIC and two AIVs.
 * - AIV0 moves the cube from GM to UB.
 * - Only after the operation of moving the cube from UB to the L1 Buffer (PIPE_MTE3) is completed can AIV0 execute asc_sync_intra_arrive to send a notification to the scheduling module.
 * - The operation of moving data from the L1 Buffer to the L0A Buffer and L0B Buffer (PIPE_MTE1) in the AIC is blocked by asc_sync_intra_wait and can only execute after AIV0 executes asc_sync_intra_arrive.
 * - Distinguish different AIVs through asc_get_sub_block_id. Only AIV0 participates in this synchronization.
 */
__global__ __mix__(1, 2) void asc_sync_intra_kernel(__gm__ half* input, __gm__ float* output)
{
    asc_init();
    __cbuf__ half matrix_a_l1[MATRIX_ELEMENTS], matrix_b_l1[MATRIX_ELEMENTS];
    __ubuf__ half input_ub[MATRIX_ELEMENTS];
    __ca__ half matrix_a_l0[MATRIX_ELEMENTS];
    __cb__ half matrix_b_l0[MATRIX_ELEMENTS];
    __cc__ float output_l0[MATRIX_ELEMENTS];

    if ASC_IS_AIV {
        if (asc_get_sub_block_id() == 0) {
            asc_copy_gm2ub_align(input_ub, input, MATRIX_BYTES);
            asc_sync_notify(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
            asc_sync_wait(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
            asc_copy_ub2l1(matrix_a_l1, input_ub, MATRIX_BYTES);
            asc_copy_ub2l1(matrix_b_l1, input_ub, MATRIX_BYTES);
            asc_sync_intra_arrive(PIPE_MTE3, SYNC_ID);
        }
    }

    if ASC_IS_AIC {
        asc_sync_intra_wait(PIPE_MTE1, SYNC_ID);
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
    asc_sync_intra_kernel<<<numBlocks, 0>>>(input_device, output_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    bool passed = true;
    for (float value : output) {
        passed = passed && (value == static_cast<float>(MATRIX_DIM));
    }
    std::cout << (passed ? "[Success] asc_sync_intra_arrive passed."
                          : "[Failed] asc_sync_intra_arrive failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
