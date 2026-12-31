# asc_atomic_inc

<!-- md-trans-meta sourceCommit=f005694a7036197d0376f802915216f4deefb348 translatedAt=2026-12-28T14:38:28.315Z pushedAt=2026-12-29T08:12:46.072Z nl=2 -->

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

The header file path is `"c_api/atomic/scalar_atomic.h"`.

Performs an atomic increment operation on a `uint32_t` or `uint64_t` element pointed to by `address` in Global Memory. After reading the old value `old_value` of the element, if `old_value` is greater than or equal to `val`, 0 is written; otherwise, `old_value + 1` is written. The new value `new_value` is calculated as follows:

$$
new\_value = (old\_value >= val) ? 0 : (old\_value + 1)
$$

`val` specifies the maximum value of the count range. When the counter initial value is within the range `[0, val]`, the counter cycles as `0, 1, ..., val, 0, ...`, and the counting period is `val + 1`.

The API returns `old_value`. The entire read, judgment, and write-back process is an atomic operation.

## Prototype

```c
__aicore__ inline <dtype> asc_atomic_inc(__gm__ <dtype>* address,
                                         <dtype> val)
```

### dtype Supported Data Types

The value of `dtype` is `uint32_t` or `uint64_t`.

### Typical Function Prototype Example

```c
// Example: atomic increment of a uint32_t scalar.
__aicore__ inline uint32_t asc_atomic_inc(__gm__ uint32_t* address,
                                          uint32_t val)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| address | Input/Output | Address in Global Memory. |
| val | Input | Maximum value of the count range. When the counter initial value is within the range `[0, val]`, the counting period is `val + 1`. |

## Return Value

Returns the value at the `address` before update.

## Pipeline Type

PIPE_S

## Constraints

- When the compiler automatic synchronization feature is enabled, the compiler can automatically insert synchronization between PIPE_MTE2/PIPE_MTE3 and PIPE_S. However, asc_atomic_inc is a scalar calculation. When reading from or writing to GM, if there is a data dependency with the transfer units (MTE2/MTE3), the compiler cannot automatically insert synchronization, and you need to manually insert synchronization according to actual conditions.
- Scalar atomic operations bypass DCache. You need to call the [asc_dcci](../../cache_ctrl/asc_dcci.md) API to ensure consistency between GM and DCache.

<!-- npu="950" id9 -->
- For Ascend 950PR&950DT products, this API does not support executing scalar atomic operations on host memory accessed through PCIe (Peripheral Component Interconnect Express).
<!-- end id9 -->

## Examples

In the following example, both the counter initial value pointed to by `address` and `val` are set to 3. After the API is called, the counter value is updated to 0, and the API returns the value 3 before update.

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command, where the `--npu-arch` parameter needs to specify the corresponding NPU architecture according to the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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
#include "acl/acl.h"

namespace {
template <typename T>
void print_data(const char* label, const std::vector<T>& values)
{
    std::cout << label << ":";
    const size_t count = values.size() < 8 ? values.size() : 8;
    for (size_t i = 0; i < count; ++i) std::cout << ' ' << +values[i];
    if (values.size() > count) std::cout << " ...";
    std::cout << std::endl;
}

constexpr uint32_t ELEMENTS = 8;

__global__ __vector__ void asc_atomic_inc_kernel(__gm__ uint32_t* output)
{
    asc_init();
    // Ensure that the data in the target cache line has been written back before Atomic accesses GM.
    asc_dcci_single(output);
    asc_sync_data_barrier(mem_dsb_t::DSB_ALL);
    const uint32_t old_value = asc_atomic_inc(output, 3U);
    asc_sync_data_barrier(mem_dsb_t::DSB_ALL);
    // Atomic bypasses DCache. Before a normal Scalar write, invalidate the old copy in the target cache line.
    asc_dcci_single(output);
    asc_sync_data_barrier(mem_dsb_t::DSB_ALL);
    output[1] = old_value;
    // Write back the dirty cache line generated by the normal Scalar write to GM.
    asc_dcci_single(output);
    asc_sync_data_barrier(mem_dsb_t::DSB_ALL);
}
} // namespace

int main()
{
    std::vector<uint32_t> input = {3, 0};
    std::vector<uint32_t> golden = {0, 3};
    input.resize(ELEMENTS, 0);
    golden.resize(ELEMENTS, 0);
    std::vector<uint32_t> output(ELEMENTS, 0xffffffffU);
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint32_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), (ELEMENTS) * sizeof(uint32_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(output_device, input.size() * sizeof(uint32_t), input.data(), input.size() * sizeof(uint32_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_atomic_inc_kernel<<<1, 0>>>(output_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(uint32_t), output_device, output.size() * sizeof(uint32_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input", input);
    print_data("Output", output);
    print_data("Golden", golden);
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_atomic_inc passed." : "[Failed] asc_atomic_inc failed.") << std::endl;
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
