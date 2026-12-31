# get_arch_version

<!-- md-trans-meta sourceCommit=f14f70433c4c87a77d4f3df78c47ee1d4265c094 translatedAt=2026-12-09T02:36:02.205Z pushedAt=2026-12-28T11:35:01.042Z nl=2 -->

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

Obtains the architecture version number of the current AI processor.

## Prototype

```cpp
__aicore__ inline uint32_t get_arch_version()
```

## Parameters

None

## Return Value

Returns the current AI processor architecture version number.

## Pipeline Type

PIPE_S

## Constraints

- None

## Examples

The following example calls the `get_arch_version` API.

```cpp
#include <cstdint>

#include "tensor_api/tensor.h"

__global__ __vector__ void get_arch_version_kernel(__gm__ int64_t* output)
{
    using namespace asc::te;
    output[0] = static_cast<int64_t>(get_arch_version());
}
```
