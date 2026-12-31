# asc_duplicate_highest_merge

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:55:45.417Z pushedAt=2026-12-28T11:33:30.844Z nl=2 -->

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

The header file path is `"c_api/reg_compute/compute/reg_broadcast.h"`.

Broadcasts the highest-order element of the source operand `src`, that is, the element with the largest subscript, to the positions in the destination operand `dst` filtered by `mask`. `mask` filters only the element positions in `dst` and does not affect the elements read from `src`; the elements in `dst` not filtered by `mask` retain their original values.

This API and [asc_duplicate_highest](asc_duplicate_highest.md) use the same broadcast data source. The difference is that this API uses merge mode to retain the elements in `dst` that do not participate in the calculation.

This API is a Reg vector calculation API and takes effect only on the AIV.

## Prototype

```cpp
// Placeholder form.
__simd_callee__ inline void asc_duplicate_highest_merge(vector_<dtype>& dst,
                                                        vector_<dtype> src,
                                                        vector_bool mask)
```

**The placeholder is described as follows:**

- `<dtype>` can be: `int8_t`, `uint8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, and `float`.

### Typical Prototype Example

```cpp
__simd_callee__ inline void asc_duplicate_highest_merge(vector_float& dst,
                                                        vector_float src,
                                                        vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Input/Output | Destination operand (vector data register). The elements filtered by `mask` are written with the broadcast value, and the elements not filtered retain the values from before calling the API. The data type must be consistent with `src`. |
| src | Input | Source operand (vector data register), whose highest-order element serves as the data to be broadcast. The data type must be consistent with `dst`. |
| mask | Input | Valid indicator for element operations on the destination operand (mask register). When the corresponding bit is 1, the element in `dst` is written with the highest-order element of `src`; when it is 0, the element in `dst` retains its original value. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- For general constraints on Reg vector calculation C APIs, see [General Constraints](../overview.md#constraints).
- `mask` filters only the positions in `dst` where the broadcast value is written, and does not filter the elements in `src`. Regardless of whether the highest-order bit of `mask` is valid, the data to be broadcast is always the highest-order element of `src`.
- `dst` must be initialized before calling the API; otherwise, the values of the elements not filtered by `mask` are undefined.
- Data dependencies within the same register are ordered by hardware, so no additional synchronization instructions are needed. Between this API and the preceding or following Reg data copy APIs, if different registers access the same Unified Buffer (UB) address with a read-after-write or write-after-write dependency, call [asc_mem_bar](../reg_sync/asc_mem_bar.md) for synchronization.

## Examples

Save the following code as `example.asc` and compile and run it with the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the `dav-3510` NPU architecture) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

The following example broadcasts the highest-order element of `src` to the first four elements of `dst`, while the remaining elements not filtered by `mask` retain their original values.

```cpp
#include <cstdint>
#include <iostream>
#include <vector>

#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;

constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t DATA_BYTES = 133 * sizeof(float);
// Record the actual processing length uniformly to calculate the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(float);
// Round up by the per-round processing capacity to ensure that tail blocks of non-integral register length are also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity by complete register blocks to avoid out-of-bounds access to the entire register in the tail round; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t ACTIVE_COUNT = 16;
constexpr uint32_t BUFFER_BYTES = TOTAL_LENGTH * sizeof(float);
constexpr uint32_t PADDED_BUFFER_BYTES = PADDED_ELEMENT_COUNT * sizeof(float);
constexpr float INITIAL_VALUE = -1.0f;

__simd_vf__ inline void duplicate_highest_merge(__ubuf__ float* dst, __ubuf__ float* src, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_float dst_reg;
    vector_float src_reg;
    // The number of remaining valid elements is updated by asc_update_mask_b32 in each round, so there is no need to recalculate it by offset.
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        // active_mask controls the positions where the broadcast takes effect in the current round: at most the first ACTIVE_COUNT elements are enabled, and only valid elements are enabled when the tail block is insufficient.
        // For example, when 133 elements are processed at 64 per round and ACTIVE_COUNT is 16, the three rounds enable 16, 16, and 5 elements respectively.
        // remaining_length_active is an independent count for the current round; update_mask decrements it to 0, so it must be recalculated in each round.
        // It must be calculated before generating store_mask, because generating store_mask updates remaining_length, which is used across rounds.
        uint32_t remaining_length_active = remaining_length < ACTIVE_COUNT ? remaining_length : ACTIVE_COUNT;
        vector_bool active_mask = asc_update_mask_b32(remaining_length_active);
        // store_mask controls the write-back range; the three rounds write back 64, 64, and 5 valid elements respectively, and automatically update the remaining count.
        // Positions where the broadcast does not take effect may also need to be written back, so active_mask cannot be used directly in place of store_mask.
        vector_bool store_mask = asc_update_mask_b32(remaining_length);
        asc_loadalign(dst_reg, dst + offset);
        asc_loadalign(src_reg, src + offset);
        asc_duplicate_highest_merge(dst_reg, src_reg, active_mask);
        asc_storealign(dst + offset, dst_reg, store_mask);
    }
}

__global__ __vector__ void asc_duplicate_highest_merge_kernel(__gm__ float* dst, __gm__ float* src)
{
    asc_init();
    __ubuf__ float dst_local[PADDED_ELEMENT_COUNT];
    __ubuf__ float src_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(dst_local, dst, PADDED_BUFFER_BYTES);
    asc_copy_gm2ub_align(src_local, src, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(float));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<duplicate_highest_merge>(dst_local, src_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<float> src(PADDED_ELEMENT_COUNT);
    std::vector<float> output(PADDED_ELEMENT_COUNT, INITIAL_VALUE);
    std::vector<float> golden(TOTAL_LENGTH, INITIAL_VALUE);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) src[i] = static_cast<float>(i + 1);
    for (uint32_t i = TOTAL_LENGTH; i < PADDED_ELEMENT_COUNT; ++i) {
        src[i] = -1000.0f - static_cast<float>(i);
    }
    for (uint32_t repeat = 0; repeat < REPEAT_COUNT; ++repeat) {
        const uint32_t offset = repeat * ELEMENTS_PER_REGISTER;
        const uint32_t remaining = TOTAL_LENGTH - offset;
        // Retain the number of remaining valid elements for updating the mask to process the tail block.
        const uint32_t remaining_length = remaining < ELEMENTS_PER_REGISTER ? remaining : ELEMENTS_PER_REGISTER;
        const uint32_t remaining_length_active = remaining_length < ACTIVE_COUNT ? remaining_length : ACTIVE_COUNT;
        const float register_highest = src[offset + ELEMENTS_PER_REGISTER - 1];
        for (uint32_t i = 0; i < remaining_length_active; ++i) golden[offset + i] = register_highest;
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    float* src_device = nullptr;
    float* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src_device, PADDED_BUFFER_BYTES, src.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(dst_device, PADDED_BUFFER_BYTES, output.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_duplicate_highest_merge_kernel<<<1, 0>>>(dst_device, src_device);
    aclrtSynchronizeDevice();
    output.resize(TOTAL_LENGTH);
    aclrtMemcpy(output.data(), output.size() * sizeof(float), dst_device, output.size() * sizeof(float),
        ACL_MEMCPY_DEVICE_TO_HOST);

    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_duplicate_highest_merge passed."
                        : "[Failed] asc_duplicate_highest_merge failed.") << std::endl;
    aclrtFree(dst_device);
    aclrtFree(src_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
