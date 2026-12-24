---
okftype: reference.api
description: "获取当前计算核的物理编号。"
tag:
  - roles: [query]
dependencies: []
version: ">=8.5.0"
version_changes:
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增对 Ascend 960DT 系列产品（NPU 架构版本 9201）的支持。"
---
# asc_get_core_id

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3系列产品：支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2系列产品：支持
<!-- end id4 -->
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas训练系列产品：不支持
<!-- end id8 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/utils/sys_var/asc_get_core_id_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/utils/sys_var.h"`。

获取当前计算核的物理编号。根据[术语表中Core的定义](../../../../../guide/technical_appendix/concepts_and_terms/glossary.md#table276611752817)，Core是拥有独立Scalar计算单元的计算核。在AI Core分离模式下，AIC与AIV各自拥有独立的Scalar计算单元，因此均为独立的计算核。

若将核函数的逻辑核数设置为`numBlocks`，则内置变量[block_idx](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#内置变量)表示各个AI Core的逻辑索引，其取值范围为[0, numBlocks - 1]；而`asc_get_core_id()`返回当前计算核的物理编号，其取值范围与产品规格有关，与`numBlocks`无关。

<!-- npu="950" id9 -->
以具有36个AI Core的Ascend 950PR&950DT产品为例，每个AI Core包含1个AIC和2个AIV，共有108个计算核，因此`asc_get_core_id()`返回值的取值范围为[0, 107]。
<!-- end id9 -->

## 函数原型

```c
__aicore__ inline int64_t asc_get_core_id()
```

## 参数说明

无

## 返回值说明

返回当前计算核的物理编号。

## 流水类型

PIPE_S

## 约束说明

无

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id10 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id10 -->

```cpp
// 示例默认启动36个逻辑核，可通过命令行参数修改为1～36。核函数使用`__mix__(1, 2)`修饰，并在AIC与AIV中分别打印`block_idx`和`asc_get_core_id()`的结果。
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include "c_api/asc_simd.h"
#include "utils/debug/asc_printf.h"
#include "acl/acl.h"

namespace {
constexpr uint32_t DEFAULT_BLOCK_NUM = 36;

// __global__标识核函数入口，__mix__(1, 2)指定AIC与AIV的配比为1:2。
__global__ __mix__(1, 2) void AscGetCoreIdKernel()
{
    asc_init();
    if ASC_IS_AIC {
        printf(
            "AIC: block_idx=%u, core_id=%lld\n", static_cast<uint32_t>(block_idx),
            static_cast<long long>(asc_get_core_id()));
    } else if ASC_IS_AIV {
        printf(
            "AIV: block_idx=%u, core_id=%lld\n", static_cast<uint32_t>(block_idx),
            static_cast<long long>(asc_get_core_id()));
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

<!-- npu="950" id11 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，默认启动36个逻辑核，AIC分支打印36条记录，AIV分支打印72条记录；`block_idx`覆盖0～35，`core_id`覆盖设备的物理计算核编号范围0～107，一次实测的部分打印结果如下：

```text
[AIC Block 0/36] AIC: block_idx=0, core_id=0
[AIV Block 0/72] AIV: block_idx=0, core_id=18
[AIV Block 1/72] AIV: block_idx=0, core_id=19
[AIC Block 35/36] AIC: block_idx=35, core_id=71
[AIV Block 71/72] AIV: block_idx=35, core_id=107
```

将示例中的`DEFAULT_BLOCK_NUM`改为6并重新编译运行后，`block_idx`的取值范围缩小为0～5，但`core_id`仍返回实际执行核函数的计算核的物理编号。一次实测的部分打印结果如下：

```text
[AIC Block 0/6] AIC: block_idx=0, core_id=0
[AIV Block 0/12] AIV: block_idx=0, core_id=18
[AIV Block 1/12] AIV: block_idx=0, core_id=19
[AIC Block 5/6] AIC: block_idx=5, core_id=56
[AIV Block 11/12] AIV: block_idx=5, core_id=77
```
<!-- end id11 -->
