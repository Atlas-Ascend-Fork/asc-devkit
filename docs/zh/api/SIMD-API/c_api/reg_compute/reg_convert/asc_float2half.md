---
okftype: reference.api
description: "把float矢量按rd、rn、rna、ro、ru、rz六种舍入与饱和或非饱和模式转换为half，并按dst_pos标签写入目的寄存器偶数或奇数索引位置，支持清零与合并模式（合并模式仅960），结果也可作为返回值，仅在AIV生效。"
tag:
  - roles: [compute]
  - operations: [conversion]
  - traits: [elementwise, rounding_mode, saturation_mode]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "需遵循Reg矢量计算C API通用约束"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/rounding_mode.md
    kind: related
    condition: "舍入与饱和模式说明"
  - path: docs/zh/api/SIMD-API/c_api/spr/asc_set_saturation_flag.md
    kind: requires
    condition: "使用饱和或非饱和模式前需通过asc_set_saturation_flag接口配置。采用USE_GLOBAL且需要修改CAST全局饱和状态时，必须执行该配置。"
version: ">=9.0.0"
version_changes:
  - since: "9.2.0"
    kind: parameter_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "新增显式编译期位置标签dst_pos（std::integral_constant<asc_position_mode, EVEN/ODD>），2:1位宽比下选择写入目的偶数或奇数索引位置、其他位置清零；原位置后缀形式自9.2.0起废弃，见deprecated_interface对应页。"
  - since: "9.2.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "新增通过函数返回值返回结果的重载（返回vector_half），9.2.0两形式合计48条声明（6种舍入×饱和与非饱和×2个位置×2种结果形式）。"
  - since: "9.3.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "新增Ascend 960DT系列产品合并模式重载（asc_float2half_<round_mode><sat_mode>_merge，仅引用参数形式，无函数返回值形式）。"
---
# asc_float2half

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/asc_float2half_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/reg_convert.h"`。

将`float`类型数据转换成`half`类型，支持多种舍入模式、饱和/非饱和模式与清零/合并模式。

关于舍入模式和饱和/非饱和模式的详细说明，请参见[舍入模式与饱和模式](rounding_mode.md)。

由于源操作数与目的操作数类型位宽比为2:1，写入数据时需要将一个`VL`大小的数据分为两部分，根据参数`dst_pos`选择写入`dst`索引为偶数的位置或奇数的位置。

```python
# 位置判断仅用于说明接口语义，实际位置参数为编译期常量。
# VL表示矢量数据寄存器位宽，取值256字节。
def asc_float2half_rn(dst, src, mask, dst_pos):
    offset = 0 if dst_pos == ASC_POSITION_EVEN else 1
    for i in range(VL // 4):
        dst[2 * i] = 0
        dst[2 * i + 1] = 0
        if mask[i]:
            dst[2 * i + offset] = half(src[i])  # float -> half，RINT舍入
```

<!-- npu="960" id9 -->
Ascend 960DT系列产品支持合并转换模式，该模式下对于不写入的位置保留`dst`的原值。例如对`dst`存储单元序列`[1, -7, 1, -7]`在存储单元索引为0、2的位置进行类型转换，合并转换模式未启用时，得到的`dst`为`[1, 0, 1, 0]`，索引为非0、2位置的`-7`清零；合并模式启用时，得到的`dst`为`[1, -7, 1, -7]`，索引为非0、2位置的`-7`保留。以合并转换模式为例，伪代码如下：

```python
# dst按16bit元素索引，src按float元素索引；VL表示矢量数据寄存器位宽，取值256字节。
def asc_float2half_rn_merge(dst, src, mask, dst_pos):
    offset = 0 if dst_pos == ASC_POSITION_EVEN else 1
    for i in range(VL // 4):
        if mask[i]:
            # 合并模式不写入的位置保留dst原值，因此无需清零
            dst[2 * i + offset] = half(src[i])
```
<!-- end id9 -->

`mask`为b32掩码，长度为256bit，每个`float`元素对应4个掩码位，仅最低位有效。`mask`中某个元素对应的掩码位为0时，清零模式下该元素的转换结果清零，合并模式下保留`dst`中的原值。

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```c
// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_float2half_<round_mode><sat_mode><merge_mode>(vector_half& dst,
                                                                  vector_float src,
                                                                  vector_bool mask,
                                                                  std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

__simd_callee__ inline void asc_float2half_<round_mode><sat_mode><merge_mode>(vector_half& dst,
                                                                  vector_float src,
                                                                  vector_bool mask,
                                                                  std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)

// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_half asc_float2half_<round_mode><sat_mode>(vector_float src,
                                                                         vector_bool mask,
                                                                         std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

__simd_callee__ inline vector_half asc_float2half_<round_mode><sat_mode>(vector_float src,
                                                                         vector_bool mask,
                                                                         std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)
```

**占位符说明如下：**

- `<round_mode>`表示支持的舍入模式，支持`rd`（`FLOOR`）、`rn`（`RINT`）、`rna`（`ROUND`）、`ro`（`ODD`）、`ru`（`CEIL`）和`rz`（`TRUNC`）。
- `<sat_mode>`表示饱和/非饱和模式，为空时表示非饱和模式，取值为`_sat`时表示饱和模式。
- `<merge_mode>`表示掩码未选中元素的处理模式：为空时表示清零模式，`mask`未选中的元素和未写入结果的位置清零；取值为`_merge`时表示合并模式，`mask`未选中的元素和未写入结果的位置保留`dst`中原值。合并模式仅提供通过引用参数输出结果的形式。
  <!-- npu="960" id10 -->
  - Ascend 960DT系列产品支持合并模式。
  <!-- end id10 -->
  <!-- npu="950" id11 -->
  - Ascend 950PR&950DT系列产品不支持合并模式。
  <!-- end id11 -->

### 函数原型典型示例

```c
// RINT舍入模式，非饱和模式，数据写入索引为偶数的位置
__simd_callee__ inline void asc_float2half_rn(vector_half& dst,
                                              vector_float src,
                                              vector_bool mask,
                                              std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)
```

<!-- npu="960" id12 -->

```c
// TRUNC舍入模式，饱和模式，合并模式，数据写入索引为奇数的位置
__simd_callee__ inline void asc_float2half_rz_sat_merge(vector_half& dst,
                                                        vector_float src,
                                                        vector_bool mask,
                                                        std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)
```

<!-- end id12 -->

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| dst | 输入/输出 | 目的操作数（矢量数据寄存器）。清零模式下为输出，未写入结果的位置置0；合并模式下为输入和输出，未写入结果的位置保留原值，调用前须初始化`dst`。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 源操作数掩码（掩码寄存器），用于指示参与计算的元素。对应位置为1时参与计算，为0时不参与计算。 |
| dst_pos | 输入 | 位置选择标签（编译期标签分发，通过编译期重载选择对应实现）。取`ASC_POSITION_EVEN`时，结果写入`dst`的偶数索引位置；取`ASC_POSITION_ODD`时，结果写入奇数索引位置。清零模式下，其他位置置0；合并模式下，其他位置保留原值。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果的函数原型无返回值。
- 通过函数返回值输出结果的函数原型返回计算结果，返回值类型与对应引用输出函数原型中`dst`参数的类型一致（去除引用）。
<!-- npu="960" id13 -->
- 合并模式（`<merge_mode>`取值为`_merge`）仅提供通过引用参数输出结果的形式，无函数返回值形式。
<!-- end id13 -->

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 位置选择标签参数仅能使用编译期常量，编译器据此在编译期分发至对应的重载。
- 位置选择标签选择目的操作数的写入地址；清零模式下其他位置清零。
- `src`与`dst`的数据类型需要与函数原型匹配。
- `mask`掩码位为0时，`dst`对应元素置0。
- 结果写入`dst`的奇数索引位置时，偶数索引位置置零；结果写入偶数索引位置时，奇数索引位置置零。
- 饱和模式的配置策略分为全局与单指令（单指令指带后缀`_sat`的重载），配置策略及方式详见[asc_set_saturation_strategy](../../spr/asc_set_saturation_strategy.md)。
<!-- npu="960" id14 -->
- 合并模式仅在Ascend 960DT系列产品上支持；合并模式下，`mask`为0的元素和未写入结果的位置保留`dst`原值，调用前须初始化`dst`。
<!-- end id14 -->

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id15 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id15 -->

<!-- npu="960" id16 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-9201 && ./main
```
<!-- end id16 -->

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

constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
constexpr uint32_t DATA_BYTES = 260;
// 统一记录实际处理长度，用于计算迭代次数并限制尾轮的有效范围。
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint8_t);
// 按单轮处理能力向上取整，确保非整寄存器长度的尾块也被处理。
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_BUFFER_BYTES = REPEAT_COUNT * ELEMENTS_PER_REGISTER;

__simd_vf__ inline void convert(
    __ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint16_t one_repeat_size, uint16_t full_repeats,
    uint16_t has_tail, uint32_t tail_mask_count, uint32_t tail_offset)
{
    const auto full_mask = asc_create_mask_b8(PAT_ALL);
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg address = asc_update_addr_reg_b8(one_repeat_size);
        vector_half dst;
        vector_float src;
        asc_loadalign(dst, reinterpret_cast<__ubuf__ half*>(output), address);
        asc_loadalign(src, reinterpret_cast<__ubuf__ float*>(input), address);
        asc_float2half_rn(dst, src, full_mask, ASC_POSITION_EVEN);
        asc_storealign(reinterpret_cast<__ubuf__ half*>(output), dst, address, full_mask);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        const uint32_t offset = tail_offset;
        uint32_t remaining_length = tail_mask_count;
        vector_bool mask = asc_update_mask_b8(remaining_length);
        vector_half dst;
        vector_float src;
        asc_loadalign(src, reinterpret_cast<__ubuf__ float*>(input + offset));
        asc_float2half_rn(dst, src, mask, ASC_POSITION_EVEN);
        asc_storealign(reinterpret_cast<__ubuf__ half*>(output + offset), dst, mask);
    }
}

__global__ __vector__ void asc_float2half_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[PADDED_BUFFER_BYTES];
    __ubuf__ uint8_t input_local[PADDED_BUFFER_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, PADDED_BUFFER_BYTES);
    asc_copy_gm2ub_align(output_local, input, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    constexpr uint16_t one_repeat_size = static_cast<uint16_t>(asc_get_vf_len() / sizeof(uint8_t));
    const uint32_t mask_lanes_b8 = asc_get_vf_len() / sizeof(uint8_t);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint16_t has_tail = static_cast<uint16_t>(TOTAL_LENGTH % one_repeat_size != 0);
    const uint32_t tail_mask_count = (TOTAL_LENGTH / sizeof(uint8_t)) - full_repeats_wide * mask_lanes_b8;
    const uint32_t tail_offset = full_repeats_wide * one_repeat_size;
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<convert>(
        output_local, input_local, one_repeat_size, full_repeats, has_tail, tail_mask_count, tail_offset);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    constexpr uint8_t input_pattern[] = {0x00, 0x00, 0x80, 0x3f};
    constexpr uint8_t golden_pattern[] = {0x00, 0x3c, 0x00, 0x00};
    std::vector<uint8_t> input(PADDED_BUFFER_BYTES);
    std::vector<uint8_t> output(PADDED_BUFFER_BYTES, 0xff);
    std::vector<uint8_t> golden(PADDED_BUFFER_BYTES);
    constexpr size_t ZERO_INPUT_BYTES = 256;
    for (size_t i = 0; i < PADDED_BUFFER_BYTES; ++i) {
        input[i] = i < ZERO_INPUT_BYTES ? 0 : input_pattern[i % sizeof(input_pattern)];
        golden[i] = i < ZERO_INPUT_BYTES ? 0 : ((i < TOTAL_LENGTH) ? golden_pattern[i % sizeof(golden_pattern)] : input[i]);
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(
        input_device, input.size() * sizeof(uint8_t), input.data(), input.size() * sizeof(uint8_t),
        ACL_MEMCPY_HOST_TO_DEVICE);
    asc_float2half_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(
        output.data(), output.size() * sizeof(uint8_t), output_device, output.size() * sizeof(uint8_t),
        ACL_MEMCPY_DEVICE_TO_HOST);
    std::cout << "Conversion: vector_float -> vector_half" << std::endl;
    print_data("Input 1.0 (raw bytes)", input);
    print_data("Output (raw bytes)", output);
    print_data("Golden 1.0 (raw bytes)", golden);
    const bool passed = compare_data(output, golden);
    std::cout << (passed ? "[Success] asc_float2half_rn/ASC_POSITION_EVEN passed." :
                           "[Failed] asc_float2half_rn/ASC_POSITION_EVEN failed.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
