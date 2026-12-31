# asc_exp_sub

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:34:40.408Z pushedAt=2026-12-28T11:33:30.907Z nl=2 -->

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

Subtracts `src1` from `src0` element-wise based on `mask`, and computes the natural exponential function with the difference as the exponent. The computation result is returned via the function return value or written to `dst`.

- `asc_exp_sub` is used for `float` type input. The computation formula is as follows:

  $$
  result_i = e^{src0_i - src1_i}
  $$

- `asc_exp_sub_half2float` is used for `half` type input. This API supports reading elements of even or odd indices from the source operands, converting them to the `float` type, and then performing the computation. The computation formula is as follows:

  $$
  \begin{cases}
  result_i = e^{float(src0_{2i}) - float(src1_{2i})} & \text{ Extract even-index elements} \\
  result_i = e^{float(src0_{2i+1}) - float(src1_{2i+1})} & \text{ Extract odd-index elements}
  \end{cases}
  $$

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

- Used to process source operands of the `float` data type.

  ```c
  // Return the result via the function return value.
  __simd_callee__ inline vector_float asc_exp_sub(vector_float src0,
                                                  vector_float src1,
                                                  vector_bool mask)

  // Output the result via a reference parameter.
  __simd_callee__ inline void asc_exp_sub(vector_float& dst,
                                          vector_float src0,
                                          vector_float src1,
                                          vector_bool mask)
  ```

- Processes source operands of the `half` data type, and supports reading source data of even or odd indices.

  ```c
  // Return the result via the function return value (placeholder form).
  __simd_callee__ inline vector_float asc_exp_sub_half2float(vector_half src0,
                                                             vector_half src1,
                                                             vector_bool mask,
                                                             std::integral_constant<asc_position_mode, <src_pos>> src_pos)

  // Output the result via a reference parameter (placeholder form).
  __simd_callee__ inline void asc_exp_sub_half2float(vector_float& dst,
                                                     vector_half src0,
                                                     vector_half src1,
                                                     vector_bool mask,
                                                     std::integral_constant<asc_position_mode, <src_pos>> src_pos)
  ```

  **The placeholders are described as follows:**

  - `<src_pos>` supports `ASC_POSITION_EVEN` and `ASC_POSITION_ODD`.

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| ------ | --------- | ---- |
| dst | Output | Destination operand (vector data register). |
| src0 | Input | Source operand 0 (vector data register). |
| src1 | Input | Source operand 1 (vector data register). |
| mask | Input | Mask register, used to control whether each element participates in the computation. When the bit in `mask` corresponding to an output element is 1, the element participates in the computation; when it is 0, the element does not participate. |
| src_pos | Input | Indicates the read position of the source operands. When the value is `ASC_POSITION_EVEN`, even-index elements are read; when the value is `ASC_POSITION_ODD`, odd-index elements are read. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

- The function prototype for outputting the result via a reference parameter has no return value, and the computation result is written to `dst`.
- The function prototype for outputting the result via the function return value returns the computation result, and the return value type is `vector_float`.

## Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- When the `mask` bit is 0, the corresponding element of the result is set to 0.
- Precision is improved during computation only when the output data type has a larger bit width than the input.

## Examples

Save the following code as `example.asc`, and then compile and run it via the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Take the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example. The compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 -lm && ./main
```

**Note:** The host-side golden computation in this example calls the mathematical function `std::exp` provided by libm. The compile command must retain `-lm` to link the math library.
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
void print_data(const char* label, const std::vector<T>& values)
{
    std::cout << label << ":";
    const size_t count = values.size() < 8 ? values.size() : 8;
    for (size_t i = 0; i < count; ++i) std::cout << ' ' << static_cast<float>(values[i]);
    if (values.size() > count) std::cout << " ...";
    std::cout << std::endl;
}

bool compare_data(const std::vector<float>& actual, const std::vector<float>& expected, double tolerance)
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
constexpr uint32_t FLOAT_COUNT = 133;
// Round up based on the single-round processing capability to ensure that the tail block of non-integer register length is also processed.
constexpr uint32_t REPEAT_COUNT = (FLOAT_COUNT + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_FLOAT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t HALF_COUNT = FLOAT_COUNT * 2;
constexpr uint32_t PADDED_HALF_COUNT = REPEAT_COUNT * 128;

constexpr uint32_t DATA_BYTES = FLOAT_COUNT * sizeof(float);
// Record the actual processing length uniformly for calculating the number of iterations and limiting the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = FLOAT_COUNT;
__simd_vf__ inline void compute(__ubuf__ float* float_dst, __ubuf__ float* half_even_dst,
    __ubuf__ float* half_odd_dst, __ubuf__ float* float_src0, __ubuf__ float* float_src1,
    __ubuf__ half* half_src0, __ubuf__ half* half_src1, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Reserve the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = FLOAT_COUNT;
    uint32_t remaining_length_2 = HALF_COUNT;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_float float_src0_reg;
        vector_float float_src1_reg;
        vector_half half_src0_reg;
        vector_half half_src1_reg;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        vector_bool mask_b16 = asc_update_mask_b16(remaining_length_2);
        asc_loadalign(float_src0_reg, float_src0 + offset);
        asc_loadalign(float_src1_reg, float_src1 + offset);
        asc_loadalign(half_src0_reg, half_src0 + offset * 2);
        asc_loadalign(half_src1_reg, half_src1 + offset * 2);

        vector_float float_result = asc_exp_sub(float_src0_reg, float_src1_reg, mask);
        vector_float half_even_result;
        asc_exp_sub_half2float(half_even_result, half_src0_reg, half_src1_reg, mask_b16,
            ASC_POSITION_EVEN);
        vector_float half_odd_result = asc_exp_sub_half2float(half_src0_reg, half_src1_reg,
            mask_b16, ASC_POSITION_ODD);

        asc_storealign(float_dst + offset, float_result, mask);
        asc_storealign(half_even_dst + offset, half_even_result, mask);
        asc_storealign(half_odd_dst + offset, half_odd_result, mask);
    }
}

__global__ __vector__ void asc_exp_sub_kernel(__gm__ float* float_dst, __gm__ float* half_even_dst,
    __gm__ float* half_odd_dst, __gm__ float* float_src0, __gm__ float* float_src1,
    __gm__ half* half_src0, __gm__ half* half_src1)
{
    asc_init();
    __ubuf__ float float_dst_local[PADDED_FLOAT_COUNT];
    __ubuf__ float half_even_dst_local[PADDED_FLOAT_COUNT];
    __ubuf__ float half_odd_dst_local[PADDED_FLOAT_COUNT];
    __ubuf__ float float_src0_local[PADDED_FLOAT_COUNT];
    __ubuf__ float float_src1_local[PADDED_FLOAT_COUNT];
    __ubuf__ half half_src0_local[PADDED_HALF_COUNT];
    __ubuf__ half half_src1_local[PADDED_HALF_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(float_src0_local, float_src0, FLOAT_COUNT * sizeof(float));
    asc_copy_gm2ub_align(float_src1_local, float_src1, FLOAT_COUNT * sizeof(float));
    asc_copy_gm2ub_align(half_src0_local, half_src0, HALF_COUNT * sizeof(half));
    asc_copy_gm2ub_align(half_src1_local, half_src1, HALF_COUNT * sizeof(half));
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(float));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<compute>(float_dst_local, half_even_dst_local, half_odd_dst_local, float_src0_local,
        float_src1_local, half_src0_local, half_src1_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(float_dst, float_dst_local, FLOAT_COUNT * sizeof(float));
    asc_copy_ub2gm_align(half_even_dst, half_even_dst_local, FLOAT_COUNT * sizeof(float));
    asc_copy_ub2gm_align(half_odd_dst, half_odd_dst_local, FLOAT_COUNT * sizeof(float));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<float> float_src0(FLOAT_COUNT);
    std::vector<float> float_src1(FLOAT_COUNT);
    std::vector<half> half_src0(HALF_COUNT);
    std::vector<half> half_src1(HALF_COUNT);
    std::vector<float> float_output(FLOAT_COUNT);
    std::vector<float> half_even_output(FLOAT_COUNT);
    std::vector<float> half_odd_output(FLOAT_COUNT);
    std::vector<float> float_golden(FLOAT_COUNT);
    std::vector<float> half_even_golden(FLOAT_COUNT);
    std::vector<float> half_odd_golden(FLOAT_COUNT);
    for (uint32_t i = 0; i < FLOAT_COUNT; ++i) {
        float_src0[i] = static_cast<float>(i % 8) * 0.125f;
        float_src1[i] = static_cast<float>((i + 1) % 8) * 0.125f;
        float_golden[i] = std::exp(float_src0[i] - float_src1[i]);
    }
    for (uint32_t i = 0; i < HALF_COUNT; ++i) {
        half_src0[i] = static_cast<half>(static_cast<float>(i % 8) * 0.125f);
        half_src1[i] = static_cast<half>(static_cast<float>((i + 2) % 8) * 0.125f);
    }
    for (uint32_t i = 0; i < FLOAT_COUNT; ++i) {
        half_even_golden[i] = std::exp(static_cast<float>(half_src0[2 * i]) -
                                       static_cast<float>(half_src1[2 * i]));
        half_odd_golden[i] = std::exp(static_cast<float>(half_src0[2 * i + 1]) -
                                      static_cast<float>(half_src1[2 * i + 1]));
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    float* float_dst_device = nullptr;
    float* half_even_dst_device = nullptr;
    float* half_odd_dst_device = nullptr;
    float* float_src0_device = nullptr;
    float* float_src1_device = nullptr;
    half* half_src0_device = nullptr;
    half* half_src1_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&float_dst_device), FLOAT_COUNT * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&half_even_dst_device), FLOAT_COUNT * sizeof(float),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&half_odd_dst_device), FLOAT_COUNT * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&float_src0_device), FLOAT_COUNT * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&float_src1_device), FLOAT_COUNT * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&half_src0_device), HALF_COUNT * sizeof(half), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&half_src1_device), HALF_COUNT * sizeof(half), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(float_src0_device, FLOAT_COUNT * sizeof(float), float_src0.data(), FLOAT_COUNT * sizeof(float),
        ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(float_src1_device, FLOAT_COUNT * sizeof(float), float_src1.data(), FLOAT_COUNT * sizeof(float),
        ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(half_src0_device, HALF_COUNT * sizeof(half), half_src0.data(), HALF_COUNT * sizeof(half),
        ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(half_src1_device, HALF_COUNT * sizeof(half), half_src1.data(), HALF_COUNT * sizeof(half),
        ACL_MEMCPY_HOST_TO_DEVICE);

    asc_exp_sub_kernel<<<1, 0>>>(float_dst_device, half_even_dst_device, half_odd_dst_device,
        float_src0_device, float_src1_device, half_src0_device, half_src1_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(float_output.data(), FLOAT_COUNT * sizeof(float), float_dst_device, FLOAT_COUNT * sizeof(float),
        ACL_MEMCPY_DEVICE_TO_HOST);
    aclrtMemcpy(half_even_output.data(), FLOAT_COUNT * sizeof(float), half_even_dst_device,
        FLOAT_COUNT * sizeof(float), ACL_MEMCPY_DEVICE_TO_HOST);
    aclrtMemcpy(half_odd_output.data(), FLOAT_COUNT * sizeof(float), half_odd_dst_device,
        FLOAT_COUNT * sizeof(float), ACL_MEMCPY_DEVICE_TO_HOST);

    print_data("Float src0", float_src0);
    print_data("Float src1", float_src1);
    print_data("Float output", float_output);
    print_data("Float golden", float_golden);
    print_data("Half src0", half_src0);
    print_data("Half src1", half_src1);
    print_data("Half even output", half_even_output);
    print_data("Half even golden", half_even_golden);
    print_data("Half odd output", half_odd_output);
    print_data("Half odd golden", half_odd_golden);
    const bool passed = compare_data(float_output, float_golden, 1e-4) &&
                        compare_data(half_even_output, half_even_golden, 1e-4) &&
                        compare_data(half_odd_output, half_odd_golden, 1e-4);
    std::cout << (passed ? "[Success] asc_exp_sub passed." : "[Failed] asc_exp_sub failed.") << std::endl;
    aclrtFree(float_dst_device);
    aclrtFree(half_even_dst_device);
    aclrtFree(half_odd_dst_device);
    aclrtFree(float_src0_device);
    aclrtFree(float_src1_device);
    aclrtFree(half_src0_device);
    aclrtFree(half_src1_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
