# asc_loadalign_downsample

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:35:50.646Z pushedAt=2026-12-28T11:33:30.817Z nl=2 -->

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

The header file path is `"c_api/reg_compute/load/loadalign.h"`.

Reads continuous data from a 32-byte-aligned start address in the Unified Buffer (UB) and performs 2x downsample. The result is returned via the function returns or written to the destination register.

- When `dst` is a vector data register, data of 2×VL (512 bytes) length is read, elements with even indices are reserved, and data of VL length is written.
- When `dst` is a mask register, data of VL/4 (64 bytes) length is read, bits with even indices are reserved, and data of VL/8 length is written.

This API provides three function modes:

- **Aligned load mode**: Loads the downsampled data from the UB source address into a vector data register or mask register. The source address is updated by the user.
- **Immediate offset load mode**: Loads data from the position offset by a specified distance relative to the source start address. This API does not automatically update the source address.
- **Address register offset load mode**: Specifies the offset relative to the source start address via an address register. It is commonly used in aligned load scenarios where the offset changes with the loop count in a Hardware Loop. It must be used together with [asc_update_addr_reg](../reg_addr_reg/asc_update_addr_reg.md).

In aligned load mode, when returning a mask register via the function returns, use [asc_loadalign_mask_downsample](asc_loadalign_mask_downsample.md).

**Figure 1** Downsample load into a mask register

![](../../../../figures/capi_loadalign_mask_downsample.png)

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

### Aligned Load Mode

```c
// Return a vector data register via the function returns.
__simd_callee__ inline vector_<dtype> asc_loadalign_downsample(__ubuf__ <dtype>* src)

// Load into a vector data register.
__simd_callee__ inline void asc_loadalign_downsample(vector_<dtype>& dst,
                                                     __ubuf__ <dtype>* src)
// Load into a mask register.
__simd_callee__ inline void asc_loadalign_downsample(vector_bool& dst,
                                                     __ubuf__ uint32_t* src)
```

#### Supported Data Types for dtype

The value of `dtype` is one of the following: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`. When `dtype` is `int4b_t`, the actual type of dst is `vector_int4x2_t`.

#### Typical Function Prototype Example

```c
// Example: half type.
__simd_callee__ inline vector_half asc_loadalign_downsample(__ubuf__ half* src)

__simd_callee__ inline void asc_loadalign_downsample(vector_half& dst,
                                                     __ubuf__ half* src)
```

### Immediate Offset Load Mode

```c
// Load into a vector data register.
__simd_callee__ inline void asc_loadalign_downsample(vector_<dtype>& dst,
                                                     __ubuf__ <dtype>* src,
                                                     int32_t offset)
// Load into a mask register.
__simd_callee__ inline void asc_loadalign_downsample(vector_bool& dst,
                                                     __ubuf__ uint32_t* src,
                                                     int32_t offset)
```

#### Supported Data Types for dtype

The value of `dtype` is one of the following: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`. When `dtype` is `int4b_t`, the actual type of dst is `vector_int4x2_t`.

#### Typical Function Prototype Example

```c
// Example: half.
__simd_callee__ inline void asc_loadalign_downsample(vector_half& dst,
                                                     __ubuf__ half* src,
                                                     int32_t offset)
```

### Address Register Offset Load Mode

```c
// Load into a vector data register.
__simd_callee__ inline void asc_loadalign_downsample(vector_<dtype>& dst,
                                                     __ubuf__ <dtype>* src,
                                                     addr_reg offset)
// Load into a mask register.
__simd_callee__ inline void asc_loadalign_downsample(vector_bool& dst,
                                                     __ubuf__ uint32_t* src,
                                                     addr_reg offset)
```

#### Supported Data Types for dtype

The value of `dtype` is one of the following: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`. When `dtype` is `int4b_t`, the actual type of dst is `vector_int4x2_t`.

#### Typical Function Prototype Example

```c
// Example: half.
__simd_callee__ inline void asc_loadalign_downsample(vector_half& dst,
                                                     __ubuf__ half* src,
                                                     addr_reg offset)
```

## Parameters

### Aligned Load Mode

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Destination vector data register or mask register. This parameter is included only in APIs without a return value.<br>&bull; When `dst` is a vector data register, dtype must be consistent with `src`, and data of VL length is loaded.<br>&bull; When `dst` is a mask register, data of VL/8 length is loaded. |
| src | Input | Source UB address. The actual read address must be 32-byte aligned. |

### Immediate Offset Load Mode

**Table 2** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Destination vector data register or mask register.<br>&bull; When `dst` is a vector data register, dtype must be consistent with `src`, and data of VL length is loaded.<br>&bull; When `dst` is a mask register, data of VL/8 length is loaded. |
| src | Input | Source UB address. The actual read address must be 32-byte aligned. |
| offset | Input | Offset relative to the `src` start address.<br>&bull; When `dst` is a vector data register, the unit is number of elements.<br>&bull; When `dst` is a mask register, the unit is bytes. |

### Address Register Offset Load Mode

**Table 3** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Destination vector data register or mask register.<br>&bull; When `dst` is a vector data register, dtype must be consistent with `src`, and data of VL length is loaded.<br>&bull; When `dst` is a mask register, data of VL/8 length is loaded. |
| src | Input | Source UB address. The actual read address must be 32-byte aligned. |
| offset | Input | Address register of type `addr_reg`, which must be generated via `asc_update_addr_reg`. This register records the offset relative to the `src` start address, in number of elements. The b8, b16, and b32 modes indicate that each element occupies 1 byte, 2 bytes, and 4 bytes, respectively. When `dst` is `vector_bool`, the b32 mode must be used. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

For APIs with a return value, the vector data register that saves the downsample load result is returned, and its data type is consistent with `src`.

## Constraints

### General Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- The actual read address in each function mode must be 32-byte aligned, and the actual read range must be within the UB address space without exceeding the boundary; otherwise an error is reported.
- The UB capacity upper limit is 256KB. The capacity available to the user changes with compilation options and programming scenarios (by default, 6KB SIMD VF stack + 2KB Ascend C reserved, leaving 248KB available; in SIMD+SIMT mixed programming, 32KB to 128KB is further allocated as Data Cache, further reducing the available capacity). After the UB address offset, the actual available capacity must not be exceeded; otherwise an error is reported.
- If this instruction has data dependencies with other instructions, a synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) must be inserted to ensure that multiple instructions are serialized and to prevent abnormal data.

### Address Register Offset Load Mode

The `asc_update_addr_reg` API must be called first.

## Examples

After saving the code as `example.asc`, it can be compiled and run via the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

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

constexpr uint32_t INPUT_ELEMENTS = 1030;
constexpr uint32_t OUTPUT_ELEMENTS = 517;
constexpr uint32_t INPUT_BYTES = INPUT_ELEMENTS * sizeof(uint8_t);
constexpr uint32_t OUTPUT_BYTES = OUTPUT_ELEMENTS * sizeof(uint8_t);
constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
// Round up based on the single-round processing capability to ensure that the tail block of non-integer register length is also processed.
constexpr uint32_t REPEAT_COUNT = AscendC::Std::ceil_div(OUTPUT_ELEMENTS, ELEMENTS_PER_REGISTER);
constexpr uint32_t OUTPUT_STORAGE_ELEMENTS = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t INPUT_STORAGE_ELEMENTS = REPEAT_COUNT * 512;

// Record the actual processing length uniformly for calculating the iteration count and limiting the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = OUTPUT_ELEMENTS;
constexpr uint32_t DATA_BYTES = TOTAL_LENGTH * sizeof(uint8_t);
__simd_vf__ inline void asc_loadalign_downsample_vf(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input,
                                                   uint32_t one_repeat_size, uint16_t repeat_time)
{
    // Reserve the number of remaining valid elements for updating the mask to process the tail block.
    uint32_t remaining_length = OUTPUT_ELEMENTS;
    vector_uint8_t dst_reg;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        vector_bool mask = asc_update_mask_b8(remaining_length);
        asc_loadalign_downsample(dst_reg, input + i * 512);
        asc_storealign(output + i * one_repeat_size, dst_reg, mask);
    }
}

__global__ __vector__ void asc_loadalign_downsample_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t input_local[INPUT_STORAGE_ELEMENTS];
    __ubuf__ uint8_t output_local[OUTPUT_STORAGE_ELEMENTS];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, INPUT_STORAGE_ELEMENTS);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<asc_loadalign_downsample_vf>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, OUTPUT_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint8_t> input(INPUT_STORAGE_ELEMENTS, 0);
    std::vector<uint8_t> output(OUTPUT_ELEMENTS, 0xff);
    std::vector<uint8_t> golden(OUTPUT_ELEMENTS, 0);
    for (uint16_t i = 0; i < INPUT_ELEMENTS; ++i) input[i] = static_cast<uint8_t>(i % 251 + 1);
    for (uint16_t i = 0; i < OUTPUT_ELEMENTS; ++i) golden[i] = input[2 * i];

    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), INPUT_STORAGE_ELEMENTS, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, INPUT_STORAGE_ELEMENTS, input.data(), INPUT_STORAGE_ELEMENTS, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_loadalign_downsample_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    const bool passed = output == golden;
    std::cout << (passed ? "[Success]" : "[Failed]") << " asc_loadalign_downsample example." << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
