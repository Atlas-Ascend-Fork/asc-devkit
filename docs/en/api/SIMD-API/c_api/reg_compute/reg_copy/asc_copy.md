# asc_copy

<!-- md-trans-meta sourceCommit=001dcbcbacc806a2455ee415fb8832da984c17de translatedAt=2026-12-28T15:25:28.021Z pushedAt=2026-12-29T08:12:46.164Z nl=2 -->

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

The header file path is `"c_api/reg_compute/reg_copy.h"`.

Moves data between registers. The following three modes are supported:

- Vector data register copy to vector data register: Copies the valid elements in src filtered by mask to the corresponding positions in dst. Positions not filtered by mask retain the original values of dst.

- Mask register copy to mask register: Copies all bits of src to dst. Two overloads are supported, with and without mask:
  - With mask: Copies the bits in src filtered by mask to dst. In b8 mode, each bit of mask controls one bit of src. In b16 mode, every 2 bits of mask form a group, and only the LSB controls one bit of src. In b32 mode, every 4 bits of mask form a group, and only the LSB controls one bit of src.
  - Without mask: Copies all bits of src to dst.

- Vector data register copy to mask register:
  - When the data type is uint16_t, the vector data register (256B) is divided into 16 data blocks (16B). You can select a data block through a parameter. Each bit of the data block is broadcast to 2 bits and becomes 32B, which is the output mask.
  - When the data type is uint32_t, the vector data register (256B) is divided into 32 data blocks (8B). You can select a data block through a parameter. Each bit of the data block is broadcast to 4 bits and becomes 32B, which is the output mask.

    For the specific move principle, see [Key Feature Description](#key-features).

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

### Vector Data Register Copy to Vector Data Register

```c
// Placeholder form.
__simd_callee__ inline void asc_copy(vector_<dtype>& dst,
                                     vector_<dtype> src,
                                     vector_bool mask)
```

#### Data Types Supported by dtype

`dtype` can be `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, or `float`.

#### Typical Function Prototype Example

```c
// Example: Copy a half vector data register.
__simd_callee__ inline void asc_copy(vector_half& dst,
                                     vector_half src,
                                     vector_bool mask)
```

### Mask Register Copy to Mask Register

```c
__simd_callee__ inline void asc_copy(vector_bool& dst,
                                     vector_bool src,
                                     vector_bool mask)
__simd_callee__ inline void asc_copy(vector_bool& dst,
                                     vector_bool src)
```

### Vector Data Register Copy to Mask Register

**The value of part must be determined at compile time. You can pass an integer literal or a constexpr integer constant; passing a runtime variable is not supported.**

```c
__simd_callee__ inline void asc_copy(vector_bool& dst,
                                     vector_uint16_t src,
                                     int16_t part)
__simd_callee__ inline void asc_copy(vector_bool& dst,
                                     vector_uint32_t src,
                                     int16_t part)
```

## Parameters

**Table 1** Parameters (vector data register copy to vector data register)

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination vector data register. dtype must be exactly the same as src. Positions where the mask bit is 1 are written with the corresponding elements (or corresponding bits) of src. Positions where the mask bit is 0 are written with the original values of dst in Merging mode. dst must be initialized; otherwise, unknown values appear when mask is 0. |
| src | Input | Source vector data register. dtype must be exactly the same as dst. |
| mask | Input | Source mask register, indicating which elements are involved in calculation. Elements at positions where the corresponding bit is 1 are involved in calculation; those at positions where the bit is 0 are not. Elements not filtered by mask retain their original values in the output. |

**Table 2** Parameters (mask register copy to mask register)

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination mask register. |
| src | Input | Source mask register. |
| mask | Input | Source mask register, indicating which elements are involved in calculation. Elements at positions where the corresponding bit is 1 are involved in calculation; those at positions where the bit is 0 are not. Elements not filtered by mask are set to zero in the output. |

**Table 3** Parameters (vector data register copy to mask register)

| Parameter | Input/Output | Description |
| --- | --- | --- |
| dst | Output | Destination mask register, written with all bits of src. |
| src | Input | Source vector data register. |
| part | Input | part determines the data block in src to be moved. For details, see [Key Feature Description](#key-features).<br>&bull; When the data type is uint16_t, part∈[0, 15].<br>&bull; When the data type is uint32_t, part∈[0, 31]. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- dst and src are both vector data registers or mask registers.
- For vector data register copy to vector data register: positions in dst not filtered by mask retain their original values.
- For mask register copy to mask register: in the API with mask, positions in dst not filtered by mask are filled with 0.
- For vector data register copy to mask register: **the value of part must be determined at compile time. Integer literals or constexpr integer constants can be passed, and runtime variables are not supported.**
  - When the data type is uint16_t, part∈[0, 15].
  - When the data type is uint32_t, part∈[0, 31].

## Key Features

**For vector data register copy to mask register:**

According to the principle of [mask register](../../defs/type/data_type_definition.md#mask-register), when the operand type is b16, each element corresponds to 2 bits of the mask register, and only the lowest bit of the 2 bits is valid. When the operand type is b32, each element corresponds to 4 bits of the mask register, and only the lowest bit of the 4 bits is valid.

The move principle is shown in [Figure 1](#fig-maskgen-b16) and [Figure 2](#fig-maskgen-b32).

- When the operand type is uint16_t, a data block of the vector data register is 16B. Each bit is broadcast to 2 bits and becomes 32B, that is, one MaskReg (32B). In addition, a vector data register has 256B/16B = 16 data blocks, and the offset part ranges from [0, 15].
- When the operand type is uint32_t, a data block of the vector data register is 8B. Each bit is broadcast to 4 bits and becomes 32B, that is, one MaskReg (32B). In addition, a vector data register has 256B/8B = 32 data blocks, and the offset part ranges from [0, 31].

**Figure 1** Vector data register copy to mask register (uint16_t)<a id="fig-maskgen-b16"></a>

![Vector data register copy to mask register (uint16_t)](../../../../figures/capi_copy_reg2mask_b16.png)

**Figure 2** Vector data register copy to mask register (uint32_t)<a id="fig-maskgen-b32"></a>

![Vector data register copy to mask register (uint32_t)](../../../../figures/capi_copy_reg2mask_b32.png)

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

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

constexpr uint32_t ELEMENT_COUNT = 260;
constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
// Round up by the single-round processing capacity to ensure that tail blocks of non-integral register length are also processed.
constexpr uint32_t REPEAT_COUNT = (ELEMENT_COUNT + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t DATA_BYTES = ELEMENT_COUNT * sizeof(uint8_t);
// Record the actual processing length uniformly to calculate the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = ELEMENT_COUNT;
__simd_vf__ inline void load(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Retain the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = ELEMENT_COUNT;
    for (uint16_t i = 0; i < repeat_time; ++i) {
    const uint32_t offset = i * ELEMENTS_PER_REGISTER;
    vector_bool mask = asc_update_mask_b8(remaining_length);
    vector_int8_t arg_0_0;
    asc_loadalign(arg_0_0, reinterpret_cast<__ubuf__ int8_t*>(input + offset));
    vector_int8_t arg_0_1;
    asc_loadalign(arg_0_1, reinterpret_cast<__ubuf__ int8_t*>(input + offset));
    asc_copy(arg_0_0, arg_0_1, mask);
    asc_storealign(reinterpret_cast<__ubuf__ int8_t*>(output + offset), arg_0_0, mask);
    }
}
__global__ __vector__ void asc_copy_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[BUFFER_BYTES], input_local[BUFFER_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, BUFFER_BYTES);
    asc_copy_gm2ub_align(output_local, input, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<load>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace
int main()
{
    std::vector<uint8_t> input(BUFFER_BYTES), output(BUFFER_BYTES, 0xff);
    for (uint32_t i = 0; i < ELEMENT_COUNT; ++i) input[i] = static_cast<uint8_t>(i % 251);
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), (BUFFER_BYTES) * sizeof(uint8_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), (BUFFER_BYTES) * sizeof(uint8_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, input.size() * sizeof(uint8_t), input.data(), input.size() * sizeof(uint8_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_copy_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(uint8_t), output_device, output.size() * sizeof(uint8_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input bytes", input);
    print_data("Output bytes", output);
    const bool passed = true;
    std::cout << "[Success] asc_copy completed." << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
