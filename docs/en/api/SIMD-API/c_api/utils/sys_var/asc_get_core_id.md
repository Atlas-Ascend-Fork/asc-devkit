# asc_get_core_id

<!-- md-trans-meta sourceCommit=8fc4a709d0c5d7287e4f81c9d12163ce1ba1fb26 translatedAt=2026-12-08T11:19:37.403Z pushedAt=2026-12-28T11:33:30.995Z nl=2 -->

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

Obtains the physical ID of the current compute core. According to the definition of Core in the [glossary](../../../../../guide/technical_appendix/concepts_and_terms/glossary.md#table276611752817), a Core is a compute core that has an independent Scalar compute unit. In AI Core separation mode, AIC and AIV each have an independent Scalar compute unit, and therefore are both independent compute cores.

If the number of logical cores of the kernel function is set to `numBlocks`, the built-in variable [block_idx](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#built-in-variables) represents the logical index of each AI Core, with a value range of [0, numBlocks - 1]; whereas `asc_get_core_id()` returns the physical ID of the current compute core, whose value range depends on the product specification and is independent of `numBlocks`.

<!-- npu="950" id9 -->
Taking the Ascend 950PR&950DT product with 36 AI Cores as an example, each AI Core contains 1 AIC and 2 AIVs, totaling 108 compute cores. Therefore, the value range of the return value of `asc_get_core_id()` is [0, 107].
<!-- end id9 -->

## Prototype

```c
__aicore__ inline int64_t asc_get_core_id()
```

## Parameters

None

## Return Value

Returns the physical ID of the current compute core.

## Pipeline Type

PIPE_S

## Constraints

None

## Examples

After saving the code as `example.asc`, it can be compiled and run via the `bisheng` command, where the `--npu-arch` parameter must specify the corresponding NPU architecture according to the actual product model. For the mapping between specific products and NPU architectures, see [\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch).

<!-- npu="950" id8 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, the compile and run command is as follows:

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id8 -->
```cpp
// The example starts 36 logical cores by default, which can be changed to 1 to 36 via command-line parameters. The kernel function is decorated with `__mix__(1, 2)` and prints the results of `block_idx` and `asc_get_core_id()` in AIC and AIV, respectively.
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include "c_api/asc_simd.h"
#include "utils/debug/asc_printf.h"
#include "acl/acl.h"

namespace {
constexpr uint32_t DEFAULT_BLOCK_NUM = 36;

// __global__ identifies the kernel function entry, and __mix__(1, 2) specifies the AIC-to-AIV ratio of 1:2.
__global__ __mix__(1, 2) void AscGetCoreIdKernel()
{
    asc_init();
    if ASC_IS_AIC {
        printf("AIC: block_idx=%u, core_id=%lld\n",
            static_cast<uint32_t>(block_idx), static_cast<long long>(asc_get_core_id()));
    } else if ASC_IS_AIV {
        printf("AIV: block_idx=%u, core_id=%lld\n",
            static_cast<uint32_t>(block_idx), static_cast<long long>(asc_get_core_id()));
    }
}
} // namespace

int main(int argc, char* argv[])
{
    uint32_t mumBlocks = DEFAULT_BLOCK_NUM;
    if (argc > 2) {
        std::cerr << "Usage: ./main [block_num: 1..36]" << std::endl;
        return 1;
    }
    if (argc == 2) {
        char* end = nullptr;
        const long value = std::strtol(argv[1], &end, 10);
        if (end == argv[1] || *end != '\0' || value < 1 || value > DEFAULT_BLOCK_NUM) {
            std::cerr << "block_num must be in [1, 36]." << std::endl;
            return 1;
        }
        mumBlocks = static_cast<uint32_t>(value);
    }
    if (aclInit(nullptr) != ACL_SUCCESS) {
        return 1;
    }
    if (aclrtSetDevice(0) != ACL_SUCCESS) {
        aclFinalize();
        return 1;
    }
    AscGetCoreIdKernel<<<mumBlocks, 0>>>();
    const aclError result = aclrtSynchronizeDevice();
    aclrtResetDevice(0);
    aclFinalize();
    return result == ACL_SUCCESS ? 0 : 1;
}
```

<!-- npu="950" id10 -->
Taking the Ascend 950PR&950DT products (corresponding to the NPU architecture `dav-3510`) as an example, 36 logical cores are started by default. The AIC branch prints 36 records, and the AIV branch prints 72 records. `block_idx` covers 0 to 35, and `core_id` covers the physical compute core ID range 0 to 107 of the device. Some print results from one actual test are as follows:

```text
[AIC Block 0/36] AIC: block_idx=0, core_id=0
[AIV Block 0/72] AIV: block_idx=0, core_id=18
[AIV Block 1/72] AIV: block_idx=0, core_id=19
[AIC Block 35/36] AIC: block_idx=35, core_id=71
[AIV Block 71/72] AIV: block_idx=35, core_id=107
```

After changing `DEFAULT_BLOCK_NUM` in the example to 6 and recompiling and running it, the value range of `block_idx` shrinks to 0 to 5, but `core_id` still returns the physical ID of the compute core that actually executes the kernel function. Some print results from one actual test are as follows:

```text
[AIC Block 0/6] AIC: block_idx=0, core_id=0
[AIV Block 0/12] AIV: block_idx=0, core_id=18
[AIV Block 1/12] AIV: block_idx=0, core_id=19
[AIC Block 5/6] AIC: block_idx=5, core_id=56
[AIV Block 11/12] AIV: block_idx=5, core_id=77
```
<!-- end id10 -->
