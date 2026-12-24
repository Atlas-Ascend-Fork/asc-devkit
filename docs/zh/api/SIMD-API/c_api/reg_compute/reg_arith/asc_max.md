---
okftype: reference.api
description: "按掩码对两个矢量数据寄存器逐元素求最大值，结果写入目的数据寄存器或由函数返回值返回，支持 8 至 32 位整型、half、bfloat16_t 与 float。"
tag:
  - roles: [compute]
  - operations: [maximum]
  - traits: [elementwise]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: requires
    condition: "矢量数据寄存器与掩码寄存器的类型定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "Reg 矢量计算 C API 通用约束"
version: ">=9.0.0"
version_changes:
  - since: "9.2.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "9.2.0 为 asc_max 补充函数返回值形式重载：9.0.0/9.1.0 只有 9 个引用输出（void）形式，9.2.0 起 include 增加 9 个返回 vector_<dtype> 的重载（int8_t/uint8_t/int16_t/uint16_t/int32_t/uint32_t/half/bfloat16_t/float）；Release Notes CANN_9_2_0「为 Reg 算术接口补充函数返回值形式的重载」明确列出 asc_max。"
  - since: "9.2.0"
    kind: header_reorganized
    scope: "page"
    scope_basis: kind_default
    note: "该族声明在 9.1.0 及更早位于 include/c_api/reg_compute/reg_vector.h，9.2.0 起统一到 include/c_api/reg_compute/compute/reg_arith.h（Release Notes CANN_9_2_0 同步说明统一公共头文件），正文头文件路径已按新位置书写。"
---
# asc_max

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_arith/asc_max_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/compute/reg_arith.h"`。

该接口根据mask，对源操作数src0、src1进行按元素求最大值操作，将结果写入目的操作数dst。

计算公式如下：

$$
dst_i = max(src0_i, src1_i)
$$

<!-- npu="960" id9 -->
Ascend 960DT系列产品支持采用合并模式（MODE_MERGING）保留`dst`中未参与计算的元素。
<!-- end id9 -->

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

<!-- npu="960" id10 -->
Ascend 960DT系列产品的函数原型如下：

```c
// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_max(vector_<dtype>& dst,
                                    vector_<dtype> src0,
                                    vector_<dtype> src1,
                                    vector_bool mask)

// 采用合并模式并通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_max_merge(vector_<dtype>& dst,
                                          vector_<dtype> src0,
                                          vector_<dtype> src1,
                                          vector_bool mask)

// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_max(vector_<dtype> src0,
                                              vector_<dtype> src1,
                                              vector_bool mask)
```
<!-- end id10 -->

<!-- npu="950" id11 -->
Ascend 950PR&950DT系列产品的函数原型如下：

```c
// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_max(vector_<dtype>& dst,
                                    vector_<dtype> src0,
                                    vector_<dtype> src1,
                                    vector_bool mask)

// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_max(vector_<dtype> src0,
                                              vector_<dtype> src1,
                                              vector_bool mask)
```
<!-- end id11 -->

### dtype支持数据类型

`dtype`取值为：`int8_t`、`uint8_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`。

### 函数原型典型示例

<!-- npu="960" id12 -->
Ascend 960DT系列产品的函数原型典型示例如下：

```c
// 通过引用参数输出结果示例：float类型
__simd_callee__ inline void asc_max(vector_float& dst,
                                    vector_float src0,
                                    vector_float src1,
                                    vector_bool mask)

// 采用合并模式并通过引用参数输出结果示例：float类型
__simd_callee__ inline void asc_max_merge(vector_float& dst,
                                          vector_float src0,
                                          vector_float src1,
                                          vector_bool mask)

// 通过函数返回值返回结果示例：float类型
__simd_callee__ inline vector_float asc_max(vector_float src0,
                                            vector_float src1,
                                            vector_bool mask)
```
<!-- end id12 -->

<!-- npu="950" id13 -->
Ascend 950PR&950DT系列产品的函数原型典型示例如下：

```c
// 通过引用参数输出结果示例：float类型
__simd_callee__ inline void asc_max(vector_float& dst,
                                    vector_float src0,
                                    vector_float src1,
                                    vector_bool mask)

// 通过函数返回值返回结果示例：float类型
__simd_callee__ inline vector_float asc_max(vector_float src0,
                                            vector_float src1,
                                            vector_bool mask)
```
<!-- end id13 -->

## 参数说明

<!-- npu="960" id14 -->
**表** 参数说明（Ascend 960DT系列产品）

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst | 输入/输出 | 目的操作数（矢量数据寄存器），仅适用于通过引用参数输出结果的函数原型。非合并模式下为输出；合并模式（MODE_MERGING）时为输入和输出，须在调用前初始化。 |
| src0 | 输入 | 源操作数（矢量数据寄存器）。 |
| src1 | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 源操作数掩码（掩码寄存器），用于指示在计算过程中哪些元素参与计算。对应位置为1时参与计算，为0时不参与计算。调用`asc_max`时mask未筛选的元素在输出中清零，调用`asc_max_merge`时mask未筛选的元素在输出中保留`dst`原有值。 |
<!-- end id14 -->

<!-- npu="950" id15 -->
**表** 参数说明（Ascend 950PR&950DT系列产品）

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst | 输出 | 目的操作数（矢量数据寄存器），仅适用于通过引用参数输出结果的函数原型。 |
| src0 | 输入 | 源操作数（矢量数据寄存器）。 |
| src1 | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 源操作数掩码（掩码寄存器），用于指示在计算过程中哪些元素参与计算。对应位置为1时参与计算，为0时不参与计算。mask未筛选的元素在输出中清零。 |
<!-- end id15 -->

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果的函数原型无返回值。
- 通过函数返回值返回结果的函数原型返回逐元素最大值计算结果，返回值类型与源操作数类型一致。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- max(-0, +0) = +0。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id16 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id16 -->

```c
#include <algorithm>
#include <cmath>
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
    for (size_t i = 0; i < count; ++i)
        std::cout << ' ' << +values[i];
    if (values.size() > count)
        std::cout << " ...";
    std::cout << std::endl;
}

template <typename T>
bool compare_data(const std::vector<T>& actual, const std::vector<T>& expected, double tolerance = 0.0)
{
    if (actual.size() != expected.size())
        return false;
    for (size_t i = 0; i < actual.size(); ++i) {
        if (actual[i] == expected[i])
            continue;
        const double diff = static_cast<double>(actual[i]) - static_cast<double>(expected[i]);
        if (!(diff <= tolerance && diff >= -tolerance))
            return false;
    }
    return true;
}

// 本示例按256字节的寄存器宽度预留UB空间，每个寄存器可容纳256 / sizeof(int32_t) = 64个元素。
constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
// 选取137个有效元素，覆盖两个完整寄存器和一个仅含9个有效元素的尾块。
constexpr uint32_t DATA_BYTES = 137 * sizeof(int32_t);
// 将字节数换算为元素数，供循环次数和有效元素掩码计算使用。
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(int32_t);
// 向上取整得到3个寄存器块；直接整除只得到2，会漏掉尾块。
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// UB容量扩展为3 * 64 = 192个元素，保证尾轮整寄存器加载时不越过已分配空间。
// 额外空间仅用于安全加载，计算和写回的有效范围仍由掩码及TOTAL_LENGTH控制。
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;

__simd_vf__ inline void max_vf(
    __ubuf__ int32_t* dst, __ubuf__ int32_t* src0, __ubuf__ int32_t* src1, uint32_t one_repeat_size,
    uint16_t full_repeats, uint16_t has_tail, uint32_t tail_mask_count, uint32_t tail_offset)
{
    vector_int32_t dst_reg;
    vector_int32_t src0_reg;
    vector_int32_t src1_reg;
    const auto full_mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg address = asc_update_addr_reg_b32(one_repeat_size);
        asc_loadalign(src0_reg, src0, address);
        asc_loadalign(src1_reg, src1, address);
        asc_max(dst_reg, src0_reg, src1_reg, full_mask);
        asc_storealign(dst, dst_reg, address, full_mask);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        const uint32_t offset = tail_offset;
        uint32_t remaining_length = tail_mask_count;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_loadalign(src0_reg, src0 + offset);
        asc_loadalign(src1_reg, src1 + offset);
        asc_max(dst_reg, src0_reg, src1_reg, mask);
        asc_storealign(dst + offset, dst_reg, mask);
    }
}

__global__ __vector__ void asc_max_kernel(__gm__ int32_t* dst, __gm__ int32_t* src0, __gm__ int32_t* src1)
{
    asc_init();
    __ubuf__ int32_t dst_local[PADDED_ELEMENT_COUNT];
    __ubuf__ int32_t src0_local[PADDED_ELEMENT_COUNT];
    __ubuf__ int32_t src1_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src0_local, src0, TOTAL_LENGTH * sizeof(int32_t));
    asc_copy_gm2ub_align(src1_local, src1, TOTAL_LENGTH * sizeof(int32_t));
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(int32_t));
    const uint32_t mask_lanes_b32 = asc_get_vf_len() / sizeof(uint32_t);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint16_t has_tail = static_cast<uint16_t>(TOTAL_LENGTH % one_repeat_size != 0);
    const uint32_t tail_mask_count = (TOTAL_LENGTH) - full_repeats_wide * mask_lanes_b32;
    const uint32_t tail_offset = full_repeats_wide * one_repeat_size;
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<max_vf>(
        dst_local, src0_local, src1_local, one_repeat_size, full_repeats, has_tail, tail_mask_count,
        tail_offset);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    // 只搬出137个有效元素，不把UB中为整寄存器加载预留的填充空间写入GM。
    asc_copy_ub2gm_align(dst, dst_local, TOTAL_LENGTH * sizeof(int32_t));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}

} // namespace

int main()
{
    std::vector<int32_t> src0(TOTAL_LENGTH);
    std::vector<int32_t> src1(TOTAL_LENGTH);
    std::vector<int32_t> output(TOTAL_LENGTH, 0);
    std::vector<int32_t> golden(TOTAL_LENGTH);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        src0[i] = static_cast<int32_t>(i) - 64;
        src1[i] = 32 - static_cast<int32_t>(i);
        golden[i] = src0[i] > src1[i] ? src0[i] : src1[i];
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    int32_t* src0_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src0_device), (TOTAL_LENGTH) * sizeof(int32_t), ACL_MEM_MALLOC_HUGE_FIRST);
    int32_t* src1_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src1_device), (TOTAL_LENGTH) * sizeof(int32_t), ACL_MEM_MALLOC_HUGE_FIRST);
    int32_t* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), (TOTAL_LENGTH) * sizeof(int32_t), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(
        src0_device, src0.size() * sizeof(int32_t), src0.data(), src0.size() * sizeof(int32_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(
        src1_device, src1.size() * sizeof(int32_t), src1.data(), src1.size() * sizeof(int32_t),
        ACL_MEMCPY_HOST_TO_DEVICE);

    asc_max_kernel<<<1, 0>>>(dst_device, src0_device, src1_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(
        output.data(), output.size() * sizeof(int32_t), dst_device, output.size() * sizeof(int32_t),
        ACL_MEMCPY_DEVICE_TO_HOST);

    print_data("Input src0", src0);
    print_data("Input src1", src1);
    print_data("Output", output);
    print_data("Golden", golden);
    const bool passed = compare_data(output, golden);
    std::cout << (passed ? "[Success] asc_max passed." : "[Failed] asc_max failed.") << std::endl;
    aclrtFree(dst_device);
    aclrtFree(src0_device);
    aclrtFree(src1_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
