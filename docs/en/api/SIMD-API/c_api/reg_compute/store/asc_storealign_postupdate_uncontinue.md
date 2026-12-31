# asc_storealign_postupdate (Non-contiguous Aligned Move-Out)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T10:58:59.404Z pushedAt=2026-12-28T11:33:30.950Z nl=2 -->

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

Moves data in a vector data register to the Unified Buffer (UB) in a non-contiguous aligned manner. With Post Update mode enabled, the destination address pointer is automatically accumulated after the move-out, so that the destination address does not need to be maintained manually when the API is called repeatedly within a hardware loop. The amount moved out in a single operation is VL (256 bytes). A mask can be configured to indicate the elements that participate in the move-out: elements with a mask bit of 1 are written to the destination address, and elements with a mask bit of 0 keep the original data at the destination address. The data format and content remain unchanged during the move. The destination operand is a UB address.

A single instruction moves 8 DataBlocks, and each DataBlock is 32 bytes. The stride between adjacent DataBlocks is configured through a parameter. After the move-out is complete, the destination address pointer is accumulated based on an immediate value, with a unit of 32 bytes.

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

```cpp
// Placeholder form.
__simd_callee__ inline void asc_storealign_postupdate(__ubuf__ <dtype>*& dst,
                                                       vector_<dtype> src,
                                                       uint16_t block_stride,
                                                       uint16_t repeat_stride,
                                                       vector_bool mask)
```

### dtype Supported Data Types

The value of `dtype` is: `int8_t`, `uint8_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, and `float`.

### Typical Function Prototype Example

```cpp
__simd_callee__ inline void asc_storealign_postupdate(__ubuf__ int8_t*& dst,
                                                      vector_int8_t src,
                                                      uint16_t block_stride,
                                                      uint16_t repeat_stride,
                                                      vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Input/Output | Start address of the destination operand (vector), passed by pointer reference (`__ubuf__ <dtype>*&`). dtype must be the same as src, and the start address must be 32-byte aligned. After the move-out is complete, this pointer is automatically updated by the hardware. |
| src | Input | Source operand (vector data register). dtype must be the same as dst. |
| block_stride | Input | Stride of the start address between adjacent data blocks of the destination operand, of type `uint16_t`, with a unit of 32 bytes. |
| repeat_stride | Input | Offset by which the destination address is updated after Post Update, of type `uint16_t`, with a unit of 32 bytes. |
| mask | Input | Source operand mask (mask register), used to indicate the elements that participate in the move-out. When the corresponding position is 1, the element participates in the move-out; when it is 0, the element does not participate. When all elements in a `DataBlock` are set to invalid by `mask`, this block does not participate in writing, and no error is reported even if the block address is out of bounds. |

For details about the vector data register and the mask register, see [reg Data Type Definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- For general constraints on Reg vector compute C APIs, see [General Constraints](../overview.md#constraints).
- The dst start address must be 32-byte aligned; otherwise, an error is reported.
- The UB capacity upper limit is 256 KB. The capacity available to you varies with compilation options and programming scenarios (by default, 6 KB of SIMD VF stack and 2 KB of Ascend C reserved space are set aside, leaving 248 KB available; in SIMD+SIMT mixed programming, 32 KB to 128 KB is further divided for Data Cache, further reducing the available capacity). The access range of the `DataBlock` that actually participates in writing must be within the actually available UB space; otherwise, an error is reported.
- If this instruction has a data dependency on other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to serialize multiple instructions and prevent abnormal data.
- Positions where the mask bit is 0 adopt the keep mode: the corresponding position of dst keeps the original value unchanged, and src data is not written.
- When all elements in a `DataBlock` are set to invalid by `mask`, this block does not participate in writing, and no error is reported even if the block address is out of bounds.
- The write address of each `DataBlock` moved out this time is determined by the current `dst` and `block_stride`, and must be 32-byte aligned. `repeat_stride` is used to update `dst` after the move-out, and the address used for the next move-out after the update must still be 32-byte aligned; otherwise, an error is reported.

## Examples

This example adopts non-contiguous move-in and non-contiguous move-out, moving 512 bytes of valid data with a stride of 2 DataBlocks. The start address is offset by 32 bytes, 256 bytes are processed per round, and two rounds are executed in total. The buffer size including gaps is 1056 bytes. On the host side, the valid data is checked byte by byte, and the unwritten area remains 0xff. Post Update automatically increases the destination pointer by 16 DataBlocks (512 bytes) per round.

After saving the code as `examples.asc`, it can be compiled and run through the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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
    // Pre-fill the destination buffer with 0xff to check that the unwritten area remains unchanged.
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
    // A total of 512 bytes are moved in two rounds: 32 bytes are moved for every other DataBlock.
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
