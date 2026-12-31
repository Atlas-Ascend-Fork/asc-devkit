# asc_copy_ub2gm_align (NPU Architecture Version 3510)

<!-- md-trans-meta sourceCommit=f005694a7036197d0376f802915216f4deefb348 translatedAt=2026-12-28T15:42:00.778Z pushedAt=2026-12-29T08:12:46.205Z nl=2 -->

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

The header file path is `"c_api/vector_datamove/vector_datamove.h"`.

Moves data from the Unified Buffer (UB) to Global Memory (GM), supporting data whose movement length is not an integer multiple of 32 bytes. During movement, the data is padded to an integer multiple of 32 bytes. When writing to GM, the padded data is discarded, and only the valid data of the specified length is written. This API supports 8-bit/16-bit/32-bit data type movement. The movement data length must still satisfy the byte alignment requirement of the corresponding data type. For the alignment requirements of the source and destination starting addresses, see [Parameters](#parameters).

This API supports the following two data movement modes. Neither mode supports setting a fill value:

- Contiguous data movement

    If the movement data length is not 32-byte aligned, the hardware automatically pads dummy data when reading UB data, padding the movement data to 32-byte alignment. When writing to GM, the padded dummy data is discarded.

- High-dimensional split data movement

    If the movement data length is not 32-byte aligned, the hardware pads dummy data when reading UB data, padding the movement data to 32-byte alignment. When writing to GM, the padded dummy data is discarded. The Normal mode or Compact mode can be selected through the `src_stride` parameter:

  - Compact mode: Set `src_stride` to `burst_len`. Multiple data blocks are tightly arranged in UB and are treated as a whole in 32-byte padding processing. If the total length of all data blocks is not 32-byte aligned, dummy data is padded only at the end of the whole to 32-byte alignment. When writing to GM, the padded dummy data is discarded.
  - Normal mode: Set `src_stride` to a value that is not equal to `burst_len` and satisfies 32-byte alignment. Each data block is processed for 32-byte alignment separately.
    - If `burst_len` is 32-byte aligned, no dummy data is read, and all data read from UB is written to GM.
    - If `burst_len` is not 32-byte aligned, dummy data is padded to 32-byte alignment when reading UB data. When writing to GM, the padded dummy data is discarded.

    For example, when moving three data blocks of 48 bytes each:
  - In Compact mode, set `src_stride` to 48. The starting offsets of the data blocks in UB are 0, 48, and 96 in order. Only 16 bytes of dummy data are padded at the end of the 144 bytes of valid data.
  - In Normal mode, set `src_stride` to 64. The starting offsets of the data blocks in UB are 0, 64, and 128 in order. Each data block is padded with 16 bytes of dummy data separately.

    **Figure 1**  Compact mode 32-byte alignment read diagram
    ![](../../../../figures/asc_copy_ub2gm_align_compact_padding.png "Compact mode 32-byte padding diagram")

    **Figure 2**  Normal mode 32-byte alignment read diagram
    ![](../../../../figures/asc_copy_ub2gm_align_normal_padding.png "Normal mode 32-byte padding diagram")

    In both modes, dummy data is not written to GM. When only one data block is moved, or when `burst_len` is already 32-byte aligned, the movement result is the same in both modes.

This API takes effect only on the AIV.

## Prototype

### Contiguous Data Movement

```c
// Placeholder form
__aicore__ inline void asc_copy_ub2gm_align(__gm__ <dtype>* dst,
                                            __ubuf__ <dtype>* src,
                                            uint32_t size)
```

#### Supported Data Types for dtype

The value of `dtype` is: `int8_t`, `uint8_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, and `float`.

#### Typical Function Prototype Example

```c
// Example: The source and destination data types are bfloat16_t.
__aicore__ inline void asc_copy_ub2gm_align(__gm__ bfloat16_t* dst,
                                            __ubuf__ bfloat16_t* src,
                                            uint32_t size)
```

### High-Dimensional Sharding Data Movement

```c
// Placeholder form
__aicore__ inline void asc_copy_ub2gm_align(__gm__ <dtype>* dst,
                                            __ubuf__ <dtype>* src,
                                            uint32_t burst_count,
                                            uint32_t burst_len,
                                            asc_store_l2_cache_mode l2_cache_mode,
                                            uint64_t dst_stride,
                                            uint32_t src_stride)
```

#### Supported Data Types for dtype

The value of `dtype` is: `int8_t`, `uint8_t`, `hifloat8_t`, `fp8_e8m0_t`, `fp8_e5m2_t`, `fp8_e4m3fn_t`, `int16_t`, `uint16_t`, `half`, `bfloat16_t`, `int32_t`, `uint32_t`, and `float`.

#### Typical Function Prototype Example

```c
// Example: The source and destination data types are bfloat16_t.
__aicore__ inline void asc_copy_ub2gm_align(__gm__ bfloat16_t* dst,
                                            __ubuf__ bfloat16_t* src,
                                            uint32_t burst_count,
                                            uint32_t burst_len,
                                            asc_store_l2_cache_mode l2_cache_mode,
                                            uint64_t dst_stride,
                                            uint32_t src_stride)
```

## Parameters

### Contiguous Data Movement

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :--- | :--- | :--- |
| dst | Output | Starting address of the destination GM. Must be 1-byte aligned. |
| src | Input | Starting address of the source UB. Must be 32-byte aligned. |
| size | Input | Size of the movement data, in bytes. Value range: [1, $2^{21}−1$]. |

### High-Dimensional Sharding Data Movement

**Table 2** Parameters

| Parameter | Input/Output | Description |
| :--- | :--- | :--- |
| dst | Output | Starting address of the destination GM. Must be 1-byte aligned. |
| src | Input | Starting address of the source UB. Must be 32-byte aligned. |
| burst_count | Input | Number of contiguous transfer data blocks to be moved. Value range: [1, $2^{21}−1$]. |
| burst_len | Input | Length of each contiguous transfer data block to be moved, in bytes. Value range: [1, $2^{21}−1$]. |
| l2_cache_mode | Input | Enumeration value of the [asc_store_l2_cache_mode](../../defs/enum/asc_store_l2_cache_mode.md) type, configuring the management policy of data in L2 Cache. |
| dst_stride | Input | Distance between adjacent contiguous data blocks of the destination operand (the interval between the head of the preceding data block and the head of the following data block), in bytes. Value range: [0, $2^{40}−1$].<br>When only one data block is moved, that is, when `burst_count` is set to 1, this parameter can be set to 0. |
| src_stride | Input | Distance between adjacent contiguous data blocks of the source operand (the interval between the head of the preceding data block and the head of the following data block), in bytes, used to select the data movement mode. Value range: [0, $2^{21}−1$].<br>&bull; Equal to `burst_len`: Compact mode, where source data blocks are tightly arranged in UB, and `src_stride` supports byte alignment.<br>&bull; Not equal to `burst_len`: Normal mode, where `src_stride` must satisfy the 32-byte alignment requirement.<br>When only one data block is moved, that is, when `burst_count` is set to 1, this parameter can be set to 0. |

## Return Value

None

## Pipeline Type

PIPE_MTE3

## Constraints

### General Constraints

- When this API is called on a non-AIV, it returns directly.
- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../../general_description_and_constraints.md#storage-unit-description).
- If this instruction has data dependencies with other instructions, insert a [synchronization instruction](../../sync/overview.md#synchronization-control-overview) to ensure that multiple instructions are serialized and to prevent abnormal data.

<!-- npu="950" id9 -->
- For Ascend 950PR&950DT products, this API supports accessing host memory through PCIe (Peripheral Component Interconnect Express). When PCIe through is enabled, the L2 Cache mode set by [asc_store_l2_cache_mode](../../defs/enum/asc_store_l2_cache_mode.md) is ignored.

- For Ascend 950PR&950DT products, when writing to host memory accessed through PCIe over the UB->GM path, only normal write is supported and atomic write is not supported. Therefore, this API cannot be used together with data movement atomic operation APIs (such as [asc_set_atomic_add](../../atomic/datamove_atomic/asc_set_atomic_add.md), [asc_set_atomic_max](../../atomic/datamove_atomic/asc_set_atomic_max.md), and [asc_set_atomic_min](../../atomic/datamove_atomic/asc_set_atomic_min.md)).
<!-- end id9 -->

### Contiguous Data Movement Constraints

- `size` must satisfy the dtype byte alignment: when dtype is b16, it must be a multiple of 2; when dtype is b32, it must be a multiple of 4.

### High-Dimensional Sharding Data Movement Constraints

- `len_burst` must satisfy the dtype byte alignment: when dtype is b16, it must be a multiple of 2; when dtype is b32, it must be a multiple of 4.
- When `src_stride` is not equal to `burst_len`, `src_stride` must be 32-byte aligned.
- When `src_stride` is set to 0, **hardware undefined behavior** may occur. To broadcast the same source data block to multiple contiguous positions in GM, use the loop function. For details, see [Key Feature Description](#key-features).

## Key Features

### Broadcast Scenario

When using the high-dimensional split movement API, it is not recommended to implement Broadcast by setting `src_stride` to 0. Broadcast can be implemented through the loop function by setting `burst_count` to 1 and configuring loop movement through [asc_set_ub2gm_loop_size](../asc_set_ub2gm_loop_size.md), [asc_set_ub2gm_loop1_stride](../asc_set_ub2gm_loop1_stride.md), and [asc_set_ub2gm_loop2_stride](../asc_set_ub2gm_loop2_stride.md):

- Set `loop1_size` to the Broadcast count and `loop2_size` to 1.
- Set `loop1_src_stride` to 0 so that each inner loop reads the same UB source data block.
- Set `loop1_dst_stride` to the number of bytes of a single data block so that each inner loop writes to the next contiguous position in GM.
- Set `loop2_src_stride` and `loop2_dst_stride` to 0. The outer loop executes only once, and these two parameters do not produce an address offset.
- Set `burst_count` of `asc_copy_ub2gm_align` to 1 and set `src_stride` to a non-zero value. After the loop movement ends, call `asc_set_ub2gm_loop_size` to reset the loop count to 1.

The following example repeatedly moves a 256-byte source data block in UB 2048 times, generating 512KB of contiguous data in GM. Before use, ensure that the UB space pointed to by `src` contains at least 256 bytes of valid data and that the GM space pointed to by `dst` contains at least 512KB of writable space.

```cpp
constexpr uint32_t block_bytes = 256;
constexpr uint32_t broadcast_count = 2048;

asc_set_ub2gm_loop_size(broadcast_count, 1);
asc_set_ub2gm_loop1_stride(0, block_bytes);
asc_set_ub2gm_loop2_stride(0, 0);
asc_copy_ub2gm_align(dst, src, 1, block_bytes,
    asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM, block_bytes, block_bytes);
asc_set_ub2gm_loop_size(1, 1);
```

## Examples

After saving the code as `example.asc`, it can be compiled and run through the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```c
#include <cstdint>
#include <iostream>
#include <vector>

#include "c_api/asc_simd.h"
#include "acl/acl.h"

namespace {

constexpr uint32_t INPUT_BYTES = 256;
constexpr uint32_t OUTPUT_BYTES = 256;

__global__ __vector__ void asc_copy_ub2gm_align_arch3510_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t local[INPUT_BYTES];
    asc_copy_gm2ub_align(local, input, INPUT_BYTES);
    // PIPE_MTE3 waits for PIPE_MTE2 to finish moving data in, and then moves the UB data out to GM.
    asc_sync_notify(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
    // Select 256 bytes to cover the data volume of one complete register, facilitating byte-by-byte verification of the aligned move-out result.
    asc_copy_ub2gm_align(output, local, INPUT_BYTES);
    asc_sync();
}

void print_data(const char* name, const std::vector<uint8_t>& data)
{
    std::cout << name << ":";
    const uint32_t count = data.size() < 32 ? data.size() : 32;
    for (uint32_t i = 0; i < count; ++i) std::cout << ' ' << +data[i];
    if (data.size() > count) std::cout << " ...";
    std::cout << std::endl;
}
} // namespace

int main()
{
    std::vector<uint8_t> input(INPUT_BYTES), output(OUTPUT_BYTES, 0), golden(OUTPUT_BYTES, 0);
    for (uint32_t i = 0; i < INPUT_BYTES; ++i) input[i] = static_cast<uint8_t>(i + 1);
    for (uint32_t i = 0; i < OUTPUT_BYTES; ++i) golden[i] = input[i];
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t *input_device = nullptr, *output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), INPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, INPUT_BYTES, input.data(), INPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, OUTPUT_BYTES, output.data(), OUTPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_copy_ub2gm_align_arch3510_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input", input);
    print_data("Output", output);
    print_data("Golden", golden);
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_copy_ub2gm_align passed." : "[Failed] asc_copy_ub2gm_align failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
