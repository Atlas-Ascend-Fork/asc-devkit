# asc_atomic_max

<!-- md-trans-meta sourceCommit=f005694a7036197d0376f802915216f4deefb348 translatedAt=2026-12-28T14:38:30.802Z pushedAt=2026-12-29T08:12:46.071Z nl=2 -->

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

Performs an atomic max operation on a single element pointed to by `address` in Global Memory: reads the old value `old_value` at the address, compares `old_value` with the input scalar value `val`, writes the larger value `new_value` back to the address, and returns `old_value`. The entire read, compare, and write-back process is an atomic operation.

The calculation formula is as follows:

$$
new\_value = Max(old\_value, val)
$$

## Prototype

```c
__aicore__ inline <dtype> asc_atomic_max(__gm__ <dtype>* address,
                                         <dtype> val)
```

### Supported Data Types for dtype

`dtype` takes the following values: `int32_t`, `uint32_t`, `float`, `int64_t`, `uint64_t`.

### Typical Function Prototype Example

```c
// Example: scalar atomic max for the int32_t type.
__aicore__ inline int32_t asc_atomic_max(__gm__ int32_t* address,
                                         int32_t val)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| --- | --- | --- |
| address | Input/Output | Address in Global Memory. |
| val | Input | Scalar value whose data type is consistent with the type of the element pointed to by `address`. |

## Return Value

Returns the original data `old_value` at the `address` before the computation.

## Pipeline Type

PIPE_S

## Constraints

- This API is not affected by data movement in-flight atomic settings such as [asc_set_atomic_max](../datamove_atomic/asc_set_atomic_max.md), nor does it affect subsequent movement instructions.
- This API runs on the scalar pipeline (`PIPE_S`). Data dependencies within the same scalar pipeline are guaranteed by the instruction execution order. If this API and a data movement instruction on `PIPE_MTE2` or `PIPE_MTE3` access the same GM address, and the execution order affects the result, the compiler cannot automatically perform cross-pipeline synchronization. The caller must insert [asc_sync_pipe](../../sync/intra_core_sync/asc_sync_pipe.md) according to the actual dependency, or use [asc_sync_notify](../../sync/intra_core_sync/asc_sync_notify.md) together with [asc_sync_wait](../../sync/intra_core_sync/asc_sync_wait.md) to ensure the execution order.
- When this API accesses GM, it bypasses the DCache and does not maintain cache coherence. If other cores or other paths access the same GM address through the cache, the caller must use [asc_dcci](../../cache_ctrl/asc_dcci.md) to clean or invalidate the corresponding Cache Line, and use [asc_sync_data_barrier](../../sync/intra_core_sync/asc_sync_data_barrier.md) to ensure the execution order and data visibility of the related memory access operations. For details, see [Scalar Atomic Operations and DCache Coherence](../../../../../guide/programming_guide/advanced_programming/memory_model/cache_coherence.md#scalar-atomic-operations-and-dcache-coherence).
- The performance of the API under the `float` type depends on whether the API returns are used, as follows:
  - When the API returns are used, the API is implemented through software emulation, and the performance of the API under the `float` type is lower than that of other data types.
  - When the API returns are not used, the performance of the API under the `float` type is consistent with that of other data types.

    The example code is as follows:

    ```cpp
    // Use the API returns.
    float old = asc_atomic_max(dst_float, 1.0f);

    // Do not use the API returns.
    asc_atomic_max(dst_float, 1.0f);
    ```

<!-- npu="950" id9 -->
- For Ascend 950PR&950DT products, this API does not support executing scalar atomic operations on host memory accessed through PCIe (Peripheral Component Interconnect Express).
<!-- end id9 -->

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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

template <typename T>
bool compare_data(const std::vector<T>& actual, const std::vector<T>& expected, double tolerance = 0.0)
{
    if (actual.size() != expected.size()) return false;
    for (size_t i = 0; i < actual.size(); ++i) {
        if (actual[i] == expected[i]) continue;
        const double diff = static_cast<double>(actual[i]) - static_cast<double>(expected[i]);
        if (!(diff <= tolerance && diff >= -tolerance)) return false;
    }
    return true;
}

constexpr uint32_t ELEMENTS = 8;

__global__ __vector__ void asc_atomic_max_kernel(__gm__ int64_t* output)
{
    asc_init();
    __gm__ uint32_t* address = reinterpret_cast<__gm__ uint32_t*>(output);
    asc_dcci_entire_all();
    const uint32_t old_value = asc_atomic_max(address, 15U);
    asc_sync_data_barrier(mem_dsb_t::DSB_ALL);
    asc_dcci_entire_all();
    output[1] = static_cast<int64_t>(old_value);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<int64_t> input = {10, 0};
    std::vector<int64_t> golden = {15, 10};
    input.resize(ELEMENTS, 0);
    golden.resize(ELEMENTS, 0);
    std::vector<int64_t> output(ELEMENTS, -1);
    aclInit(nullptr);
    aclrtSetDevice(0);
    int64_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), (ELEMENTS) * sizeof(int64_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(output_device, input.size() * sizeof(int64_t), input.data(), input.size() * sizeof(int64_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_atomic_max_kernel<<<1, 0>>>(output_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), output.size() * sizeof(int64_t), output_device, output.size() * sizeof(int64_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input", input);
    print_data("Output", output);
    print_data("Golden", golden);
    const bool passed = compare_data(output, golden);
    std::cout << (passed ? "[Success] asc_atomic_max passed." : "[Failed] asc_atomic_max failed.") << std::endl;
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
