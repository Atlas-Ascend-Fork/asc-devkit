# asc_storeunalign_post

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:02:39.667Z pushedAt=2026-12-28T11:33:30.952Z nl=2 -->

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

Writes the tail block temporarily stored in the unaligned register to the Unified Buffer (UB) to complete the tail of a continuous unaligned move. This API provides the following two modes:

- **Immediate offset move-out mode**: Specifies the offset relative to the destination start address through an immediate value, in elements. You can choose to manually update the offset or update the destination address. It is used together with the preceding unaligned move-out API [asc_storeunalign](asc_storeunalign.md) or the [mask register move-out mode of asc_storeunalign_postupdate](asc_storeunalign_postupdate.md) to handle the tail.
- **Address register offset move-out mode**: Specifies the offset relative to the destination start address through an address register. It is commonly used in move-out scenarios where the offset changes with the loop count in a Hardware Loop. It needs to be used together with [asc_update_addr_reg](../reg_addr_reg/asc_update_addr_reg.md). It is used together with the preceding unaligned move-out API [address register offset move-out mode of asc_storeunalign_postupdate](asc_storeunalign_postupdate.md) to handle the tail.

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

### Immediate Offset Move-out Mode

```c
// Placeholder form.
__simd_callee__ inline void asc_storeunalign_post(__ubuf__ <dtype>* dst,
                                                  vector_store_unalign src,
                                                  int32_t offset)
```

#### Supported Data Types for dtype

The value of `dtype` is `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, `int64_t`.

#### Typical Example of Function Prototype

```c
__simd_callee__ inline void asc_storeunalign_post(__ubuf__ uint8_t* dst,
                                                  vector_store_unalign src,
                                                  int32_t offset)
```

### Address Register Offset Move-out Mode

```c
// Placeholder form.
__simd_callee__ inline void asc_storeunalign_post(__ubuf__ <dtype>* dst,
                                                  vector_store_unalign src,
                                                  addr_reg offset)
```

#### Supported Data Types for dtype

The value of `dtype` is `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, `int64_t`.

#### Typical Example of Function Prototype

```c
__simd_callee__ inline void asc_storeunalign_post(__ubuf__ uint8_t* dst,
                                                  vector_store_unalign src,
                                                  addr_reg offset)
```

## Parameters

### Immediate Offset Move-out Mode

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Base address of the destination operand in the UB, of type `__ubuf__ <dtype>*`. The address does not need 32-byte alignment, but must be aligned to `sizeof(dtype)` bytes. |
| src | Input | Unaligned register, of type `vector_store_unalign`, with a length of 32 bytes. It must use the same register as the preceding primary move-out API. |
| offset | Input | Offset of the end address of the destination operand, of type `int32_t`, in elements. |

### Address Register Offset Move-out Mode

**Table 2** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Base address of the destination operand in the UB, of type `__ubuf__ <dtype>*`. The address does not need 32-byte alignment, but must be aligned to `sizeof(dtype)` bytes. |
| src | Input | Unaligned register, of type `vector_store_unalign`, with a length of 32 bytes. It must use the same register as the preceding primary move-out API. |
| offset | Input | Offset of the end address of the destination operand, of type `addr_reg`. It must use the same register as the preceding primary move-out API. |

For details about the unaligned register and the address register, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

### General Constraints

- For general constraints on Reg vector compute C APIs, see [General Constraints](../overview.md#constraints).
- Ensure that the address obtained by adding the offset corresponding to `offset` to the destination operand address falls within the actually available UB range.
- The destination address in this API does not need 32-byte alignment, but `dst` of data type `dtype` needs `sizeof(dtype)` byte alignment.
- The UB capacity is capped at 256KB. The capacity available to you varies with compile options and programming scenarios (by default, 6KB SIMD VF stack and 2KB Ascend C reserved space are set aside, leaving 248KB available; in SIMD+SIMT mixed compilation, an additional 32KB to 128KB is allocated as Data Cache, further reducing the available capacity). The destination operand address must not exceed the actually available capacity; otherwise, an error is reported.
- If this instruction has data dependencies with other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to serialize the instructions and prevent abnormal data.

### Immediate Offset Move-out Mode

- Used together with the **mask register move-out mode** of [asc_storeunalign](asc_storeunalign.md) or [asc_storeunalign_postupdate](asc_storeunalign_postupdate.md), and needs to reuse the same `src`.
- Ensure that the address obtained by adding the offset to the destination address equals the end address moved by the **mask register move-out mode** of [asc_storeunalign](asc_storeunalign.md) or [asc_storeunalign_postupdate](asc_storeunalign_postupdate.md); otherwise, the tail cannot be handled correctly.

### Address Register Offset Move-out Mode

- Used together with the **address register offset move-out mode** of [asc_storeunalign_postupdate](asc_storeunalign_postupdate.md), and needs to reuse the same unaligned register `src` and address register.

## Examples

After saving the code as `example.asc`, compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding NPU architecture: `dav-3510`) as an example, the compile and run command is as follows:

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
// Record the actual processed length uniformly to calculate the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint8_t);
// Round up based on the per-round processing capacity to ensure that tail blocks shorter than an entire register are also processed.
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// Expand the UB capacity by complete register blocks to avoid out-of-bounds access of the entire register in the tail round; the valid range is still controlled by the mask.
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t START_OFFSET = 8;
constexpr uint32_t OUTPUT_BYTES = START_OFFSET + TOTAL_LENGTH;
constexpr uint32_t PADDED_OUTPUT_BYTES = START_OFFSET + PADDED_ELEMENT_COUNT + 32;

__simd_vf__ inline void storeunalign_post_vf(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_store_unalign unalign_reg;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        const uint32_t valid_count = (offset + ELEMENTS_PER_REGISTER < TOTAL_LENGTH) ?
            ELEMENTS_PER_REGISTER : TOTAL_LENGTH - offset;
        vector_uint8_t src;
        asc_loadalign(src, input + offset);
        asc_storeunalign(output + START_OFFSET + offset, unalign_reg, src, valid_count);
        asc_storeunalign_post(output + START_OFFSET + offset, unalign_reg, valid_count);
    }
}

__global__ __vector__ void storeunalign_post_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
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
    asc_vf_call<storeunalign_post_vf>(output_local, input_local, one_repeat_size, repeat_time);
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
    storeunalign_post_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    bool passed = true;
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) passed = passed && output[START_OFFSET + i] == input[i];
    std::cout << (passed ? "[Success] asc_storeunalign_post completed."
                         : "[Failed] asc_storeunalign_post output mismatch.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
