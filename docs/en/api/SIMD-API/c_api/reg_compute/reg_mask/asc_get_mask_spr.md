# asc_get_mask_spr

<!-- md-trans-meta sourceCommit=c456d42736a5aeb17fbb4c42157cea8f41cfd3fd translatedAt=2026-12-28T15:28:16.842Z pushedAt=2026-12-29T08:12:46.172Z nl=2 -->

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

The header file path is `"c_api/reg_compute/compute/reg_mask.h"`.

Reads the mask value from the SPR (Special Purpose Register) and returns it after formatting it according to the data type.

- For the b16 data type: reads 128 bits of mask data from the SPR, expands each bit to 2 bits, and assembles them into a 256-bit mask register to return.
- For the b32 data type: reads 64 bits of mask data from the SPR, expands each bit to 4 bits, and assembles them into a 256-bit mask register to return.

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

```c
__simd_callee__ inline vector_bool asc_get_mask_spr_b16()
__simd_callee__ inline vector_bool asc_get_mask_spr_b32()
```

## Parameters

None

## Return Value

vector_bool, the mask register.

## Constraints

- For the general constraints of Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- During Reg vector computation, if `mask` is not set properly and causes access to an invalid memory location, undefined behavior occurs.
- This API must be called within a Vector Function (a function marked with `__simd_vf__`).
- [asc_set_vector_mask](../../vector_compute/vector_mask_config/asc_set_vector_mask.md) is used to set the mask register outside the VF scenario. When configuring Reg vector computation, use `asc_get_mask_spr_b16` or `asc_get_mask_spr_b32` to obtain the mask register value. It is more recommended to use the APIs within the VF scenario ([asc_create_mask](./asc_create_mask.md) and [asc_update_mask.md](./asc_update_mask.md)) to complete the Reg vector computation mask configuration.

## Examples

The following example performs addition on 259 `half` elements. The SPR mask is set outside the VF through `asc_set_vector_mask`, and the mask is read inside the VF using `asc_get_mask_spr_b16`. The first two complete blocks are fully valid, and only the lower 3 elements of the tail block are valid; the padding area is verified with a sentinel value.

After saving the code as `example.asc`, it can be compiled and run through the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```cpp
/*
 * Performs addition on 259 half elements. Sets the SPR mask outside the VF, and reads and uses the mask inside the VF.
 * Uses a fully valid mask for the two complete register blocks, and a mask with only the lower 3 bits valid for the tail block.
 */
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;
constexpr uint32_t ELEMENTS_PER_REGISTER = 128;
constexpr uint32_t TAIL_ELEMENTS = 3;
constexpr uint32_t TOTAL_LENGTH = 2 * ELEMENTS_PER_REGISTER + TAIL_ELEMENTS;
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_ELEMENTS = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = BUFFER_ELEMENTS * sizeof(half);

__simd_vf__ inline void add_vf(__ubuf__ half* dst, __ubuf__ half* src0, __ubuf__ half* src1,
                                uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_half src0_reg, src1_reg, dst_reg;
    // Read the SPR mask configured outside the VF; half data uses b16 mode.
    vector_bool mask = asc_get_mask_spr_b16();
    for (uint32_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        asc_loadalign(src0_reg, src0 + offset);
        asc_loadalign(src1_reg, src1 + offset);
        asc_add(dst_reg, src0_reg, src1_reg, mask);
        asc_storealign(dst + offset, dst_reg, mask);
    }
}

__global__ __vector__ void asc_get_mask_spr_kernel(__gm__ half* dst, __gm__ half* src0, __gm__ half* src1)
{
    asc_init();
    __ubuf__ half dst_local[BUFFER_ELEMENTS];
    __ubuf__ half src0_local[BUFFER_ELEMENTS];
    __ubuf__ half src1_local[BUFFER_ELEMENTS];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src0_local, src0, BUFFER_BYTES);
    asc_copy_gm2ub_align(src1_local, src1, BUFFER_BYTES);
    asc_copy_gm2ub_align(dst_local, dst, BUFFER_BYTES); // Used as a sentinel check.
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(half));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    uint16_t full_repeat_time = repeat_time - 1;
    // Both complete blocks are fully valid. Each SPR bit corresponds to one half element.
    asc_set_vector_mask(UINT64_MAX, UINT64_MAX);
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<add_vf>(dst_local, src0_local, src1_local, one_repeat_size, full_repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);
    // Wait for the previous VF to finish using the SPR mask, then set the lower 3 bits of the tail block.
    asc_sync();
    asc_set_vector_mask(0, (1ULL << TAIL_ELEMENTS) - 1);
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<add_vf>(dst_local + full_repeat_time * one_repeat_size,
                        src0_local + full_repeat_time * one_repeat_size,
                        src1_local + full_repeat_time * one_repeat_size, one_repeat_size, 1);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    constexpr float SENTINEL = -999.0f; // Sentinel.
    std::vector<half> src0(BUFFER_ELEMENTS, half(0));
    std::vector<half> src1(BUFFER_ELEMENTS, half(0));
    std::vector<half> output(BUFFER_ELEMENTS, half(SENTINEL));
    std::vector<half> expected(BUFFER_ELEMENTS, half(SENTINEL));
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        const int32_t lhs = static_cast<int32_t>(i % 31) - 15;
        const int32_t rhs = static_cast<int32_t>(i % 13) - 6;
        src0[i] = half(lhs);
        src1[i] = half(rhs);
        expected[i] = half(lhs + rhs);
    }

    if (aclInit(nullptr) != ACL_SUCCESS) return 1;
    if (aclrtSetDevice(0) != ACL_SUCCESS) {
        aclFinalize();
        return 1;
    }
    half* src0_device = nullptr;
    half* src1_device = nullptr;
    half* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src0_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&src1_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src0_device, BUFFER_BYTES, src0.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(src1_device, BUFFER_BYTES, src1.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(dst_device, BUFFER_BYTES, output.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_get_mask_spr_kernel<<<1, 0>>>(dst_device, src0_device, src1_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BUFFER_BYTES, dst_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    bool passed = true;
    for (uint32_t i = 0; i < BUFFER_ELEMENTS && passed; ++i) {
        if (static_cast<float>(output[i]) != static_cast<float>(expected[i])) {
            std::cout << "Mismatch at " << i << ": actual=" << static_cast<float>(output[i])
                      << ", expected=" << static_cast<float>(expected[i]) << std::endl;
            passed = false;
        }
    }
    std::cout << (passed ? "[Success] asc_get_mask_spr_b16 passed." : "[Failed] asc_get_mask_spr_b16 failed.") << std::endl;
    if (src0_device != nullptr) aclrtFree(src0_device);
    if (src1_device != nullptr) aclrtFree(src1_device);
    if (dst_device != nullptr) aclrtFree(dst_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
