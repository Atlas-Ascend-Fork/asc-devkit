# asc_loadalign_deintlv

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:35:02.393Z pushedAt=2026-12-28T11:33:30.814Z nl=2 -->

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

The header file path is: `"c_api/reg_compute/load/loadalign.h"`.

Reads 2×VL-length data from a 32-byte-aligned start address in the Unified Buffer (UB), writes even-indexed elements to the vector data register `dst0`, and writes odd-indexed elements to the vector data register `dst1`. This API provides three functional modes:

- **Aligned load mode**: Deinterleaves the data at the UB source address and loads it into two vector data registers. The user updates the source address manually.
- **Immediate offset load mode**: Loads data from a position offset by a specified distance relative to the source start address. This API does not automatically update the source address.
- **Address register offset load mode**: Specifies the offset relative to the source start address through an address register. It is commonly used in aligned load scenarios where the offset within a Hardware Loop changes with the loop count. It must be used together with [asc_update_addr_reg](../reg_addr_reg/asc_update_addr_reg.md).

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

### Aligned Load Mode

```c
__simd_callee__ inline void asc_loadalign_deintlv(vector_<dtype>& dst0,
                                                  vector_<dtype>& dst1,
                                                  __ubuf__ <dtype>* src)
```

#### Supported Data Types for dtype

The value of `dtype` is: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`. When `dtype` is `int4b_t`, the actual types of `dst0` and `dst1` are both `vector_int4x2_t`.

#### Typical Example of Function Prototype

```c
// Example: float type.
__simd_callee__ inline void asc_loadalign_deintlv(vector_float& dst0,
                                                  vector_float& dst1,
                                                  __ubuf__ float* src)
```

### Immediate Offset Load Mode

```c
__simd_callee__ inline void asc_loadalign_deintlv(vector_<dtype>& dst0,
                                                  vector_<dtype>& dst1,
                                                  __ubuf__ <dtype>* src,
                                                  int32_t offset)
```

#### Supported Data Types for dtype

The value of `dtype` is: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`. When `dtype` is `int4b_t`, the actual types of `dst0` and `dst1` are both `vector_int4x2_t`.

#### Typical Example of Function Prototype

```c
// Example: float type.
__simd_callee__ inline void asc_loadalign_deintlv(vector_float& dst0,
                                                  vector_float& dst1,
                                                  __ubuf__ float* src,
                                                  int32_t offset)
```

### Address Register Offset Load Mode

```c
__simd_callee__ inline void asc_loadalign_deintlv(vector_<dtype>& dst0,
                                                  vector_<dtype>& dst1,
                                                  __ubuf__ <dtype>* src,
                                                  addr_reg offset)
```

#### Supported Data Types for dtype

The value of `dtype` is: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`. When `dtype` is `int4b_t`, the actual types of `dst0` and `dst1` are both `vector_int4x2_t`.

#### Typical Example of Function Prototype

```c
// Example: float type.
__simd_callee__ inline void asc_loadalign_deintlv(vector_float& dst0,
                                                  vector_float& dst1,
                                                  __ubuf__ float* src,
                                                  addr_reg offset)
```

## Parameters

### Aligned Load Mode

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst0 | Output | Destination vector data register. dtype must be consistent with `src`. Loads even-indexed elements from source data, with a data length of VL. |
| dst1 | Output | Destination vector data register. dtype must be consistent with `src`. Loads odd-indexed elements from source data, with a data length of VL. |
| src | Input | Source UB address. The actual read address must be 32-byte aligned. |

### Immediate Offset Load Mode

**Table 2** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst0 | Output | Destination vector data register. dtype must be consistent with `src`. Loads even-indexed elements from source data, with a data length of VL. |
| dst1 | Output | Destination vector data register. dtype must be consistent with `src`. Loads odd-indexed elements from source data, with a data length of VL. |
| src | Input | Source UB address. The actual read address must be 32-byte aligned. |
| offset | Input | Offset relative to the `src` start address, in units of elements. |

### Address Register Offset Load Mode

**Table 3** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst0 | Output | Destination vector data register. dtype must be consistent with `src`. Loads even-indexed elements from source data, with a data length of VL. |
| dst1 | Output | Destination vector data register. dtype must be consistent with `src`. Loads odd-indexed elements from source data, with a data length of VL. |
| src | Input | Source UB address. The actual read address must be 32-byte aligned. |
| offset | Input | Address register of type `addr_reg`, which must be generated through `asc_update_addr_reg`. This register records the offset relative to the `src` start address, in units of elements. The b8, b16, and b32 modes indicate that each element occupies 1 byte, 2 bytes, and 4 bytes, respectively. |

For details about vector data registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

### General Constraints

- For general constraints on Reg vector compute C APIs, see [General Constraints](../overview.md#constraints).
- In each functional mode, the actual read address must be 32-byte aligned, and the actual read range must be within the UB address space without exceeding the boundary; otherwise, an error is reported.
- `dst0` and `dst1` must be different vector data registers.
- The UB capacity upper limit is 256KB. The available capacity for users varies with compilation options and programming scenarios (by default, 6KB is reserved for the SIMD VF stack and 2KB for Ascend C, leaving 248KB available; in SIMD+SIMT mixed programming, an additional 32KB to 128KB is allocated as Data Cache, further reducing the available capacity). After the UB address offset, the address must not exceed the actual available capacity; otherwise, an error is reported.
- If this instruction has data dependencies with other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to serialize multiple instructions and prevent abnormal data.

### Address Register Offset Load Mode

The `asc_update_addr_reg` API must be called first.

## Examples

After saving the code as `example.asc`, it can be compiled and run using the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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

constexpr uint32_t INPUT_ELEMENTS = 1030;
constexpr uint32_t OUTPUT_ELEMENTS = 1030;
constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
constexpr uint32_t PAIR_COUNT = (OUTPUT_ELEMENTS + 1) / 2;
// Round up by the single-round processing capacity to ensure that the tail block with a non-integral register length is also processed.
constexpr uint32_t REPEAT_COUNT = AscendC::Std::ceil_div(PAIR_COUNT, ELEMENTS_PER_REGISTER);
constexpr uint32_t STORAGE_ELEMENTS = REPEAT_COUNT * ELEMENTS_PER_REGISTER * 2;
constexpr uint32_t INPUT_BYTES = STORAGE_ELEMENTS * sizeof(uint8_t);
constexpr uint32_t OUTPUT_BYTES = STORAGE_ELEMENTS * sizeof(uint8_t);

// Record the actual processing length uniformly to calculate the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = PAIR_COUNT;
constexpr uint32_t DATA_BYTES = TOTAL_LENGTH * sizeof(uint8_t);
__simd_vf__ inline void asc_loadalign_deintlv_vf(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input,
                                                 uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_uint8_t even_reg;
    vector_uint8_t odd_reg;
    uint32_t remaining_length_even = (OUTPUT_ELEMENTS + 1) / 2;
    uint32_t remaining_length_odd = OUTPUT_ELEMENTS / 2;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        vector_bool even_mask = asc_update_mask_b8(remaining_length_even);
        vector_bool odd_mask = asc_update_mask_b8(remaining_length_odd);
        asc_loadalign_deintlv(even_reg, odd_reg, input + i * 512);
        asc_storealign(output + i * 512, even_reg, even_mask);
        asc_storealign(output + i * 512 + one_repeat_size, odd_reg, odd_mask);
    }
}

__global__ __vector__ void asc_loadalign_deintlv_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t input_local[STORAGE_ELEMENTS];
    __ubuf__ uint8_t output_local[STORAGE_ELEMENTS];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, INPUT_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<asc_loadalign_deintlv_vf>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, OUTPUT_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint8_t> input(STORAGE_ELEMENTS, 0);
    std::vector<uint8_t> output(STORAGE_ELEMENTS, 0xff);
    std::vector<uint8_t> golden(STORAGE_ELEMENTS, 0xff);
    for (uint16_t i = 0; i < INPUT_ELEMENTS; ++i) input[i] = static_cast<uint8_t>(i % 251 + 1);
    for (uint32_t i = 0; i < PAIR_COUNT; ++i) {
        const uint32_t repeat = i / ELEMENTS_PER_REGISTER;
        const uint32_t offset = i % ELEMENTS_PER_REGISTER;
        golden[repeat * 512 + offset] = input[repeat * 512 + 2 * offset];
        if (2 * i + 1 < OUTPUT_ELEMENTS) {
            golden[repeat * 512 + ELEMENTS_PER_REGISTER + offset] = input[repeat * 512 + 2 * offset + 1];
        }
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), INPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, INPUT_BYTES, input.data(), INPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_loadalign_deintlv_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    bool passed = true;
    for (uint32_t i = 0; i < PAIR_COUNT; ++i) {
        const uint32_t repeat = i / ELEMENTS_PER_REGISTER;
        const uint32_t offset = i % ELEMENTS_PER_REGISTER;
        passed = passed && output[repeat * 512 + offset] == golden[repeat * 512 + offset];
        if (2 * i + 1 < OUTPUT_ELEMENTS) {
            passed = passed && output[repeat * 512 + ELEMENTS_PER_REGISTER + offset] ==
                golden[repeat * 512 + ELEMENTS_PER_REGISTER + offset];
        }
    }
    std::cout << (passed ? "[Success]" : "[Failed]") << " asc_loadalign_deintlv example." << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
