---
okftype: reference.api
description: "从矢量数据寄存器的指定数据块提取bit并扩展为掩码寄存器、通过函数返回值返回结果的接口，支持uint16_t与uint32_t两种源类型，part需为编译期常量，仅在AIV上生效。"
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
    condition: "搬运原理与同功能的dst引用形式接口见该页关键特性说明"
version: ">=9.2.0"
version_changes:
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增 Ascend 960DT 系列产品支持（架构 9201）。"
---
# asc_extract_mask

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_copy/asc_extract_mask_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/reg_copy.h"`。

从矢量数据寄存器中提取掩码寄存器，并通过函数返回值返回结果。

- 数据类型为uint16_t时，矢量数据寄存器（256B）分成16个数据块（16B），用户通过参数可选择某一个数据块，数据块的每个bit 广播成2bit后变为32B，即输出的mask。
- 数据类型为uint32_t时，矢量数据寄存器（256B）分成32个数据块（8B），用户通过参数可选择某一个数据块，数据块的每个bit 广播成4bit后变为32B，即输出的mask。

具体搬运原理请参考[asc_copy关键特性说明](asc_copy.md#关键特性说明)。

本接口与[asc_copy](asc_copy.md)的矢量数据寄存器复制到掩码寄存器模式功能相同，区别在于本接口通过函数返回值返回结果。

本接口为Reg矢量搬运接口，仅在AIV上生效。

## 函数原型

**part的值必须在编译期确定，可传入整数字面量或constexpr整数常量，不支持传入运行时变量。**

```c
__simd_callee__ inline vector_bool asc_extract_mask(vector_uint16_t src,
                                                    int16_t part)
__simd_callee__ inline vector_bool asc_extract_mask(vector_uint32_t src,
                                                    int16_t part)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| src | 输入 | 源矢量数据寄存器。 |
| part | 输入 | part决定了src中需要搬运的数据块，具体描述请参考[asc_copy关键特性说明](asc_copy.md#关键特性说明)。<br>&bull; 当数据类型为uint16_t，part∈[0, 15]。<br>&bull; 当数据类型为uint32_t，part∈[0, 31]。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

返回保存提取结果的掩码寄存器，类型为`vector_bool`。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- src为矢量数据寄存器。
- **part的值必须在编译期确定，可传入整数字面量或constexpr整数常量，不支持传入运行时变量。**
    - 当数据类型为uint16_t时，part∈[0, 15]。
    - 当数据类型为uint32_t时，part∈[0, 31]。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id9 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510&& ./main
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

constexpr uint32_t ELEMENTS_PER_REGISTER = 128;
constexpr uint32_t ELEMENT_COUNT = 323;
// 按单轮处理能力向上取整，确保非整寄存器长度的尾块也被处理。
constexpr uint32_t REPEAT_COUNT = (ELEMENT_COUNT + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t STORAGE_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t MASK_WORDS_PER_REGISTER = 8;
constexpr uint32_t OUTPUT_WORD_COUNT = REPEAT_COUNT * MASK_WORDS_PER_REGISTER;
constexpr uint32_t DATA_BYTES = ELEMENT_COUNT * sizeof(uint16_t);
// 统一记录实际处理长度，用于计算迭代次数并限制尾轮的有效范围。
constexpr uint32_t TOTAL_LENGTH = ELEMENT_COUNT;
__simd_vf__ inline void extract_mask(
    __ubuf__ uint32_t* output, __ubuf__ uint16_t* input, uint32_t total_length, uint32_t one_repeat_size,
    uint32_t mask_words_per_repeat, uint16_t full_repeats, uint16_t has_tail, uint32_t tail_valid_mask_count,
    uint32_t tail_src_offset, uint32_t tail_dst_offset)
{
    vector_uint16_t src_reg;
    vector_bool all_mask = asc_create_mask_b16(PAT_ALL);
    const auto full_valid_mask = asc_create_mask_b16(PAT_ALL);
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg src_addr = asc_update_addr_reg_b16(one_repeat_size);
        const addr_reg dst_addr = asc_update_addr_reg_b32(mask_words_per_repeat);
        asc_loadalign(src_reg, input, src_addr);
        vector_bool mask = asc_extract_mask(src_reg, 0);
        mask = asc_and(mask, full_valid_mask, all_mask);
        asc_storealign(output, mask, dst_addr);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        const uint32_t tail_src_addr = tail_src_offset;
        const uint32_t tail_dst_addr = tail_dst_offset;
        uint32_t remaining_length = tail_valid_mask_count;
        vector_bool valid_mask = asc_update_mask_b16(remaining_length);
        asc_loadalign(src_reg, input + tail_src_addr);
        vector_bool mask = asc_extract_mask(src_reg, 0);
        mask = asc_and(mask, valid_mask, all_mask);
        asc_storealign(output + tail_dst_addr, mask);
    }
}
__global__ __vector__ void asc_extract_mask_kernel(__gm__ uint32_t* output, __gm__ uint16_t* input)
{
    asc_init();
    __ubuf__ uint32_t output_local[OUTPUT_WORD_COUNT];
    __ubuf__ uint16_t input_local[STORAGE_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, STORAGE_COUNT * sizeof(uint16_t));
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    constexpr uint32_t one_repeat_size = asc_get_vf_len() / sizeof(uint16_t);
    constexpr uint32_t repeat_count = AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size);
    const uint32_t mask_lanes_b16 = asc_get_vf_len() / sizeof(uint16_t);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint16_t has_tail = static_cast<uint16_t>(TOTAL_LENGTH % one_repeat_size != 0);
    const uint32_t tail_valid_mask_count = (TOTAL_LENGTH) - full_repeats_wide * mask_lanes_b16;
    const uint32_t tail_src_offset = full_repeats_wide * (one_repeat_size);
    const uint32_t tail_dst_offset = full_repeats_wide * MASK_WORDS_PER_REGISTER;
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<extract_mask>(
        output_local, input_local, TOTAL_LENGTH, one_repeat_size, MASK_WORDS_PER_REGISTER, full_repeats,
        has_tail, tail_valid_mask_count, tail_src_offset, tail_dst_offset);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, OUTPUT_WORD_COUNT * sizeof(uint32_t));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace
int main()
{
    std::vector<uint16_t> input(STORAGE_COUNT, 0);
    std::vector<uint32_t> output(OUTPUT_WORD_COUNT, 0);
    for (uint32_t i = 0; i < ELEMENT_COUNT; ++i)
        input[i] = static_cast<uint16_t>(i * 37U + i / ELEMENTS_PER_REGISTER * 19U + 11U);
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint16_t* input_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), (STORAGE_COUNT) * sizeof(uint16_t), ACL_MEM_MALLOC_HUGE_FIRST);
    uint32_t* output_device = nullptr;
    aclrtMalloc(
        reinterpret_cast<void**>(&output_device), (OUTPUT_WORD_COUNT) * sizeof(uint32_t), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(
        input_device, input.size() * sizeof(uint16_t), input.data(), input.size() * sizeof(uint16_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_extract_mask_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(
        output.data(), output.size() * sizeof(uint32_t), output_device, output.size() * sizeof(uint32_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input", input);
    print_data("Output", output);
    std::vector<uint32_t> golden(OUTPUT_WORD_COUNT, 0);
    // part为0时取每组的前16字节，b16有效掩码仅保留每对位的最低位。
    for (uint32_t lane = 0; lane < ELEMENT_COUNT; ++lane) {
        const uint32_t block = lane / ELEMENTS_PER_REGISTER;
        const uint32_t bit = lane % ELEMENTS_PER_REGISTER;
        const uint32_t selected_word = block * ELEMENTS_PER_REGISTER + bit / 16;
        const uint32_t mask_bit = 2 * lane;
        golden[mask_bit / 32] |= ((input[selected_word] >> (bit % 16)) & 1U) << (mask_bit % 32);
    }
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_extract_mask passed." : "[Failed] asc_extract_mask failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
