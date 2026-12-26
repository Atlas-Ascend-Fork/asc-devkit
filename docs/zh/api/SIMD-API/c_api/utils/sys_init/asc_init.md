---
okftype: reference.api
description: "将当前AI Core上可能由前序算子遗留的控制状态初始化为接口约定的初始状态，仅初始化控制状态、不清零用户数据。"
tag:
  - roles: [control]
dependencies: []
version: ">=8.5.0"
version_changes:
  - since: "9.2.0"
    kind: behavior_fixed
    scope: "section:函数原型"
    scope_basis: resolved
    note: "3510架构补齐CTRL、Mask、搬运循环、Padding和数据搬运原子操作类型的初始化。"
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增对 Ascend 960DT 系列产品（NPU 架构版本 9201）的支持。"
  - since: "9.3.0"
    kind: capability_extended
    scope: "section:约束说明"
    scope_basis: resolved
    note: "CANN 9.3.0及以后版本由编译器在核函数入口托管初始化，用户无需手动调用`asc_init`，`asc_init`不执行初始化动作；CANN 9.3.0之前版本仍需用户在核函数入口显式调用。"
---
# asc_init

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/utils/sys_init/asc_init_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/utils/sys_init.h"`。

本接口将当前AI Core上可能由前序算子遗留的全局状态初始化为接口约定的初始状态，避免这些状态影响当前算子的计算结果。本接口仅初始化控制状态，不会清零Global Memory、Local Memory或用户数据。

不同产品的初始化范围和初始化后的状态如下。

<!-- npu="960" id9 -->
**表1** Ascend 960DT系列产品初始化结果

| 状态类别 | 初始化项 | 初始化后的状态 |
| -------- | -------- | -------- |
| 公共状态 | 原子累加状态                                       | 清空原子累加状态，后续数据搬运不执行原子累加。                                                                                 |
| 公共状态 | `Mask`工作模式                                     | 设置为`Normal`模式。                                                                                                           |
| 公共状态 | `CTRL`寄存器                                       | 将`CTRL`寄存器初始化为接口约定的初始状态，其中保持位的值保持调用本接口前的值。                                                 |
| AIC      | `asc_copy_l12l0a`进行3D格式搬运时的`Padding`填充值 | 设置为0。                                                                                                                      |
| AIC      | `GM->L1`搬运的循环次数                             | 内层循环次数和外层循环次数均设置为1，恢复为普通搬运模式。                                                                      |
| AIV      | `Mask`                                             | 高位`Mask`和低位`Mask`均设置为`0xffffffffffffffff`。在`Normal`模式下，单次迭代内的所有元素均参与计算。                         |
| AIV      | `GM->UB`与`UB->GM`搬运的循环次数                   | 内层循环次数和外层循环次数均设置为1，恢复为普通搬运模式。                                                                      |

> Ascend 960DT系列产品的实现不调用`set_st_atomic_cfg`，原子操作类型字段保持调用前的值；原子累加状态已由`set_atomic_none`清空，初始化后不执行原子累加。

<!-- end id9 -->

<!-- npu="950" id10 -->
**表2** Ascend 950PR&950DT系列产品初始化结果

| 状态类别 | 初始化项                                           | 初始化后的状态                                                                                                                 |
| -------- | -------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------ |
| 公共状态 | 原子累加状态                                       | 清空原子累加状态，后续数据搬运不执行原子累加。                                                                                 |
| 公共状态 | `Mask`工作模式                                     | 设置为`Normal`模式。                                                                                                           |
| 公共状态 | `CTRL`寄存器                                       | 将`CTRL`寄存器初始化为接口约定的初始状态，其中保持位的值保持调用本接口前的值。                                                 |
| 公共状态 | 原子操作开启位与原子操作类型                       | 寄存器配置值设置为`0b00100100`，其中数据类型字段为`half`，操作类型字段为求和。原子累加状态已清空，因此初始化后不执行原子累加。 |
| AIC      | `asc_copy_l12l0a`进行3D格式搬运时的`Padding`填充值 | 设置为0。                                                                                                                      |
| AIC      | `GM->L1`搬运的循环次数                             | 内层循环次数和外层循环次数均设置为1，恢复为普通搬运模式。                                                                      |
| AIV      | `Mask`                                             | 高位`Mask`和低位`Mask`均设置为`0xffffffffffffffff`。在`Normal`模式下，单次迭代内的所有元素均参与计算。                         |
| AIV      | `GM->UB`与`UB->GM`搬运的循环次数                   | 内层循环次数和外层循环次数均设置为1，恢复为普通搬运模式。                                                                      |

<!-- end id10 -->

<!-- npu="A3" id11 -->
**表3** Atlas A3系列产品初始化结果

| 状态类别 | 初始化项       | 初始化后的状态                                                                                         |
| -------- | -------------- | ------------------------------------------------------------------------------------------------------ |
| AIC      | 全局状态       | 不修改Cube Core的状态。                                                                                |
| AIV      | 原子累加状态   | 清空原子累加状态，后续数据搬运不执行原子累加。                                                         |
| AIV      | `Mask`工作模式 | 设置为`Normal`模式。                                                                                   |
| AIV      | `Mask`         | 高位`Mask`和低位`Mask`均设置为`0xffffffffffffffff`。在`Normal`模式下，单次迭代内的所有元素均参与计算。 |

<!-- end id11 -->

<!-- npu="910b" id12 -->
**表4** Atlas A2系列产品初始化结果

| 状态类别 | 初始化项       | 初始化后的状态                                                                                         |
| -------- | -------------- | ------------------------------------------------------------------------------------------------------ |
| AIC      | 全局状态       | 不修改Cube Core的状态。                                                                                |
| AIV      | 原子累加状态   | 清空原子累加状态，后续数据搬运不执行原子累加。                                                         |
| AIV      | `Mask`工作模式 | 设置为`Normal`模式。                                                                                   |
| AIV      | `Mask`         | 高位`Mask`和低位`Mask`均设置为`0xffffffffffffffff`。在`Normal`模式下，单次迭代内的所有元素均参与计算。 |

<!-- end id12 -->

## 函数原型

```cpp
__aicore__ inline void asc_init()
```

## 参数说明

无

## 返回值说明

无

## 流水类型

`PIPE_S`

## 约束说明

在实际运行中，这些值可能被前序执行的算子修改，若不进行初始化，非预期的值可能导致计算结果出现精度错误。

例如前序算子使用`Counter`模式但未重置为`Normal`模式，当前算子以默认的`Normal`模式设置`Mask`时，会导致`Mask`设置不符合预期，进而引发精度错误。

`asc_init`仅用于在核函数入口执行初始化，应作为核函数入口的第一条语句，并在所有配置类接口（如`asc_set_ctrl`、`asc_set_atomic_*`、Mask配置等）之前调用，不应在核函数代码中间调用。本接口只执行初始化，不提供运行过程中的状态复位能力；若核函数执行过程中修改了控制状态并需要恢复，应使用对应的配套接口，例如原子操作使用[asc_disable_dma_atomic](../../atomic/datamove_atomic/asc_disable_dma_atomic.md)接口关闭。

CANN 9.3.0及以后版本由编译器在核函数入口托管初始化，用户无需手动调用`asc_init`，`asc_init`不执行初始化动作；CANN 9.3.0之前版本用户仍需在核函数入口显式调用`asc_init`完成初始化。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id13 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id13 -->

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
    for (size_t i = 0; i < count; ++i)
        std::cout << ' ' << data[i];
    if (data.size() > count)
        std::cout << " ...";
    std::cout << std::endl;
}

__global__ __vector__ void asc_init_kernel(__gm__ uint64_t* output, __gm__ uint64_t* input)
{
    // 核函数入口初始化控制状态；CANN 9.3.0及以后版本由编译器在核函数入口自动完成，9.3.0之前版本需手动调用。
    asc_init();
    __ubuf__ uint32_t local[BYTES / sizeof(uint32_t)];
    asc_copy_gm2ub_align(local, reinterpret_cast<__gm__ uint32_t*>(input), BYTES);
    // PIPE_MTE3等待PIPE_MTE2搬入完成后，再将UB数据搬出到GM。
    asc_sync_notify(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
    asc_set_atomic_add_int32();
    // 使用配套接口清除前面设置的原子模式，避免该状态影响后续普通搬出。
    asc_disable_dma_atomic();
    // 原子模式已关闭，此处搬出应按普通UB到GM复制得到与输入一致的结果。
    asc_copy_ub2gm(reinterpret_cast<__gm__ uint32_t*>(output), local, BYTES);
    asc_sync();
}

} // namespace

int main()
{
    std::vector<uint64_t> input(ELEMENTS), output(ELEMENTS, 0);
    for (uint32_t i = 0; i < ELEMENTS; ++i) {
        input[i] = i + 1;
        output[i] = 10;
    }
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
