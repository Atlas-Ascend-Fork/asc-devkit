---
okftype: reference.api
description: "依次提取每个 32 字节 DataBlock 的首元素，连续写入同类型目的矢量的低位，其余位置置零。支持引用输出和返回值两种形式。"
tag:
  - roles: [compute]
  - operations: [compression]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: requires
    condition: "矢量数据寄存器与掩码寄存器的类型定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "Reg 矢量计算 C API 通用约束"
version: ">=9.3.0"
version_changes: []
---

# asc_pack_datablock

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

头文件路径为：`"c_api/reg_compute/compute/reg_permute_sel.h"`。

以DataBlock（32B）为粒度进行数据打包：将源操作数划分为多个DataBlock，依次取出每个DataBlock的首个元素，连续写入目的操作数的低位。写入目的操作数的元素个数与DataBlock的个数相同，其余元素位置填充0。源操作数和目的操作数的数据类型一致。

**图1**  asc_pack_datablock示意图（以`uint16_t`为例）

![asc_pack_datablock示意图](../../../../figures/svg/asc_pack_data_block.drawio.svg)

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```cpp
// 通过引用参数输出结果。
__simd_callee__ inline void asc_pack_datablock(vector_<dtype>& dst, vector_<dtype> src)

// 通过函数返回值返回结果。
__simd_callee__ inline vector_<dtype> asc_pack_datablock(vector_<dtype> src)
```

### dtype支持数据类型

`dtype`取值为：`int16_t`、`uint16_t`、`half`、`int32_t`、`uint32_t`、`float`、`int64_t`、`uint64_t`。

### 函数原型典型示例

```cpp
// 通过引用参数输出结果示例：uint16_t类型
__simd_callee__ inline void asc_pack_datablock(vector_uint16_t& dst, vector_uint16_t src)

// 通过函数返回值返回结果示例：uint16_t类型
__simd_callee__ inline vector_uint16_t asc_pack_datablock(vector_uint16_t src)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| dst | 输出 | 目的操作数（矢量数据寄存器），仅适用于通过引用参数输出结果的函数原型。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |

矢量数据寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果的函数原型无返回值。
- 通过函数返回值返回结果的函数原型返回打包后的结果，返回值类型与源操作数类型一致。

## 流水类型

PIPE_V

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 源操作数和目的操作数的数据类型必须一致。

## 调用示例

以下示例以`uint16_t`为例。输入寄存器包含8个32B的DataBlock，每个DataBlock的首个元素分别为`0`、`16`、…、`112`；打包后，这8个首元素连续写入结果寄存器的前8个元素。

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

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

namespace {
constexpr uint32_t ELEMENT_COUNT = 128;
constexpr uint32_t BUFFER_BYTES = ELEMENT_COUNT * sizeof(uint16_t);
constexpr uint32_t DATABLOCK_BYTES = 32;
constexpr uint32_t VALID_RESULT_COUNT = BUFFER_BYTES / DATABLOCK_BYTES;
constexpr uint32_t ELEMENTS_PER_DATABLOCK = DATABLOCK_BYTES / sizeof(uint16_t);

__simd_vf__ inline void pack_datablock_vf(__ubuf__ uint16_t* dst_addr, __ubuf__ uint16_t* src_addr)
{
    vector_uint16_t src;
    vector_uint16_t dst;
    // 按16位粒度创建全选掩码，用于将整个结果寄存器写回UB。
    vector_bool mask = asc_create_mask_b16(PAT_ALL);
    // 从UB加载128个uint16_t元素，将8个DataBlock的首元素依次打包到dst的前8个位置。
    asc_loadalign(src, src_addr);
    asc_pack_datablock(dst, src);
    asc_storealign(dst_addr, dst, mask);
}

__global__ __vector__ void asc_pack_datablock_kernel(__gm__ uint16_t* output, __gm__ uint16_t* input)
{
    asc_init();
    __ubuf__ uint16_t input_local[ELEMENT_COUNT];
    __ubuf__ uint16_t output_local[ELEMENT_COUNT];
    // 将输入从GM搬到UB，矢量流水线等待MTE2搬运完成后再读取数据。
    asc_copy_gm2ub_align(input_local, input, BUFFER_BYTES);
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
    pack_datablock_vf(output_local, input_local);
    // MTE3等待矢量流水线将结果写入UB后，再将结果搬回GM。
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm_align(output, output_local, BUFFER_BYTES);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint16_t> input(ELEMENT_COUNT);
    std::vector<uint16_t> output(ELEMENT_COUNT, 0);
    std::vector<uint16_t> golden(VALID_RESULT_COUNT);
    for (uint32_t i = 0; i < ELEMENT_COUNT; ++i) {
        input[i] = static_cast<uint16_t>(i);
    }
    // 每个32B的DataBlock包含16个uint16_t元素，取各块首元素作为期望值。
    for (uint32_t i = 0; i < VALID_RESULT_COUNT; ++i) {
        golden[i] = input[i * ELEMENTS_PER_DATABLOCK];
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    uint16_t* input_device = nullptr;
    uint16_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, BUFFER_BYTES, input.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    // 启动核函数，等待设备执行完成后再将结果拷回主机。
    asc_pack_datablock_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BUFFER_BYTES, output_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    // 仅校验前8个打包结果。
    bool passed = true;
    for (uint32_t i = 0; i < VALID_RESULT_COUNT; ++i) {
        if (output[i] != golden[i]) {
            passed = false;
            break;
        }
    }
    std::cout << (passed ? "[Success] asc_pack_datablock passed."
                         : "[Failed] asc_pack_datablock failed.")
              << std::endl;
    aclrtFree(output_device);
    aclrtFree(input_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
