# asc_loadalign (Non-contiguous Aligned Move-In)

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T09:37:40.145Z pushedAt=2026-12-28T11:33:30.822Z nl=2 -->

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

Loads eight `DataBlock` units non-contiguously from a 32-byte-aligned start address in the Unified Buffer (UB) and writes them to the destination vector data register. Each `DataBlock` contains 32 bytes of data. The address stride between adjacent data blocks and the start read position of this load-in can be configured.

To return the non-contiguous aligned load-in result through the function return value, use [asc_loadalign_datablock_strided](asc_loadalign_datablock_strided.md).

This API is a Reg vector copy API and takes effect only on the AIV.

## Prototype

```c
__simd_callee__ inline void asc_loadalign(vector_<dtype>& dst,
                                          __ubuf__ <dtype>* src,
                                          uint16_t block_stride,
                                          uint16_t repeat_stride,
                                          vector_bool mask)
```

### dtype Supported Data Types

The value of `dtype` can be `int4b_t`, `int8_t`, `uint8_t`, `fp4x2_e2m1_t`, `fp4x2_e1m2_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, `float`, or `int64_t`. When `dtype` is `int4b_t`, the actual type of dst is `vector_int4x2_t`.

### Typical Function Prototype Example

```c
// Example: float type.
__simd_callee__ inline void asc_loadalign(vector_float& dst,
                                          __ubuf__ float* src,
                                          uint16_t block_stride,
                                          uint16_t repeat_stride,
                                          vector_bool mask)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Destination vector data register. dtype must be consistent with `src`. Data of VL length is loaded in. This mode does not support the `vector_bool` destination register. |
| src | Input | Source UB address. The actual read address must be aligned to 32 bytes. |
| block_stride | Input | Stride between the start addresses of adjacent `DataBlock` units in the source operand, in units of 32 bytes. |
| repeat_stride | Input | Offset of the start read address of this load-in relative to `src`, in units of 32 bytes. The actual start read address is `src` offset by `repeat_stride × 32` bytes. |
| mask | Input | Mask register, used to indicate which elements participate in the computation. This API uses `DataBlock` as the data transfer unit.<br>&bull; When any element in a `DataBlock` is filtered as a valid element by `mask`, all data in that `DataBlock` is loaded into the vector data register.<br>&bull; When all elements in a `DataBlock` are filtered as invalid elements by `mask`, the data in that `DataBlock` is not loaded into the vector data register, the element at the corresponding position is set to 0, and no error is reported even if the UB is out of bounds. |

For details about the vector data register and the mask register, see [reg Data Type Definition](../../defs/type/data_type_definition.md).

## Return Value

None

## Constraints

- For general constraints on Reg vector compute C APIs, see [General Constraints](../overview.md#constraints).
- The actual read address must be aligned to 32 bytes; otherwise an error is reported.
- The UB capacity upper limit is 256KB. The capacity available to you varies with compile options and programming scenarios (6KB SIMD VF stack + 2KB Ascend C reserved by default, leaving 248KB available; in SIMD+SIMT mixed programming, 32KB to 128KB is further allocated as Data Cache, further reducing the available capacity). The read range of the valid `DataBlock` units that actually participate in reading must be within the actually available UB space; otherwise an error is reported.
- When all elements in a `DataBlock` are set to invalid by `mask`, that block does not participate in reading, the element at the corresponding register position is set to 0, and no error is reported even if the block address is out of bounds.
- If this instruction has a data dependency on other instructions, insert the synchronization instruction [asc_mem_bar](../reg_sync/asc_mem_bar.md) to serialize multiple instructions and prevent abnormal data.
- When dtype is `int64_t`, because the mask creation API does not support the b64 mode, first generate a b32 mask through [asc_create_mask_b32](../reg_mask/asc_create_mask.md), then expand it into a mask applicable to b64 data through [asc_unpack_lower](../reg_permute_sel/asc_unpack.md) before passing it to this API. In the expanded mask, every 8 consecutive bits form a group, and only the lowest bit of each group is valid, used to control the corresponding b64 element.

    ```cpp
    vector_int64_t dst_reg;
    vector_bool mask_b32 = asc_create_mask_b32(PAT_ALL);
    vector_bool mask_b64;
    asc_unpack_lower(mask_b64, mask_b32);
    asc_loadalign(dst_reg, input, 1, 0, mask_b64);
    ```

## Examples

This example uses non-contiguous load-in and non-contiguous load-out to transfer 512 bytes of valid data with a stride of 2 DataBlock units. The start address is offset by 32 bytes, 256 bytes are processed per round, and two rounds are executed in total. The buffer size including gaps is 1056 bytes. On the host side, the valid data is checked byte by byte, and the unwritten regions remain 0xff.

After saving the code as `example.asc`, compile and run it with the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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
        asc_loadalign(reg, input + i * STRIDED_REPEAT_BYTES, BLOCK_STRIDE, 0, mask);
        asc_storealign(output + i * STRIDED_REPEAT_BYTES, reg, BLOCK_STRIDE, 0, mask);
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
    // Two rounds transfer 512 bytes in total: 32 bytes are transferred for every other DataBlock.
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
