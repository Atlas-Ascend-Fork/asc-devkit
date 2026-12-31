# asc_copy_ub2ub

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:43:25.235Z pushedAt=2026-12-28T11:33:31.071Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Supported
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

Moves data from the Unified Buffer (UB) to the UB.

This API supports continuous data movement and high-dimensional split data movement. Continuous data movement moves data continuously within the UB by the number of bytes specified by `size`, as shown in Figure 1. High-dimensional split data movement moves data by the number of data blocks specified by `burst_count`, where each data block is moved by the number of DataBlocks specified by `burst_len`, and `src_gap` and `dst_gap` specify the interval between adjacent data blocks of the source operand and the destination operand, as shown in Figure 2.

**Figure 1**  Continuous movement diagram
![](../../../figures/asc_copy_ub2ub_continuous.png "Continuous movement diagram")

**Figure 2**  High-dimensional split movement diagram
![](../../../figures/asc_copy_ub2ub_highdim_split.png "High-dimensional split movement diagram")

This API takes effect only on the AIV.

## Prototype

### Continuous Data Movement

```c
__aicore__ inline void asc_copy_ub2ub(__ubuf__ void* dst,
                                      __ubuf__ void* src,
                                      uint32_t size)
```

### High-Dimensional Split Data Movement

```cpp
__aicore__ inline void asc_copy_ub2ub(__ubuf__ void* dst, __ubuf__ void* src, uint16_t burst_count, uint16_t burst_len, uint16_t src_gap, uint16_t dst_gap)
```

## Parameters

### Continuous Data Movement

**Table 1** Parameter description

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Starting address of the destination UB. Must be 32-byte aligned. |
| src | Input | Starting address of the source UB. Must be 32-byte aligned. |
| size | Input | Size of the data to be moved, in bytes. Value range: [32, 65535×32], and must be an integer multiple of 32. |

### High-Dimensional Split Data Movement

**Table 2** Parameters

| Parameter | Input/Output | Description |
|---|---|---|
| dst | Output | Starting address of the destination UB. Must be 32-byte aligned. |
| src | Input | Starting address of the source UB. Must be 32-byte aligned. |
| burst_count | Input | Number of continuous data blocks to be moved. Value range: [1, 65535]. |
| burst_len | Input | Length of each continuous data block, in DataBlocks (32 bytes). Value range: [1, 65535]. |
| src_gap | Input | Interval between adjacent continuous data blocks of the source operand (the interval between the tail of the preceding data block and the head of the following data block), in DataBlocks (32 bytes). Value range: [0, $2^{16}−1$]. |
| dst_gap | Input | Interval between adjacent continuous data blocks of the destination operand (the interval between the tail of the preceding data block and the head of the following data block), in DataBlocks (32 bytes). Value range: [0, $2^{16}−1$]. |

## Return Value

None

## Pipeline Type

PIPE_V

## Constraints

### General Constraints

- When this API is called on a non-AIV, it returns directly.
- For the space size and alignment requirements of each storage unit, see [Storage Unit Description](../general_description_and_constraints.md#storage-unit-description).
- The effective DataBlocks moved by the source operand and the destination operand must not overlap. In high-dimensional split movement mode, if `src_gap` and `dst_gap` make the actual DataBlocks moved by the source and destination non-overlapping, the overall address spans covered by `src` and `dst` are allowed to overlap.
<!-- npu="950" id9 -->
- For Ascend 950PR&950DT products, the internal synchronization of `PIPE_V` is automatically guaranteed by hardware, and no additional synchronization needs to be inserted between multiple instructions of this API.
<!-- end id9 -->
<!-- npu="A3,910b" id10 -->
- If this instruction has a data dependency on other instructions, a [synchronization instruction](../sync/overview.md#synchronization-control-overview) must be inserted to guarantee that multiple instructions are serialized and to prevent abnormal data.
<!-- end id10 -->

### Continuous Movement Mode Constraints

- `size` must be an integer multiple of 32. Otherwise, after `size/32` is truncated, the actual number of bytes moved is insufficient, and the remaining part that is not a multiple of 32 bytes is discarded.

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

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

__global__ __vector__ void asc_copy_ub2ub_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t source[INPUT_BYTES], copied[INPUT_BYTES];
    asc_copy_gm2ub_align(source, input, INPUT_BYTES);
    // Data movement within the UB uses PIPE_V, which must wait for PIPE_MTE2 to finish moving data in.
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
    // First generate an independent copy within the UB, then move the copy out to verify that the source data and destination data are not mixed up.
    asc_copy_ub2ub(copied, source, INPUT_BYTES);
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm_align(output, copied, INPUT_BYTES);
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
    for (uint32_t i = 0; i < 256; ++i) golden[i] = input[i];
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t *input_device = nullptr, *output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), INPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, INPUT_BYTES, input.data(), INPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, OUTPUT_BYTES, output.data(), OUTPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_copy_ub2ub_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input", input);
    print_data("Output", output);
    print_data("Golden", golden);
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_copy_ub2ub passed." : "[Failed] asc_copy_ub2ub failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```

## See Also

| API | Description |
| --- | --- |
| [asc_copy](asc_copy.md) | Use asc_copy when the continuous movement length is given by the number of elements, or when high-dimensional split is described using iteration parameters. |
