# asc_mul_scalar_float2half_rna

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:36:07.222Z pushedAt=2026-12-28T11:33:30.910Z nl=2 -->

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

The header file path is `"c_api/reg_compute/compute/reg_fused.h"`.

The `_rna` suffix indicates the ROUND rounding mode. This naming is consistent with the actual rounding behavior; the multiplication, type conversion, mask, and even/odd position semantics remain unchanged.

According to `mask`, the source operand `src` (float type) is multiplied element-wise by the scalar `value`, and then converted to the half type using the ROUND rounding mode to obtain the computation result. The computation formula is as follows:

$$
dst_i = round\_to\_half(src_i \times value)
$$

Because the bit-width ratio between the source operand and destination operand types is 2:1, when writing data, a VL-sized data block must be divided into two parts. The `dst_pos` parameter specifies whether the result is written to even-indexed or odd-indexed positions in `dst`, and the unwritten positions are set to 0.

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

```cpp
// Return the result via the function return value, and write data to even-indexed positions.
__simd_callee__ inline vector_half asc_mul_scalar_float2half_rna(vector_float src,
                                                                float value,
                                                                vector_bool mask,
                                                                std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

// Return the result via the function return value, and write data to odd-indexed positions.
__simd_callee__ inline vector_half asc_mul_scalar_float2half_rna(vector_float src,
                                                                float value,
                                                                vector_bool mask,
                                                                std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)

// Output the result via the reference parameter, and write data to even-indexed positions.
__simd_callee__ inline void asc_mul_scalar_float2half_rna(vector_half& dst,
                                                         vector_float src,
                                                         float value,
                                                         vector_bool mask,
                                                         std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

// Output the result via the reference parameter, and write data to odd-indexed positions.
__simd_callee__ inline void asc_mul_scalar_float2half_rna(vector_half& dst,
                                                         vector_float src,
                                                         float value,
                                                         vector_bool mask,
                                                         std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| -------- | --------- | -------------------------------------------------------------------------------------------------------------------------------------------------------- |
| dst | Output | Destination operand (vector data register, half type). |
| src | Input | Source operand (vector data register, float type). |
| value | Input | Source operand (scalar, float type). |
| mask | Input | Mask register, used to control whether each element participates in the computation. When the bit in `mask` corresponding to an element is 1, the element participates in the computation; when it is 0, the element does not participate. |
| dst_pos | Input | Data write position mode, with the value `ASC_POSITION_EVEN` (even positions) or `ASC_POSITION_ODD` (odd positions). When even positions are selected, odd positions are set to 0; when odd positions are selected, even positions are set to 0. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

- Output the result via the reference parameter: the computation result is written to `dst`.
- Return the result via the function return value: returns the computation result, of type `vector_half`.

## Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- When the `mask` bit is 0, the corresponding element of the result is set to 0.
- When `dst_pos` is `ASC_POSITION_EVEN`, the result is written to even-indexed positions of `dst`, and odd-indexed positions are set to 0; when `dst_pos` is `ASC_POSITION_ODD`, the result is written to odd-indexed positions of `dst`, and even-indexed positions are set to 0.

## Examples

Save the following code as `example.asc`, and then compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture according to the actual product model. For the mapping between specific products and NPU architectures, see [__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```cpp
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;

template <typename T>
bool compare_data(const std::vector<T>& actual, const std::vector<T>& expected, double tolerance = 0.0)
{
    if (actual.size() != expected.size()) return false;
    for (size_t i = 0; i < actual.size(); ++i) {
        if (actual[i] == expected[i]) continue;
        const double diff = static_cast<double>(actual[i]) - static_cast<double>(expected[i]);
        if (!(diff <= tolerance && diff >= -tolerance)) return false;
    }
    return true;
}

constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t DATA_BYTES = 133 * sizeof(half);
// Record the actual processing length uniformly, to compute the number of iterations and limit the valid range of the tail loop.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(half);
// Round up according to the per-loop processing capability, to ensure that the tail block of a non-whole-register length is also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity according to complete register blocks, to avoid out-of-bounds access to the whole register in the tail loop; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr float SCALAR_VALUE = 2.0f;

__simd_vf__ inline void compute(__ubuf__ half* dst, __ubuf__ float* src, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Retain the number of remaining valid elements, for updating the mask to process the tail block.
    uint32_t remaining_length = TOTAL_LENGTH;
    vector_bool mask_b16_all = asc_create_mask_b16(PAT_ALL);
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_half dst_reg;
        vector_float src_reg;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_loadalign(src_reg, src + offset);
        asc_mul_scalar_float2half_rna(dst_reg, src_reg, SCALAR_VALUE, mask, ASC_POSITION_EVEN);
        asc_storealign(dst + offset * 2, dst_reg, mask_b16_all);
    }
}

__global__ __vector__ void asc_mul_scalar_float2half_rna_kernel(__gm__ half* dst, __gm__ float* src)
{
    asc_init();
    __ubuf__ half dst_local[PADDED_ELEMENT_COUNT * 2];
    __ubuf__ float src_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src_local, src, PADDED_ELEMENT_COUNT * sizeof(float));
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(float));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<compute>(dst_local, src_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, PADDED_ELEMENT_COUNT * sizeof(float));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<float> src(PADDED_ELEMENT_COUNT, 0.0f);
    std::vector<half> output(PADDED_ELEMENT_COUNT * 2, half(0));
    std::vector<half> golden(PADDED_ELEMENT_COUNT * 2, half(0));
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        src[i] = (static_cast<int>(i) - 16) * 0.25f;
    }
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        golden[2 * i] = static_cast<half>(src[i] * SCALAR_VALUE);
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    float* src_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src_device), (PADDED_ELEMENT_COUNT) * sizeof(float),
        ACL_MEM_MALLOC_HUGE_FIRST);
    half* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), (PADDED_ELEMENT_COUNT * 2) * sizeof(half),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src_device, src.size() * sizeof(float), src.data(), src.size() * sizeof(float),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_mul_scalar_float2half_rna_kernel<<<1, 0>>>(dst_device, src_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(half), dst_device, output.size() * sizeof(half),
        ACL_MEMCPY_DEVICE_TO_HOST);
    bool passed = true;
    for (uint32_t i = 0; i < TOTAL_LENGTH * 2; ++i) {
        passed = passed && compare_data(std::vector<half>{output[i]}, std::vector<half>{golden[i]}, 1e-3);
    }
    std::cout << (passed ? "[Success] asc_mul_scalar_float2half_rna passed." : "[Failed] asc_mul_scalar_float2half_rna failed.") << std::endl;
    aclrtFree(dst_device);
    aclrtFree(src_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
