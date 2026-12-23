---
okftype: reference.api
description: "从源地址所在的GM地址一次预加载多条Cache Line数据到Data Cache，与asc_datacache_preload相比单次调用可通过cacheline_num指定预加载的Cache Line数量，为后续标量读取提前填充缓存、降低首次访问延迟。"
tag:
  - roles: [data_movement]
  - operations: [load]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/cache_ctrl/asc_datacache_preload.md
    kind: related
---

# asc_multi_datacache_preload

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：不支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3系列产品：不支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2系列产品：不支持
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

## 功能说明

头文件路径为：`"c_api/cache_ctrl/cache_ctrl.h"`。

从源地址所在的特定GM地址预加载多条数据到Data Cache中。与[asc_datacache_preload](asc_datacache_preload.md)相比，本接口单次调用可通过`cacheline_num`指定预加载的Cache Line数量。

## 函数原型

```cpp
__aicore__ inline void asc_multi_datacache_preload(__gm__ uint64_t* address, int64_t offset, uint32_t cacheline_num)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| ------ | --------- | ---- |
| address | 输入 | 源操作数的起始地址。 |
| offset | 输入 | 在源操作数上偏移offset大小开始加载数据，单位为字节。 |
| cacheline_num | 输入 | 请求预加载的Cache Line条数，取值范围为$[1, 2^{16}]$；单个Cache Line长度为64字节。 |

## 返回值说明

无

## 流水类型

PIPE_S

## 约束说明

- 接口请求加载的Cache Line的结束地址（address + offset + cacheline_num × 64）必须小于GM内存的最大地址。
- 频繁调用此接口可能导致保留站（Reservation Station，用于暂存待执行指令的硬件队列）发生拥塞。在此情况下，该指令将被视为NOP指令，进而阻塞Scalar流水线。因此不建议频繁调用此接口。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="960" id9 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-9201 && ./main
```
<!-- end id9 -->

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "acl/acl.h"
#include "c_api/asc_simd.h"
#include "c_api/cache_ctrl/cache_ctrl.h"

namespace {
constexpr uint32_t ELEMENT_COUNT = 512;
constexpr uint32_t BUFFER_BYTES = ELEMENT_COUNT * sizeof(uint32_t);
constexpr uint32_t CACHELINE_BYTES = 64;
constexpr uint32_t ELEMENTS_PER_CACHELINE = CACHELINE_BYTES / sizeof(uint32_t);

__global__ __vector__ void asc_multi_datacache_preload_kernel(__gm__ uint32_t* output, __gm__ uint32_t* input)
{
    asc_init();
    __ubuf__ uint32_t output_local[ELEMENT_COUNT];

    // offset=0，预加载首条Cache Line（cacheline_num取最小值1），随后Scalar读取该区域。
    asc_multi_datacache_preload(reinterpret_cast<__gm__ uint64_t*>(input), 0, 1);
    for (uint32_t i = 0; i < ELEMENTS_PER_CACHELINE; ++i) {
        output_local[i] = input[i];
    }

    // 非零offset（64字节），一次预加载30条Cache Line，随后Scalar读取中间区域。
    asc_multi_datacache_preload(reinterpret_cast<__gm__ uint64_t*>(input), CACHELINE_BYTES, 30);
    for (uint32_t i = ELEMENTS_PER_CACHELINE; i < ELEMENT_COUNT - ELEMENTS_PER_CACHELINE; ++i) {
        output_local[i] = input[i];
    }

    // 预加载最后1条Cache Line，结束地址（address + offset + cacheline_num * 64）恰为缓冲区末尾。
    asc_multi_datacache_preload(reinterpret_cast<__gm__ uint64_t*>(input), BUFFER_BYTES - CACHELINE_BYTES, 1);
    for (uint32_t i = ELEMENT_COUNT - ELEMENTS_PER_CACHELINE; i < ELEMENT_COUNT; ++i) {
        output_local[i] = input[i];
    }

    asc_sync();
    asc_copy_ub2gm_align(output, output_local, BUFFER_BYTES);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint32_t> input(ELEMENT_COUNT);
    std::vector<uint32_t> output(ELEMENT_COUNT, 0);
    for (uint32_t i = 0; i < ELEMENT_COUNT; ++i) {
        input[i] = 0x5A000000u + i;
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    uint32_t* input_device = nullptr;
    uint32_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, BUFFER_BYTES, input.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_multi_datacache_preload_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BUFFER_BYTES, output_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    bool passed = true;
    for (uint32_t i = 0; i < ELEMENT_COUNT; ++i) {
        if (output[i] != input[i]) {
            passed = false;
            break;
        }
    }
    std::cout << (passed ? "[Success] asc_multi_datacache_preload passed."
        : "[Failed] asc_multi_datacache_preload failed.")
        << std::endl;
    aclrtFree(output_device);
    aclrtFree(input_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
