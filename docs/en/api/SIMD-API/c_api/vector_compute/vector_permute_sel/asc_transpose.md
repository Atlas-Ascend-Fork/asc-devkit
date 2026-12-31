# asc_transpose

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:38:05.102Z pushedAt=2026-12-28T11:33:31.057Z nl=2 -->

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

The header file path is `"c_api/vector_compute/compute/vector_permute_sel.h"`.

Implements the transpose of a 16*16 two-dimensional cube data block.

## Prototype

```c
// Placeholder form
__simd_callee__ inline void asc_transpose(__ubuf__ <dtype>* dst,
                                          __ubuf__ <dtype>* src)
```

### dtype Supported Data Types

`dtype` can be `int16_t` or `uint16_t`.

### Typical Function Prototype Example

```c
// Example: transpose a 16*16 two-dimensional cube of int16_t data blocks
__simd_callee__ inline void asc_transpose(__ubuf__ int16_t* dst,
                                          __ubuf__ int16_t* src)
```

## Parameters

**Table 1** Parameter description

|Parameter|Input/Output|Description|
| ------------ | ------------ | ------------ |
|dst|Output|Start address of the destination operand (vector).|
|src|Input|Start address of the source operand (vector).|

## Return Value

None

## Pipeline Type

PIPE_V

## Constraints

- For operand address overlap constraints, see [General Address Overlap Constraints](../../general_description_and_constraints.md#general-address-overlap-constraints).
- The start addresses of dst and src must be 32-byte aligned.

## Examples

Save the code as `example.asc` and compile and run it with the `bisheng` command. The `--npu-arch` parameter must be set to the NPU architecture corresponding to the actual product model. For the mapping between products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
For the Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`), the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "acl/acl.h"
namespace {

constexpr uint32_t SIDE = 16;
constexpr uint32_t ELEMENTS = SIDE * SIDE;
constexpr uint32_t BYTES = ELEMENTS * sizeof(uint16_t);

__global__ __vector__ void AscTransposeKernel(__gm__ uint16_t* output, __gm__ uint16_t* input)
{
    asc_init();
    __ubuf__ uint16_t src[ELEMENTS], dst[ELEMENTS];
    asc_copy_gm2ub_align(src, input, BYTES);
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
    // The input is arranged as a 16x16 cube. The API rearranges the data according to the row-column relationship of the cube, so the row and column indices of the result are swapped.
    asc_transpose(dst, src);
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm_align(output, dst, BYTES);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint16_t> input(ELEMENTS), output(ELEMENTS), golden(ELEMENTS);
    for (uint32_t row = 0; row < SIDE; ++row) {
        for (uint32_t column = 0; column < SIDE; ++column) {
            input[row * SIDE + column] = row * 16 + column;
            golden[row * SIDE + column] = column * 16 + row;
        }
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint16_t *input_device = nullptr, *output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, BYTES, input.data(), BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    AscTransposeKernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BYTES, output_device, BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    std::cout << "Input row 0:";
    for (uint32_t i = 0; i < SIDE; ++i) std::cout << ' ' << input[i];
    std::cout << " ...\nOutput row 0:";
    for (uint32_t i = 0; i < SIDE; ++i) std::cout << ' ' << output[i];
    std::cout << " ..." << std::endl;
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_transpose passed." : "[Failed] asc_transpose failed.") << std::endl;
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
| [asc_transto5hd](asc_transto5hd.md) | Use asc_transto5hd when the transpose shape needs to vary with the data type, or when multiple Repeat operations are required. A single Repeat operation processes 512 bytes. |
