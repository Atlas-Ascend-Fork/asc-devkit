# asc_init

<!-- md-trans-meta sourceCommit=a5710bf3f79bd344e7d43939c591ad06eba17605 translatedAt=2026-12-28T15:34:21.399Z pushedAt=2026-12-29T08:12:46.188Z nl=2 -->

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

The header file path is `"c_api/utils/sys_init.h"`.

This API initializes the global state that may be left by preceding operators on the current AI Core to the initial state defined by the API, preventing these states from affecting the calculation result of the current operator. This API initializes only the control state and does not clear Global Memory, Local Memory, or user data.

The initialization scope and state after initialization vary by product as follows.

<!-- npu="950" id8 -->
**Table 1** Ascend 950PR&950DT products initialization result

| State Category | Initialization Item | State After Initialization |
| -------- | -------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------ |
| Common state | Atomic accumulation state | Clears the atomic accumulation state, and subsequent data movement does not perform atomic accumulation. |
| Common state | `Mask` working mode | Set to `Normal` mode. |
| Common state | `CTRL` register | Initializes the `CTRL` register to the initial state defined by the API, where the value of the hold bits remains the value before this API is called. |
| Common state | Atomic operation enable bit and atomic operation type | The register configuration value is set to `0b00100100`, where the data type field is `half` and the operation type field is sum. The atomic accumulation state has been cleared, so atomic accumulation is not performed after initialization. |
| AIC | `Padding` fill value for 3D-format movement by `asc_copy_l12l0a` | Set to 0. |
| AIV | `Mask` | Both the high-bit `Mask` and the low-bit `Mask` are set to `0xffffffffffffffff`. In `Normal` mode, all elements within a single iteration participate in the computation. |
| AIV | Loop count for `GM->UB` and `UB->GM` movement | Both the inner loop count and the outer loop count are set to 1, restoring the normal movement mode. |

<!-- end id8 -->

<!-- npu="A3" id9 -->
**Table 2** Atlas A3 products initialization result

| State Category | Initialization Item | State After Initialization |
| -------- | -------------- | ------------------------------------------------------------------------------------------------------ |
| AIC | Global state | Does not modify the Cube Core state. |
| AIV | Atomic accumulation state | Clears the atomic accumulation state, and subsequent data movement does not perform atomic accumulation. |
| AIV | `Mask` working mode | Set to `Normal` mode. |
| AIV | `Mask` | Both the high-bit `Mask` and the low-bit `Mask` are set to `0xffffffffffffffff`. In `Normal` mode, all elements within a single iteration participate in the computation. |

<!-- end id9 -->

<!-- npu="910b" id10 -->
**Table 3** Atlas A2 products initialization result

| State Category | Initialization Item | State After Initialization |
| -------- | -------------- | ------------------------------------------------------------------------------------------------------ |
| AIC | Global state | Does not modify the Cube Core state. |
| AIV | Atomic accumulation state | Clears the atomic accumulation state, and subsequent data movement does not perform atomic accumulation. |
| AIV | `Mask` working mode | Set to `Normal` mode. |
| AIV | `Mask` | Both the high-bit `Mask` and the low-bit `Mask` are set to `0xffffffffffffffff`. In `Normal` mode, all elements within a single iteration participate in the computation. |

<!-- end id10 -->

## Prototype

```cpp
__aicore__ inline void asc_init()
```

## Parameters

None

## Return Value

None

## Pipeline Type

`PIPE_S`

## Constraints

In actual execution, these values may be modified by preceding operators. If initialization is not performed, unexpected values may cause precision errors in the calculation result.

For example, if a preceding operator uses `Counter` mode but does not reset it to `Normal` mode, when the current operator sets `Mask` in the default `Normal` mode, the `Mask` setting does not meet expectations, which in turn causes precision errors.

`asc_init` is used only to perform initialization at the Kernel entry. It should be the first statement at the Kernel entry and must be called before all configuration APIs (such as `asc_set_ctrl`, `asc_set_atomic_*`, and Mask configuration). It should not be called in the middle of the Kernel code. This API only performs initialization and does not provide the ability to reset the state during execution. If the control state is modified during Kernel execution and needs to be restored, use the corresponding supporting API. For example, for atomic operations, use the [asc_disable_dma_atomic](../../atomic/datamove_atomic/asc_disable_dma_atomic.md) API to close them.

In CANN 9.3.0 and later versions, the compiler will manage initialization at the Kernel entry, so the user does not need to manually call `asc_init`, and `asc_init` does not execute the initialization action. In versions before CANN 9.3.0, the user still needs to explicitly call `asc_init` at the Kernel entry to complete initialization.

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id11 -->
Taking the Ascend 950PR&950DT products (corresponding NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id11 -->

```c
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "acl/acl.h"

namespace {
constexpr uint32_t ELEMENTS = 16;
constexpr uint32_t BYTES = ELEMENTS * sizeof(uint64_t);

void print_data(const char* label, const std::vector<uint64_t>& data)
{
    std::cout << label << ":";
    const size_t count = data.size() < 8 ? data.size() : 8;
    for (size_t i = 0; i < count; ++i) std::cout << ' ' << data[i];
    if (data.size() > count) std::cout << " ...";
    std::cout << std::endl;
}

__global__ __vector__ void asc_init_kernel(__gm__ uint64_t* output, __gm__ uint64_t* input)
{
    // Kernel entry initialization control state; CANN 9.3.0 and later versions, the compiler will automatically complete it at the Kernel entry, while versions before 9.3.0 requires manual call.
    asc_init();
    __ubuf__ uint32_t local[BYTES / sizeof(uint32_t)];
    asc_copy_gm2ub_align(local, reinterpret_cast<__gm__ uint32_t*>(input), BYTES);
    // PIPE_MTE3 waits for PIPE_MTE2 to finish moving data in, and then moves the UB data out to GM.
    asc_sync_notify(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
    asc_set_atomic_add_int32();
    // Use the supporting API to clear the previously set atomic mode, avoiding this state impact on subsequent normal move out.
    asc_disable_dma_atomic();
    // The atomic mode is closed, and the move out here should be a normal UB-to-GM copy, yielding a result consistent with the input.
    asc_copy_ub2gm(reinterpret_cast<__gm__ uint32_t*>(output), local, BYTES);
    asc_sync();
}

} // namespace

int main()
{
    std::vector<uint64_t> input(ELEMENTS), output(ELEMENTS, 0);
    for (uint32_t i = 0; i < ELEMENTS; ++i) { input[i] = i + 1; output[i] = 10; }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint64_t *input_device = nullptr, *output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, BYTES, input.data(), BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, BYTES, output.data(), BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_init_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BYTES, output_device, BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input", input);
    print_data("Output after atomic disabled", output);
    print_data("Golden ordinary copy", input);
    const bool passed = output == input;
    std::cout << (passed ? "[Success] asc_init passed." : "[Failed] asc_init failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
