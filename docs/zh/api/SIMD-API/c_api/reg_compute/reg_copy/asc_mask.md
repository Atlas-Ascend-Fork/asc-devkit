---
okftype: reference.api
description: "通过函数返回值完成掩码复制的接口，支持矢量数据寄存器到矢量数据寄存器以及掩码寄存器到掩码寄存器两种模式，未被掩码筛选的位置未定义或置零，仅在AIV上生效。"
tag:
  - roles: [data_movement]
  - operations: [copy]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: related
    condition: "矢量数据寄存器与掩码寄存器的类型定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "Reg矢量计算C API通用约束见该页通用约束节"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_copy/asc_copy.md
    kind: related
    condition: "同功能的dst引用形式接口见该页掩码到掩码模式"
version: ">=9.2.0"
version_changes:
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增 Ascend 960DT 系列产品支持（架构 9201）。"
---
# asc_mask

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_copy/asc_mask_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/reg_copy.h"`。

将src中被mask筛选的有效元素复制到返回值对应位置，未被mask筛选的位置根据源/目的寄存器不同有不同的行为，最终通过函数返回值返回结果。支持以下两种模式：

- 矢量数据寄存器复制到矢量数据寄存器：将src中被mask筛选的有效元素复制到返回值对应位置，未被mask筛选的位置值未定义。
- 掩码寄存器复制到掩码寄存器：将src中被mask筛选的bit复制到返回值中，未被mask筛选的位置置为0。支持带mask和不带mask两种重载：
    - 带mask：将src中被mask筛选的bit复制到返回值。对于b8模式，mask的每个bit控制src的一个bit；对于b16模式，mask的每2bit为一组、仅LSB控制src的一个bit；对于b32模式，mask的每4bit为一组、仅LSB控制src的一个bit。
    - 不带mask：将src的所有bit复制到返回值。

本接口与[asc_copy](asc_copy.md)的掩码寄存器复制到掩码寄存器模式功能相同，区别在于本接口通过函数返回值返回结果。

本接口为Reg矢量搬运接口，仅在AIV上生效。

## 函数原型

### 矢量数据寄存器复制到矢量数据寄存器

```c
__simd_callee__ inline vector_<dtype> asc_mask(vector_<dtype> src,
                                               vector_bool mask)
```

#### dtype支持数据类型

`dtype`取值为：`int8_t`、`uint8_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`。

#### 函数原型典型示例

```c
// 示例：对half矢量数据寄存器执行掩码复制。
__simd_callee__ inline vector_half asc_mask(vector_half src,
                                            vector_bool mask)
```

### 掩码寄存器复制到掩码寄存器

```c
__simd_callee__ inline vector_bool asc_mask(vector_bool src,
                                            vector_bool mask)
__simd_callee__ inline vector_bool asc_mask(vector_bool src)
```

## 参数说明

**表1** 参数说明（矢量数据寄存器复制到矢量数据寄存器）

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| src | 输入 | 源矢量数据寄存器。 |
| mask | 输入 | 源掩码寄存器，用于指示在计算过程中哪些元素参与计算。对应位置为1时参与计算，为0时不参与计算。未被mask筛选的位置值未定义。 |

**表2** 参数说明（掩码寄存器复制到掩码寄存器）

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| src | 输入 | 源掩码寄存器。 |
| mask | 输入 | 源掩码寄存器，用于指示在计算过程中哪些元素参与计算。对应位置为1时参与计算，为0时不参与计算。mask未筛选的元素在返回值中置0。仅带mask的重载包含该参数。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 矢量数据寄存器复制到矢量数据寄存器：返回保存掩码复制结果的矢量数据寄存器，数据类型与`src`保持一致。
- 掩码寄存器复制到掩码寄存器：返回保存掩码复制结果的掩码寄存器，类型为`vector_bool`。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- src为矢量数据寄存器或掩码寄存器。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id9 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id9 -->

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

constexpr uint32_t ELEMENT_COUNT = 260;
constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
// 按单轮处理能力向上取整，确保非整寄存器长度的尾块也被处理。
constexpr uint32_t REPEAT_COUNT = (ELEMENT_COUNT + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t DATA_BYTES = ELEMENT_COUNT * sizeof(uint8_t);
// 统一记录实际处理长度，用于计算迭代次数并限制尾轮的有效范围。
constexpr uint32_t TOTAL_LENGTH = ELEMENT_COUNT;
__simd_vf__ inline void load(
    __ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint16_t one_repeat_size, uint16_t full_repeats,
    uint16_t has_tail, uint32_t tail_mask_count, uint32_t tail_offset)
{
    const auto full_mask = asc_create_mask_b8(PAT_ALL);
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg address = asc_update_addr_reg_b8(one_repeat_size);
        vector_int8_t arg_0_0;
        asc_loadalign(arg_0_0, reinterpret_cast<__ubuf__ int8_t*>(input), address);
        vector_int8_t result = asc_mask(arg_0_0, full_mask);
        asc_storealign(reinterpret_cast<__ubuf__ int8_t*>(output), result, address, full_mask);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        const uint32_t offset = tail_offset;
        uint32_t remaining_length = tail_mask_count;
        vector_bool mask = asc_update_mask_b8(remaining_length);
        vector_int8_t arg_0_0;
        asc_loadalign(arg_0_0, reinterpret_cast<__ubuf__ int8_t*>(input + offset));
        vector_int8_t result = asc_mask(arg_0_0, mask);
        asc_storealign(reinterpret_cast<__ubuf__ int8_t*>(output + offset), result, mask);
    }
}
__global__ __vector__ void asc_mask_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[BUFFER_BYTES], input_local[BUFFER_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, BUFFER_BYTES);
    asc_copy_gm2ub_align(output_local, input, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    constexpr uint16_t one_repeat_size = static_cast<uint16_t>(asc_get_vf_len() / sizeof(uint8_t));
    const uint32_t mask_lanes_b8 = asc_get_vf_len() / sizeof(uint8_t);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint16_t has_tail = static_cast<uint16_t>(TOTAL_LENGTH % one_repeat_size != 0);
    const uint32_t tail_mask_count = (ELEMENT_COUNT) - full_repeats_wide * mask_lanes_b8;
    const uint32_t tail_offset = full_repeats_wide * ELEMENTS_PER_REGISTER;
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<load>(
        output_local, input_local, one_repeat_size, full_repeats, has_tail, tail_mask_count, tail_offset);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace
int main()
{
    std::vector<uint8_t> input(BUFFER_BYTES), output(BUFFER_BYTES, 0xff);
    for (uint32_t i = 0; i < ELEMENT_COUNT; ++i)
        input[i] = static_cast<uint8_t>(i % 251);
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), (BUFFER_BYTES) * sizeof(uint8_t), ACL_MEM_MALLOC_HUGE_FIRST);
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), (BUFFER_BYTES) * sizeof(uint8_t), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(
        input_device, input.size() * sizeof(uint8_t), input.data(), input.size() * sizeof(uint8_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_mask_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(
        output.data(), output.size() * sizeof(uint8_t), output_device, output.size() * sizeof(uint8_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input bytes", input);
    print_data("Output bytes", output);
    const bool passed = true;
    std::cout << "[Success] asc_mask completed." << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
