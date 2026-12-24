---
okftype: reference.api
description: "按掩码求每个 32 字节 DataBlock 的最大值，在对应目的块的前两个元素中存放该值和块内索引，第 2 个元素的最低位标记 NaN。并列时取最小索引。"
tag:
  - roles: [compute]
  - operations: [maximum, reduction]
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
# asc_datablock_reduce_max_stride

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

根据`mask`对源操作数`src`的每个`DataBlock`（32B）求块内最大值。块内最大值写入`dst`对应块的第0个元素，最大值的块内索引写入第1个元素。若有多个相同的最大值（比较时`+0`和`-0`视为不同元素），取最小的块内索引。归约结果的存放方式如[图1](#fig-datablock-reduce-max-stride)所示。

若块内参与计算的元素中存在NaN，则归约值为NaN（饱和处理前），索引写入第一个NaN的块内索引，并将第2个元素的最低位置1，作为`isNaN`标志位，没有NaN时该标志位为0。除归约值、索引和标志位外，`dst`中的其余位均置0。饱和处理仅影响写入第0个元素的归约值，不改变块内索引或`isNaN`标志位。

**图1** asc_datablock_reduce_max_stride示意图<a id="fig-datablock-reduce-max-stride"></a>

![asc_datablock_reduce_max_stride示意图](../../../../figures/svg/asc_datablock_reduce_max_stride.drawio.svg)

参考伪代码（`apply_saturation`仅在写入结果值时按[约束说明](#约束说明)应用饱和规则，`enable_saturation`表示是否开启浮点饱和模式）：

```python
def asc_datablock_reduce_max_stride(src, mask, dtype, enable_saturation):
    elements_per_block = 32 // sizeof(dtype)
    dst = [0] * len(src)
    for base in range(0, len(src), elements_per_block):
        active = [j for j in range(elements_per_block) if mask[base + j]]
        value = min_value(dtype)  # 浮点类型为-inf，整数类型为该类型最小值
        index, is_nan = 0, False
        for j in active:
            if isnan(src[base + j]):
                value, index, is_nan = src[base + j], j, True
                break
        if active and not is_nan:
            # max_key按数值比较，+0大于-0；并列时max保留第一个索引。
            index = max(active, key=lambda j: max_key(src[base + j]))
            value = src[base + index]
        dst[base] = apply_saturation(value, dtype, enable_saturation)
        write_uint_bits(dst, base + 1, index)        # 按原始位模式写入索引
        write_uint_bits(dst, base + 2, int(is_nan))  # 仅最低位可能为1
    return dst
```

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```c
// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_datablock_reduce_max_stride(vector_<dtype> src,
                                                                      vector_bool mask)

// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_datablock_reduce_max_stride(vector_<dtype>& dst,
                                                             vector_<dtype> src,
                                                             vector_bool mask)
```

### dtype支持数据类型

`dtype`取值为：`int16_t`、`uint16_t`、`half`、`int32_t`、`uint32_t`、`float`。

### 函数原型典型示例

```c
// 示例：对half矢量数据寄存器执行DataBlock归约最大值
__simd_callee__ inline void asc_datablock_reduce_max_stride(vector_half& dst,
                                                            vector_half src,
                                                            vector_bool mask)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| ------ | --------- | ---------------------------------------- |
| dst | 输出 | 目的操作数（矢量数据寄存器）。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 掩码寄存器，用于控制各元素是否参与归约。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果：归约结果写入`dst`。
- 通过函数返回值返回结果：返回归约结果，类型为矢量数据寄存器，与`src`的数据类型一致。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 浮点饱和模式通过[asc_set_saturation_flag](../../spr/asc_set_saturation_flag.md)接口配置。对于`half`，饱和模式下NaN写为`+0`，`+inf`和`-inf`分别写为`+65504`和`-65504`；非饱和模式下不做上述转换。`float`的归约值不受该浮点饱和配置影响。
- 如果一个`DataBlock`内所有元素均未被`mask`选中，则该块的第0个元素写入以下值，块内其余位均置0：
  - `half`：饱和模式下为`-65504`，非饱和模式下为`-inf`。
  - `float`：为`-inf`。
  - 整数类型：为对应数据类型的最小值。
- 浮点数比较时遵循`max(-0, +0) = +0`。

## 关键特性

**读取块内索引和`isNaN`标志位**：

块内索引按原始位模式存放，不能将输出元素的数值直接转换为整数。读取时，16位数据类型按`uint16_t`解释原始位，32位数据类型按`uint32_t`解释原始位。读取`isNaN`标志时，以相同方式读取块内第2个元素的原始位，再取最低位。

## 调用示例

将以下代码保存为`example.asc`后，可通过`bisheng`命令编译运行。其中，`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="960" id9 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-9201 && ./main
```
<!-- end id9 -->

```cpp
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <vector>

#include "c_api/asc_simd.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;
constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t ELEMENTS_PER_BLOCK = 32 / sizeof(float);
constexpr uint32_t TOTAL_LENGTH = 137;
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = PADDED_ELEMENT_COUNT * sizeof(float);

__simd_vf__ inline void compute(__ubuf__ float* dst, __ubuf__ float* src)
{
    uint32_t remaining = TOTAL_LENGTH;
    vector_bool store_mask = asc_create_mask_b32(PAT_ALL);
    for (uint32_t i = 0; i < REPEAT_COUNT; ++i) {
        const uint32_t offset = i * ELEMENTS_PER_REGISTER;
        vector_float src_reg;
        vector_float dst_reg;
        vector_bool mask = asc_update_mask_b32(remaining);
        asc_loadalign(src_reg, src + offset);
        asc_datablock_reduce_max_stride(dst_reg, src_reg, mask);
        // 用全量掩码搬出，保留块内的值、索引和NaN标志位。
        asc_storealign(dst + offset, dst_reg, store_mask);
    }
}

__global__ __vector__ void asc_datablock_reduce_max_stride_kernel(__gm__ float* dst, __gm__ float* src)
{
    asc_init();
    __ubuf__ float src_local[PADDED_ELEMENT_COUNT];
    __ubuf__ float dst_local[PADDED_ELEMENT_COUNT];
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
    std::vector<float> src(PADDED_ELEMENT_COUNT, 0.0f);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        src[i] = static_cast<float>(i % 4); // 同一块内可出现相同的最大值。
    }
    src[1] = src[5] = std::numeric_limits<float>::quiet_NaN();

    aclInit(nullptr);
    aclrtSetDevice(0);
    float* src_device = nullptr;
    uint32_t* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src_device, BUFFER_BYTES, src.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_datablock_reduce_max_stride_kernel<<<1, 0>>>(reinterpret_cast<float*>(dst_device), src_device);
    aclrtSynchronizeDevice();
    // 索引和NaN标志位按位读取，不做浮点到整数的数值转换。
    std::vector<uint32_t> output(PADDED_ELEMENT_COUNT);
    aclrtMemcpy(output.data(), BUFFER_BYTES, dst_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    bool passed = true;
    for (uint32_t block = 0; block < PADDED_ELEMENT_COUNT; block += ELEMENTS_PER_BLOCK) {
        float expected = -std::numeric_limits<float>::infinity();
        uint32_t index = 0;
        for (uint32_t j = 0; j < ELEMENTS_PER_BLOCK && block + j < TOTAL_LENGTH; ++j) {
            const float value = src[block + j];
            if (std::isnan(value) || value > expected) {
                expected = value;
                index = j;
            }
            if (std::isnan(value)) {
                break;
            }
        }
        float actual;
        std::memcpy(&actual, &output[block], sizeof(actual));
        const bool is_nan = std::isnan(expected);
        if ((is_nan ? !std::isnan(actual) : actual != expected) ||
            output[block + 1] != index || output[block + 2] != static_cast<uint32_t>(is_nan)) {
            passed = false;
            break;
        }
    }
    std::cout << (passed ? "[Success] asc_datablock_reduce_max_stride passed."
                         : "[Failed] asc_datablock_reduce_max_stride failed.") << std::endl;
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
| [asc_reduce_max_datablock](asc_reduce_max_datablock.md) | 各块的最大值连续存放在`dst`的低位，不输出块内索引或`isNaN`标志位。 |
| [asc_reduce_max_last_elem](asc_reduce_max_last_elem.md) | 可在块内归约之后继续合并各块的结果，得到寄存器范围内的最大值和索引。 |
