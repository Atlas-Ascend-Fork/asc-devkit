---
okftype: reference.api
description: "把源寄存器元素截取低位后压缩写入目的寄存器的高半部分，掩码源则每 2bit 取低位 bit 压缩，支持引用输出与返回值两种形式。"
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
version: ">=9.2.0"
version_changes:
  - since: "9.2.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "增加函数返回值形式，将选出的内容写入结果的高半部分。"
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增 Ascend 960DT 系列产品支持（架构 9201）。"
---
# asc_pack_to_high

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_permute_sel/asc_pack_to_high_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/compute/reg_permute_sel.h"`。

<!-- npu="960" id9 -->
Ascend 960DT系列产品

将源操作数中的元素选取低8位（b16）、低16位（b32）或低32位（b64）写入目的操作数的高半部分。
当源操作数为vector_bool时，其按bit位进行压缩，每2bit将其中的低位bit存储至目的操作数的高半部分。
<!-- end id9 -->

<!-- npu="950" id10 -->
Ascend 950PR&950DT系列产品

将源操作数中的元素选取低8位（b16）、低16位（b32）写入目的操作数的高半部分。
当源操作数为vector_bool时，其按bit位进行压缩，每2bit将其中的低位bit存储至目的操作数的高半部分。
<!-- end id10 -->

> [!NOTE]说明
> - 源操作数为矢量数据寄存器时，目的操作数的低半部分行为未定义。
> - 源操作数为掩码寄存器时，目的操作数的低半部分置为0。

**图1**  asc_pack_to_high功能示意图（源操作数为矢量数据寄存器）

![asc_pack_to_high功能示意图](../../../../figures/svg/asc_pack_to_high.drawio.svg)

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```c
// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_pack_to_high(vector_<dtype_dst>& dst,
                                             vector_<dtype_src> src)

// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype_dst> asc_pack_to_high(vector_<dtype_src> src)
```

### dtype支持数据类型

<!-- npu="960" id11 -->
Ascend 960DT系列产品支持的数据类型对如下：

| dtype_src | dtype_dst |
|---|---|
| bool | bool |
| int16_t | uint8_t |
| uint16_t | uint8_t |
| int32_t | uint16_t |
| uint32_t | uint16_t |
| int64_t | uint32_t |
| uint64_t | uint32_t |
<!-- end id11 -->

<!-- npu="950" id12 -->
Ascend 950PR&950DT系列产品支持的数据类型对如下：

| dtype_src | dtype_dst |
|---|---|
| bool | bool |
| int16_t | uint8_t |
| uint16_t | uint8_t |
| int32_t | uint16_t |
| uint32_t | uint16_t |
<!-- end id12 -->

### 函数原型典型示例

<!-- npu="960" id13 -->
Ascend 960DT系列产品的函数原型典型示例如下：

```c
// 示例：将uint64_t矢量数据寄存器压缩为uint32_t。
__simd_callee__ inline void asc_pack_to_high(vector_uint32_t& dst, vector_uint64_t src)

// 示例：将vector_uint64_t的低32位写入vector_uint32_t的高半部分，通过函数返回值返回结果。
__simd_callee__ inline vector_uint32_t asc_pack_to_high(vector_uint64_t src)
```
<!-- end id13 -->

<!-- npu="950" id14 -->
Ascend 950PR&950DT系列产品的函数原型典型示例如下：

```c
// 示例：将uint16_t矢量数据寄存器压缩为uint8_t。
__simd_callee__ inline void asc_pack_to_high(vector_uint8_t& dst,
                                             vector_uint16_t src)

// 示例：将uint16_t矢量数据寄存器压缩为uint8_t，通过函数返回值返回结果。
__simd_callee__ inline vector_uint8_t asc_pack_to_high(vector_uint16_t src)
```
<!-- end id14 -->

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --------- | ----- | ---------------- |
| dst | 输出 | 目的操作数（矢量数据寄存器/掩码寄存器）。 |
| src | 输入 | 源操作数（矢量数据寄存器/掩码寄存器）。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果的函数原型无返回值，压缩结果写入`dst`。
- 通过函数返回值返回结果的函数原型返回压缩结果，类型为矢量数据寄存器或掩码寄存器，与`dst`的数据类型一致。

## 流水类型

PIPE_V

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 源操作数和目的操作数为矢量数据寄存器或掩码寄存器。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="960" id15 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-9201 && ./main
```
<!-- end id15 -->

<!-- npu="950" id16 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id16 -->

```cpp
#include <cstdint>
#include <iostream>
#include <vector>

#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;

template <typename T>
void PrintData(const char* label, const std::vector<T>& values)
{
    std::cout << label << ":";
    const size_t count = values.size() < 8 ? values.size() : 8;
    for (size_t i = 0; i < count; ++i)
        std::cout << ' ' << +values[i];
    if (values.size() > count)
        std::cout << " ...";
    std::cout << std::endl;
}

template <typename T>
bool CompareRangeData(
    const std::vector<T>& actual, const std::vector<T>& expected, size_t begin, size_t count, double tolerance = 0.0)
{
    if (begin + count > actual.size() || begin + count > expected.size())
        return false;
    for (size_t i = begin; i < begin + count; ++i) {
        if (actual[i] == expected[i])
            continue;
        const double diff = static_cast<double>(actual[i]) - static_cast<double>(expected[i]);
        if (!(diff <= tolerance && diff >= -tolerance))
            return false;
    }
    return true;
}

constexpr uint32_t ELEMENTS_PER_REGISTER = 128;
constexpr uint32_t SRC_COUNT = 133;
// 按单轮处理能力向上取整，确保非整寄存器长度的尾块也被处理。
constexpr uint32_t REPEAT_COUNT = (SRC_COUNT + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_SRC_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t DST_ELEMENTS_PER_REGISTER = 256;
constexpr uint32_t DST_COUNT = REPEAT_COUNT * DST_ELEMENTS_PER_REGISTER;

constexpr uint32_t DATA_BYTES = SRC_COUNT * sizeof(uint16_t);
// 统一记录实际处理长度，用于计算迭代次数并限制尾轮的有效范围。
constexpr uint32_t TOTAL_LENGTH = SRC_COUNT;
__simd_vf__ inline void pack(
    __ubuf__ uint8_t* high, __ubuf__ uint16_t* src, uint32_t total_length, uint32_t one_repeat_size,
    uint32_t dst_repeat_size, uint16_t full_repeats, uint16_t has_tail, uint32_t tail_src_mask_count,
    uint32_t tail_src_offset, uint32_t tail_dst_offset, uint32_t tail_output_count)
{
    vector_bool dst_mask = asc_create_mask_b8(PAT_ALL);
    const auto src_full_mask = asc_create_mask_b16(PAT_ALL);
    const auto full_src_mask = asc_create_mask_b16(PAT_ALL);
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg src_addr = asc_update_addr_reg_b16(one_repeat_size);
        const addr_reg dst_addr = asc_update_addr_reg_b8(dst_repeat_size);
        vector_uint8_t high_reg;
        vector_uint16_t src_reg;
        vector_uint16_t valid_src;
        asc_loadalign(src_reg, src, src_addr);
        // asc_copy会保留未选位置，因此每轮都须重新清零valid_src。
        asc_duplicate_scalar(valid_src, static_cast<uint16_t>(0), src_full_mask);
        asc_copy(valid_src, src_reg, full_src_mask);

        asc_pack_to_high(high_reg, valid_src);

        // pack只定义结果的高半区，另一半不用于结果校验。
        asc_storealign(high, high_reg, dst_addr, dst_mask);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        // 尾轮写回一个完整结果向量。
        uint32_t output_remaining = tail_output_count;
        const auto tail_output_mask = asc_update_mask_b8(output_remaining);
        const uint32_t tail_src_addr = tail_src_offset;
        const uint32_t tail_dst_addr = tail_dst_offset;
        uint32_t remaining_length = tail_src_mask_count;
        vector_bool src_mask = asc_update_mask_b16(remaining_length);
        vector_uint8_t high_reg;
        vector_uint16_t src_reg;
        vector_uint16_t valid_src;
        asc_loadalign(src_reg, src + tail_src_addr);
        // asc_copy会保留未选位置，因此每轮都须重新清零valid_src。
        asc_duplicate_scalar(valid_src, static_cast<uint16_t>(0), src_full_mask);
        asc_copy(valid_src, src_reg, src_mask);

        asc_pack_to_high(high_reg, valid_src);

        // pack只定义结果的高半区，另一半不用于结果校验。
        asc_storealign(high + tail_dst_addr, high_reg, tail_output_mask);
    }
}

__global__ __vector__ void AscPackToHighKernel(__gm__ uint8_t* high, __gm__ uint16_t* src)
{
    asc_init();
    __ubuf__ uint8_t high_local[DST_COUNT];
    __ubuf__ uint16_t src_local[PADDED_SRC_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src_local, src, PADDED_SRC_COUNT * sizeof(uint16_t));
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    constexpr uint32_t dst_repeat_size = asc_get_vf_len() / sizeof(uint8_t);
    constexpr uint32_t one_repeat_size = asc_get_vf_len() / sizeof(uint16_t);
    constexpr uint32_t repeat_count = AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size);
    const uint32_t mask_lanes_b16 = asc_get_vf_len() / sizeof(uint16_t);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint16_t has_tail = static_cast<uint16_t>(TOTAL_LENGTH % one_repeat_size != 0);
    const uint32_t tail_src_mask_count = (TOTAL_LENGTH) - full_repeats_wide * mask_lanes_b16;
    const uint32_t tail_src_offset = full_repeats_wide * (one_repeat_size);
    const uint32_t tail_dst_offset = full_repeats_wide * (dst_repeat_size);
    const uint32_t tail_output_count = dst_repeat_size;
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<pack>(
        high_local, src_local, TOTAL_LENGTH, one_repeat_size, dst_repeat_size, full_repeats, has_tail,
        tail_src_mask_count, tail_src_offset, tail_dst_offset, tail_output_count);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(high, high_local, DST_COUNT);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    // 使用非零填充值，校验尾轮无效元素是否被清零。
    std::vector<uint16_t> src(PADDED_SRC_COUNT, 0x00A5u);
    std::vector<uint8_t> high(DST_COUNT, 0);
    std::vector<uint8_t> golden_high(DST_COUNT, 0);
    for (uint32_t i = 0; i < SRC_COUNT; ++i) {
        src[i] = static_cast<uint16_t>(0x1200U + i);
        const uint32_t dst_offset =
            (i / ELEMENTS_PER_REGISTER) * DST_ELEMENTS_PER_REGISTER + ELEMENTS_PER_REGISTER + i % ELEMENTS_PER_REGISTER;
        golden_high[dst_offset] = static_cast<uint8_t>(src[i]);
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint16_t* src_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src_device), PADDED_SRC_COUNT * sizeof(uint16_t), ACL_MEM_MALLOC_HUGE_FIRST);
    uint8_t* high_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&high_device), (DST_COUNT) * sizeof(uint8_t), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(
        src_device, src.size() * sizeof(uint16_t), src.data(), src.size() * sizeof(uint16_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    AscPackToHighKernel<<<1, 0>>>(high_device, src_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(
        high.data(), high.size() * sizeof(uint8_t), high_device, high.size() * sizeof(uint8_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    PrintData("Input", src);
    PrintData("High output (first defined half)",
        std::vector<uint8_t>(high.begin() + ELEMENTS_PER_REGISTER, high.begin() + DST_ELEMENTS_PER_REGISTER));
    PrintData("High Golden (first defined half)",
        std::vector<uint8_t>(golden_high.begin() + ELEMENTS_PER_REGISTER, golden_high.begin() + DST_ELEMENTS_PER_REGISTER));
    bool passed = true;
    for (uint32_t repeat = 0; repeat < REPEAT_COUNT; ++repeat) {
        const uint32_t begin = repeat * DST_ELEMENTS_PER_REGISTER + ELEMENTS_PER_REGISTER;
        passed = passed && CompareRangeData(high, golden_high, begin, ELEMENTS_PER_REGISTER);
    }
    std::cout << (passed ? "[Success] asc_pack_to_high passed." : "[Failed] asc_pack_to_high failed.") << std::endl;
    aclrtFree(high_device);
    aclrtFree(src_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
