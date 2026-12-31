# asc_loadalign_postupdate (Non-contiguous Aligned Move-In)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:37:05.883Z pushedAt=2026-12-28T11:33:30.819Z nl=2 -->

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

Reads data from a 32-byte-aligned start address in the Unified Buffer (UB) and loads it into a vector data register. The data format and content remain unchanged during the transfer. This API uses the Post Update mode and automatically updates the source address pointer after the transfer is complete.

This API implements non-contiguous aligned load-in. It loads eight `DataBlock` blocks non-contiguously from the current source address at the specified data block interval, with each `DataBlock` containing 32 bytes of data. After the load-in is complete, the source address is automatically updated by the specified stride.

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

```cpp
__simd_callee__ inline void asc_loadalign_postupdate(vector_<dtype>& dst,
                                                     __ubuf__ <dtype>*& src,
                                                     uint16_t block_stride,
                                                     uint16_t repeat_stride,
                                                     vector_bool mask)
```

### dtype Supported Data Types

`dtype` can be one of the following: `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, `int64_t`. When `dtype` is `int4b_t`, the actual type of dst is `vector_int4x2_t`.

### Typical Function Prototype Example

```c
// Example: float type.
__simd_callee__ inline void asc_loadalign_postupdate(vector_float& dst,
                                                     __ubuf__ float*& src,
                                                     uint16_t block_stride,
                                                     uint16_t repeat_stride,
                                                     vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Destination vector data register. dtype must be consistent with `src`, and VL-length data is loaded in. |
| src | Input/Output | Source UB address. The actual read address must be aligned to 32 bytes. |
| block_stride | Input | Stride between the start addresses of adjacent `DataBlock` blocks in the source operand, in units of 32 bytes. |
| repeat_stride | Input | Post Update stride, in units of 32 bytes. After this API completes the current load-in, it increases the `src` address by `repeat_stride × 32` bytes. |
| mask | Input | Mask register, used to indicate which elements participate in the computation. This API uses `DataBlock` as the data transfer unit.<br>&bull; When any element in a `DataBlock` is filtered as a valid element by `mask`, all data in that `DataBlock` is loaded into the vector data register.<br>&bull; When all elements in a `DataBlock` are filtered as invalid elements by `mask`, the data in that `DataBlock` is not loaded into the vector data register, the element at the corresponding position is set to 0, and no error is reported even if the UB is out of bounds. |

For details about vector data registers and mask registers, see [reg Data Type Definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- For general constraints on Reg vector computation C APIs, see [General Constraints](../overview.md#constraints).
- The current actual read address and the address used for the next load-in after the Post Update must be aligned to 32 bytes; otherwise, an error is reported.
- The UB capacity is capped at 256 KB. The capacity available to you varies with the compile options and programming scenario (by default, 6 KB is reserved for the SIMD VF stack and 2 KB for Ascend C, leaving 248 KB available; in SIMD+SIMT mixed programming, an additional 32 KB to 128 KB is allocated as Data Cache, further reducing the available capacity). The read range of the valid `DataBlock` blocks that actually participate in reading must be within the actually available UB space; otherwise, an error is reported.
- When all elements in a `DataBlock` are set to invalid by `mask`, that block does not participate in reading, the element at the corresponding register position is set to 0, and no error is reported even if the block address is out of bounds.
- If this instruction has a data dependency on other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to serialize multiple instructions and prevent abnormal data.
- When dtype is `int64_t`, because the mask creation API does not support the b64 mode, first generate a b32 mask through [asc_create_mask_b32](../reg_mask/asc_create_mask.md), then expand it into a mask applicable to b64 data through [asc_unpack_lower](../reg_permute_sel/asc_unpack.md) before passing it to this API. In the expanded mask, every eight contiguous bits form a group, and only the lowest bit of each group is valid, used to control the corresponding b64 element.

## Examples

This example uses non-contiguous load-in and non-contiguous store-out, transferring 512 bytes of valid data with a stride of two DataBlock blocks. The start address is offset by 32 bytes, 256 bytes are processed per round, and two rounds are executed in total. The buffer including gaps is 1056 bytes. The Host side checks the valid data byte by byte and verifies that the unwritten regions remain 0xff.

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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
constexpr uint32_t DATA_BLOCK_BYTES = 32;
constexpr uint32_t REGISTER_BYTES = 256;
constexpr uint32_t BLOCKS_PER_REGISTER = REGISTER_BYTES / DATA_BLOCK_BYTES;
constexpr uint16_t BLOCK_STRIDE = 2;
constexpr uint16_t START_BLOCK = 1;
constexpr uint32_t DATA_BYTES = 512;
constexpr uint16_t REPEAT_COUNT = DATA_BYTES / REGISTER_BYTES;
constexpr uint16_t REPEAT_STRIDE = BLOCKS_PER_REGISTER * BLOCK_STRIDE;
constexpr uint32_t STRIDED_REPEAT_BYTES = REPEAT_STRIDE * DATA_BLOCK_BYTES;
constexpr uint32_t BUFFER_BYTES = START_BLOCK * DATA_BLOCK_BYTES + REPEAT_COUNT * STRIDED_REPEAT_BYTES;

__simd_vf__ inline void noncontinuous_vf(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint16_t repeat_time)
{
    input += START_BLOCK * DATA_BLOCK_BYTES;
    output += START_BLOCK * DATA_BLOCK_BYTES;
    vector_bool mask = asc_create_mask_b8(PAT_ALL);
    for (uint16_t i = 0; i < repeat_time; ++i) {
        vector_uint8_t reg;
        asc_loadalign_postupdate(reg, input, BLOCK_STRIDE, REPEAT_STRIDE, mask);
        asc_storealign_postupdate(output, reg, BLOCK_STRIDE, REPEAT_STRIDE, mask);
    }
}

__global__ __vector__ void noncontinuous_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t input_local[BUFFER_BYTES], output_local[BUFFER_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, BUFFER_BYTES);
    // Pre-fill the destination buffer with 0xff to verify that unwritten regions remain unchanged.
    asc_copy_gm2ub_align(output_local, output, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(DATA_BYTES, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<noncontinuous_vf>(output_local, input_local, repeat_time);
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
    std::vector<uint8_t> expected(BUFFER_BYTES, 0xff);
    for (uint32_t i = 0; i < BUFFER_BYTES; ++i)
        input[i] = static_cast<uint8_t>(i % 251);
    // A total of 512 bytes is transferred in two rounds: 32 bytes per DataBlock, skipping every other DataBlock.
    // The header, inter-block gaps, and tail positions that are not written should remain 0xff.
    for (uint32_t i = 0; i < DATA_BYTES; ++i) {
        const uint32_t offset = START_BLOCK * DATA_BLOCK_BYTES +
                                (i / DATA_BLOCK_BYTES) * BLOCK_STRIDE * DATA_BLOCK_BYTES + i % DATA_BLOCK_BYTES;
        expected[offset] = input[offset];
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, BUFFER_BYTES, input.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, BUFFER_BYTES, output.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    noncontinuous_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BUFFER_BYTES, output_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    const bool passed = expected == output;
    if (!passed) {
        for (uint32_t i = 0; i < BUFFER_BYTES; ++i) {
            if (output[i] != expected[i]) {
                std::cout << "Mismatch at byte " << i << ": expected " << +expected[i] << ", got " << +output[i]
                          << std::endl;
                break;
            }
        }
    }
    std::cout << (passed ? "[Success] Noncontinuous copy completed." : "[Failed] Noncontinuous copy output mismatch.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
