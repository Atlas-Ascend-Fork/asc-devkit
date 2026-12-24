---
okftype: reference.api
description: "无需掩码，仅对各 32 字节 DataBlock 的首元素求和，将结果写入目的矢量第 0 个元素，其余元素置零。"
tag:
  - roles: [compute]
  - operations: [reduction]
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
# asc_reduce_sum_last_elem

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

头文件路径为：`"c_api/reg_compute/compute/reg_reduce.h"`。

取`src`中每个`DataBlock`（32字节）的第0个元素（块首元素）求和，将结果写入`dst`的第0个元素，其余元素置0。块内其他元素不参与计算。本接口没有`mask`参数。

计算公式如下：

$$
dst_0 = \sum_{b=0}^{K-1} src_{bB}
$$

其中，$K$为`src`中的DataBlock个数，$B$为每个DataBlock的元素个数。公式仅说明参与求和的元素，累加顺序和饱和规则见[约束说明](#约束说明)。

可使用[asc_datablock_reduce_sum_stride](asc_datablock_reduce_sum_stride.md)生成这种布局的输入。

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```c
// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_reduce_sum_last_elem(vector_<dtype> src)

// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_reduce_sum_last_elem(vector_<dtype>& dst,
                                                     vector_<dtype> src)
```

### dtype支持数据类型

`dtype`取值为：`half`、`int32_t`、`uint32_t`、`float`。

### 函数原型典型示例

```c
// 示例：对half矢量数据寄存器执行归约求和
__simd_callee__ inline void asc_reduce_sum_last_elem(vector_half& dst,
                                                     vector_half src)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| ------ | --------- | ---------------------------------------- |
| dst | 输出 | 目的操作数（矢量数据寄存器），第0个元素存放求和结果。 |
| src | 输入 | 源操作数（矢量数据寄存器），各DataBlock的第0个元素参与求和。 |

矢量数据寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果：归约结果写入`dst`。
- 通过函数返回值返回结果：返回归约结果，类型为矢量数据寄存器，与`src`的数据类型一致。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- `dst`与`src`的数据类型需要保持一致。
- 指令内采用二叉树方式累加，首轮将相邻的块首元素两两相加，后续各轮将相邻的部分和两两相加。
- 浮点饱和模式通过[asc_set_saturation_flag](../../spr/asc_set_saturation_flag.md)接口的`FLOAT`模式配置。对于`half`，开启饱和模式后，对每次加法的结果进行饱和处理：NaN、`+inf`和`-inf`分别转换为`+0`、`+65504`和`-65504`。首轮相加时，若一对块首元素中含有NaN，则这两个元素的和转换为`+0`，再参与后续累加。关闭饱和模式时不做上述转换，`float`始终不受该配置影响。这两种情况下，若任一块首元素为NaN，则和值为NaN。

## 调用示例

将以下代码保存为`example.asc`后，可通过`bisheng`命令编译运行。其中，`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="960" id9 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-9201 && ./main
```
<!-- end id9 -->

以下示例先按掩码求出各块的和值，再将每轮的归约结果写入该轮输出的第0个元素。

```cpp
#include <cstdint>
#include <iostream>
#include <vector>

#include "c_api/asc_simd.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;
constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t TOTAL_LENGTH = 133;
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = PADDED_ELEMENT_COUNT * sizeof(uint32_t);

__simd_vf__ inline void compute(__ubuf__ uint32_t* dst, __ubuf__ uint32_t* src)
{
    uint32_t remaining = TOTAL_LENGTH;
    vector_bool store_mask = asc_create_mask_b32(PAT_ALL);
    for (uint32_t i = 0; i < REPEAT_COUNT; ++i) {
        const uint32_t offset = i * ELEMENTS_PER_REGISTER;
        vector_uint32_t src_reg, block_sums, dst_reg;
        vector_bool mask = asc_update_mask_b32(remaining);
        asc_loadalign(src_reg, src + offset);
        // 第一级按掩码计算各块的和值。
        asc_datablock_reduce_sum_stride(block_sums, src_reg, mask);
        // 第二级将各块的和值归约到当前寄存器的第0个元素。
        asc_reduce_sum_last_elem(dst_reg, block_sums);
        asc_storealign(dst + offset, dst_reg, store_mask);
    }
}

__global__ __vector__ void asc_reduce_sum_last_elem_kernel(__gm__ uint32_t* dst, __gm__ uint32_t* src)
{
    asc_init();
    __ubuf__ uint32_t src_local[PADDED_ELEMENT_COUNT];
    __ubuf__ uint32_t dst_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src_local, src, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<compute>(dst_local, src_local);
    asc_unlock(PIPE_V, MUTEX_ID);
    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    // 补齐区填入非零值，用于验证掩码能排除尾部元素。
    std::vector<uint32_t> src(PADDED_ELEMENT_COUNT, 1);
    std::vector<uint32_t> output(PADDED_ELEMENT_COUNT);
    std::vector<uint32_t> golden(PADDED_ELEMENT_COUNT, 0);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        src[i] = i + 1;
        const uint32_t register_start = i / ELEMENTS_PER_REGISTER * ELEMENTS_PER_REGISTER;
        golden[register_start] += src[i];
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    uint32_t* src_device = nullptr;
    uint32_t* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src_device, BUFFER_BYTES, src.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);

    asc_reduce_sum_last_elem_kernel<<<1, 0>>>(dst_device, src_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BUFFER_BYTES, dst_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_reduce_sum_last_elem passed."
                         : "[Failed] asc_reduce_sum_last_elem failed.") << std::endl;
    aclrtFree(dst_device);
    aclrtFree(src_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```

## 另见

| 接口 | 描述 |
| --- | --- |
| [asc_datablock_reduce_sum_stride](asc_datablock_reduce_sum_stride.md) | 将块内和值写入对应块的第0个元素，可直接作为本接口的输入。 |
| [asc_reduce_sum](asc_reduce_sum.md) | 直接对原始源寄存器中被掩码选中的元素求和，不要求先生成各块的和值。 |
