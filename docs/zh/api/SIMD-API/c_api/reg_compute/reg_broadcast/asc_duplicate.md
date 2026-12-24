---
okftype: reference.api
description: "把源矢量数据寄存器的最低元素广播到目的寄存器中被掩码筛选的位置，未筛选位置置零，支持含 fp8_e8m0_t 在内的整型、半精度与浮点类型。"
tag:
  - roles: [compute]
  - operations: [broadcast]
  - traits: [elementwise]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: requires
    condition: "矢量数据寄存器与掩码寄存器的类型定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "Reg 矢量计算 C API 通用约束"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_sync/asc_mem_bar.md
    kind: requires
    condition: "与前后 Reg 数据搬运接口访问同一 UB 地址且存在写后读/写后写依赖时需同步"
version: ">=9.0.0"
version_changes:
  - since: "9.2.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "9.2.0 新增 fp8_e8m0_t 引用输出重载（9.0.0/9.1.0 的 11 种 dtype 不含 fp8_e8m0_t，9.2.0 增至 12 种），Release Notes CANN_9_2_0 记录 asc_duplicate、asc_duplicate_scalar 新增 fp8_e8m0_t 引用输出重载。"
  - since: "9.2.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "9.2.0 为 12 种 dtype 补充函数返回值形式重载（vector_<dtype> asc_duplicate(vector_<dtype> src, vector_bool mask)），9.0.0/9.1.0 只有引用输出形式；当前 include 共 24 条声明。"
  - since: "9.2.0"
    kind: header_reorganized
    scope: "page"
    scope_basis: kind_default
    note: "声明位置由 include/c_api/reg_compute/reg_vector.h（9.1.0 及更早）统一到 include/c_api/reg_compute/compute/reg_broadcast.h（9.2.0 起），与正文头文件路径一致。"
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增 Ascend 960DT 系列产品支持（架构 9201）。"
---
# asc_duplicate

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_broadcast/asc_duplicate_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/compute/reg_broadcast.h"`。

将源操作数src的最低位元素（即下标为0的元素）广播到目的操作数dst中被mask筛选的位置。mask仅用于筛选dst中的元素位置，不影响从src中读取的元素；dst中未被mask筛选的位置置零。

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```c
// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_duplicate(vector_<dtype> src,
                                                    vector_bool mask)

// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_duplicate(vector_<dtype>& dst,
                                          vector_<dtype> src,
                                          vector_bool mask)
```

### dtype支持数据类型

`dtype`取值为：`int8_t`、`uint8_t`、`fp8_e8m0_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`。

### 函数原型典型示例

```c
// 通过函数返回值返回结果
__simd_callee__ inline vector_int8_t asc_duplicate(vector_int8_t src,
                                                   vector_bool mask)
// 通过引用参数输出结果
__simd_callee__ inline void asc_duplicate(vector_int8_t& dst,
                                          vector_int8_t src,
                                          vector_bool mask)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| dst | 输出 | 目的操作数（矢量数据寄存器），保存广播结果。数据类型需要与src保持一致。仅无返回值类型接口包含该参数。 |
| src | 输入 | 源操作数（矢量数据寄存器），其最低位元素作为待广播的数据。数据类型需要与dst保持一致。 |
| mask | 输入 | 目的操作数中接收广播值的位置（掩码寄存器）。mask筛选的位置填充为src的最低位元素，未筛选的位置置零；mask不筛选src。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

对于返回值类型接口，返回保存广播结果的矢量数据寄存器，数据类型与src保持一致。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 同一寄存器的数据依赖由硬件保序，无需额外插入同步指令。本接口与前后Reg数据搬运接口之间，如果不同寄存器访问同一Unified Buffer（UB）地址且存在写后读或写后写依赖，需要调用[asc_mem_bar](../reg_sync/asc_mem_bar.md)进行同步。
- mask仅筛选dst中写入广播值的位置，不筛选src中的元素。无论mask的最低位是否有效，待广播的数据均为src的最低位元素。

<!-- npu="950" id9 -->
## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```

以下调用示例代码仅Ascend 950PR&950DT系列产品支持。

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;

constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t DATA_BYTES = 133 * sizeof(float);
// 统一记录实际处理长度，用于计算迭代次数并限制尾轮的有效范围。
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(float);
// 按单轮处理能力向上取整，确保非整寄存器长度的尾块也被处理。
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// 按完整寄存器块扩展UB容量，避免尾轮整寄存器访问越界；有效范围仍由掩码控制。
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t ACTIVE_COUNT = 16;
constexpr uint32_t BUFFER_BYTES = TOTAL_LENGTH * sizeof(float);
constexpr uint32_t PADDED_BUFFER_BYTES = PADDED_ELEMENT_COUNT * sizeof(float);

__simd_vf__ inline void duplicate(__ubuf__ float* dst, __ubuf__ float* src, uint32_t one_repeat_size,
    uint16_t full_repeats, uint16_t has_tail, uint32_t tail_offset, uint32_t tail_count, uint32_t tail_active_count)
{
    uint32_t active_count = ACTIVE_COUNT;
    const auto active_mask = asc_update_mask_b32(active_count);
    const auto store_mask = asc_create_mask_b32(PAT_ALL);
    vector_float dst_reg;
    vector_float src_reg;
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg offset = asc_update_addr_reg_b32(one_repeat_size);
        asc_loadalign(src_reg, src, offset);
        dst_reg = asc_duplicate(src_reg, active_mask);
        asc_storealign(dst, dst_reg, offset, store_mask);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        uint32_t tail_active_remaining = tail_active_count;
        uint32_t tail_store_count = tail_count;
        const auto tail_active_mask = asc_update_mask_b32(tail_active_remaining);
        const auto tail_store_mask = asc_update_mask_b32(tail_store_count);
        asc_loadalign(src_reg, src + tail_offset);
        dst_reg = asc_duplicate(src_reg, tail_active_mask);
        asc_storealign(dst + tail_offset, dst_reg, tail_store_mask);
    }
}

__global__ __vector__ void asc_duplicate_kernel(__gm__ float* dst, __gm__ float* src)
{
    const uint32_t one_repeat_size = asc_get_vf_len() / sizeof(float);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint32_t tail_count = TOTAL_LENGTH % one_repeat_size;
    const uint16_t has_tail = tail_count != 0;
    const uint32_t tail_offset = TOTAL_LENGTH - tail_count;
    const uint32_t tail_active_count = tail_count < ACTIVE_COUNT ? tail_count : ACTIVE_COUNT;

    asc_init();
    __ubuf__ float dst_local[PADDED_ELEMENT_COUNT];
    __ubuf__ float src_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src_local, src, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<duplicate>(dst_local, src_local, one_repeat_size, full_repeats, has_tail, tail_offset, tail_count,
        tail_active_count);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<float> src(PADDED_ELEMENT_COUNT);
    std::vector<float> output(TOTAL_LENGTH);
    std::vector<float> golden(TOTAL_LENGTH, 0.0f);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i)
        src[i] = static_cast<float>(i + 1);
    for (uint32_t i = TOTAL_LENGTH; i < PADDED_ELEMENT_COUNT; ++i) {
        src[i] = -1000.0f - static_cast<float>(i);
    }
    for (uint32_t repeat = 0; repeat < REPEAT_COUNT; ++repeat) {
        const uint32_t offset = repeat * ELEMENTS_PER_REGISTER;
        const uint32_t remaining = TOTAL_LENGTH - offset;
        // 保留剩余有效元素数，供更新掩码处理尾块。
        const uint32_t remaining_length = remaining < ELEMENTS_PER_REGISTER ? remaining : ELEMENTS_PER_REGISTER;
        const uint32_t remaining_length_active = remaining_length < ACTIVE_COUNT ? remaining_length : ACTIVE_COUNT;
        for (uint32_t i = 0; i < remaining_length_active; ++i)
            golden[offset + i] = src[offset];
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    float *src_device = nullptr, *dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), output.size() * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src_device, PADDED_BUFFER_BYTES, src.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_duplicate_kernel<<<1, 0>>>(dst_device, src_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(
        output.data(), output.size() * sizeof(float), dst_device, output.size() * sizeof(float),
        ACL_MEMCPY_DEVICE_TO_HOST);

    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_duplicate passed." : "[Failed] asc_duplicate failed.") << std::endl;
    aclrtFree(dst_device);
    aclrtFree(src_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
<!-- end id9 -->
