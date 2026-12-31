# asc_storealign_pack_postupdate

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:57:35.468Z pushedAt=2026-12-28T11:33:30.945Z nl=2 -->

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

Stores data from a vector data register or mask register to the Unified Buffer (UB) in compressed form. After the write completes, Post Update mode is enabled to automatically accumulate the destination address pointer, so that the destination address does not need to be maintained manually when the API is called repeatedly within a hardware loop. When the source operand is a vector data register, `mask` indicates the elements that participate in the store. When the corresponding position of `mask` is 1, the lower-half bit data of the valid element is written to the corresponding destination position after compression. When the corresponding position of `mask` is 0, the corresponding destination position after compression remains unchanged. When the source operand is a mask register, 1 bit is discarded every other bit, and the retained bits are stored contiguously in compressed form to the destination address. The mask register store scenario does not support configuring a mask. The destination operand is a UB address.

This API provides the following two function modes:

- **Vector data register store mode**: The unit of `offset` is element. After the store completes, the destination address accumulates `offset × sizeof(dtype)` bytes.
- **Mask register store mode**: The unit of `offset` is byte. After the store completes, the destination address accumulates `offset` bytes.

Taking the **b32 bit width compressed to b16 bit width store** process as an example, the schematic diagram is as follows:

**Figure 1** Compressed store data

![](../../../../figures/reg_store_pack.png)

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

### Vector Data Register Store Mode

```c
// Placeholder form
__simd_callee__ inline void asc_storealign_pack_postupdate(__ubuf__ <dtype>*& dst,
                                                           vector_<dtype> src,
                                                           int32_t offset,
                                                           vector_bool mask)
```

#### Supported Data Types for dtype

The value of `dtype` is `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, `int64_t`, or `uint64_t`. The corresponding vector register type is `vector_<dtype>`.

#### Typical Function Prototype Example

```c
__simd_callee__ inline void asc_storealign_pack_postupdate(__ubuf__ uint32_t*& dst,
                                                           vector_uint32_t src,
                                                           int32_t offset,
                                                           vector_bool mask)
```

### Mask Register Store Mode

```c
// Placeholder form
__simd_callee__ inline void asc_storealign_pack_postupdate(__ubuf__ <dtype>*& dst,
                                                           vector_bool src,
                                                           int32_t offset)
```

#### Supported Data Types for dtype

The value of `dtype` is `uint8_t`, `uint16_t`, or `uint32_t`.

#### Typical Function Prototype Example

```c
__simd_callee__ inline void asc_storealign_pack_postupdate(__ubuf__ uint8_t*& dst,
                                                           vector_bool src,
                                                           int32_t offset)
```

## Parameters

### Vector Data Register Store Mode

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Input/Output | Start address of the destination operand, passed by pointer reference. The type is `__ubuf__ <dtype>*&`, and the start address must be 32-byte aligned. After the store completes, the pointer is automatically updated by hardware. |
| src | Input | Source operand (vector data register). `dtype` must be consistent with `dst`. |
| offset | Input | Address offset, of type `int32_t`, with the unit being element. After the API executes, the destination address accumulates `offset × sizeof(dtype)` bytes. |
| mask | Input | Source operand mask (mask register), indicating the elements that participate in the store. When the corresponding position is 1, the element participates in the store; when it is 0, the element does not participate in the store. |

### Mask Register Store Mode

**Table 2** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Input/Output | Start address of the destination operand, passed by pointer reference. The type is `__ubuf__ <dtype>*&`, and the start address must be 16-byte aligned. After the store completes, the pointer is automatically updated by hardware. |
| src | Input | Source operand (mask register). |
| offset | Input | Address offset, of type `int32_t`, with the unit being byte. After the API executes, the underlying UB address of the `dst` pointer is updated by `offset` bytes. |

For details about vector data registers and mask registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

### General Constraints

- For general constraints on Reg vector compute C APIs, see [general constraints](../overview.md#constraints).
- The source operand is a vector data register or mask register, and the destination operand is a UB address. A pointer outside the UB address space must not be passed in as the destination address.
- The total UB capacity is 256KB. The available capacity for users varies with compilation options and programming scenarios (by default, 6KB SIMD VF stack and 2KB Ascend C reserved space are reserved, leaving 248KB available; in SIMD+SIMT mixed programming, 32KB to 128KB is further partitioned as Data Cache, further reducing the available capacity). The write-out range of the destination operand and the address after Post Update must not exceed the actual available capacity; otherwise, an error is reported.
- If this instruction has data dependencies with other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to serialize multiple instructions and prevent abnormal data.

### Vector Data Register Compressed Store Scenario

- The `dst` start address must be 32-byte aligned.
- The content of an unassigned mask register is undefined, which may cause incorrect valid element positions.
- Source operand elements whose `mask` bit is 1 participate in the store, and their lower-half bit data is written to the corresponding destination position after compression; elements whose bit is 0 do not participate in the store, and the corresponding destination position after compression remains unchanged.
- The unit of `offset` is element. The new `dst` address after Post Update must still be 32-byte aligned, and both the current write-out range and the updated address must fall within the UB available capacity.

### Mask Register Compressed Store Scenario

- The `dst` start address must be 16-byte aligned.
- The unit of `offset` is byte. The new `dst` address after Post Update must still be 16-byte aligned, and both the current write-out range and the updated address must fall within the UB available capacity.

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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


constexpr uint32_t MASK_BYTES = 32;
constexpr uint32_t PACKED_BYTES = 16;
// Number of valid packed bytes per partition, adjustable to other lengths; 19 covers the non-block-aligned tail.
constexpr uint32_t TOTAL_LENGTH = 19;
constexpr uint32_t DATA_BYTES = TOTAL_LENGTH * sizeof(uint8_t);
// Mask compression writes a fixed 16 bytes each time, rounding up to allocate complete write blocks.
constexpr uint32_t REPEAT_TIME = AscendC::Std::ceil_div(TOTAL_LENGTH, PACKED_BYTES);
// Write 16 bytes each time, reserving a 16-byte sentinel area; all start addresses are 16-byte aligned.
constexpr uint32_t STEP_BYTES = 32;
// Reserve one extra stride so that the address after the last Post Update still falls within this partition.
constexpr uint32_t SECTION_BYTES = (REPEAT_TIME + 1) * STEP_BYTES;
constexpr uint32_t OUTPUT_BYTES = 3 * SECTION_BYTES;
constexpr uint8_t SENTINEL = 0xa5;

// This mask register reload does not support tail-block masks: the final round still fills up 16 bytes, and the tail padding is validated within the reserved UB space.
__simd_vf__ inline void pack_postupdate_vf(__ubuf__ uint8_t* dst,
                                           __ubuf__ uint32_t* src, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_bool src_reg;
    asc_loadalign(src_reg, src);

    __ubuf__ uint8_t* dst8 = dst;
    __ubuf__ uint16_t* dst16 = reinterpret_cast<__ubuf__ uint16_t*>(dst + SECTION_BYTES);
    __ubuf__ uint32_t* dst32 = reinterpret_cast<__ubuf__ uint32_t*>(dst + 2 * SECTION_BYTES);
    const int32_t step_bytes = static_cast<int32_t>(one_repeat_size + PACKED_BYTES);
    for (uint16_t i = 0; i < repeat_time; ++i) {
        asc_storealign_pack_postupdate(dst8, src_reg, step_bytes);
        asc_storealign_pack_postupdate(dst16, src_reg, step_bytes);
        asc_storealign_pack_postupdate(dst32, src_reg, step_bytes);
    }
}

__global__ __vector__ void asc_storealign_pack_postupdate_kernel(
    __gm__ uint8_t* dst, __gm__ uint32_t* src)
{
    asc_init();
    __ubuf__ uint8_t dst_local[OUTPUT_BYTES];
    __ubuf__ uint32_t src_local[MASK_BYTES / sizeof(uint32_t)];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub(dst_local, dst, OUTPUT_BYTES);
    asc_copy_gm2ub(src_local, src, MASK_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    // The source mask register is 32 bytes in total; after every-other-bit compression, each round outputs 16 bytes.
    uint32_t one_repeat_size = PACKED_BYTES;
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<pack_postupdate_vf>(dst_local, src_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm(dst, dst_local, OUTPUT_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint32_t> src(MASK_BYTES / sizeof(uint32_t), 0x55555555u);
    std::vector<uint8_t> output(OUTPUT_BYTES, SENTINEL);
    std::vector<uint8_t> golden(OUTPUT_BYTES, SENTINEL);
    // Fill up PACKED_BYTES each time: validate both valid data and final-round padding, keeping the sentinels between blocks and at partition ends unchanged.
    for (uint32_t base = 0; base < OUTPUT_BYTES; base += SECTION_BYTES) {
        for (uint32_t repeat = 0; repeat < REPEAT_TIME; ++repeat) {
            for (uint32_t i = 0; i < PACKED_BYTES; ++i) {
                golden[base + repeat * STEP_BYTES + i] = 0xff;
            }
        }
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    uint32_t* mask_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&mask_device), MASK_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(mask_device, MASK_BYTES, src.data(), MASK_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, OUTPUT_BYTES, output.data(), OUTPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_storealign_pack_postupdate_kernel<<<1, 0>>>(output_device, mask_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_storealign_pack_postupdate passed."
                         : "[Failed] asc_storealign_pack_postupdate output mismatch.")
              << std::endl;
    aclrtFree(mask_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
