# asc_store

<!-- md-trans-meta sourceCommit=f7b8fdcbbcc595610ba7779d8ca4be65a585b16b translatedAt=2026-12-28T15:30:24.660Z pushedAt=2026-12-29T08:12:46.177Z nl=2 -->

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

The header file path is `"c_api/composite/storeunalign_composite.h"`.

Moves the data in the vector data register out to the Unified Buffer (UB). The destination address must follow `dtype` alignment. The underlying unaligned move-out instruction completes a single continuous write, and the data format and content remain unchanged during the move. For scenarios that pursue ultimate performance, the [asc_storealign](asc_storealign.md) API is recommended for aligned scenarios. This API provides two functional modes with different parameter lists:

- **Continuous move-out mode**: Writes the entire content of the vector data register to the `dst` start address, with a move-out quantity of one vector length (`VL`, 256 bytes by default).
- **Band move-out quantity mode**: Writes only the first `count` elements of the vector data register to the `dst` start address, for partial move-out scenarios.

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

### Continuous Move-out Mode

```c
// Placeholder form.
__simd_callee__ inline void asc_store(__ubuf__ <dtype>* dst,
                                      vector_<dtype> src)
```

#### Supported Data Types for dtype

The value of `dtype` is: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e1m2_t`, `fp4x2_e2m1_t`, `hifloat8_t`, `fp8_e4m3fn_t`, `fp8_e5m2_t`, `fp8_e8m0_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, `int64_t`. The corresponding vector register type is `vector_<dtype>`, and `int4b_t` corresponds to `vector_int4x2_t`.

#### Typical Function Prototype Example

```c
__simd_callee__ inline void asc_store(__ubuf__ int8_t* dst,
                                      vector_int8_t src)
```

### Band Move-out Quantity Mode

```c
__simd_callee__ inline void asc_store(__ubuf__ <dtype>* dst,
                                      vector_<dtype> src,
                                      uint32_t count)
```

#### Supported Data Types for dtype

The value of `dtype` is: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e1m2_t`, `fp4x2_e2m1_t`, `hifloat8_t`, `fp8_e4m3fn_t`, `fp8_e5m2_t`, `fp8_e8m0_t`, `half`, `int16_t`, `uint16_t`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, `int64_t`. The corresponding vector register type is `vector_<dtype>`, and `int4b_t` corresponds to `vector_int4x2_t`.

#### Typical Function Prototype Example

```c
__simd_callee__ inline void asc_store(__ubuf__ int8_t* dst,
                                      vector_int8_t src,
                                      uint32_t count)
```

## Parameters

### Continuous Move-out Mode

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Start address of the destination operand (vector), of type `__ubuf__ <dtype>*`. The address must follow `dtype` alignment. |
| src | Input | Source vector data register. |

### Band Move-out Quantity Mode

**Table 2** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Start address of the destination operand (vector), of type `__ubuf__ <dtype>*`. The address must follow `dtype` alignment. |
| src | Input | Source vector data register. `dtype` must be consistent with `dst`. Only the first `count` elements participate in the move-out, and the remaining elements are ignored. |
| count | Input | Number of elements actually moved out. It must not be greater than the maximum number of elements that the vector data register can hold. |

For details about the vector data register, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

### General Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- The source operand is a vector data register, and the destination operand is a UB address. A pointer outside the UB address space must not be passed as `dst`.
- The `dst` start address must follow `dtype` alignment. This API writes the content of the vector data register to the UB in an unaligned manner, so alignment is not required and no error is reported.
- The UB capacity is capped at 256 KB. The capacity available to you varies with compile options and programming scenarios (by default, 6KB SIMD VF stack and 2KB Ascend C reserved space are set aside, leaving 248KB available; in SIMD+SIMT mixed compilation, an additional 32KB to 128KB is allocated as Data Cache, further reducing the available capacity). The destination address must not exceed the actually available capacity; otherwise, an error will be reported.
- If this instruction has a data dependency with other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to ensure that multiple instructions are serialized and to prevent abnormal data.

### Band Move-out Quantity Mode Constraints

- The value range of `count` is `[0, VL/sizeof(dtype)]`, where `VL` is 256 bytes. Exceeding this range leads to undefined behavior. After the offset, it must not exceed the actual available UB capacity; otherwise, an error is reported.

## Examples

After saving the code as `example.asc`, it can be compiled and run using the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```c
#include <cstdint>
#include <iostream>
#include <vector>
#include "acl/acl.h"
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;


constexpr uint32_t ELEMENT_COUNT = 128;
constexpr uint32_t PARTIAL_COUNT = 16;
constexpr uint32_t REPEAT_TIMES = 2;
constexpr uint32_t TOTAL_STORE_COUNT = ELEMENT_COUNT + PARTIAL_COUNT;
constexpr uint32_t FULL_BASE = 1;
constexpr uint32_t FULL_STRIDE = 144;
constexpr uint32_t PARTIAL_BASE = 288;
constexpr uint32_t PARTIAL_OFFSET = 7;
constexpr uint32_t PARTIAL_STRIDE = 32;
constexpr uint32_t OUTPUT_COUNT = 384;
constexpr uint16_t SENTINEL = 0xffff;
constexpr uint32_t INPUT_BYTES = ELEMENT_COUNT * sizeof(uint16_t);
constexpr uint32_t OUTPUT_BYTES = OUTPUT_COUNT * sizeof(uint16_t);

// Record the actual processing length uniformly for computing the number of iterations and limiting the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = TOTAL_STORE_COUNT;
constexpr uint32_t DATA_BYTES = TOTAL_LENGTH * sizeof(uint16_t);
__simd_vf__ inline void store_vf(__ubuf__ uint16_t* output, __ubuf__ uint16_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_uint16_t src;
    asc_loadalign(src, input);
    uint32_t remaining = TOTAL_STORE_COUNT;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t valid_count = remaining > ELEMENT_COUNT ? ELEMENT_COUNT : remaining;
        if (valid_count == ELEMENT_COUNT) {
            asc_store(output + FULL_BASE + i * FULL_STRIDE, src);
        } else {
            asc_store(output + FULL_BASE + i * FULL_STRIDE, src, valid_count);
        }
        asc_store(output + PARTIAL_BASE + PARTIAL_OFFSET + i * PARTIAL_STRIDE,
                  src, valid_count > PARTIAL_COUNT ? PARTIAL_COUNT : valid_count);
        remaining -= valid_count;
    }
}

__global__ __vector__ void store_kernel(__gm__ uint16_t* output, __gm__ uint16_t* input)
{
    asc_init();
    __ubuf__ uint16_t input_local[ELEMENT_COUNT];
    __ubuf__ uint16_t output_local[OUTPUT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub(input_local, input, INPUT_BYTES);
    asc_copy_gm2ub(output_local, output, OUTPUT_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint16_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<store_vf>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm(output, output_local, OUTPUT_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

#define CHECK_ACL(expr)                                                                     \
    do {                                                                                    \
        if ((expr) != ACL_SUCCESS) {                                                        \
            std::cerr << "ACL call failed: " << #expr << std::endl;                        \
            return 1;                                                                       \
        }                                                                                   \
    } while (0)

int main()
{
    std::vector<uint16_t> input(ELEMENT_COUNT);
    std::vector<uint16_t> output(OUTPUT_COUNT, SENTINEL);
    for (uint32_t i = 0; i < ELEMENT_COUNT; ++i) {
        input[i] = static_cast<uint16_t>(i + 1);
    }

    CHECK_ACL(aclInit(nullptr));
    CHECK_ACL(aclrtSetDevice(0));
    aclrtStream stream = nullptr;
    uint16_t* input_device = nullptr;
    uint16_t* output_device = nullptr;
    CHECK_ACL(aclrtCreateStream(&stream));
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void**>(&input_device), INPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMalloc(reinterpret_cast<void**>(&output_device), OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST));
    CHECK_ACL(aclrtMemcpy(input_device, INPUT_BYTES, input.data(), INPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    CHECK_ACL(aclrtMemcpy(output_device, OUTPUT_BYTES, output.data(), OUTPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE));
    store_kernel<<<1, 0, stream>>>(output_device, input_device);
    CHECK_ACL(aclrtSynchronizeStream(stream));
    CHECK_ACL(aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST));

    std::vector<uint16_t> expected(OUTPUT_COUNT, SENTINEL);
    uint32_t remaining = TOTAL_STORE_COUNT;
    for (uint32_t repeat = 0; repeat < REPEAT_TIMES; ++repeat) {
        const uint32_t valid_count = remaining > ELEMENT_COUNT ? ELEMENT_COUNT : remaining;
        for (uint32_t i = 0; i < valid_count; ++i) {
            expected[FULL_BASE + repeat * FULL_STRIDE + i] = input[i];
        }
        for (uint32_t i = 0; i < valid_count && i < PARTIAL_COUNT; ++i) {
            expected[PARTIAL_BASE + PARTIAL_OFFSET + repeat * PARTIAL_STRIDE + i] = input[i];
        }
        remaining -= valid_count;
    }

    bool passed = true;
    for (uint32_t i = 0; i < OUTPUT_COUNT; ++i) {
        if (output[i] != expected[i]) {
            std::cerr << "Mismatch at " << i << ", expected " << expected[i]
                      << ", actual " << output[i] << std::endl;
            passed = false;
            break;
        }
    }
    std::cout << (passed ? "[Success] asc_store completed."
                         : "[Failed] asc_store output mismatch.") << std::endl;

    CHECK_ACL(aclrtFree(output_device));
    CHECK_ACL(aclrtFree(input_device));
    CHECK_ACL(aclrtDestroyStream(stream));
    CHECK_ACL(aclrtResetDevice(0));
    CHECK_ACL(aclFinalize());
    return passed ? 0 : 1;
}
```
