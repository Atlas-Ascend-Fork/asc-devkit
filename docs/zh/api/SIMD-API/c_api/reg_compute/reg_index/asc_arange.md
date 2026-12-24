---
okftype: reference.api
description: "以标量 value 为起点在矢量数据寄存器中生成递增或递减的索引序列，支持 int8_t、int16_t、half、int32_t、float，整型结果超出可表示范围时按回绕处理。"
tag:
  - roles: [compute]
  - operations: [fill]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: related
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "需遵守 Reg 矢量计算 C API 通用约束"
version: ">=9.0.0"
version_changes:
  - since: "9.1.0"
    kind: parameter_changed
    scope: "param:value"
    scope_basis: resolved
    note: "公开头声明中的标量参数名由 index 统一为 value（9.0.0 的 include/c_api/reg_compute/reg_vector.h 使用 index，9.1.0 起使用 value），签名的类型与语义不变；CANN_9_1_0 Bug修复节记录该改名。"
  - since: "9.1.0"
    kind: parameter_changed
    scope: "param:value"
    scope_basis: resolved
    note: "asc_arange和asc_arange_descend将参数名从index统一为value。"
  - since: "9.2.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "为 asc_arange 与 asc_arange_descend 补充函数返回值形式的重载（返回 vector_<dtype>），引用输出形式保留；history_probe 显示 vector_int32_t asc_arange(int32_t value) 等返回值形式最早出现于 9.2.0 的 impl/c_api/reg_base_impl/reg_index_intf_impl.h:107，CANN_9_2_0 增强节列出该批返回值形式重载。"
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增 Ascend 960DT 系列产品支持（架构 9201）。"
---
# asc_arange

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：支持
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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_index/asc_arange_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/compute/reg_index.h"`。

以传入的`value`为起始值，生成递增/递减的索引，并将生成的索引保存在`dst`中，[Vector Length (VL)](../../defs/type/data_type_definition.md)表示矢量数据寄存器的位宽，`VL_T`表示该寄存器可存储的元素数量。算法逻辑表示如下：

```cpp
// 递增
{
    value, value + 1, value + 2, ... value + VL_T - 2, value + VL_T - 1
}
// 递减
{
    value + VL_T - 1, value + VL_T - 2, value + VL_T - 3, ... value + 1, value
}
```

以int16_t数据类型，起始值`value=10`为例：
递增索引为{10, 11, 12, 13, ... 135, 136, 137}，递减索引为{137, 136, 135, 134, ... 12, 11, 10}。

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

### 递增模式

```c
// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_arange(vector_<dtype>& dst,
                                       <dtype> value)

// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_arange(<dtype> value)
```

#### dtype支持数据类型

`dtype`取值为：`int8_t`、`int16_t`、`half`、`int32_t`、`float`。

#### 函数原型典型示例

```c
// 示例：以half标量为基值生成递增序列
// 通过引用参数输出结果
__simd_callee__ inline void asc_arange(vector_half& dst,
                                       half value)

// 通过函数返回值返回结果
__simd_callee__ inline vector_half asc_arange(half value)
```

### 递减模式

```c
// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_arange_descend(vector_<dtype>& dst,
                                               <dtype> value)

// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_arange_descend(<dtype> value)
```

#### dtype支持数据类型

`dtype`取值为：`int8_t`、`int16_t`、`half`、`int32_t`、`float`。

#### 函数原型典型示例

```c
// 示例：以half标量为基值生成递减序列
// 通过引用参数输出结果
__simd_callee__ inline void asc_arange_descend(vector_half& dst,
                                               half value)

// 通过函数返回值返回结果
__simd_callee__ inline vector_half asc_arange_descend(half value)
```

## 参数说明

### 递增模式

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --------- | ----- | ----------------- |
| dst | 输出 | 目的操作数（矢量数据寄存器）。 |
| value | 输入 | 源操作数（标量），dtype须与dst一致。作为递增序列的起点，序列第0个元素等于value，后续元素按1递增。取值范围为该dtype的可表示范围。 |

### 递减模式

**表2** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --------- | ----- | ----------------- |
| dst | 输出 | 目的操作数（矢量数据寄存器）。 |
| value | 输入 | 源操作数（标量），dtype须与dst一致。作为递减序列的起点，序列第0个元素等于`value + VL_T - 1`，后续元素按1递减。取值范围为该dtype的可表示范围。 |

矢量数据寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果的函数原型无返回值。
- 通过函数返回值输出结果的函数原型返回计算结果，返回值类型与对应引用输出函数原型中`dst`参数的类型一致（去除引用）。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 整型dtype（int8_t、int16_t、int32_t）结果在超出该dtype可表示范围时回绕（wrap-around），不触发异常。例如int8_t取value=127时，序列前128个元素依次为127、−128、−127、…、-2；value=−128时，序列前128个元素依次为−128、−127、…、−1。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id9 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id9 -->

```c
#include <cstdint>
#include <iostream>
#include <vector>

#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;

template <typename T>
void print_data(const char* label, const std::vector<T>& values)
{
    std::cout << label << ":";
    const size_t count = values.size() < 8 ? values.size() : 8;
    for (size_t i = 0; i < count; ++i) std::cout << ' ' << +values[i];
    if (values.size() > count) std::cout << " ...";
    std::cout << std::endl;
}

constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t DATA_BYTES = 137 * sizeof(int32_t);
// 统一记录实际处理长度，用于计算迭代次数并限制尾轮的有效范围。
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(int32_t);
// 按单轮处理能力向上取整，确保非整寄存器长度的尾块也被处理。
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// 按完整寄存器块扩展UB容量，避免尾轮整寄存器访问越界；有效范围仍由掩码控制。
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr int32_t START_VALUE = 10;

__simd_vf__ inline void arange_vf(
    __ubuf__ int32_t* ascending, __ubuf__ int32_t* descending, uint32_t one_repeat_size,
    uint16_t full_repeats, uint16_t has_tail, uint32_t tail_mask_count, uint32_t tail_offset)
{
    const auto full_mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg address = asc_update_addr_reg_b32(one_repeat_size);
        const uint32_t offset = i * one_repeat_size;
        vector_int32_t ascending_reg;
        vector_int32_t descending_reg;
        asc_arange(ascending_reg, START_VALUE + static_cast<int32_t>(offset));
        asc_arange_descend(descending_reg, START_VALUE + static_cast<int32_t>(offset));
        asc_storealign(ascending, ascending_reg, address, full_mask);
        asc_storealign(descending, descending_reg, address, full_mask);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        const uint32_t offset = tail_offset;
        vector_int32_t ascending_reg;
        vector_int32_t descending_reg;
        uint32_t remaining_length = tail_mask_count;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_arange(ascending_reg, START_VALUE + static_cast<int32_t>(offset));
        asc_arange_descend(descending_reg, START_VALUE + static_cast<int32_t>(offset));
        asc_storealign(ascending + offset, ascending_reg, mask);
        asc_storealign(descending + offset, descending_reg, mask);
    }
}

__global__ __vector__ void asc_arange_kernel(__gm__ int32_t* ascending, __gm__ int32_t* descending)
{
    asc_init();
    __ubuf__ int32_t ascending_local[PADDED_ELEMENT_COUNT];
    __ubuf__ int32_t descending_local[PADDED_ELEMENT_COUNT];
    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(int32_t));
    const uint32_t mask_lanes_b32 = asc_get_vf_len() / sizeof(uint32_t);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint16_t has_tail = static_cast<uint16_t>(TOTAL_LENGTH % one_repeat_size != 0);
    const uint32_t tail_mask_count = (TOTAL_LENGTH) - full_repeats_wide * mask_lanes_b32;
    const uint32_t tail_offset = full_repeats_wide * one_repeat_size;
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<arange_vf>(
        ascending_local, descending_local, one_repeat_size, full_repeats, has_tail, tail_mask_count,
        tail_offset);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(ascending, ascending_local, TOTAL_LENGTH * sizeof(int32_t));
    asc_copy_ub2gm_align(descending, descending_local, TOTAL_LENGTH * sizeof(int32_t));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<int32_t> input = {START_VALUE};
    std::vector<int32_t> ascending(TOTAL_LENGTH, 0), descending(TOTAL_LENGTH, 0);
    aclInit(nullptr);
    aclrtSetDevice(0);
    int32_t* ascending_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&ascending_device), (TOTAL_LENGTH) * sizeof(int32_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    int32_t* descending_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&descending_device), (TOTAL_LENGTH) * sizeof(int32_t),
        ACL_MEM_MALLOC_HUGE_FIRST);
    asc_arange_kernel<<<1, 0>>>(ascending_device, descending_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(ascending.data(), ascending.size() * sizeof(int32_t), ascending_device, ascending.size() * sizeof(int32_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    aclrtMemcpy(descending.data(), descending.size() * sizeof(int32_t), descending_device, descending.size() * sizeof(int32_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input start", input);
    print_data("Ascending output", ascending);
    print_data("Descending output", descending);
    aclrtFree(ascending_device);
    aclrtFree(descending_device);
    aclrtResetDevice(0);
    aclFinalize();
    bool passed = true;
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        const int32_t expected_ascending = START_VALUE + static_cast<int32_t>(i);
        // 递减顺序按每个寄存器独立生成，不是对整段137个元素反转。
        const uint32_t block_start = (i / ELEMENTS_PER_REGISTER) * ELEMENTS_PER_REGISTER;
        const int32_t expected_descending = START_VALUE + static_cast<int32_t>(
            block_start + ELEMENTS_PER_REGISTER - 1 - i % ELEMENTS_PER_REGISTER);
        if (ascending[i] != expected_ascending || descending[i] != expected_descending) {
            std::cerr << "Mismatch at index " << i << std::endl;
            passed = false;
            break;
        }
    }
    std::cout << (passed ? "[Success] arange passed." : "[Failed] arange failed.") << std::endl;
    return passed ? 0 : 1;
}
```
