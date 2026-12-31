# asc_storeunalign_postupdate

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:04:40.371Z pushedAt=2026-12-28T11:33:30.955Z nl=2 -->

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

The header file path is `"c_api/reg_compute/store/storeunalign.h"`.

Continuously moves out the data in a vector data register or mask register to a Unified Buffer (UB) address that is not 32-byte aligned. With Post Update mode enabled, the destination address pointer or address register is automatically accumulated after the move-out, so that the destination address does not need to be maintained manually when the API is called multiple times in succession within a hardware loop.

For vector data registers, this API provides the following two modes:

- **Immediate offset move-out mode:** Uses `count` to specify the number of elements to move out, and updates the `dst` pointer by `count` elements. It requires the post-processing API [asc_storeunalign_post_postupdate](asc_storeunalign_post_postupdate.md).
- **Address register offset move-out mode:** Moves out a fixed VL (256 bytes) length, and uses `addr_reg` to specify the iterative offset of the destination address. After the instruction moves out the data, the offset in the address register is accumulated by VL (256 bytes). It requires the post-processing API [asc_storeunalign_post](asc_storeunalign_post.md).

The move-out principle for vector data registers is as follows:

Let the start address of the destination operand be `dst_start`, the end address be `dst_end`, and the number of tail block elements be `unalign_count = (dst_end - dst_end / 32 * 32) / sizeof(dtype)`. The moved-out data is then divided into the following two parts:

- The 32-byte-aligned main block portion `UB[dst_start, dst_end - unalign_count * sizeof(dtype)]`.
- The non-32-byte-aligned tail block portion `UB[dst_end - unalign_count * sizeof(dtype), dst_end]`.

For mask registers, this API provides one mode:

- **Mask register move-out mode:** When the data type at the UB address is `b16`, the hardware instruction extracts the least significant bit (LSB) from every 2 bits of data, packs the 32B data in the mask register into 16B, and writes it to the UB. After the move is complete, the UB address is updated by a 16B offset. When the data type at the UB address is `b32`, the hardware instruction extracts the least significant bit (LSB) from every 4 bits of data, packs the 32B data in the mask register into 8B, and writes it to the UB. After the move is complete, the UB address is updated by an 8B offset. It requires the post-processing API [asc_storeunalign_post](asc_storeunalign_post.md).

This API can concatenate the previous **continuous tail block** with the main block portion of the current move, and simultaneously update the current tail block data into the unaligned register. An uninitialized unaligned register can be used for the first move. If the tail block of the previous move and the main block of the current move are not continuous, the post-processing API must be called for every tail block processing. If they are continuous, the post-processing API needs to be called only for the last tail block processing.

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

### Immediate Offset Move-out Mode

```c
// Placeholder form.
__simd_callee__ inline void asc_storeunalign_postupdate(__ubuf__ <dtype>*& dst,
                                                        vector_store_unalign& src0,
                                                        vector_<dtype> src1,
                                                        uint32_t count)
```

#### Supported Data Types for dtype

`dtype` can be: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, `int64_t`. The corresponding vector data register type is `vector_<dtype>`, where `int4b_t` corresponds to `vector_int4x2_t`.

#### Typical Example of Function Prototype

```c
__simd_callee__ inline void asc_storeunalign_postupdate(__ubuf__ uint8_t*& dst,
                                                        vector_store_unalign& src0,
                                                        vector_uint8_t src1,
                                                        uint32_t count)
```

### Address Register Offset Move-out Mode

```c
// Placeholder form.
__simd_callee__ inline void asc_storeunalign_postupdate(__ubuf__ <dtype>* dst,
                                                        vector_store_unalign& src0,
                                                        vector_<dtype> src1,
                                                        addr_reg& count)
```

#### Supported Data Types for dtype

`dtype` can be: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, `int64_t`. The corresponding vector data register type is `vector_<dtype>`, where `int4b_t` corresponds to `vector_int4x2_t`.

#### Typical Example of Function Prototype

```c
__simd_callee__ inline void asc_storeunalign_postupdate(__ubuf__ uint8_t* dst,
                                                        vector_store_unalign& src0,
                                                        vector_uint8_t src1,
                                                        addr_reg& count)
```

### Mask Register Move-out Mode

```c
// Placeholder form.
__simd_callee__ inline void asc_storeunalign_postupdate(__ubuf__ <dtype>*& dst,
                                                        vector_store_unalign& src0,
                                                        vector_bool src1)
```

#### Supported Data Types for dtype

`dtype` can be: `uint16_t`, `uint32_t`.

#### Typical Example of Function Prototype

```c
__simd_callee__ inline void asc_storeunalign_postupdate(__ubuf__ uint16_t*& dst,
                                                        vector_store_unalign& src0,
                                                        vector_bool src1)
```

## Parameters

### Immediate Offset Move-out Mode

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Input/Output | Start address of the destination operand in the UB, of type `__ubuf__ <dtype>*&`. |
| src0 | Input/Output | Unaligned register, of type `vector_store_unalign&`, with a length of 32 bytes. |
| src1 | Input | Source operand (vector data register), of type `vector_<dtype>`. `dtype` must be consistent with the data type pointed to by `dst`. |
| count | Input | Number of elements to move out this time, of type `uint32_t`. |

### Address Register Offset Move-out Mode

**Table 2** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Start address of the destination operand in the UB, of type `__ubuf__ <dtype>*`. |
| src0 | Input/Output | Unaligned register, of type `vector_store_unalign&`, with a length of 32 bytes. |
| src1 | Input | Source operand (vector data register), of type `vector_<dtype>`. `dtype` must be consistent with the data type pointed to by `dst`. |
| count | Input/Output | Iterative offset of the destination address, of type `addr_reg&`, pre-constructed by the matching address register construction API. This parameter is used to update the destination address and does not control the amount of data moved out in a single operation. After the instruction is executed, the offset in the address register is accumulated by one VL (256 bytes). |

### Mask Register Move-out Mode

**Table 3** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Input/Output | Start address of the destination operand in the UB, of type `__ubuf__ <dtype>*&`. For the `b16` type, the destination address must be 16-byte aligned; for the `b32` type, the destination address must be 8-byte aligned. After the move-out, `dst` is automatically updated to the end address of this move-out. |
| src0 | Input/Output | Unaligned register, of type `vector_store_unalign&`, with a length of 32 bytes. |
| src1 | Input | Source operand (mask register), of type `vector_bool`. |

For detailed descriptions of vector data registers, mask registers, unaligned registers, and address registers, see [reg data type definitions](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

### General Constraints

- For general constraints on Reg vector compute C APIs, see [General Constraints](../overview.md#constraints).
- The UB capacity upper limit is 256 KB. The capacity available to you varies with compilation options and programming scenarios (by default, 6 KB SIMD VF stack + 2 KB Ascend C reserved, leaving 248 KB available; in SIMD+SIMT mixed programming, 32 KB to 128 KB is further allocated as Data Cache, further reducing the available capacity). After the destination operand address is updated, it must not exceed the actual available capacity; otherwise, an error is reported.
- If this instruction has a data dependency on other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to serialize multiple instructions and prevent abnormal data.

### Instruction Constraints

- The same `src0` must be reused in successive calls.
- The mask register continuous move-out mode must be wrapped up using the immediate offset move-out mode of [asc_storeunalign_post](asc_storeunalign_post.md), reusing the same `src0`.
- The immediate offset move-out mode must be wrapped up using [asc_storeunalign_post_postupdate](asc_storeunalign_post_postupdate.md), reusing the same `src0`.
- In the address register offset move-out mode, `addr_reg` must be pre-constructed by [asc_update_addr_reg](../reg_addr_reg/asc_update_addr_reg.md) and assigned for use within the inner loop body. [asc_storeunalign_post](asc_storeunalign_post.md) must be used for wrap-up, reusing the same `src0` and address register.
- In the immediate offset move-out mode, the maximum value of `count` must not exceed the number of elements that a single vector data register can hold.
- In the vector data register move-out scenario, the destination address does not need to be 32-byte aligned, but it must be aligned by `sizeof(dtype)` bytes.
- In the mask register move-out scenario, the `b16` type destination address must be 16-byte aligned, and the `b32` type destination address must be 8-byte aligned.

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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

constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
constexpr uint32_t DATA_BYTES = 260 * sizeof(uint8_t);
// Record the actual processing length uniformly, to calculate the number of iterations and limit the valid range of the tail wheel.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint8_t);
// Round up based on the single-round processing capacity, to ensure that tail blocks of non-entire-register length are also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity by complete register blocks, to avoid out-of-bounds access to the entire register in the tail wheel; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t START_OFFSET = 8;
constexpr uint32_t OUTPUT_BYTES = START_OFFSET + TOTAL_LENGTH;
constexpr uint32_t PADDED_OUTPUT_BYTES = START_OFFSET + PADDED_ELEMENT_COUNT + 32;

__simd_vf__ inline void storeunalign_postupdate_vf(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_store_unalign unalign_reg;
    __ubuf__ uint8_t* dst = output + START_OFFSET;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        const uint32_t valid_count = (offset + ELEMENTS_PER_REGISTER < TOTAL_LENGTH) ?
            ELEMENTS_PER_REGISTER : TOTAL_LENGTH - offset;
        vector_uint8_t src;
        asc_loadalign(src, input + offset);
        asc_storeunalign_postupdate(dst, unalign_reg, src, valid_count);
    }
    asc_storeunalign_post_postupdate(dst, unalign_reg, 0);
}

__global__ __vector__ void storeunalign_postupdate_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[PADDED_OUTPUT_BYTES];
    __ubuf__ uint8_t input_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, PADDED_ELEMENT_COUNT);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<storeunalign_postupdate_vf>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, OUTPUT_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint8_t> input(PADDED_ELEMENT_COUNT, 0);
    std::vector<uint8_t> output(OUTPUT_BYTES, 0);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) input[i] = static_cast<uint8_t>(i);
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), PADDED_ELEMENT_COUNT, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, PADDED_ELEMENT_COUNT, input.data(), PADDED_ELEMENT_COUNT, ACL_MEMCPY_HOST_TO_DEVICE);
    storeunalign_postupdate_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    bool passed = true;
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) passed = passed && output[START_OFFSET + i] == input[i];
    std::cout << (passed ? "[Success] asc_storeunalign_postupdate completed."
                         : "[Failed] asc_storeunalign_postupdate output mismatch.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
