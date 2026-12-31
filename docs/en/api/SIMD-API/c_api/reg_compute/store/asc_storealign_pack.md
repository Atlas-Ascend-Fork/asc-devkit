# asc_storealign_pack

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:00:16.707Z pushedAt=2026-12-28T11:33:30.948Z nl=2 -->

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

Spills out the data in a vector data register or mask register to the Unified Buffer (UB) in compressed form. When the source operand is a vector data register, `mask` is used to indicate the elements that participate in the spill-out. When the corresponding position of `mask` is 1, the lower half of the bit data of the valid element is written to the corresponding destination position after compression. When the corresponding position of `mask` is 0, the corresponding destination position after compression maintains its original value. When the source operand is a mask register, one bit is discarded at every interval of one bit, and the retained bits are continuously compressed and stored to the destination address. The mask register spill-out scenario does not support configuring a mask.

This API provides six functional modes with different parameter lists. You can select the corresponding overload as needed.

The vector data register compressed spill-out scenario provides the following three modes:

- **Continuous alignment spill-out mode**: Spills out the compressed data to the UB start address. The user updates the destination address by themselves.
- **Immediate offset spill-out mode**: Specifies the offset relative to the destination start address through `int32_t offset`. The offset unit is **element**. The user can choose to update the offset or the destination address.
- **Address register offset compressed spill-out mode**: Specifies the offset relative to the destination start address through the address register `addr_reg offset`. It is commonly used in the compressed spill-out scenario where the internal offset changes with the loop count in a Hardware Loop. It must be used together with [asc_update_addr_reg](../reg_addr_reg/asc_update_addr_reg.md).

The mask register compressed spill-out scenario provides the following three modes:

- **Continuous alignment spill-out mode**: Spills out the compressed data to the UB start address. The user updates the destination address by themselves.
- **Immediate offset spill-out mode**: Specifies the offset relative to the destination start address through `int32_t offset`. The offset unit is **byte**. The user can choose to update the offset or the destination address.
- **Address register offset spill-out mode**: Specifies the offset relative to the destination start address through the address register `addr_reg offset`. It is commonly used in the compressed spill-out scenario where the internal offset changes with the loop count in a Hardware Loop. It must be used together with [asc_update_addr_reg](../reg_addr_reg/asc_update_addr_reg.md).

Taking the **b32 bit width compressed to b16 bit width spill-out** process as an example, the schematic diagram is as follows:

**Figure 1** Compressed spill-out data

![](../../../../figures/reg_store_pack.png)

The API that spills out data from a vector data register to the UB in compressed form continuously stores the lower half of the bit data of the valid elements in `src` to `dst` according to `mask`. The supported data types are `b16`, `b32`, and `b64`.

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

### Vector Data Register Continuous Alignment Spill-out Mode

```c
// Placeholder form
__simd_callee__ inline void asc_storealign_pack(__ubuf__ <dtype>* dst,
                                                vector_<dtype> src,
                                                vector_bool mask)
```

#### dtype Supported Data Types

The value of `dtype` is `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, `int64_t`, or `uint64_t`. The corresponding vector register type is `vector_<dtype>`.

#### Typical Example of Function Prototype

```c
__simd_callee__ inline void asc_storealign_pack(__ubuf__ int16_t* dst,
                                                vector_int16_t src,
                                                vector_bool mask)
```

### Vector Data Register Immediate Offset Spill-out Mode

```c
__simd_callee__ inline void asc_storealign_pack(__ubuf__ <dtype>* dst,
                                                vector_<dtype> src,
                                                int32_t offset,
                                                vector_bool mask)
```

#### dtype Supported Data Types

The value of `dtype` is `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, `int64_t`, or `uint64_t`. The corresponding vector register type is `vector_<dtype>`.

#### Typical Example of Function Prototype

```c
__simd_callee__ inline void asc_storealign_pack(__ubuf__ int16_t* dst,
                                                vector_int16_t src,
                                                int32_t offset,
                                                vector_bool mask)
```

### Vector Data Register Address Register Offset Compressed Spill-out

```c
__simd_callee__ inline void asc_storealign_pack(__ubuf__ <dtype>* dst,
                                                vector_<dtype> src,
                                                addr_reg offset,
                                                vector_bool mask)
```

#### dtype Supported Data Types

The value of `dtype` is `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, `int64_t`, or `uint64_t`. The corresponding vector register type is `vector_<dtype>`.

#### Typical Example of Function Prototype

```c
__simd_callee__ inline void asc_storealign_pack(__ubuf__ int16_t* dst,
                                                vector_int16_t src,
                                                addr_reg offset,
                                                vector_bool mask)
```

### Mask Register Continuous Alignment Spill-out Mode

```c
__simd_callee__ inline void asc_storealign_pack(__ubuf__ <dtype>* dst,
                                                vector_bool src)
```

#### dtype Supported Data Types

The value of `dtype` is `uint8_t`, `uint16_t`, or `uint32_t`.

#### Typical Example of Function Prototype

```c
__simd_callee__ inline void asc_storealign_pack(__ubuf__ uint8_t* dst,
                                                vector_bool src)
```

### Mask Register Immediate Offset Compressed Spill-out

```c
__simd_callee__ inline void asc_storealign_pack(__ubuf__ <dtype>* dst,
                                                vector_bool src,
                                                int32_t offset)
```

#### dtype Supported Data Types

The value of `dtype` is `uint8_t`, `uint16_t`, or `uint32_t`.

#### Typical Example of Function Prototype

```c
__simd_callee__ inline void asc_storealign_pack(__ubuf__ uint8_t* dst,
                                                vector_bool src,
                                                int32_t offset)
```

### Mask Register Address Register Offset Compressed Spill-out

```c
__simd_callee__ inline void asc_storealign_pack(__ubuf__ <dtype>* dst,
                                                vector_bool src,
                                                addr_reg offset)
```

#### dtype Supported Data Types

The value of `dtype` is `uint8_t`, `uint16_t`, or `uint32_t`.

#### Typical Example of Function Prototype

```c
__simd_callee__ inline void asc_storealign_pack(__ubuf__ uint8_t* dst,
                                                vector_bool src,
                                                addr_reg offset)
```

## Parameters

### Vector Data Register Continuous Alignment Spill-out Mode

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Start address of the destination operand. The type is `__ubuf__ <dtype>*`, and the start address must be 32-byte aligned. |
| src | Input | Source operand (vector data register). `dtype` must match `dst`. |
| mask | Input | Source operand mask (mask register), used to indicate the elements that participate in the spill-out. When the corresponding position is 1, the element participates in the spill-out; when it is 0, the element does not participate in the spill-out. |

### Vector Data Register Immediate Offset Spill-out Mode

**Table 2** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Start address of the destination operand. The type is `__ubuf__ <dtype>*`, and the start address must be 32-byte aligned. |
| src | Input | Source operand (vector data register). `dtype` must match `dst`. |
| offset | Input | Offset from the start address of `dst`. The type is `int32_t`, and the unit is element. |
| mask | Input | Source operand mask (mask register), used to indicate the elements that participate in the spill-out. When the corresponding position is 1, the element participates in the spill-out; when it is 0, the element does not participate in the spill-out. |

### Vector Data Register Address Register Offset Spill-out Mode

**Table 3** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Start address of the destination operand. The type is `__ubuf__ <dtype>*`, and the start address must be 32-byte aligned. |
| src | Input | Source operand (vector data register). `dtype` must match `dst`. |
| offset | Input | Address register offset. The type is `addr_reg`, pre-constructed by the paired address register construction API. |
| mask | Input | Source operand mask (mask register), used to indicate the elements that participate in the spill-out. When the corresponding position is 1, the element participates in the spill-out; when it is 0, the element does not participate in the spill-out. |

### Mask Register Continuous Alignment Spill-out Mode

**Table 4** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Start address of the destination operand. The type is `__ubuf__ <dtype>*`, and the start address must be 16-byte aligned. |
| src | Input | Source operand (mask register). |

### Mask Register Immediate Offset Spill-out Mode

**Table 5** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Start address of the destination operand. The type is `__ubuf__ <dtype>*`, and the start address must be 16-byte aligned. |
| src | Input | Source operand (mask register). |
| offset | Input | Offset from the start address of `dst`. The type is `int32_t`, and the unit is byte. |

### Mask Register Address Register Offset Spill-out Mode

**Table 6** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Start address of the destination operand. The type is `__ubuf__ <dtype>*`, and the start address must be 16-byte aligned. |
| src | Input | Source operand (mask register). |
| offset | Input | Address register offset. The type is `addr_reg`, pre-constructed by the paired address register construction API. |

For details about vector data registers, mask registers, and address registers, see [reg data type definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

### General Constraints

- For the general constraints of Reg vector compute C APIs, see [General Constraints](../overview.md#constraints).
- The source operand is a vector data register or mask register, and the destination operand is a UB address. A pointer outside the UB address space cannot be passed as the destination address.
- The total UB capacity is 256 KB. The available capacity for the user changes with the compilation options and programming scenario (by default, 6 KB of SIMD VF stack and 2 KB of Ascend C reserved space are reserved, leaving 248 KB available; in SIMD+SIMT mixed compilation, 32 KB to 128 KB is further partitioned as Data Cache, further reducing the available capacity). The UB range corresponding to the destination operand address after offset must not exceed the actual available capacity; otherwise, an error is reported.
- If this instruction has a data dependency with other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to ensure that multiple instructions are serialized and to prevent abnormal data.

### Vector Data Register Spill-out Scenario

- The start address of `dst` must be 32-byte aligned.
- The source operand elements whose `mask` bit is 1 participate in the spill-out, and the lower half of the bit data is written to the corresponding destination position after compression; the elements whose bit is 0 do not participate in the spill-out, and the corresponding destination position after compression maintains its original value.
- The unit of `int32_t offset` is element. The actual access address after offset through the `offset` parameter must fall within the UB address range and still be 32-byte aligned; otherwise, an error is reported.
- `addr_reg offset` must be pre-constructed by the paired address register construction API. The actual access address after offset must fall within the UB address range and still be 32-byte aligned; otherwise, an error is reported.

### Mask Register Spill-out Scenario

- The start address of `dst` must be 16-byte aligned.
- The unit of `int32_t offset` is byte. The actual access address after offset through the `offset` parameter must fall within the UB address range and still be 16-byte aligned; otherwise, an error is reported.
- `addr_reg offset` must be pre-constructed by the paired address register construction API. The actual access address after offset must fall within the UB address range and still be 16-byte aligned; otherwise, an error is reported.

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture according to the actual product model. For the mapping between specific products and NPU architectures, see [__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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

constexpr uint32_t MASK_BYTES = 32;
constexpr uint32_t PACKED_BYTES = 16;
// Number of valid packed bytes per partition, which can be adjusted to other lengths; 19 is used to cover the non-block-aligned tail.
constexpr uint32_t TOTAL_LENGTH = 19;
constexpr uint32_t DATA_BYTES = TOTAL_LENGTH * sizeof(uint8_t);
// Mask compression writes a fixed 16 bytes each time, rounding up to allocate complete write-out blocks.
constexpr uint32_t REPEAT_TIME = AscendC::Std::ceil_div(TOTAL_LENGTH, PACKED_BYTES);
// Write 16 bytes each time and reserve a 16-byte sentinel area; all start addresses are 16-byte aligned.
constexpr uint32_t STEP_BYTES = 32;
// Reserve one extra stride so that the address after the last Post Update still falls within this partition.
constexpr uint32_t SECTION_BYTES = (REPEAT_TIME + 1) * STEP_BYTES;
constexpr uint32_t OUTPUT_BYTES = 3 * SECTION_BYTES;
constexpr uint8_t SENTINEL = 0xa5;

constexpr uint8_t MUTEX_ID = 0;

// This mask register overload does not support a tail-block mask: the final round still writes a full 16 bytes, and the tail padding is validated within the reserved UB space.
__simd_vf__ inline void pack_vf(__ubuf__ uint8_t* dst, __ubuf__ uint32_t* src, uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_bool src_reg;
    asc_loadalign(src_reg, src);
    for (uint16_t i = 0; i < repeat_time; ++i) {
        // Reserve PACKED_BYTES bytes of sentinel after each round of complete write-out, so the next write address remains 16-byte aligned.
        const uint32_t offset = i * (one_repeat_size + PACKED_BYTES);
        asc_storealign_pack(dst + offset, src_reg);
        asc_storealign_pack(reinterpret_cast<__ubuf__ uint16_t*>(
            dst + SECTION_BYTES + offset), src_reg);
        asc_storealign_pack(reinterpret_cast<__ubuf__ uint32_t*>(
            dst + 2 * SECTION_BYTES + offset), src_reg);
    }
}

__global__ __vector__ void asc_storealign_pack_kernel(__gm__ uint8_t* dst, __gm__ uint32_t* src)
{
    asc_init();
    __ubuf__ uint8_t dst_local[OUTPUT_BYTES];
    __ubuf__ uint32_t src_local[MASK_BYTES / sizeof(uint32_t)];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub(dst_local, dst, OUTPUT_BYTES);
    asc_copy_gm2ub(src_local, src, MASK_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    // The source mask register is 32 bytes in total, and outputs 16 bytes per round after alternate-bit compression.
    uint32_t one_repeat_size = PACKED_BYTES;
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<pack_vf>(dst_local, src_local, one_repeat_size, repeat_time);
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
    // Write a full PACKED_BYTES each time: validate both the valid data and the final-round padding, while the sentinels between blocks and at the partition tail remain unchanged.
    for (uint32_t section = 0; section < 3; ++section) {
        for (uint32_t repeat = 0; repeat < REPEAT_TIME; ++repeat) {
            for (uint32_t i = 0; i < PACKED_BYTES; ++i) {
                golden[section * SECTION_BYTES + repeat * STEP_BYTES + i] = 0xff;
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
    asc_storealign_pack_kernel<<<1, 0>>>(output_device, mask_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_storealign_pack passed."
                         : "[Failed] asc_storealign_pack output mismatch.")
              << std::endl;
    aclrtFree(mask_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
