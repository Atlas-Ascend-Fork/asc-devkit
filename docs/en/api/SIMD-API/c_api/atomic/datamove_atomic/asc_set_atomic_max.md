# asc_set_atomic_max

<!-- md-trans-meta sourceCommit=f005694a7036197d0376f802915216f4deefb348 translatedAt=2026-12-28T14:36:02.224Z pushedAt=2026-12-29T08:12:46.064Z nl=2 -->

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

The header file path is `"c_api/atomic/datamove_atomic.h"`.

The atomic maximum process compares the data to be transferred to GM with the existing data on GM, and then writes the larger of the two to GM. This API enables atomic compare-and-max for subsequent data transfer instructions whose destination address is GM. For the data transfer paths supported by different products, see [Constraints](#constraints).

The API can select different function prototypes to set different compare-and-max data types.

## Prototype

```c
__aicore__ inline void asc_set_atomic_max_int8()
__aicore__ inline void asc_set_atomic_max_int16()
__aicore__ inline void asc_set_atomic_max_float16()
__aicore__ inline void asc_set_atomic_max_bfloat()
__aicore__ inline void asc_set_atomic_max_int32()
__aicore__ inline void asc_set_atomic_max_float()
```

## Parameters

None

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- Due to different hardware architectures, the supported data paths vary by product, as follows:
  <!-- npu="950" id11 -->
  - For Ascend 950PR&950DT products, the supported data path is UB/L0C Buffer->GM.
  <!-- end id11 -->
  <!-- npu="A3" id8 -->
  - For Atlas A3 products, the supported data path is UB/L0C Buffer/L1 Buffer->GM.
  <!-- end id8 -->
  <!-- npu="910b" id9 -->
  - For Atlas A2 products, the supported data path is UB/L0C Buffer/L1 Buffer->GM.
  <!-- end id9 -->
- After this API is called, atomic operations are enabled for all subsequent data transfer instructions whose destination address is GM. The [asc_disable_dma_atomic](asc_disable_dma_atomic.md) API can be called to disable atomic operations.
- This API does not automatically zero the existing data on GM before execution. If the original data on GM is expected to be zero before atomic maximum, it must be cleared manually.
- This API takes effect only on subsequent data transfer instructions whose destination address is GM (transferred through the MTE3 and Fixpipe units). It does not take effect on scalar write-to-GM instructions, such as [asc_store_dev](../../scalar_compute/scalar_store/asc_store_dev.md).
- The synchronization between this API and the immediately following data transfer instruction is guaranteed by hardware. Therefore, the multi-pipeline synchronization inserted in the following example is unnecessary:

    ```c
    asc_set_atomic_max_int8();

    /*
    The synchronization between asc_set_atomic_max_int8 and asc_copy_ub2gm is guaranteed by hardware. Therefore, the following synchronization is unnecessary.
    asc_sync_notify(PIPE_S, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_S, PIPE_MTE3, EVENT_ID0);
    */

    asc_copy_ub2gm(dst, src1, total_length * sizeof(int8_t));
    // Disable atomic operations.
    asc_disable_dma_atomic();
    ```

- The operation data type of subsequent data transfer instructions must be consistent with the data type set by the selected API.
- This API does not guarantee the execution order of subsequent data transfer instructions. To guarantee a deterministic execution order, see [Key Features](../key_features.md).

<!-- npu="950" id12 -->
- For Ascend 950PR&950DT products, when the destination address in the UB->GM path is host memory accessed through PCIe (Peripheral Component Interconnect Express), only normal write is supported and atomic write is not supported. Therefore, this API cannot be used together with the data movement of this path.
<!-- end id12 -->

## Examples

After saving the code as `example.asc`, it can be compiled and run using the `bisheng` command. The `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id10 -->
Taking Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id10 -->

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "acl/acl.h"

namespace {
constexpr uint32_t ELEMENTS = 64;
constexpr uint32_t BYTES = ELEMENTS * sizeof(float);

template <typename T>
void print_data(const char* label, const std::vector<T>& data)
{
    std::cout << label << ":";
    const size_t count = data.size() < 8 ? data.size() : 8;
    for (size_t i = 0; i < count; ++i) std::cout << ' ' << +data[i];
    if (data.size() > count) std::cout << " ...";
    std::cout << std::endl;
}

__global__ __vector__ void asc_set_atomic_max_kernel(__gm__ float* output, __gm__ float* input0, __gm__ float* input1)
{
    asc_init();
    __ubuf__ float local0[ELEMENTS];
    __ubuf__ float local1[ELEMENTS];
    asc_copy_gm2ub_align(local0, input0, BYTES);
    asc_copy_gm2ub_align(local1, input1, BYTES);
    asc_sync_notify(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm(output, local0, BYTES);
    asc_set_atomic_max_float();
    asc_sync_pipe(PIPE_MTE3);
    asc_copy_ub2gm(output, local1, BYTES);
    asc_disable_dma_atomic();
    asc_sync();
}

}

int main()
{
    std::vector<float> input0(ELEMENTS), input1(ELEMENTS), output(ELEMENTS), golden(ELEMENTS);
    for (uint32_t i = 0; i < ELEMENTS; ++i) {
        input0[i] = static_cast<float>(i % 8 + 1);
        input1[i] = 2.0f;
        golden[i] = input0[i] > input1[i] ? input0[i] : input1[i];
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    float *input0_device = nullptr, *input1_device = nullptr, *output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input0_device), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&input1_device), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input0_device, BYTES, input0.data(), BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(input1_device, BYTES, input1.data(), BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_set_atomic_max_kernel<<<1, 0>>>(output_device, input0_device, input1_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BYTES, output_device, BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input0", input0);
    print_data("Input1", input1);
    print_data("Output", output);
    print_data("Golden", golden);
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_set_atomic_max passed." : "[Failed] asc_set_atomic_max failed.") << std::endl;
    aclrtFree(input0_device);
    aclrtFree(input1_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
