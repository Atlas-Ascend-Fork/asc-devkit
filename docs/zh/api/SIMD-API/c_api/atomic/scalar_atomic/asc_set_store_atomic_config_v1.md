---
okftype: reference.api
description: "设置标量原子操作的数据类型和求和操作类型；两参数原型仅配置状态，四参数重载同时将value原子累加到address指向的GM元素。支持float、half、int16_t、int32_t、int8_t和bfloat16_t，仅支持Atlas A2、Atlas A3系列产品，type需匹配操作数类型，不影响数据搬运原子状态。"
tag:
  - roles: [data_movement_configuration]
  - traits: [atomic]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/atomic/scalar_atomic/asc_get_store_atomic_config.md
    kind: related
    condition: "示例中用于回读并校验本接口写入的配置值"
version: ">=9.0.0"
version_changes:
  - since: "9.2.0"
    kind: header_reorganized
    scope: "page"
    scope_basis: kind_default
    note: "公共头文件模块拆分后，本接口由 include/c_api/atomic/atomic.h 改到正文所写的 c_api/atomic/scalar_atomic.h，实现迁至 impl/c_api/memory_base_impl/scalar_atomic_intf_impl.h；type_mask=0x7、op_bit=3 的编码方式与两参数签名保持不变。"
---
# asc_set_store_atomic_config_v1

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：不支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：不支持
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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/atomic/scalar_atomic/asc_set_store_atomic_config_v1_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/atomic/scalar_atomic.h"`。

设置原子操作启用位与原子操作类型的值。带address和value参数的重载还会对指定GM地址执行一次标量原子操作。

## 函数原型

```cpp
__aicore__ inline void asc_set_store_atomic_config_v1(uint16_t type,
                                                      uint16_t op)

__aicore__ inline void asc_set_store_atomic_config_v1(uint16_t type, uint16_t op,
                                                      __gm__ float* address, float value);
__aicore__ inline void asc_set_store_atomic_config_v1(uint16_t type, uint16_t op,
                                                      __gm__ half* address, half value);
__aicore__ inline void asc_set_store_atomic_config_v1(uint16_t type, uint16_t op,
                                                      __gm__ int16_t* address, int16_t value);
__aicore__ inline void asc_set_store_atomic_config_v1(uint16_t type, uint16_t op,
                                                      __gm__ int32_t* address, int32_t value);
__aicore__ inline void asc_set_store_atomic_config_v1(uint16_t type, uint16_t op,
                                                      __gm__ int8_t* address, int8_t value);
__aicore__ inline void asc_set_store_atomic_config_v1(uint16_t type, uint16_t op,
                                                      __gm__ bfloat16_t* address, bfloat16_t value);
```

> [!CAUTION]注意
> 仅设置原子操作启用位与原子操作类型，无法单独起到标量原子操作的效果。要在指定GM地址上执行标量原子操作，需要调用带type、op、address和value四个参数的函数原型，并根据address和value的数据类型选择对应重载。

## 参数说明

**表1** 参数说明

| 参数名  | 输入/输出 | 描述 |
| :----- | :------- | :------- |
| type | 输入 | 原子操作启用位。<br>0：无原子操作。<br>1：开启原子操作，进行原子操作的数据类型为float。<br>2：开启原子操作，进行原子操作的数据类型为half。<br>3：开启原子操作，进行原子操作的数据类型为int16_t。<br>4：开启原子操作，进行原子操作的数据类型为int32_t。<br>5：开启原子操作，进行原子操作的数据类型为int8_t。<br>6：开启原子操作，进行原子操作的数据类型为bfloat16_t。 |
| op | 输入 | 原子操作类型。<br>0：求和操作。 |
| address | 输入/输出 | 标量原子操作的GM地址。 |
| value | 输入 | 标量原子加操作的值，类型需与address指向的数据类型一致。 |

## 数据类型

支持float、half、int16_t、int32_t、int8_t和bfloat16_t。

## 返回值说明

无

## 流水类型

PIPE_S

## 约束说明

- 该指令执行前不会对GM的数据做清零操作，开发者需在需要时手动添加清零操作。
- address、value的数据类型必须与type所对应的数据类型一致，否则标量原子操作后的值不符合预期。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="A3,910b" id9 -->
以Atlas A2系列产品和Atlas A3系列产品为例（对应NPU架构为`dav-2201`），使用三个核对同一个GM元素执行标量原子加操作，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-2201 && ./main
```
<!-- end id9 -->

```cpp
#include <cmath>
#include <cstdio>
#include "acl/acl.h"
#include "c_api/asc_simd.h"

namespace {
constexpr uint32_t BLOCK_NUM = 3;
constexpr float INITIAL_VALUE = 10.0f;
constexpr float ADD_VALUE = 4.1f;
constexpr float TOLERANCE = 0.001f;
}

__global__ __vector__ void ScalarAtomicKernel(__gm__ float* output)
{
    asc_init();
    asc_store_atomic_config config{};
    asc_get_store_atomic_config(config);
    asc_set_store_atomic_config_v1(1, 0, output, ADD_VALUE);
    asc_get_store_atomic_config(config);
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
