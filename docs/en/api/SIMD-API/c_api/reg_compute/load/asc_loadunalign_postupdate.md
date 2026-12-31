# asc_loadunalign_postupdate

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:42:04.400Z pushedAt=2026-12-28T11:33:30.824Z nl=2 -->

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

The header file path is `"c_api/reg_compute/load/loadunalign.h"`.

Reads VL-length continuous data from the Unified Buffer (UB) starting at a dtype-aligned address and loads it into a vector data register. This API concatenates the prerequisite data cached in the unaligned register (32 bytes) of [asc_loadunalign_pre](asc_loadunalign_pre.md) with the subsequent data read from the UB, obtains VL-length data, and loads it into the vector data register. After loading is complete, the API synchronously updates the address and the unaligned register.

Let the start byte address of this actual read be `src_start_addr` and the end byte address be `src_end_addr`, where `src_end_addr = src_start_addr + VL`. Align `src_start_addr` downward to a 32-byte boundary to obtain `aligned_src_start_addr`. [asc_loadunalign_pre](asc_loadunalign_pre.md) caches the data in the byte address range `[aligned_src_start_addr, aligned_src_start_addr + 32)` into the unaligned register. This API concatenates that cache with the subsequent data read from the UB to obtain the data in the byte address range `[src_start_addr, src_end_addr)`.

This API provides two function modes:

- **Continuous unaligned load mode**: Let the current UB address pointer be `src_ptr`. After loading is complete, the source address pointer is updated to `src_ptr = src_ptr + count`, and the unaligned register is synchronously updated. This pointer operation is in units of elements, that is, the source address increases by `count × sizeof(dtype)` bytes.

- **Address register offset load mode**: Let the current UB address pointer be `src_ptr`, the loop iteration index be `i`, and the unit of the step `stride` be the number of elements. [asc_update_addr_reg](../reg_addr_reg/asc_update_addr_reg.md) generates the start offset `offset = i * stride` of the current iteration, and this actual read address is `src_ptr + offset`. After loading is complete, the API updates `offset` to `offset + inc`, so the next actual read address within the current loop iteration is `src_ptr + i * stride + inc`. The pointer and offset operations above are all in units of elements. `src_ptr` remains unchanged. `inc` only updates the address offset within the current loop iteration and does not affect the start offset of the next loop iteration.

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

### Continuous Unaligned Load Mode

```c
__simd_callee__ inline void asc_loadunalign_postupdate(vector_<dtype>& dst,
                                                       vector_load_unalign& src0,
                                                       __ubuf__ <dtype>*& src1,
                                                       uint32_t count)
```

#### Supported Data Types for dtype

The values of `dtype` are: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, and `int64_t`. When `dtype` is `int4b_t`, the actual type of `dst` is `vector_int4x2_t`.

#### Typical Function Prototype Example

```c
// Example: int8_t type.
__simd_callee__ inline void asc_loadunalign_postupdate(vector_int8_t& dst,
                                                       vector_load_unalign& src0,
                                                       __ubuf__ int8_t*& src1,
                                                       uint32_t count)
```

### Address Register Offset Load Mode

```c
__simd_callee__ inline void asc_loadunalign_postupdate(vector_<dtype>& dst,
                                                       vector_load_unalign& src0,
                                                       __ubuf__ <dtype>* src1,
                                                       addr_reg& offset,
                                                       uint32_t inc)
```

#### Supported Data Types for dtype

The values of `dtype` are: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, and `int64_t`. When `dtype` is `int4b_t`, the actual type of `dst` is `vector_int4x2_t`.

#### Typical Function Prototype Example

```c
// Example: int8_t type.
__simd_callee__ inline void asc_loadunalign_postupdate(vector_int8_t& dst,
                                                       vector_load_unalign& src0,
                                                       __ubuf__ int8_t* src1,
                                                       addr_reg& offset,
                                                       uint32_t inc)
```

## Parameters

### Continuous Unaligned Load Mode

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Destination vector data register. dtype must be consistent with `src1`, and VL-length data is loaded. |
| src0 | Input/Output | Unaligned register, 32 bytes in size. After this API is called, the data cached in `src0` is updated to the prerequisite data required for the actual read address determined by the updated `src1`, available for the next load. |
| src1 | Input/Output | Source UB address. The actual read address must be dtype-aligned. |
| count | Input | Post Update step, in units of the number of elements. After the API completes loading using the current `src1` address, it increases `src1` by `count × sizeof(dtype)` bytes. |

### Address Register Offset Load Mode

**Table 2** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Destination vector data register. dtype must be consistent with `src1`, and VL-length data is loaded. |
| src0 | Input/Output | Unaligned register, 32 bytes in size. After this API is called, the data cached in `src0` is updated to the prerequisite data required for the actual read address determined by `src1` and the updated `offset`, available for the next load within the current loop iteration. |
| src1 | Input | Source UB base address. This address and `offset` together determine the actual read address, which must be dtype-aligned. |
| offset | Input/Output | Address register, of type `addr_reg`, representing the offset relative to the `src1` base address. It is generated by the [asc_update_addr_reg](../reg_addr_reg/asc_update_addr_reg.md) series APIs. The unit of the offset parameter of the generating API is determined by the selected mode: the b8, b16, and b32 modes use 1 byte, 2 bytes, and 4 bytes as the unit, respectively. After this API completes loading, it updates this register according to `inc`. |
| inc | Input | Post Update step, in units of the number of elements. After this API completes loading using the current `offset`, it increases the byte offset represented by `offset` by `inc × sizeof(dtype)`. When dtype is `int64_t`, `inc=4` means an offset of 32 bytes. |

## Return Value

None

## Constraints

### General Constraints

- For general constraints on Reg vector compute C APIs, see [General Constraints](../overview.md#constraints).
- The `src1` start address, or the actual access address determined by `src1` and `offset`, must be dtype-aligned, and the actual access range must be within the UB address space; otherwise an error is reported.
- The UB capacity upper limit is 256 KB. The capacity available to you varies with compile options and programming scenarios (by default, 6 KB SIMD VF stack + 2 KB Ascend C reserved, leaving 248 KB available; in SIMD+SIMT mixed programming, 32 KB to 128 KB is further allocated as Data Cache, further reducing the available capacity). After the UB address offset, it must not exceed the actual available capacity; otherwise an error is reported.
- If this instruction has a data dependency on other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to serialize multiple instructions and prevent abnormal data.

### Continuous Unaligned Load Mode

- Before the first load, [asc_loadunalign_pre](asc_loadunalign_pre.md) must be called for initialization. This initialization API and the immediately following first load must use the same `src1`.
- When subsequent calls continue to use the `src1` updated by the previous call, the updated `src0` can be reused. If `src1` is modified, `src0` must be reinitialized according to the modified `src1`.

### Address Register Offset Load Mode

- In each loop iteration, `asc_update_addr_reg` must be called first to generate the start offset of that iteration, and then [asc_loadunalign_pre](asc_loadunalign_pre.md) must be called to initialize `src0`. This initialization call and the immediately following first load must use the same `src1` and `offset`.
- Within the same loop iteration, when subsequent loads continue to use the `offset` updated by `inc` in the previous call of this API, the synchronously updated `src0` can be reused. If `src1` or `offset` is modified separately, `src0` must be reinitialized according to the modified actual read address.
- When dtype is `int64_t`, use [asc_update_addr_reg_b32](../reg_addr_reg/asc_update_addr_reg.md) to generate the address register. Each dimension offset of this API is in units of 4 bytes. Therefore, when an offset of N `int64_t` elements is expected, the corresponding parameter should be set to `2 × N`. The `inc` of this API is in units of the number of elements, and the offset represented by the address register increases by `inc × sizeof(dtype)` bytes after each load. For `int64_t`, when advancing N elements each time, `inc` should be set to N, without multiplying by 2.

    ```c
    vector_int64_t src_reg;
    vector_bool mask_b32 = asc_create_mask_b32(PAT_ALL);
    vector_bool mask_b64;
    asc_unpack_lower(mask_b64, mask_b32);
    addr_reg load_offset;
    addr_reg store_offset;
    for (uint16_t i = 0; i < repeatTimes; ++i) {
        load_offset = asc_update_addr_reg_b32(elements_vl * 2);
        // After moving out to the UB, the data type is B32, so the offset does not need to be multiplied by 2.
        store_offset = asc_update_addr_reg_b32(elements_vl);
        asc_loadalign(src_reg, input, load_offset);
        asc_storealign_pack(output, src_reg, store_offset, mask_b64);
    }
    ```

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture according to the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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

constexpr uint32_t DATA_ELEMENTS = 260;
constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
constexpr uint32_t PADDED_DATA_ELEMENTS =
    AscendC::Std::ceil_div(DATA_ELEMENTS, ELEMENTS_PER_REGISTER) * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_ELEMENTS = PADDED_DATA_ELEMENTS + 32;
constexpr uint32_t BUFFER_BYTES = BUFFER_ELEMENTS * sizeof(uint8_t);

// Record the actual processing length uniformly to calculate the number of iterations and limit the valid range of the tail round.
constexpr uint32_t TOTAL_LENGTH = DATA_ELEMENTS;
constexpr uint32_t DATA_BYTES = TOTAL_LENGTH * sizeof(uint8_t);
__simd_vf__ inline void asc_loadunalign_postupdate_vf(__ubuf__ uint8_t* dst,
                                                      __ubuf__ uint8_t* src,
                                                      uint32_t one_repeat_size, uint16_t repeat_time)
{
    vector_load_unalign load_unalign_reg;
    vector_store_unalign store_unalign_reg;
    vector_uint8_t dst_reg;
    asc_loadunalign_pre(load_unalign_reg, src);
    uint32_t remaining = DATA_ELEMENTS;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint16_t valid_count = remaining > one_repeat_size ? one_repeat_size : remaining;
        asc_loadunalign_postupdate(dst_reg, load_unalign_reg, src, valid_count);
        asc_storeunalign_postupdate(dst, store_unalign_reg, dst_reg, valid_count);
        remaining -= valid_count;
    }
    asc_storeunalign_post_postupdate(dst, store_unalign_reg, 0);
}

__global__ __vector__ void asc_loadunalign_postupdate_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t input_local[BUFFER_ELEMENTS];
    __ubuf__ uint8_t output_local[BUFFER_ELEMENTS];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<asc_loadunalign_postupdate_vf>(
        output_local + 1, input_local + 1, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint8_t> input(BUFFER_ELEMENTS);
    std::vector<uint8_t> output(BUFFER_ELEMENTS, 0xff);
    for (uint16_t i = 0; i < BUFFER_ELEMENTS; ++i) input[i] = static_cast<uint8_t>(i % 251 + 1);

    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, BUFFER_BYTES, input.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_loadunalign_postupdate_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BUFFER_BYTES, output_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    bool passed = true;
    for (uint16_t i = 0; i < DATA_ELEMENTS; ++i) passed = passed && output[i + 1] == input[i + 1];
    std::cout << (passed ? "[Success]" : "[Failed]") << " asc_loadunalign_postupdate example." << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
