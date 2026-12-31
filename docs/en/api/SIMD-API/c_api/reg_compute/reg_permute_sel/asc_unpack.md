# asc_unpack

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:51:15.203Z pushedAt=2026-12-28T11:33:30.933Z nl=2 -->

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

Writes the elements in the low half or high half of src to dst by expanding their bit width, or returns them via function returns. The following operations are supported:

- asc_unpack_lower: Takes the low half (LOWER) of src, fills the high bits of each element with 0 to expand the bit width, and then writes the result to dst or returns it via function returns.
- asc_unpack_upper: Takes the high half (HIGHER) of src, fills the high bits of each element with 0 to expand the bit width, and then writes the result to dst or returns it via function returns.

Expansion methods for different data types:

- Unsigned integer: Fill the high bits with 0 to expand. For example, from vector_uint8_t to vector_uint16_t, each uint8_t element in src is extended to uint16_t by padding the high bits with 0.
- Signed integer: Keep the sign bit to expand. For example, from vector_int8_t to vector_int16_t, each int8_t element in src is extended to int16_t according to the sign bit.
- bool type (mask register): Expand each bit to 2 bits, filling the high bit with 0.

The vector data register unpack flow is shown in Figure 1:

**Figure 1** Vector data register unpack flow

![Vector data register unpack flow](../../../../figures/capi_unpack_reg.png)

The mask data register unpack flow is shown in Figure 2:

**Figure 2** Mask data register unpack flow

![Mask data register unpack flow](../../../../figures/capi_unpack_mask.png)

This API is a Reg vector computation API and takes effect only on the AIV.

## Prototype

### Vector Data Register Decompression

```c
// Decompress the low bits and return the result via function returns (placeholder form).
__simd_callee__ inline vector_<dtype_dst> asc_unpack_lower(vector_<dtype_src> src)
// Decompress the high bits and return the result via function returns (placeholder form).
__simd_callee__ inline vector_<dtype_dst> asc_unpack_upper(vector_<dtype_src> src)

// Decompress the low bits and output the result via reference parameters (placeholder form).
__simd_callee__ inline void asc_unpack_lower(vector_<dtype_dst>& dst,
                                             vector_<dtype_src> src)
// Decompress the high bits and output the result via reference parameters (placeholder form).
__simd_callee__ inline void asc_unpack_upper(vector_<dtype_dst>& dst,
                                             vector_<dtype_src> src)
```

#### Supported Data Types for dtype

The supported data type pairs for dtype_src and dtype_dst are as follows:

| dtype_src | dtype_dst |
|---|---|
| uint8_t | uint16_t |
| int8_t | int16_t |
| uint16_t | uint32_t |
| int16_t | int32_t |

#### Typical Function Prototype Example

```c
// Example: Decompress a uint16_t vector data register to uint32_t and return the result via function returns.
__simd_callee__ inline vector_uint32_t asc_unpack_lower(vector_uint16_t src)

// Example: Decompress a uint16_t vector data register to uint32_t.
__simd_callee__ inline void asc_unpack_lower(vector_uint32_t& dst,
                                             vector_uint16_t src)
```

### Mask Register Decompression

```c
// Decompress the low bits and return the result via function returns.
__simd_callee__ inline vector_bool asc_unpack_lower(vector_bool src)
// Decompress the high bits and return the result via function returns.
__simd_callee__ inline vector_bool asc_unpack_upper(vector_bool src)

// Decompress the low bits and output the result via reference parameters.
__simd_callee__ inline void asc_unpack_lower(vector_bool& dst,
                                             vector_bool src)
// Decompress the high bits and output the result via reference parameters.
__simd_callee__ inline void asc_unpack_upper(vector_bool& dst,
                                             vector_bool src)
```

## Parameters

**Table 1** Parameter description (operand is a vector data register)

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination vector data register. Only APIs without return type include this parameter. Reads the elements in the low half or high half of src, expands their bit width, and writes the result to all valid positions of dst. All valid positions of dst are overwritten. |
| src | Input | Source vector data register. Takes the elements in the low half or high half of src, expands their bit width, and writes the result to dst. |

**Table 2** Parameter description (operand is a mask register)

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination mask register. Only APIs without return type include this parameter. Reads the elements in the low half or high half of src, expands their bit width, and writes the result to all valid positions of dst. All valid positions of dst are overwritten. |
| src | Input | Source mask register. Takes the elements in the low half or high half of src, expands their bit width, and writes the result to dst. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

For APIs with return type, returns the vector data register or mask register that stores the decompression result, with the data type consistent with `dst`.

## Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- dst and src are both vector data registers or mask registers.
- Low-half unpack and high-half unpack can be used together to unpack the first half and second half of the source register respectively. Two calls expand all narrow-type data in the entire source register to wide type and write them into two destination registers.

## Examples

After saving the code as `example.asc`, compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510&& ./main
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

template <typename T>
bool compare_range_data(const std::vector<T>& actual, const std::vector<T>& expected,
    size_t begin, size_t remaining_length, double tolerance = 0.0)
{
    if (begin + remaining_length > actual.size() || begin + remaining_length > expected.size()) return false;
    for (size_t i = begin; i < begin + remaining_length; ++i) {
        if (actual[i] == expected[i]) continue;
        const double diff = static_cast<double>(actual[i]) - static_cast<double>(expected[i]);
        if (!(diff <= tolerance && diff >= -tolerance)) return false;
    }
    return true;
}

constexpr uint32_t SRC_ELEMENTS_PER_REGISTER = 256;
constexpr uint32_t DST_ELEMENTS_PER_REGISTER = 128;
constexpr uint32_t SRC_COUNT = 269;
// Round up based on the single-round processing capability to ensure that the tail block of non-integer register length is also processed.
constexpr uint32_t REPEAT_COUNT = (SRC_COUNT + SRC_ELEMENTS_PER_REGISTER - 1) / SRC_ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_SRC_COUNT = REPEAT_COUNT * SRC_ELEMENTS_PER_REGISTER;
constexpr uint32_t DST_COUNT = REPEAT_COUNT * DST_ELEMENTS_PER_REGISTER;
constexpr uint32_t DATA_BYTES = SRC_COUNT * sizeof(uint8_t);
// Record the actual processing length uniformly for calculating the number of iterations and limiting the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = SRC_COUNT;
__simd_vf__ inline void unpack(__ubuf__ uint16_t* lower, __ubuf__ uint16_t* upper, __ubuf__ uint8_t* src, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Keep the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = DST_COUNT;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        const uint32_t dst_offset = (offset / SRC_ELEMENTS_PER_REGISTER) * DST_ELEMENTS_PER_REGISTER;
        vector_uint16_t lower_reg;
        vector_uint16_t upper_reg;
        vector_uint8_t src_reg;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        asc_loadalign(src_reg, src + offset);
        asc_unpack_lower(lower_reg, src_reg);
        asc_unpack_upper(upper_reg, src_reg);
        asc_storealign(lower + dst_offset, lower_reg, mask);
        asc_storealign(upper + dst_offset, upper_reg, mask);
    }
}
__global__ __vector__ void asc_unpack_kernel(__gm__ uint16_t* lower, __gm__ uint16_t* upper, __gm__ uint8_t* src)
{
    asc_init();
    __ubuf__ uint16_t lower_local[DST_COUNT];
    __ubuf__ uint16_t upper_local[DST_COUNT];
    __ubuf__ uint8_t src_local[PADDED_SRC_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src_local, src, PADDED_SRC_COUNT);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<unpack>(lower_local, upper_local, src_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(lower, lower_local, DST_COUNT * sizeof(uint16_t));
    asc_copy_ub2gm_align(upper, upper_local, DST_COUNT * sizeof(uint16_t));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace
int main()
{
    std::vector<uint8_t> src(PADDED_SRC_COUNT, 0);
    std::vector<uint16_t> lower(DST_COUNT, 0), upper(DST_COUNT, 0);
    std::vector<uint16_t> golden_lower(DST_COUNT, 0), golden_upper(DST_COUNT, 0);
    for (uint32_t i = 0; i < SRC_COUNT; ++i) src[i] = static_cast<uint8_t>(i);
    for (uint32_t offset = 0; offset < SRC_COUNT; offset += SRC_ELEMENTS_PER_REGISTER) {
        const uint32_t dst_offset = (offset / SRC_ELEMENTS_PER_REGISTER) * DST_ELEMENTS_PER_REGISTER;
        const uint32_t chunk_count = (offset + SRC_ELEMENTS_PER_REGISTER < SRC_COUNT) ?
            SRC_ELEMENTS_PER_REGISTER : SRC_COUNT - offset;
        const uint32_t lower_count = chunk_count < DST_ELEMENTS_PER_REGISTER ? chunk_count : DST_ELEMENTS_PER_REGISTER;
        for (uint32_t i = 0; i < lower_count; ++i) golden_lower[dst_offset + i] = src[offset + i];
        if (chunk_count > DST_ELEMENTS_PER_REGISTER) {
            for (uint32_t i = 0; i < chunk_count - DST_ELEMENTS_PER_REGISTER; ++i) {
                golden_upper[dst_offset + i] = src[offset + DST_ELEMENTS_PER_REGISTER + i];
            }
        }
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* src_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src_device), PADDED_SRC_COUNT * sizeof(uint8_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    uint16_t* lower_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&lower_device), (DST_COUNT) * sizeof(uint16_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    uint16_t* upper_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&upper_device), (DST_COUNT) * sizeof(uint16_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src_device, src.size() * sizeof(uint8_t), src.data(), src.size() * sizeof(uint8_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_unpack_kernel<<<1, 0>>>(lower_device, upper_device, src_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(lower.data(), lower.size() * sizeof(uint16_t), lower_device, lower.size() * sizeof(uint16_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    aclrtMemcpy(upper.data(), upper.size() * sizeof(uint16_t), upper_device, upper.size() * sizeof(uint16_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input", src);
    print_data("Lower output", lower);
    print_data("Lower Golden", golden_lower);
    print_data("Upper output", upper);
    print_data("Upper Golden", golden_upper);
    const bool passed = compare_data(lower, golden_lower) && compare_data(upper, golden_upper);
    std::cout << (passed ? "[Success] asc_unpack_lower/asc_unpack_upper passed."
                         : "[Failed] asc_unpack_lower/asc_unpack_upper failed.") << std::endl;
    aclrtFree(lower_device);
    aclrtFree(src_device);
    aclrtFree(upper_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
