---
okftype: reference.api
description: "按掩码对每个 32 字节 DataBlock 内的元素求最小值，结果连续写入目的寄存器低位的前 8 个元素，其余元素置零。"
tag:
  - roles: [compute]
  - operations: [minimum, reduction]
  - traits: [datablock_granularity]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: requires
    condition: "矢量数据寄存器与掩码寄存器的类型定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "Reg 矢量计算 C API 通用约束"
version: ">=9.1.0"
version_changes:
  - since: "9.1.0"
    kind: renamed
    scope: "page"
    scope_basis: kind_default
    note: "9.0.0 头文件声明为 asc_reduce_min_datablock_（尾部下划线为笔误），9.1.0 起统一为 asc_reduce_min_datablock；Release Notes CANN_9_1_0 记录「将 asc_reduce_min_datablock_ 修正为 asc_reduce_min_datablock，去除多余的尾部下划线」，9.0.0 的带下划线写法在当前头文件中已不存在。"
  - since: "9.2.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "9.2.0 为 asc_reduce_min_datablock 的 6 种 dtype 补充 6 个函数返回值形式重载，9.0.0/9.1.0 只有把结果写入 dst 的引用输出形式；当前 include 中该名字共 6 条引用输出 + 6 条返回值声明。"
  - since: "9.2.0"
    kind: header_reorganized
    scope: "page"
    scope_basis: kind_default
    note: "声明位置由 include/c_api/reg_compute/reg_vector.h（9.1.0 及更早）统一到 include/c_api/reg_compute/compute/reg_reduce.h（9.2.0 起），与正文头文件路径一致。"
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增 Ascend 960DT 系列产品支持（架构 9201）。"
---
# asc_reduce_min_datablock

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_reduce/asc_reduce_min_datablock_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/compute/reg_reduce.h"`。

根据`mask`对每个`DataBlock`（32B）内的元素求最小值，得到各`DataBlock`的归约结果。结果依次保存在`dst`的低位。计算公式如下：

$$
dst_k = \min\{src_i \mid kB \le i < (k + 1)B,\ mask_i = 1\}
$$

其中，$k$表示`DataBlock`的索引，$B$为一个`DataBlock`内的元素个数。

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```c
// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_reduce_min_datablock(vector_<dtype> src,
                                                               vector_bool mask)

// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_reduce_min_datablock(vector_<dtype>& dst,
                                                     vector_<dtype> src,
                                                     vector_bool mask)
```

### dtype支持数据类型

`dtype`取值为：`int16_t`、`uint16_t`、`half`、`int32_t`、`uint32_t`、`float`。

### 函数原型典型示例

```c
// 示例：对half矢量数据寄存器按DataBlock执行归约最小值操作
__simd_callee__ inline void asc_reduce_min_datablock(vector_half& dst,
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
- 比较时遵循$min(-0, +0) = -0$。
- 每个`DataBlock`内的最小值连续写入`dst`的前8个元素，这8个元素为有效输出，`dst`中的其他元素置0。
- 未被`mask`选中的元素被视为对应数据类型的最大值，浮点数类型的最大值为`+inf`。如果一个`DataBlock`中的所有元素均未被`mask`选中，则将该最大值写入`dst`的对应位置。
- 仅输出最小值，不输出索引。

<!-- npu="960" id9 -->
- `asc_reduce_min_datablock` 接口在Ascend 960DT系列产品上硬件指令已下线，改用软仿实现；软仿会额外占用 1 个矢量寄存器。若该开销使寄存器用量超出硬件上限，编译器会改用 UB 溢出保证功能，性能下降；溢出量超过 6KB 时编译失败。请预留寄存器余量。
<!-- end id9 -->

## 调用示例

将以下代码保存为`example.asc`后，可通过`bisheng`命令编译运行。其中，`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id10 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id10 -->

```cpp
#include <cstdint>
#include <algorithm>
#include <limits>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"
namespace {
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

constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t DATA_BYTES = 133 * sizeof(uint32_t);
// 统一记录实际处理长度，用于计算迭代次数并限制尾轮的有效范围。
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint32_t);
// 按单轮处理能力向上取整，确保非整寄存器长度的尾块也被处理。
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// 按完整寄存器块扩展UB容量，避免尾轮整寄存器访问越界；有效范围仍由掩码控制。
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint8_t MUTEX_ID = 0;

__simd_vf__ inline void reduce(
    __ubuf__ uint32_t* dst, __ubuf__ uint32_t* src, uint32_t total_length, uint32_t one_repeat_size,
    uint32_t dst_repeat_size, uint16_t full_repeats, uint16_t has_tail, uint32_t tail_mask_count,
    uint32_t tail_src_offset, uint32_t tail_dst_offset)
{
    // 每轮固定写出8个归约值，输出掩码独立于输入尾块掩码。
    uint32_t result_count = dst_repeat_size;
    vector_bool dst_mask = asc_update_mask_b32(result_count);
    const auto full_mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg src_addr = asc_update_addr_reg_b32(one_repeat_size);
        const addr_reg dst_addr = asc_update_addr_reg_b32(dst_repeat_size);
        vector_uint32_t dst_reg, src_reg;
        asc_loadalign(src_reg, src, src_addr);
        asc_reduce_min_datablock(dst_reg, src_reg, full_mask);
        asc_storealign(dst, dst_reg, dst_addr, dst_mask);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        uint32_t tail_result_count = dst_repeat_size;
        vector_bool tail_result_mask = asc_update_mask_b32(tail_result_count);
        const uint32_t tail_src_addr = tail_src_offset;
        const uint32_t tail_dst_addr = tail_dst_offset;
        vector_uint32_t dst_reg, src_reg;
        uint32_t remaining_length = tail_mask_count;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_loadalign(src_reg, src + tail_src_addr);
        asc_reduce_min_datablock(dst_reg, src_reg, mask);
        asc_storealign(dst + tail_dst_addr, dst_reg, tail_result_mask);
    }
}
__global__ __vector__ void asc_reduce_min_datablock_kernel(__gm__ uint32_t* dst, __gm__ uint32_t* src)
{
    asc_init();
    __ubuf__ uint32_t dst_local[PADDED_ELEMENT_COUNT], src_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src_local, src, PADDED_ELEMENT_COUNT * sizeof(uint32_t));
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    constexpr uint32_t one_repeat_size = asc_get_vf_len() / sizeof(uint32_t);
    constexpr uint32_t repeat_count = AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size);
    constexpr uint32_t dst_repeat_size = asc_get_vf_len() / 32; // 每个32字节DataBlock产生一个结果。
    const uint32_t mask_lanes_b32 = asc_get_vf_len() / sizeof(uint32_t);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint16_t has_tail = static_cast<uint16_t>(TOTAL_LENGTH % one_repeat_size != 0);
    const uint32_t tail_mask_count = (TOTAL_LENGTH) - full_repeats_wide * mask_lanes_b32;
    const uint32_t tail_src_offset = full_repeats_wide * (one_repeat_size);
    const uint32_t tail_dst_offset = full_repeats_wide * (dst_repeat_size);
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<reduce>(
        dst_local, src_local, TOTAL_LENGTH, one_repeat_size, dst_repeat_size, full_repeats, has_tail,
        tail_mask_count, tail_src_offset, tail_dst_offset);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, PADDED_ELEMENT_COUNT * sizeof(uint32_t));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace
int main()
{
    std::vector<uint32_t> src(PADDED_ELEMENT_COUNT), output(PADDED_ELEMENT_COUNT, 0),
        golden(PADDED_ELEMENT_COUNT, std::numeric_limits<uint32_t>::max());
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i)
        src[i] = i + 1;
    for (uint32_t offset = 0; offset < TOTAL_LENGTH; offset += ELEMENTS_PER_REGISTER) {
        const uint32_t end =
            (offset + ELEMENTS_PER_REGISTER < TOTAL_LENGTH) ? offset + ELEMENTS_PER_REGISTER : TOTAL_LENGTH;
        for (uint32_t block = 0; block < 8 && offset + block * 8 < end; ++block) {
            const uint32_t block_end = (offset + block * 8 + 8 < end) ? offset + block * 8 + 8 : end;
            uint32_t value = src[offset + block * 8];
            for (uint32_t i = offset + block * 8 + 1; i < block_end; ++i)
                value = value < src[i] ? value : src[i];
            golden[(offset / ELEMENTS_PER_REGISTER) * (ELEMENTS_PER_REGISTER / 8) + block] = value;
        }
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint32_t* src_device = nullptr;
    aclrtMalloc(
        reinterpret_cast<void**>(&src_device), PADDED_ELEMENT_COUNT * sizeof(uint32_t), ACL_MEM_MALLOC_HUGE_FIRST);
    uint32_t* dst_device = nullptr;
    aclrtMalloc(
        reinterpret_cast<void**>(&dst_device), PADDED_ELEMENT_COUNT * sizeof(uint32_t), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(
        src_device, src.size() * sizeof(uint32_t), src.data(), src.size() * sizeof(uint32_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_reduce_min_datablock_kernel<<<1, 0>>>(dst_device, src_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(
        output.data(), output.size() * sizeof(uint32_t), dst_device, output.size() * sizeof(uint32_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    const bool passed =
        std::equal(output.begin(), output.begin() + (REPEAT_COUNT * ELEMENTS_PER_REGISTER / 8), golden.begin());
    std::cout << (passed ? "[Success] asc_reduce_min_datablock passed." : "[Failed] asc_reduce_min_datablock failed.")
              << std::endl;
    aclrtFree(dst_device);
    aclrtFree(src_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
