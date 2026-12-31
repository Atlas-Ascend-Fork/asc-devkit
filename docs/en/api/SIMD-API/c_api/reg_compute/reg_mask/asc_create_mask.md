# asc_create_mask

<!-- md-trans-meta sourceCommit=c456d42736a5aeb17fbb4c42157cea8f41cfd3fd translatedAt=2026-12-28T15:28:13.278Z pushedAt=2026-12-29T08:12:46.171Z nl=2 -->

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

Generates the corresponding mask register according to the passed pat_mode, supporting three bit width modes: b8, b16, and b32. The pat_mode parameter specifies the mode of the mask, that is, which positions of elements participate in calculation.

Bit width mode description:

- b8 mode: Each bit corresponds to one 8-bit element (256 elements in total), used for vector computation of 8-bit data types.
- b16 mode: Every 2 bits correspond to one 16-bit element (128 elements in total), used for vector computation of 16-bit data types.
- b32 mode: Every 4 bits correspond to one 32-bit element (64 elements in total), used for vector computation of 32-bit data types.

**Figure 1** asc_create_mask principle

![asc_create_mask principle](../../../../figures/capi_create_mask.png)

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

```c
asc_create_mask_b8(pat_mode)
asc_create_mask_b16(pat_mode)
asc_create_mask_b32(pat_mode)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| pat_mode | Input | Mask mode. The values are as follows:<br>&bull; PAT_ALL: All elements are set as valid data and all participate in calculation.<br>&bull; PAT_VL1: The lowest 1 element is set as valid data.<br>&bull; PAT_VL2: The lowest 2 elements are set as valid data.<br>&bull; PAT_VL3: The lowest 3 elements are set as valid data.<br>&bull; PAT_VL4: The lowest 4 elements are set as valid data.<br>&bull; PAT_VL8: The lowest 8 elements are set as valid data.<br>&bull; PAT_VL16: The lowest 16 elements are set as valid data.<br>&bull; PAT_VL32: The lowest 32 elements are set as valid data.<br>&bull; PAT_VL64: The lowest 64 elements are set as valid data.<br>&bull; PAT_VL128: The lowest 128 elements are set as valid data.<br>&bull; PAT_M3: Elements whose subscripts are multiples of 3 are set as valid data.<br>&bull; PAT_M4: Elements whose subscripts are multiples of 4 are set as valid data.<br>&bull; PAT_H: The lower half of the elements are set as valid data.<br>&bull; PAT_Q: The lower quarter of the elements are set as valid data.<br>&bull; PAT_ALLF: All elements are set as invalid elements and none participate in calculation. |

## Return Value

vector_bool, mask register.

## Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- During Reg vector computation, if `mask` is not set properly and an invalid memory position is accessed, undefined behavior occurs.
- The maximum number of mask registers is 8. Mask registers exceeding this limit are written to the reserved 8K Unified Buffer (UB) memory, which may cause performance degradation. The compiler automatically reuses registers and reserved memory whose lifecycles have ended. If both are available, registers are reused first.

## Examples

After saving the code as `example.asc`, it can be compiled and run using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture according to the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id10 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id10 -->
```cpp
/*
 * The following example performs addition on 259 half elements.
 * The remaining element count is manually maintained in each round. The first two rounds use `PAT_ALL`, and the last round uses `PAT_VL3` to process 3 tail elements.
 * The padding area uses a sentinel value, and the result verification checks whether it remains unchanged.
 * pat_mode supports only the modes listed in Table 1. For other tail block lengths, select a suitable mode or use another processing method.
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
    uint32_t remaining = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        // half is 16-bit data, so b16 is used. For other data types, select b8 or b32 according to the element bit width.
        // The tail block in this example is fixed at 3 elements, so PAT_VL3 is selected. The API does not automatically update remaining.
        vector_bool mask = remaining >= one_repeat_size ? asc_create_mask_b16(PAT_ALL)
                                                        : asc_create_mask_b16(PAT_VL3);
        asc_loadalign(src0_reg, src0 + offset);
        asc_loadalign(src1_reg, src1 + offset);
        asc_add(dst_reg, src0_reg, src1_reg, mask);
        asc_storealign(dst + offset, dst_reg, mask);
        remaining = remaining > one_repeat_size ? remaining - one_repeat_size : 0;
    }
}

__global__ __vector__ void asc_create_mask_kernel(__gm__ half* dst, __gm__ half* src0, __gm__ half* src1)
{
    asc_init();
    __ubuf__ half dst_local[BUFFER_ELEMENTS];
    __ubuf__ half src0_local[BUFFER_ELEMENTS];
    __ubuf__ half src1_local[BUFFER_ELEMENTS];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(output_local, input, BUFFER_BYTES); // Used as a sentinel for judgment.
    asc_copy_gm2ub_align(src0_local, src0, BUFFER_BYTES);
    asc_copy_gm2ub_align(src1_local, src1, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(half));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<add_vf>(dst_local, src0_local, src1_local, one_repeat_size, repeat_time);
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
    asc_create_mask_kernel<<<1, 0>>>(dst_device, src0_device, src1_device);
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
    std::cout << (passed ? "[Success] asc_create_mask_b16 passed." : "[Failed] asc_create_mask_b16 failed.") << std::endl;
    if (src0_device != nullptr) aclrtFree(src0_device);
    if (src1_device != nullptr) aclrtFree(src1_device);
    if (dst_device != nullptr) aclrtFree(dst_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
