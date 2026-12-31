# asc_storealign_postupdate

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:59:22.746Z pushedAt=2026-12-28T11:33:30.948Z nl=2 -->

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

The header file path is `"c_api/reg_compute/store/storealign.h"`.

Stores the data in a vector data register or mask register continuously and aligned to the Unified Buffer (UB). In Post Update mode, the destination address pointer is automatically accumulated after the store, which facilitates consecutive calls within a hardware loop without manually maintaining the destination address. When the source operand is a vector data register, the amount stored in a single operation is VL (256 bytes), and a mask can be configured to indicate the elements that participate in the store. Elements with a mask of 1 are written to the destination address, and elements with a mask of 0 keep the original data at the destination address. When the source operand is a mask register, the amount stored in a single operation is the mask register length (32 bytes), and configuring a mask is not supported. During the transfer, the data format and content remain unchanged. The destination operand is a UB address.

This API supports immediate offset store:

- **Vector data register store**: Stores the data in the vector data register continuously and aligned to the current destination address. After the store is complete, the destination address pointer is accumulated based on the immediate, with the unit being element.

The mask register store scenario provides the following mode:

- **Mask register store**: Stores the data in the mask register continuously and aligned to the current destination address. After the store is complete, the destination address pointer is accumulated based on the immediate, with the unit being byte.

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

### Vector Data Register Immediate Offset Store Mode

```c
// Placeholder form.
__simd_callee__ inline void asc_storealign_postupdate(__ubuf__ <dtype>*& dst,
                                                      vector_<dtype> src,
                                                      int32_t offset,
                                                      vector_bool mask)
```

#### Supported Data Types of dtype

The value of `dtype` is `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, or `float`.

#### Function Prototype and Typical Example

```c
__simd_callee__ inline void asc_storealign_postupdate(__ubuf__ int8_t*& dst,
                                                      vector_int8_t src,
                                                      int32_t offset,
                                                      vector_bool mask)
```

### Mask Register Immediate Offset Move-Out Mode

```c
// Placeholder form.
__simd_callee__ inline void asc_storealign_postupdate(__ubuf__ <dtype>*& dst,
                                                       vector_bool src,
                                                       int32_t offset)
```

#### Supported Data Types of dtype

The value of `dtype` is `uint8_t`, `uint16_t`, or `uint32_t`.

#### Function Prototype and Typical Example

```c
__simd_callee__ inline void asc_storealign_postupdate(__ubuf__ uint8_t*& dst,
                                                      vector_bool src,
                                                      int32_t offset)
```

## Parameters

### Vector Data Register Immediate Offset Store Mode

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Input/Output | Start address of the destination operand (vector), passed in by pointer reference (`__ubuf__ <dtype>*&`). dtype must be consistent with src, and the start address must be 32-byte aligned. After the store is complete, the pointer is automatically updated by hardware. |
| src | Input | Source operand (vector data register). dtype must be consistent with dst. |
| offset | Input | Destination address update amount, of type `int32_t`, with the unit being element. After the API is executed, the destination address is offset by `offset × sizeof(dtype)` bytes. |
| mask | Input | Source operand mask (mask register), used to indicate the elements that participate in the store. A value of 1 at the corresponding position indicates participation in the store, and a value of 0 indicates no participation. |

### Mask Register Immediate Offset Move-Out Mode

**Table 2** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Input/Output | Start address of the destination operand (vector), passed in by pointer reference (`__ubuf__ <dtype>*&`). The start address must be 32-byte aligned. After the store is complete, the pointer is automatically updated by hardware. |
| src | Input | Source operand (mask register). |
| offset | Input | Destination address update amount, of type `int32_t`, with the unit being byte. After the API is executed, the underlying UB address of the dst pointer is offset by offset bytes. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

### General Constraints

- For the general constraints of Reg vector compute C APIs, see [General Constraints](../overview.md#constraints).
- The dst start address must be 32-byte aligned; otherwise, an error will be reported.
- The UB capacity upper limit is 256 KB. The available capacity for users varies with compilation options and programming scenarios (by default, 6 KB SIMD VF stack + 2 KB Ascend C reserved, leaving 248 KB available; in SIMD+SIMT mixed programming, 32 KB to 128 KB is further allocated as Data Cache, further reducing the available capacity). The actual access address of the destination operand and the address after Post Update must not exceed the actual available capacity; otherwise, an error will be reported.
- If this instruction has data dependencies with other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to ensure that multiple instructions are serialized and prevent abnormal data.

### Vector Data Register Store Scenario

- Positions where the mask bit is 0 use the keep mode: the corresponding position of dst keeps the original value unchanged, and src data is not written.
- The new dst address after Post Update still needs to be 32-byte aligned; otherwise, the next call to this API will report an error.

### Mask Register Store Scenario

- The new dst address after Post Update still needs to be 32-byte aligned; otherwise, the next call to this API will report an error.

## Examples

After saving the code as `examples.asc`, it can be compiled and run using the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng examples.asc -o main --npu-arch=dav-3510 && ./main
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

constexpr uint32_t REGISTER_BYTES = 256;
constexpr uint32_t BUFFER_BYTES = 260;
// Round up based on the single-round processing capability to ensure that the tail block with a non-integral register length is also processed.
constexpr uint32_t REPEAT_COUNT = (BUFFER_BYTES + REGISTER_BYTES - 1) / REGISTER_BYTES;
constexpr uint32_t STORAGE_BYTES = REPEAT_COUNT * REGISTER_BYTES;
constexpr uint32_t DATA_BYTES = BUFFER_BYTES;
// Record the actual processing length uniformly, which is used to calculate the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = BUFFER_BYTES / sizeof(uint8_t);
__simd_vf__ inline void Store(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Keep the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = BUFFER_BYTES;
    for (uint16_t i = 0; i < repeat_time; ++i) {
      vector_bool mask = asc_update_mask_b8(remaining_length);
      vector_uint8_t src;
      asc_loadalign(src, input + i * REGISTER_BYTES);
      asc_storealign_postupdate(output, src, REGISTER_BYTES, mask);
    }
}

__global__ __vector__ void asc_storealign_postupdate_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[STORAGE_BYTES], input_local[STORAGE_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<Store>(output_local, input_local, one_repeat_size, repeat_time);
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
    for (uint32_t i = 0; i < BUFFER_BYTES; ++i) input[i] = static_cast<uint8_t>(i % 251);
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
    asc_storealign_postupdate_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(uint8_t), output_device, output.size() * sizeof(uint8_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input bytes", input);
    print_data("Output bytes", output);
    const bool passed = input == output;
    std::cout << (passed ? "[Success] asc_loadalign completed." : "[Failed] asc_loadalign output mismatch.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
