# asc_get_system_cycle

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:21:10.814Z pushedAt=2026-12-28T11:33:30.999Z nl=2 -->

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

The header file path is `"c_api/utils/sys_var.h"`.

Reads the current system cycle counter and returns the current count value of the int64_t type. This counter is a read-only system counter with a width of 64 bits and a reset value of 0. It increments continuously with the system clock and reflects the cumulative number of cycles since the hardware started running. It is commonly used for performance statistics, elapsed time measurement, and timing determination of the execution sequence. This API can be called on both AIC and AIV, and the meaning of the return value is the same.

> [!NOTE]Note
> To directly obtain a microsecond-level time value (with frequency conversion performed inside the API), use [asc_get_system_clock](asc_get_system_clock.md).

<!-- npu="950" id8 -->
- For Ascend 950PR&950DT products, to convert to time, follow the frequency of 1GHz. The time unit is us, and the conversion formula is: time = (cycle count/1000)us.
<!-- end id8 -->

<!-- npu="A3" id9 -->
- For Atlas A3 products, to convert to time, follow the frequency of 50MHz. The time unit is us, and the conversion formula is: time = (cycle count/50)us.
<!-- end id9 -->

<!-- npu="910b" id10 -->
- For Atlas A2 products, to convert to time, follow the frequency of 50MHz. The time unit is us, and the conversion formula is: time = (cycle count/50)us.
<!-- end id10 -->

## Prototype

```c
__aicore__ inline int64_t asc_get_system_cycle()
```

## Parameters

None

## Return Value

Returns the number of system cycles.

## Pipeline Type

PIPE_S

## Constraints

- This API runs on the PIPE_S pipeline. To measure the instruction time of other pipelines, insert synchronization for the corresponding pipeline before calling this API.
- This API is a read-only query API. It reads a read-only system counter and does not modify any register or storage state. It can be called in both AIC and AIV contexts.
- The return value is provided in real time by the system clock counter and increments continuously with the system clock. It does not reflect the kernel launch configuration or other static parameters.

## Examples

After saving the code as `example.asc`, you can compile and run it using the `bisheng` command. The `--npu-arch` parameter must be set to the corresponding NPU architecture based on the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id11 -->
Taking Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id11 -->

```cpp
#include <cstdint>
#include <iomanip>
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
    for (uint32_t i = 0; i < 8; ++i) std::cout << ' ' << data[i];
    std::cout << " ..." << std::endl;
}

void print_hex(const char* label, const std::vector<uint64_t>& data)
{
    std::cout << label << ":" << std::hex;
    for (uint32_t i = 0; i < 4; ++i) std::cout << " 0x" << data[i];
    std::cout << std::dec << std::endl;
}

__global__ __vector__ void asc_get_system_cycle_kernel(__gm__ uint64_t* output)
{
    asc_init();
    const uint64_t before = static_cast<uint64_t>(asc_get_system_cycle());
    for (volatile uint32_t i = 0; i < 256; ++i) {}
    const uint64_t after = static_cast<uint64_t>(asc_get_system_cycle());
    output[0] = before;
    output[1] = after;
    output[2] = after - before;
    asc_dcci_single(output);
}

} // namespace

int main()
{
    std::vector<uint64_t> output(ELEMENTS, ~0ULL);
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint64_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(output_device, BYTES, output.data(), BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_get_system_cycle_kernel<<<1, 0>>>(output_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BYTES, output_device, BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Observed", output);
    print_hex("Observed hex", output);
    const bool passed = output[1] > output[0] && output[2] > 0;
    std::cout << (passed ? "[Success] asc_get_system_cycle passed." : "[Failed] asc_get_system_cycle failed.") << std::endl;
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
