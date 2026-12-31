# asc_deintlv

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:47:46.995Z pushedAt=2026-12-28T11:33:30.927Z nl=2 -->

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

The header file path is `"c_api/reg_compute/compute/reg_permute_sel.h"`.

Deinterleaves the elements in src0 and src1 and stores them into dst0 and dst1. This API provides two function modes: vector data deinterleaving and mask deinterleaving:

- **Vector data deinterleaving**: Deinterleaves the valid elements in two source vector data registers pair by pair. The even-indexed elements of src0 are written to the first half of dst0, and the odd-indexed elements are written to the first half of dst1. The even-indexed elements of src1 are written to the second half of dst0, and the odd-indexed elements are written to the second half of dst1.
- **Mask deinterleaving**: Groups the bits in two source mask registers according to the granularity specified by the API suffix and then deinterleaves them. `asc_deintlv_b8` uses 1 bit per group, `asc_deintlv_b16` uses 2 bits per group, and `asc_deintlv_b32` uses 4 bits per group. The order of bits within a group remains unchanged. Groups are numbered from 0 starting from the low bit to the high bit. The even-indexed groups of src0 are written to the first half of dst0, and the odd-indexed groups are written to the first half of dst1. The even-indexed groups of src1 are written to the second half of dst0, and the odd-indexed groups are written to the second half of dst1.

Using the int8_t data type as an example, the implementation flow of asc_deintlv is shown in Figure 1:

**Figure 1** Deinterleaving implementation flow

![Deinterleaving implementation flow](../../../../figures/capi_deintlv_reg.png)

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

### Vector Data Deinterleaving

```c
// Placeholder form.
__simd_callee__ inline void asc_deintlv(vector_<dtype>& dst0,
                                        vector_<dtype>& dst1,
                                        vector_<dtype> src0,
                                        vector_<dtype> src1)
```

#### Supported Data Types for dtype

`dtype` can be: `int8_t`, `uint8_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, and `float`.

#### Typical Function Prototype Example

```c
// Example: Deinterleave a half vector data register.
__simd_callee__ inline void asc_deintlv(vector_half& dst0,
                                        vector_half& dst1,
                                        vector_half src0,
                                        vector_half src1)
```

### Mask Deinterleaving

```c
__simd_callee__ inline void asc_deintlv_b8(vector_bool& dst0,
                                            vector_bool& dst1,
                                            vector_bool src0,
                                            vector_bool src1)
__simd_callee__ inline void asc_deintlv_b16(vector_bool& dst0,
                                            vector_bool& dst1,
                                            vector_bool src0,
                                            vector_bool src1)
__simd_callee__ inline void asc_deintlv_b32(vector_bool& dst0,
                                            vector_bool& dst1,
                                            vector_bool src0,
                                            vector_bool src1)
```

## Parameters

**Table 1** Parameter description (operands are vector data registers)

| Parameter | Input/Output | Description |
|---|---|---|
| dst0 | Output | Purpose vector data register, into which the set of even-indexed elements after deinterleaving is written. dtype must be consistent with dst1, src0, and src1. |
| dst1 | Output | Purpose vector data register, into which the set of odd-indexed elements after deinterleaving is written. dtype must be consistent with dst0, src0, and src1. |
| src0 | Input | Source vector data register, an operand involved in deinterleaving. dtype must be consistent with dst0. Its even-indexed elements are written to the first half of dst0, and its odd-indexed elements are written to the first half of dst1. |
| src1 | Input | Source vector data register, an operand involved in deinterleaving. dtype must be consistent with dst0. Its even-indexed elements are written to the second half of dst0, and its odd-indexed elements are written to the second half of dst1. |

**Table 2** Parameter description (operands are mask registers)

| Parameter | Input/Output | Description |
|---|---|---|
| dst0 | Output | Purpose mask register, into which the set of even-indexed groups after deinterleaving is written. |
| dst1 | Output | Purpose mask register, into which the set of odd-indexed groups after deinterleaving is written. |
| src0 | Input | Source mask register, an operand involved in deinterleaving. Its even-indexed groups are written to the first half of dst0, and its odd-indexed groups are written to the first half of dst1. |
| src1 | Input | Source mask register, an operand involved in deinterleaving. Its even-indexed groups are written to the second half of dst0, and its odd-indexed groups are written to the second half of dst1. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- The data types of src0, src1, dst0, and dst1 must be consistent.
- src0 and src1 can be the same vector data register or mask register.
- dst0 and dst1 must be different vector data registers or mask registers. If they reference the same register, the two outputs overwrite each other and the result is undefined.
- The source operands and purpose operands are allowed to be the same vector data register, for example, asc_deintlv(src0, src1, src0, src1).

## Examples

After saving the code as `example.asc`, compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id10 -->
Using the Ascend 950PR&950DT products (corresponding to the `dav-3510` NPU architecture) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id10 -->

This example contains 133 valid float elements. The input is zero-padded to 192 elements and then deinterleaved by full register, and all 192 output elements are verified. Deinterleaving does not compact the tail block. The even-indexed and odd-indexed elements of src1 are still written starting from the second half of the two purpose registers, respectively.

```cpp
#include <cstdint>
#include <algorithm>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;

template <typename T>
void print_data(const char* label, const std::vector<T>& values)
{
    std::cout << label << ":";
    const size_t count = values.size() < 8 ? values.size() : 8;
    for (size_t i = 0; i < count; ++i) std::cout << ' ' << +values[i];
    if (values.size() > count) std::cout << " ...";
    std::cout << std::endl;
}

// The vector register of dav-3510 can hold 64 float elements.
constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t TOTAL_LENGTH = 133;
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Zero-pad to a full register to ensure that the last round of full-register reads and writes stays within the buffer.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;

__simd_vf__ inline void rearrange(__ubuf__ float* dst0, __ubuf__ float* dst1,
    __ubuf__ float* src0, __ubuf__ float* src1)
{
    vector_bool full_mask = asc_create_mask_b32(PAT_ALL);
    for (uint32_t i = 0; i < REPEAT_COUNT; ++i) {
        const uint32_t offset = i * ELEMENTS_PER_REGISTER;
        vector_float dst0_reg, dst1_reg, src0_reg, src1_reg;
        asc_loadalign(src0_reg, src0 + offset);
        asc_loadalign(src1_reg, src1 + offset);
        asc_deintlv(dst0_reg, dst1_reg, src0_reg, src1_reg);
        asc_storealign(dst0 + offset, dst0_reg, full_mask);
        asc_storealign(dst1 + offset, dst1_reg, full_mask);
    }
}
__global__ __vector__ void asc_deintlv_kernel(__gm__ float* dst0, __gm__ float* dst1,
    __gm__ float* src0, __gm__ float* src1)
{
    asc_init();
    __ubuf__ float dst0_local[PADDED_ELEMENT_COUNT], dst1_local[PADDED_ELEMENT_COUNT];
    __ubuf__ float src0_local[PADDED_ELEMENT_COUNT], src1_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src0_local, src0, PADDED_ELEMENT_COUNT * sizeof(float));
    asc_copy_gm2ub_align(src1_local, src1, PADDED_ELEMENT_COUNT * sizeof(float));
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<rearrange>(dst0_local, dst1_local, src0_local, src1_local);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst0, dst0_local, PADDED_ELEMENT_COUNT * sizeof(float));
    asc_copy_ub2gm_align(dst1, dst1_local, PADDED_ELEMENT_COUNT * sizeof(float));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<float> src0(PADDED_ELEMENT_COUNT), src1(PADDED_ELEMENT_COUNT);
    std::vector<float> output0(PADDED_ELEMENT_COUNT, 0), output1(PADDED_ELEMENT_COUNT, 0);
    std::vector<float> golden0(PADDED_ELEMENT_COUNT, 0), golden1(PADDED_ELEMENT_COUNT, 0);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) { src0[i] = static_cast<float>(i); src1[i] = 1000.0f + i; }
    for (uint32_t offset = 0; offset < PADDED_ELEMENT_COUNT; offset += ELEMENTS_PER_REGISTER) {
        // Deinterleaving always splits a full register into the first and second halves, and the tail block is not compacted.
        for (uint32_t i = 0; i < ELEMENTS_PER_REGISTER / 2; ++i) {
            golden0[offset + i] = src0[offset + 2 * i];
            golden1[offset + i] = src0[offset + 2 * i + 1];
            golden0[offset + ELEMENTS_PER_REGISTER / 2 + i] = src1[offset + 2 * i];
            golden1[offset + ELEMENTS_PER_REGISTER / 2 + i] = src1[offset + 2 * i + 1];
        }
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    float* src0_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src0_device), PADDED_ELEMENT_COUNT * sizeof(float),
        ACL_MEM_MALLOC_HUGE_FIRST);
    float* src1_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src1_device), PADDED_ELEMENT_COUNT * sizeof(float),
        ACL_MEM_MALLOC_HUGE_FIRST);
    float* dst0_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&dst0_device), PADDED_ELEMENT_COUNT * sizeof(float),
        ACL_MEM_MALLOC_HUGE_FIRST);
    float* dst1_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&dst1_device), PADDED_ELEMENT_COUNT * sizeof(float),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src0_device, src0.size() * sizeof(float), src0.data(), src0.size() * sizeof(float),
        ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(src1_device, src1.size() * sizeof(float), src1.data(), src1.size() * sizeof(float),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_deintlv_kernel<<<1, 0>>>(dst0_device, dst1_device, src0_device, src1_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output0.data(), output0.size() * sizeof(float), dst0_device, output0.size() * sizeof(float),
        ACL_MEMCPY_DEVICE_TO_HOST);
    aclrtMemcpy(output1.data(), output1.size() * sizeof(float), dst1_device, output1.size() * sizeof(float),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input 0", src0);
    print_data("Input 1", src1);
    print_data("Output 0", output0);
    print_data("Golden 0", golden0);
    print_data("Output 1", output1);
    print_data("Golden 1", golden1);
    const bool passed = std::equal(output0.begin(), output0.end(), golden0.begin()) &&
        std::equal(output1.begin(), output1.end(), golden1.begin());
    std::cout << (passed ? "[Success] asc_deintlv passed." : "[Failed] asc_deintlv failed.") << std::endl;
    aclrtFree(dst0_device);
    aclrtFree(dst1_device);
    aclrtFree(src0_device);
    aclrtFree(src1_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```

## See Also

| API | Description |
| --- | --- |
| [asc_intlv](asc_intlv.md) | Use asc_intlv when the split vector data needs to be re-interleaved. |
