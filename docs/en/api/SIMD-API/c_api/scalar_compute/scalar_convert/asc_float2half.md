# asc_float2half

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:08:28.453Z pushedAt=2026-12-28T11:33:30.967Z nl=2 -->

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

The header file path is `"c_api/scalar_compute/compute/scalar_convert.h"`.

Converts a scalar of the `float` type to the `half` type and returns the result. The rounding mode is fixed to ODD (round to nearest odd).

For details about the rounding mode and saturated/non-saturated mode, see [rounding mode and saturated mode](../../reg_compute/reg_convert/rounding_mode.md).

## Prototype

```c
__aicore__ inline half asc_float2half_ro(float value)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :--- | :--- | :--- |
| value | Input | Source operand (scalar) of the `float` data type. |

## Return Value

Returns the result of converting the input data `value` to the `half` type.

## Constraints

- The saturated/non-saturated mode can be configured through the [asc_set_saturation_flag](../../spr/asc_set_saturation_flag.md) API.
- For how `nan`, `inf`, and input values beyond the representable range of `half` are handled, see [rounding mode and saturated mode](../../reg_compute/reg_convert/rounding_mode.md).
- This API runs on the scalar pipeline (`PIPE_S`). Data dependencies within the same pipeline are guaranteed by the instruction execution order, and no additional synchronization is required.

## Examples

After saving the code as `example.asc`, it can be compiled and run using the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture based on the actual product model. For the mapping between products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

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
constexpr uint32_t ELEMENTS = 1;
constexpr uint32_t BYTES = ELEMENTS * sizeof(half);
constexpr float INPUT_VALUE = 1.5f;

__global__ __vector__ void asc_float2half_kernel(__gm__ half* output)
{
    asc_init();
    output[0] = asc_float2half_ro(INPUT_VALUE);
}
} // namespace

int main()
{
    std::vector<half> output(ELEMENTS, half(0.0f));
    const std::vector<half> golden(ELEMENTS, half(INPUT_VALUE));
    aclInit(nullptr);
    aclrtSetDevice(0);
    half* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    asc_float2half_kernel<<<1, 0>>>(output_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BYTES, output_device, BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_float2half_ro passed."
                         : "[Failed] asc_float2half_ro failed.")
              << std::endl;
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
