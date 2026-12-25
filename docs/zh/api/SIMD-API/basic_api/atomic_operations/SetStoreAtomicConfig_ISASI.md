---
type: API
title: SetStoreAtomicConfig
description: 设置原子操作的开启位和操作类型，支持多种数据类型配置。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.implementation.atomic
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/atomic_operations/SetStoreAtomicConfig_ISASI.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-11-03T03:31:27Z'
platforms:
- '950'
- a2
- a3
- 310b
source_headers:
- include/basic_api/kernel_operator_common_intf.h
---

# SetStoreAtomicConfig\(ISASI\)<a name="ZH-CN_TOPIC_0000001790206710"></a>

## 产品支持情况<a name="section1550532418810"></a>
<!-- npu="960" id1 -->
- Ascend 960DT系列产品：不支持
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
- Atlas 200I/500 A2推理产品：支持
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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/atomic_operations/SetStoreAtomicConfig_ISASI_res.md#id1 -->

## 功能说明<a name="section618mcpsimp"></a>

头文件路径为：`"basic_api/kernel_operator_common_intf.h"`。

设置原子操作开启位与原子操作类型。带address和value参数的重载还会对指定GM地址执行一次标量原子操作。

## 函数原型<a name="section620mcpsimp"></a>

```cpp
template <AtomicDtype type, AtomicOp op>
__aicore__ inline void SetStoreAtomicConfig()

template <AtomicDtype type, AtomicOp op, typename T>
__aicore__ inline void SetStoreAtomicConfig(__gm__ T* address, T value)
```

> [!CAUTION]注意
> 仅设置原子操作开启位与原子操作类型，无法单独起到标量原子操作的效果。要在指定GM地址上执行标量原子操作，需要调用带address和value参数的函数原型。

## 参数说明<a name="section622mcpsimp"></a>

<a name="table622mcpsimp"></a>**表1**  模板参数说明

| 参数名 | 输入/输出 | 描述 |
|--------|-----------|------|
| type | 输入 | 原子操作开启位，AtomicDtype枚举类的定义如下：<br>enum class AtomicDtype {<br>    ATOMIC_NONE = 0,  // 无原子操作<br>    ATOMIC_F32,       // 开启原子操作，进行原子操作的数据类型为float<br>    ATOMIC_F16,       // 开启原子操作，进行原子操作的数据类型为half<br>    ATOMIC_S16,       // 开启原子操作，进行原子操作的数据类型为int16_t<br>    ATOMIC_S32,       // 开启原子操作，进行原子操作的数据类型为int32_t<br>    ATOMIC_S8,        // 开启原子操作，进行原子操作的数据类型为int8_t<br>    ATOMIC_BF16       // 开启原子操作，进行原子操作的数据类型为bfloat16_t<br>}; |
| op | 输入 | 原子操作类型，仅当开启原子操作时有效（即"type"为非"ATOMIC_NONE"的场景），当前仅支持求和操作。<br>enum class AtomicOp {<br>    ATOMIC_SUM = 0   // 求和操作<br>}; |
| T | 输入 | address指向的数据类型及value的数据类型。 |

**表2** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| address | 输入/输出 | 执行标量原子操作的GM地址。 |
| value | 输入 | 参与标量原子操作的标量值，类型需与address指向的数据类型一致。 |

## 数据类型

支持的数据类型为int8_t、int16_t、half、bfloat16_t、int32_t、float。

## 返回值说明<a name="section640mcpsimp"></a>

无

## 约束说明<a name="section633mcpsimp"></a>

- 该指令执行前不会对GM的数据做清零操作，开发者需在需要时手动添加清零操作。
- address、value的数据类型T必须与模板参数type所对应的数据类型一致，否则标量原子操作后的值不符合预期。

## 调用示例<a name="section837496171220"></a>

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[__NPU_ARCH__](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="A3,910b" id15 -->
以Atlas A2系列产品和Atlas A3系列产品为例（对应NPU架构为`dav-2201`），使用三个核对同一个GM元素执行标量原子加操作，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-2201 && ./main
```
<!-- end id15 -->

```cpp
#include <cmath>
#include <cstdio>
#include "acl/acl.h"
#include "kernel_operator.h"

namespace {
constexpr uint32_t BLOCK_NUM = 3;
constexpr float INITIAL_VALUE = 10.0f;
constexpr float ADD_VALUE = 4.1f;
constexpr float TOLERANCE = 0.001f;
}

__global__ __vector__ void ScalarAtomicKernel(__gm__ float* output)
{
    uint16_t type = 0;
    uint16_t op = 0;
    AscendC::GetStoreAtomicConfig(type, op);
    AscendC::printf("设置前：type=%u, op=%u\n", type, op);
    AscendC::SetStoreAtomicConfig<AscendC::AtomicDtype::ATOMIC_F32, AscendC::AtomicOp::ATOMIC_SUM>(
        output, ADD_VALUE);
    AscendC::GetStoreAtomicConfig(type, op);
    AscendC::printf("设置后：type=%u, op=%u\n", type, op);
}

int main()
{
    aclInit(nullptr);
    constexpr int32_t DEVICE_ID = 0;
    aclrtSetDevice(DEVICE_ID);
    aclrtStream stream = nullptr;
    aclrtCreateStream(&stream);

    float output = INITIAL_VALUE;
    float* outputDevice = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&outputDevice), sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(outputDevice, sizeof(float), &output, sizeof(float), ACL_MEMCPY_HOST_TO_DEVICE);

    // 三个核分别向同一个GM元素原子累加ADD_VALUE。
    ScalarAtomicKernel<<<BLOCK_NUM, nullptr, stream>>>(outputDevice);
    aclrtSynchronizeStream(stream);
    aclrtMemcpy(&output, sizeof(float), outputDevice, sizeof(float), ACL_MEMCPY_DEVICE_TO_HOST);

    const float expected = INITIAL_VALUE + BLOCK_NUM * ADD_VALUE;
    const bool passed = std::fabs(output - expected) < TOLERANCE;
    std::printf("output=%f, expected=%f, %s\n", output, expected, passed ? "PASS" : "FAIL");

    aclrtFree(outputDevice);
    aclrtDestroyStream(stream);
    aclrtResetDevice(DEVICE_ID);
    aclFinalize();
    return passed ? 0 : 1;
}
```
