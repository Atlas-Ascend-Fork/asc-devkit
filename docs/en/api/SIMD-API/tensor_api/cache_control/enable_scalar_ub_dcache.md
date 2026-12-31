# enable_scalar_ub_dcache

<!-- md-trans-meta sourceCommit=4165cf8b76d4df11b4ec3380d904c2320e8a22de translatedAt=2026-12-09T01:11:39.963Z pushedAt=2026-12-28T11:35:00.968Z nl=2 -->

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

The header file path is `tensor_api/tensor.h`.

Configures scalar unit access to read from DCache when accessing the Unified Buffer (UB). DCache reads are faster than UB reads, so you can enable this mode when performing a large number of reads from UB and the data in UB is not written by the Vector unit.

## Prototype

```cpp
__aicore__ inline void enable_scalar_ub_dcache()
```

## Parameters

None

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- This API only configures the DCache path for scalar unit access to UB and does not affect other control configurations.
- If the data in UB will be written by the Vector unit, this mode should not be enabled.
- The setting of this API takes effect continuously. After the related reads complete, if subsequent scalar unit access to UB needs to read directly from UB, call [disable_scalar_ub_dcache](disable_scalar_ub_dcache.md).

## Examples

The following example first prepares 64 int32_t data elements in UB, then enables the DCache path for scalar unit access to UB, completes the scalar read summation, and finally disables the path and writes the result to GM.

```cpp
#include "tensor_api/tensor.h"

__global__ __vector__ void enable_scalar_ub_dcache_kernel(__gm__ int32_t* output)
{
    using namespace asc::te;
    constexpr uint32_t element_count = 64;
    __ubuf__ int32_t input_buffer[element_count];
    for (uint32_t i = 0; i < element_count; ++i) {
        input_buffer[i] = static_cast<int32_t>(i) + 1;
    }

    int32_t sum = 0;
    enable_scalar_ub_dcache();
    for (uint32_t i = 0; i < element_count; ++i) {
        sum += input_buffer[i];
    }
    disable_scalar_ub_dcache();
    output[0] = sum;
}
```
