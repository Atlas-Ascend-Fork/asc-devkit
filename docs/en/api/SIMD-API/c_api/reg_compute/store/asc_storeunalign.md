# asc_storeunalign

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:05:27.348Z pushedAt=2026-12-28T11:33:30.956Z nl=2 -->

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

The header file path is `"c_api/reg_compute/store/storeunalign.h"`.

Moves the first `count` elements in the vector data register consecutively to a Unified Buffer (UB) address that is not 32-byte aligned. `src0` is an unaligned register, passed by reference and updated after the call to this API with the tail data of this move-out, for continued concatenation by the next call to this API or the unaligned move-out finalization API. After each call, you must manually update the address of the destination operand in the UB.

The vector data register move-out principle is as follows:
Let the start address of the destination operand be `dst_start`, the end address be `dst_end`, and the number of tail block elements be `unalign_count = (dst_end - dst_end / 32 * 32) / sizeof(T)`.
The moved data is then divided into two parts:

- The 32B-aligned main block part `UB[dst_start, dst_end - unalign_count * sizeof(T)]`.
- The non-32B-aligned tail block part `UB[dst_end - unalign_count * sizeof(T), dst_end]`.

When this API is executed, it moves the main block out to the UB and temporarily stores the tail block in the unaligned register [0, `unalign_count`]. When called consecutively, this API can concatenate the previous **consecutive tail block** with the main block part of this move, and simultaneously update the tail block data of this move into the unaligned register. The first move can use an uninitialized unaligned register. If the tail block of the previous move and the main block of this move are not consecutive, each tail block process requires calling the post-processing API [asc_storeunalign_post](asc_storeunalign_post.md). If they are consecutive, only the last tail block process requires calling the post-processing API.

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

```c
// Placeholder form.
__simd_callee__ inline void asc_storeunalign(__ubuf__ <dtype>* dst,
                                             vector_store_unalign& src0,
                                             vector_<dtype> src1,
                                             uint32_t count)
```

### dtype Supported Data Types

The values of `dtype` are: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, and `int64_t`. The corresponding vector register type is `vector_<dtype>`, and `int4b_t` corresponds to `vector_int4x2_t`.

### Typical Function Prototype Example

```c
__simd_callee__ inline void asc_storeunalign(__ubuf__ uint8_t* dst,
                                             vector_store_unalign& src0,
                                             vector_uint8_t src1,
                                             uint32_t count)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Start address of the destination operand in the UB, of type `__ubuf__ <dtype>*`. The address does not need to be 32-byte aligned, but must be aligned to `sizeof(dtype)` bytes. |
| src0 | Input/Output | Unaligned register, of type `vector_store_unalign`, with a length of 32 bytes. It carries the tail block moved out previously and temporarily stores the tail block moved out this time. No initialization is required before the first call. |
| src1 | Input | Source operand (vector data register). Its data type must be consistent with `dst`. |
| count | Input | Number of elements moved out this time, of type `uint32_t`, not exceeding the maximum number of elements that a single vector data register can hold. |

For details about vector data registers and unaligned registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

### General Constraints

- For general constraints on Reg vector compute C APIs, see [General Constraints](../overview.md#constraints).
- The UB capacity upper limit is 256KB. The available capacity for users varies with compile options and programming scenarios (by default, 6KB SIMD VF stack + 2KB Ascend C reserved, leaving 248KB available; in SIMD+SIMT mixed programming, an additional 32KB to 128KB is allocated as Data Cache, further reducing the available capacity). After the destination operand address is offset, it must not exceed the actual available capacity; otherwise an error is reported.
- If this instruction has a data dependency with other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to serialize multiple instructions and prevent abnormal data.

### Instruction Constraints

- When called consecutively, the same `src0` must be reused, and `dst` must be updated according to the number of elements moved out.
- After calling this API, call [asc_storeunalign_post](asc_storeunalign_post.md) to process the tail block of the unaligned move-out. The tail block data is stored in the same unaligned register.
- The maximum value of `count` does not exceed the number of elements that a single vector data register can hold. The destination access range must not exceed the UB available capacity upper limit; otherwise an error is reported.

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;

constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
constexpr uint32_t DATA_BYTES = 300 * sizeof(uint8_t);
// Record the actual processing length uniformly, to compute the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint8_t);
// Round up by the per-round processing capacity to ensure that tail blocks of non-whole-register length are also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity by whole register blocks to avoid out-of-bounds whole-register access in the tail round; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t START_OFFSET = 8;
constexpr uint32_t PADDED_OUTPUT_BYTES = START_OFFSET + PADDED_ELEMENT_COUNT;

__simd_vf__ inline void storeunalign_vf(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_store_unalign unalign_reg;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        const uint32_t count = (TOTAL_LENGTH - offset > ELEMENTS_PER_REGISTER) ?
            ELEMENTS_PER_REGISTER : TOTAL_LENGTH - offset;
        vector_uint8_t src;
        asc_loadalign(src, input + offset);
        asc_storeunalign(output + START_OFFSET + offset, unalign_reg, src, count);
    }
    asc_storeunalign_post(output + START_OFFSET, unalign_reg, TOTAL_LENGTH);
}

__global__ __vector__ void storeunalign_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[PADDED_OUTPUT_BYTES];
    __ubuf__ uint8_t input_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, PADDED_ELEMENT_COUNT);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<storeunalign_vf>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, PADDED_OUTPUT_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint8_t> input(PADDED_ELEMENT_COUNT, 0);
    std::vector<uint8_t> output(PADDED_OUTPUT_BYTES, 0);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) input[i] = static_cast<uint8_t>(i);
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), PADDED_ELEMENT_COUNT, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), PADDED_OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, PADDED_ELEMENT_COUNT, input.data(), PADDED_ELEMENT_COUNT, ACL_MEMCPY_HOST_TO_DEVICE);
    storeunalign_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), PADDED_OUTPUT_BYTES, output_device, PADDED_OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    bool passed = true;
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) passed = passed && output[START_OFFSET + i] == input[i];
    std::cout << (passed ? "[Success] asc_storeunalign completed."
                         : "[Failed] asc_storeunalign output mismatch.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
