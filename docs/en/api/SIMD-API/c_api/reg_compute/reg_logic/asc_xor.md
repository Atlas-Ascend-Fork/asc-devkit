# asc_xor

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T15:27:30.228Z pushedAt=2026-12-29T08:12:46.170Z nl=2 -->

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

The header file path is `"c_api/reg_compute/compute/reg_logic.h"`.

asc_xor supports two APIs:

- Operating on vector data registers:
    Performs a bitwise XOR (^) operation on the source vector data registers `src0` and `src1` according to `mask`, and writes the result to the destination vector data register `dst` or returns it via the function return value. Positions not filtered by `mask` are set to 0.
- Operating on mask registers:
    Performs a bitwise XOR (^) operation on the two source mask registers `src0` and `src1` according to `mask`, and writes the result to the destination mask register `dst` or via function returns. Positions not filtered by `mask` are set to 0.

The pseudocode is as follows:

```python
def asc_xor(dst, src0, src1, mask):
    for i in range(len(src0)):
        dst[i] = src0[i] ^ src1[i] if mask[i] else 0
```

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

### Bitwise XOR on Vector Data Registers

```c
// Return the result via the function return value (placeholder form).
__simd_callee__ inline vector_<dtype> asc_xor(vector_<dtype> src0,
                                              vector_<dtype> src1,
                                              vector_bool mask)

// Output the result via a reference parameter (placeholder form).
__simd_callee__ inline void asc_xor(vector_<dtype>& dst,
                                    vector_<dtype> src0,
                                    vector_<dtype> src1,
                                    vector_bool mask)
```

#### Supported Data Types of dtype

`dtype` can be `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `int32_t`, or `uint32_t`.

#### Typical Function Prototype Example

```c
// Example: Perform bitwise XOR on int8_t vector data registers and return the result via the function return value.
__simd_callee__ inline vector_int8_t asc_xor(vector_int8_t src0,
                                             vector_int8_t src1,
                                             vector_bool mask)

// Example: Perform bitwise XOR on int8_t vector data registers.
__simd_callee__ inline void asc_xor(vector_int8_t& dst,
                                    vector_int8_t src0,
                                    vector_int8_t src1,
                                    vector_bool mask)
```

### Bitwise XOR on Mask Registers

```c
// Return the result via the function return value.
__simd_callee__ inline vector_bool asc_xor(vector_bool src0,
                                           vector_bool src1,
                                           vector_bool mask)

// Output the result via a reference parameter.
__simd_callee__ inline void asc_xor(vector_bool& dst,
                                    vector_bool src0,
                                    vector_bool src1,
                                    vector_bool mask)
```

## Parameters

**Table 1** Parameter description (operands are vector data registers)

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination vector data register. Only APIs with no return value type contain this parameter, which writes the bitwise XOR result. `dtype` must be consistent with `src0` and `src1`. |
| src0 | Input | Source vector data register, an operand participating in the bitwise XOR. `dtype` must be consistent with `dst`. |
| src1 | Input | Source vector data register, an operand participating in the bitwise XOR. `dtype` must be consistent with `dst`. |
| mask | Input | Source operand mask (mask register), which indicates which elements participate in the computation. When the corresponding position is 1, the element participates in the computation; when it is 0, the element does not participate in the computation. Elements not filtered by `mask` are set to zero in the output. |

**Table 2** Parameter description (operands are mask registers)

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination mask register. Only APIs with no return value type contain this parameter, which writes the bitwise XOR result. |
| src0 | Input | Source mask register, an operand participating in the bitwise XOR. |
| src1 | Input | Source mask register, an operand participating in the bitwise XOR. |
| mask | Input | Source mask register, which indicates which elements participate in the computation. When the corresponding position is 1, the element participates in the computation; when it is 0, the element does not participate in the computation. Elements not filtered by `mask` are set to zero in the output. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

For APIs with a return value type, the API returns the vector data register or mask register that saves the bitwise XOR result, with the data type consistent with `src0`.

## Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- Positions in `dst` not filtered by `mask` are set to 0.

## Examples

After saving the code as `example.asc`, compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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

template <typename T>
void print_data(const char* label, const std::vector<T>& values)
{
    std::cout << label << ":";
    const size_t count = values.size() < 8 ? values.size() : 8;
    for (size_t i = 0; i < count; ++i) std::cout << ' ' << +values[i];
    if (values.size() > count) std::cout << " ...";
    std::cout << std::endl;
}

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
constexpr uint32_t DATA_BYTES = 137 * sizeof(int32_t);
// Record the actual processing length uniformly to calculate the number of iterations and limit the valid range of the tail iteration.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(int32_t);
// Round up based on the per-iteration processing capacity to ensure that the tail block with a non-entire-register length is also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity by complete register blocks to avoid out-of-bounds access to the entire register in the tail iteration; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;

__simd_vf__ inline void compute(__ubuf__ int32_t* dst, __ubuf__ int32_t* src0, __ubuf__ int32_t* src1, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_int32_t dst_reg;
    vector_int32_t src0_reg;
    vector_int32_t src1_reg;
    // Retain the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_loadalign(src0_reg, src0 + offset);
        asc_loadalign(src1_reg, src1 + offset);
        asc_xor(dst_reg, src0_reg, src1_reg, mask);
        asc_storealign(dst + offset, dst_reg, mask);
    }
}

__global__ __vector__ void asc_xor_kernel(__gm__ int32_t* dst, __gm__ int32_t* src0, __gm__ int32_t* src1)
{
    asc_init();
    __ubuf__ int32_t dst_local[PADDED_ELEMENT_COUNT];
    __ubuf__ int32_t src0_local[PADDED_ELEMENT_COUNT];
    __ubuf__ int32_t src1_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src0_local, src0, TOTAL_LENGTH * sizeof(int32_t));
    asc_copy_gm2ub_align(src1_local, src1, TOTAL_LENGTH * sizeof(int32_t));
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(int32_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<compute>(dst_local, src0_local, src1_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, TOTAL_LENGTH * sizeof(int32_t));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<int32_t> src0(TOTAL_LENGTH);
    std::vector<int32_t> src1(TOTAL_LENGTH);
    std::vector<int32_t> output(TOTAL_LENGTH, 0);
    std::vector<int32_t> golden(TOTAL_LENGTH);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        src0[i] = static_cast<int32_t>(0x101010U + i);
        src1[i] = static_cast<int32_t>(0x0f0f0000U + i);
        golden[i] = src0[i] ^ src1[i];
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    int32_t* src0_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src0_device), (TOTAL_LENGTH) * sizeof(int32_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    int32_t* src1_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src1_device), (TOTAL_LENGTH) * sizeof(int32_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    int32_t* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), (TOTAL_LENGTH) * sizeof(int32_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src0_device, src0.size() * sizeof(int32_t), src0.data(), src0.size() * sizeof(int32_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(src1_device, src1.size() * sizeof(int32_t), src1.data(), src1.size() * sizeof(int32_t),
        ACL_MEMCPY_HOST_TO_DEVICE);

    asc_xor_kernel<<<1, 0>>>(dst_device, src0_device, src1_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(int32_t), dst_device, output.size() * sizeof(int32_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input src0", src0);
    print_data("Input src1", src1);
    print_data("Output", output);
    print_data("Golden", golden);
    const bool passed = compare_data(output, golden);
    std::cout << (passed ? "[Success] asc_xor passed." : "[Failed] asc_xor failed.") << std::endl;
    aclrtFree(dst_device);
    aclrtFree(src0_device);
    aclrtFree(src1_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
