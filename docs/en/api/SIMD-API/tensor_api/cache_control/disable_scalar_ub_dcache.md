# disable_scalar_ub_dcache

<!-- md-trans-meta sourceCommit=4165cf8b76d4df11b4ec3380d904c2320e8a22de translatedAt=2026-12-09T01:11:13.147Z pushedAt=2026-12-28T11:35:00.967Z nl=2 -->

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

Configures the scalar unit to read directly from the Unified Buffer (UB) when accessing the UB.

## Prototype

```cpp
__aicore__ inline void disable_scalar_ub_dcache()
```

## Parameters

None

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- This API only configures the path for the scalar unit to access the UB and does not affect other control configurations.
- This API remains in effect after being set. If the scalar unit is required to read from the DCache when accessing the UB later, call [enable_scalar_ub_dcache](enable_scalar_ub_dcache.md).

## Examples

The following example first prepares 64 int32_t data elements in the UB, then configures the scalar unit to directly access the UB, performs scalar read and summation, and writes the result to the GM.

```cpp
#include "tensor_api/tensor.h"

__global__ __vector__ void disable_scalar_ub_dcache_kernel(__gm__ int32_t* output)
{
    using namespace asc::te;
    constexpr uint32_t element_count = 64;
    __ubuf__ int32_t input_buffer[element_count];
    for (uint32_t i = 0; i < element_count; ++i) {
        input_buffer[i] = static_cast<int32_t>(i) + 1;
    }

    int32_t sum = 0;
    disable_scalar_ub_dcache();
    for (uint32_t i = 0; i < element_count; ++i) {
        sum += input_buffer[i];
    }
    output[0] = sum;
}
```
