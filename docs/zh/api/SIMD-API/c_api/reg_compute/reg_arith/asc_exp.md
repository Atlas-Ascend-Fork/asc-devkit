---
okftype: reference.api
description: "按mask对矢量寄存器元素逐元素求自然指数，即以e为底、以源元素为指数，结果写入目的寄存器或由函数返回值返回，仅支持half与float。Ascend 960DT系列产品还支持通过编译期精度标签选择half的计算精度。"
tag:
  - roles: [compute]
  - operations: [exponential]
  - traits: [elementwise]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: related
    condition: "正文据此说明矢量数据寄存器与掩码寄存器"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: related
    condition: "正文据此引用 Reg 矢量计算通用约束"
  - path: docs/zh/api/SIMD-API/c_api/defs/enum/asc_exp_precision.md
    kind: related
    condition: "Ascend 960DT精度控制重载的precision标签及其常量"
version: ">=9.0.0"
version_changes:
  - since: "9.2.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "新增函数返回值形式重载：CANN 9.2.0 Release Notes 明确列出 asc_exp 补充函数返回值形式重载；探测 inline vector_* asc_exp 首次出现在 9.2.0 的 reg_base_impl/reg_arith_intf_impl.h:1261，对应正文 vector_<dtype> asc_exp(vector_<dtype> src, vector_bool mask)。"
  - since: "9.3.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "新增 Ascend 960DT系列产品（NPU架构9201）的half精度控制重载：precision分别取ASC_EXP_PRECISION_NORMAL和ASC_EXP_PRECISION_HIGH，并提供引用参数输出与函数返回值两种形式。"
---
# asc_exp

## 产品支持情况

<!-- npu="960" id9 -->
- Ascend 960DT系列产品：支持
<!-- end id9 -->
<!-- npu="950" id1 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3系列产品：不支持
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2系列产品：不支持
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas训练系列产品：不支持
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_arith/asc_exp_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/compute/reg_arith.h"`。

该接口根据mask，对源操作数src进行按元素求自然指数操作，将结果写入目的操作数dst。

计算公式如下：
$$
dst_i = e^{src_i}
$$

本接口为Reg矢量计算接口，仅在AIV上生效。

<!-- npu="960" id10 -->
本接口提供两类函数原型：

- 基础重载：不指定精度模式。
- 精度控制重载：仅Ascend 960DT系列产品支持，通过编译期精度标签`precision`选择half的计算精度。`ASC_EXP_PRECISION_NORMAL`表示直接以half精度计算；`ASC_EXP_PRECISION_HIGH`表示先将half源数据提升为float，按float精度计算指数后再转回half，转换采用四舍六入五成双舍入并饱和。
<!-- end id10 -->

## 函数原型

```c
// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_exp(vector_<dtype>& dst,
                                    vector_<dtype> src,
                                    vector_bool mask)

// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_exp(vector_<dtype> src,
                                              vector_bool mask)
```

<!-- npu="960" id11 -->

  ```cpp
  // Ascend 960DT系列产品支持half精度控制重载
  __simd_callee__ inline void asc_exp(vector_half& dst,
                                      vector_half src,
                                      vector_bool mask,
                                      std::integral_constant<asc_exp_precision, asc_exp_precision::NORMAL> precision)
  __simd_callee__ inline void asc_exp(vector_half& dst,
                                      vector_half src,
                                      vector_bool mask,
                                      std::integral_constant<asc_exp_precision, asc_exp_precision::HIGH> precision)

  // 通过函数返回值返回结果
  __simd_callee__ inline vector_half asc_exp(vector_half src,
                                             vector_bool mask,
                                             std::integral_constant<asc_exp_precision, asc_exp_precision::NORMAL> precision)
  __simd_callee__ inline vector_half asc_exp(vector_half src,
                                             vector_bool mask,
                                             std::integral_constant<asc_exp_precision, asc_exp_precision::HIGH> precision)
  ```
<!-- end id11 -->

### dtype支持数据类型

`dtype`取值为：`half`、`float`。

<!-- npu="960" id12 -->
精度控制重载接口仅支持`half`。
<!-- end id12 -->

### 函数原型典型示例

```c
// 通过引用参数输出结果示例：float类型
__simd_callee__ inline void asc_exp(vector_float& dst,
                                    vector_float src,
                                    vector_bool mask)

// 通过函数返回值返回结果示例：float类型
__simd_callee__ inline vector_float asc_exp(vector_float src,
                                            vector_bool mask)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst | 输出 | 目的操作数（矢量数据寄存器），仅适用于通过引用参数输出结果的函数原型。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 源操作数掩码（掩码寄存器），用于指示在计算过程中哪些元素参与计算。对应位置为1时参与计算，为0时不参与计算。mask未筛选的元素在输出中置零。 |

<!-- npu="960" id13 -->
**表2** 精度控制重载专用参数

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| precision | 输入 | 编译期精度标签，仅精度控制重载使用。类型为`std::integral_constant<asc_exp_precision, asc_exp_precision::NORMAL>`或`std::integral_constant<asc_exp_precision, asc_exp_precision::HIGH>`，可分别传入常量[ASC_EXP_PRECISION_NORMAL](../../defs/enum/asc_exp_precision.md)和[ASC_EXP_PRECISION_HIGH](../../defs/enum/asc_exp_precision.md)。`ASC_EXP_PRECISION_NORMAL`和`ASC_EXP_PRECISION_HIGH`本身即为对应类型的`integral_constant`对象。仅支持编译期常量。 |
<!-- end id13 -->

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果的函数原型无返回值。
- 通过函数返回值返回结果的函数原型返回逐元素指数计算结果，返回值类型与源操作数类型一致。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。

## 调用示例

<!-- npu="960" id14 -->
在VF内，假设`src`为已加载数据的`vector_half`寄存器，`mask`为已设置的掩码，可通过以下方式选择计算精度。

```cpp
vector_half normal_result;
asc_exp(normal_result, src, mask, ASC_EXP_PRECISION_NORMAL);
vector_half high_result = asc_exp(src, mask, ASC_EXP_PRECISION_HIGH);
```
<!-- end id14 -->

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id8 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 -lm && ./main
```

**注意：** 本示例主机侧golden计算会调用需由libm提供的数学函数：`std::exp`，编译命令需要保留`-lm`以链接数学库。
<!-- end id8 -->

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

constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t DATA_BYTES = 137 * sizeof(float);
// 统一记录实际处理长度，用于计算迭代次数并限制尾轮的有效范围。
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(float);
// 按单轮处理能力向上取整，确保非整寄存器长度的尾块也被处理。
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// 按完整寄存器块扩展UB容量，避免尾轮整寄存器访问越界；有效范围仍由掩码控制。
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;

__simd_vf__ inline void exp_vf(
    __ubuf__ float* dst, __ubuf__ float* src, uint16_t one_repeat_size, uint16_t full_repeats,
    uint16_t has_tail, uint32_t tail_mask_count, uint32_t tail_offset)
{
    vector_float dst_reg;
    vector_float src_reg;
    const auto full_mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg address = asc_update_addr_reg_b32(one_repeat_size);
        asc_loadalign(src_reg, src, address);
        asc_exp(dst_reg, src_reg, full_mask);
        asc_storealign(dst, dst_reg, address, full_mask);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        const uint32_t offset = tail_offset;
        uint32_t remaining_length = tail_mask_count;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_loadalign(src_reg, src + offset);
        asc_exp(dst_reg, src_reg, mask);
        asc_storealign(dst + offset, dst_reg, mask);
    }
}

__global__ __vector__ void asc_exp_kernel(__gm__ float* dst, __gm__ float* src)
{
    asc_init();
    __ubuf__ float dst_local[PADDED_ELEMENT_COUNT];
    __ubuf__ float src_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src_local, src, TOTAL_LENGTH * sizeof(float));
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    constexpr uint16_t one_repeat_size = static_cast<uint16_t>(asc_get_vf_len() / sizeof(float));
    const uint32_t mask_lanes_b32 = asc_get_vf_len() / sizeof(uint32_t);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint16_t has_tail = static_cast<uint16_t>(TOTAL_LENGTH % one_repeat_size != 0);
    const uint32_t tail_mask_count = (TOTAL_LENGTH) - full_repeats_wide * mask_lanes_b32;
    const uint32_t tail_offset = full_repeats_wide * one_repeat_size;
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<exp_vf>(
        dst_local, src_local, one_repeat_size, full_repeats, has_tail, tail_mask_count, tail_offset);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, TOTAL_LENGTH * sizeof(float));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<float> src(TOTAL_LENGTH);
    std::vector<float> output(TOTAL_LENGTH, 0.0f);
    std::vector<float> golden(TOTAL_LENGTH);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        src[i] = (static_cast<int>(i % 5) - 2) * 0.25f;
        golden[i] = std::exp(src[i]);
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    float* src_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src_device), (TOTAL_LENGTH) * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    float* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), (TOTAL_LENGTH) * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(
        src_device, src.size() * sizeof(float), src.data(), src.size() * sizeof(float), ACL_MEMCPY_HOST_TO_DEVICE);

    asc_exp_kernel<<<1, 0>>>(dst_device, src_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(
        output.data(), output.size() * sizeof(float), dst_device, output.size() * sizeof(float),
        ACL_MEMCPY_DEVICE_TO_HOST);

    print_data("Input", src);
    print_data("Output", output);
    print_data("Golden", golden);
    const bool passed = compare_data(output, golden, 1e-3);
    std::cout << (passed ? "[Success] asc_exp passed." : "[Failed] asc_exp failed.") << std::endl;
    aclrtFree(dst_device);
    aclrtFree(src_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
