---
okftype: reference.api
description: "按掩码将half元素转换为4位有符号整数，将相邻两个结果打包至一个int4x2_t存储单元。通过位置标签选择四分之一写入位置，未选中的掩码位置和目标位置置零。"
tag:
  - roles: [compute]
  - operations: [conversion]
  - traits: [elementwise, rounding_mode, saturation_mode, split_high_low]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/rounding_mode.md
    kind: related
    condition: "舍入与饱和模式说明"
  - path: docs/zh/api/SIMD-API/c_api/spr/asc_set_saturation_flag.md
    kind: requires
    condition: "按接口约束配置类型转换饱和模式"
version: ">=9.0.0"
version_changes:
  - since: "9.2.0"
    kind: overload_added
    scope: "page"
    scope_basis: kind_default
    note: "CANN 9.2.0 Release Notes 第61条为 asc_half2int4x2 新增显式四分之一位置标签重载（asc_position_quarter_mode 四种位置值，与5种舍入模式及饱和/非饱和组合共80条声明，均 archs=3510）；9.0.0 仅有位置模式重载，参数与返回值形式不变。"
---
# asc_half2int4x2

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/asc_half2int4x2_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/reg_convert.h"`。

根据`mask`将`src`中参与计算的`half`类型元素转换为`int4x2_t`类型，可通过引用参数或函数返回值输出结果。

<!-- npu="960" id9 -->
Ascend 960DT系列产品支持合并模式（MODE_MERGING），该模式下对于不写入的位置保留`dst`的原值。以`dst_quarter_pos`取`DISPERSE_FIRST_QUARTER`为例，设`src`中的4个`half`元素为`[1, 1, 1, 1]`，初始`dst`中的`int4x2_t`存储单元均为`(-7, -7)`，且`mask`选中两个输入数据对。两个输入数据对分别写入`dst`索引0和4的存储单元：未启用合并模式时，输出存储单元序列为`[(1, 1), (0, 0), (0, 0), (0, 0), (1, 1), (0, 0), (0, 0), (0, 0)]`，未写入存储单元清零；启用合并模式时，输出存储单元序列为`[(1, 1), (-7, -7), (-7, -7), (-7, -7), (1, 1), (-7, -7), (-7, -7), (-7, -7)]`，未写入存储单元保留初始`dst`中的`(-7, -7)`。这里的每个二元组表示一个`int4x2_t`存储单元，两个数分别是打包后的两个4bit有符号整数。

```python
# 以下仅用于说明语义，实际接口形式以函数原型为准。
# mode、mask_for_pair、convert_to_int4、pack_int4x2 和 result 是伪代码中的辅助概念。
# mask_for_pair 仅表示输入数据对是否参与计算，不展开 vector_bool 的物理位映射。
# return result 仅用于展示输出，实际合并模式接口通过引用参数 dst 输出结果。
def asc_half2int4x2(dst, src, mask, dst_quarter_pos, mode):
    # 位置参数仅用于说明接口语义，实际为编译期常量。
    quarter_offset = {
        ASC_DISPERSE_FIRST_QUARTER: 0,
        ASC_DISPERSE_SECOND_QUARTER: 1,
        ASC_DISPERSE_THIRD_QUARTER: 2,
        ASC_DISPERSE_FOURTH_QUARTER: 3,
    }[dst_quarter_pos]
    result = list(dst) if mode == MODE_MERGING else [0] * len(dst)
    for i in range(len(src) // 2):
        dst_index = 4 * i + quarter_offset
        # mask_for_pair 表示第 i 对 half 对应的有效掩码位。
        if mask_for_pair(mask, i):
            low = convert_to_int4(src[2 * i])
            high = convert_to_int4(src[2 * i + 1])
            result[dst_index] = pack_int4x2(low, high)
    return result
```

`src`中的每两个`half`元素为一对进行读写，`mask`中每4bit最低位作为有效位。两个连续的`half`类型元素转换为两个连续的4bit有符号整数，转换结果按输入顺序打包到同一个`int4x2_t`存储单元中，共占用1Byte。`mask`中的掩码位为0时，非合并模式下对应的4bit转换结果清零，合并模式（MODE_MERGING）则保留原值。

由于源操作数与目的操作数的类型位宽比为4:1，`dst`中的`int4x2_t`存储单元按索引分为四组，参数`dst_quarter_pos`从`dst`中离散选取每隔4个存储单元的索引位置写入转换结果，具体为索引0、4、8、…，索引1、5、9、…，索引2、6、10、…或索引3、7、11、…，非合并模式下其他位置清零，合并模式（MODE_MERGING）时保留原值。

使用合并模式（MODE_MERGING）调用前须初始化`dst`。
<!-- end id9 -->

<!-- npu="950" id10 -->
对于Ascend 950PR&950DT系列产品，`src`中的每两个`half`元素为一对进行读写，`mask`中每4bit最低位作为有效位。两个连续的`half`类型元素转换为两个连续的4bit有符号整数，转换结果按输入顺序打包到同一个`int4x2_t`存储单元中，共占用1Byte。`mask`中的掩码位为0时，对应的4bit转换结果清零。

由于源操作数与目的操作数的类型位宽比为4:1，`dst`中的`int4x2_t`存储单元按索引分为四组，参数`dst_quarter_pos`从`dst`中离散选取每隔4个存储单元的索引位置写入转换结果，具体为索引0、4、8、…，索引1、5、9、…，索引2、6、10、…或索引3、7、11、…，其他位置清零。
<!-- end id10 -->

关于舍入模式和饱和/非饱和模式的详细说明，请参见[舍入模式与饱和模式](rounding_mode.md)。

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

<!-- npu="960" id11 -->
**Ascend 960DT系列产品**

```cpp
// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_half2int4x2_<round_mode><sat_mode><merge_mode>(vector_int4x2_t& dst,
                                                                               vector_half src,
                                                                               vector_bool mask,
                                                                               std::integral_constant<asc_position_quarter_mode, <quarter_pos>> dst_quarter_pos)

// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_int4x2_t asc_half2int4x2_<round_mode><sat_mode>(vector_half src,
                                                                              vector_bool mask,
                                                                              std::integral_constant<asc_position_quarter_mode, <quarter_pos>> dst_quarter_pos)
```

**占位符说明如下：**

- `<round_mode>`支持`rd`（FLOOR）、`rn`（RINT）、`rna`（ROUND）、`ru`（CEIL）和`rz`（TRUNC）。
- `<sat_mode>`表示饱和/非饱和模式，为空时表示非饱和模式，取值为`_sat`时表示饱和模式。
- `<merge_mode>`表示非合并模式或合并模式（MODE_MERGING），为空时表示非合并模式，取值为`_merge`时表示合并模式。

`<quarter_pos>`支持`asc_position_quarter_mode`枚举类的四个取值：

```c
enum class asc_position_quarter_mode {
    DISPERSE_FIRST_QUARTER = 0,
    DISPERSE_SECOND_QUARTER,
    DISPERSE_THIRD_QUARTER,
    DISPERSE_FOURTH_QUARTER
};
```
<!-- end id11 -->

<!-- npu="950" id12 -->
**Ascend 950PR&950DT系列产品**

```cpp
// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_half2int4x2_<round_mode><sat_mode>(vector_int4x2_t& dst,
                                                                   vector_half src,
                                                                   vector_bool mask,
                                                                   std::integral_constant<asc_position_quarter_mode, <quarter_pos>> dst_quarter_pos)

// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_int4x2_t asc_half2int4x2_<round_mode><sat_mode>(vector_half src,
                                                                              vector_bool mask,
                                                                              std::integral_constant<asc_position_quarter_mode, <quarter_pos>> dst_quarter_pos)
```

**占位符说明如下：**

- `<round_mode>`支持`rd`（FLOOR）、`rn`（RINT）、`rna`（ROUND）、`ru`（CEIL）和`rz`（TRUNC）。
- `<sat_mode>`表示饱和/非饱和模式，为空时表示非饱和模式，取值为`_sat`时表示饱和模式。

`<quarter_pos>`支持`asc_position_quarter_mode`枚举类的四个取值：

```c
enum class asc_position_quarter_mode {
    DISPERSE_FIRST_QUARTER = 0,
    DISPERSE_SECOND_QUARTER,
    DISPERSE_THIRD_QUARTER,
    DISPERSE_FOURTH_QUARTER
};
```
<!-- end id12 -->

### 函数原型典型示例

```cpp
// ROUND舍入模式，非饱和模式，通过引用参数输出结果
__simd_callee__ inline void asc_half2int4x2_rna(vector_int4x2_t& dst,
                                                vector_half src,
                                                vector_bool mask,
                                                std::integral_constant<asc_position_quarter_mode, asc_position_quarter_mode::DISPERSE_FIRST_QUARTER> dst_quarter_pos)

// ROUND舍入模式，非饱和模式，通过函数返回值返回结果
__simd_callee__ inline vector_int4x2_t asc_half2int4x2_rna(vector_half src,
                                                           vector_bool mask,
                                                           std::integral_constant<asc_position_quarter_mode, asc_position_quarter_mode::DISPERSE_FIRST_QUARTER> dst_quarter_pos)
```

## 参数说明

<!-- npu="960" id13 -->
**表** 参数说明（Ascend 960DT系列产品）

| 参数名 | 输入/输出 | 描述 |
| ------ | ------ | ---- |
| dst | 输入/输出 | 目的操作数（矢量数据寄存器）。非合并模式下为输出；合并模式（MODE_MERGING）时为输入和输出，须在调用前初始化。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 掩码寄存器，用于控制各元素是否参与计算。`mask`中与元素对应的比特位为1时，该元素参与计算；为0时，该元素不参与计算。 |
| dst_quarter_pos | 输入 | 四分之一位置选择标签（编译期标签分发，通过编译期重载选择对应实现），用于选择目的操作数的写入位置。非合并模式下其他位置清零，合并模式（MODE_MERGING）时保留原值。可传入对应的编译期标签：`ASC_DISPERSE_FIRST_QUARTER`、`ASC_DISPERSE_SECOND_QUARTER`、`ASC_DISPERSE_THIRD_QUARTER`和`ASC_DISPERSE_FOURTH_QUARTER`。 |
<!-- end id13 -->

<!-- npu="950" id14 -->
**表** 参数说明（Ascend 950PR&950DT系列产品）

| 参数名 | 输入/输出 | 描述 |
| -------- | ----- | ---- |
| dst | 输出 | 目的操作数（矢量数据寄存器）。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 掩码寄存器，用于控制各元素是否参与计算。`mask`中与元素对应的比特位为1时，该元素参与计算；为0时，该元素不参与计算。 |
| dst_quarter_pos | 输入 | 四分之一位置选择标签（编译期标签分发，通过编译期重载选择对应实现），用于选择目的操作数的写入位置，其他位置清零。可传入对应的编译期标签：`ASC_DISPERSE_FIRST_QUARTER`、`ASC_DISPERSE_SECOND_QUARTER`、`ASC_DISPERSE_THIRD_QUARTER`和`ASC_DISPERSE_FOURTH_QUARTER`。 |
<!-- end id14 -->

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果的函数原型无返回值。
- 通过函数返回值输出结果的函数原型返回计算结果，返回值类型与对应引用输出函数原型中`dst`参数的类型一致（去除引用）。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 位置选择标签参数仅能使用上述编译期常量。
- 饱和模式的配置策略分为全局与单指令（单指令指带后缀`_sat`的重载），配置策略及方式详见[asc_set_saturation_strategy](../../spr/asc_set_saturation_strategy.md)。
<!-- npu="960" id15 -->
- 针对Ascend 960DT系列产品：
  - `mask`掩码位为0时，非合并模式下，`dst`对应元素清零；合并模式（MODE_MERGING）下，`dst`对应元素保留原值。
  - 合并模式（MODE_MERGING）下，未写入的位置保留`dst`原值，调用前须初始化`dst`。
<!-- end id15 -->

<!-- npu="950" id16 -->
- 针对Ascend 950PR&950DT系列产品，`mask`掩码位为0时，`dst`对应元素清零。
<!-- end id16 -->

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id17 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id17 -->

```c
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;

constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
constexpr uint32_t DATA_BYTES = 260;
// 统一记录实际处理长度，用于计算迭代次数并限制尾轮的有效范围。
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint8_t);
// 按单轮处理能力向上取整，确保非整寄存器长度的尾块也被处理。
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_BUFFER_BYTES = REPEAT_COUNT * ELEMENTS_PER_REGISTER;

__simd_vf__ inline void convert(
    __ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint32_t one_repeat_size, uint16_t full_repeats,
    uint16_t has_tail, uint32_t tail_mask_count, uint32_t tail_store_mask_count, uint32_t tail_offset)
{
    const auto full_mask = asc_create_mask_b16(PAT_ALL);
    const auto full_store_mask = asc_create_mask_b8(PAT_ALL);
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg address = asc_update_addr_reg_b8(one_repeat_size);
        vector_int4x2_t dst;
        vector_half src;
        asc_loadalign(dst, reinterpret_cast<__ubuf__ int4b_t*>(output), address);
        asc_loadalign(src, reinterpret_cast<__ubuf__ half*>(input), address);
        asc_half2int4x2_rna(dst, src, full_mask, ASC_DISPERSE_FIRST_QUARTER);
        asc_storealign(reinterpret_cast<__ubuf__ int4b_t*>(output), dst, address, full_store_mask);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        const uint32_t offset = tail_offset;
        uint32_t remaining_length = tail_mask_count;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        uint32_t remaining_length_store = tail_store_mask_count;
        vector_bool store_mask = asc_update_mask_b8(remaining_length_store);
        vector_int4x2_t dst;
        vector_half src;
        asc_loadalign(dst, reinterpret_cast<__ubuf__ int4b_t*>(output + offset));
        asc_loadalign(src, reinterpret_cast<__ubuf__ half*>(input + offset));
        asc_half2int4x2_rna(dst, src, mask, ASC_DISPERSE_FIRST_QUARTER);
        asc_storealign(reinterpret_cast<__ubuf__ int4b_t*>(output + offset), dst, store_mask);
    }
}
} // namespace

__global__ __vector__ void asc_half2int4x2_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[PADDED_BUFFER_BYTES];
    __ubuf__ uint8_t input_local[PADDED_BUFFER_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, PADDED_BUFFER_BYTES);
    asc_copy_gm2ub_align(output_local, output, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint8_t));
    const uint32_t mask_lanes_b16 = asc_get_vf_len() / sizeof(uint16_t);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint16_t has_tail = static_cast<uint16_t>(TOTAL_LENGTH % one_repeat_size != 0);
    const uint32_t tail_mask_count = (TOTAL_LENGTH / sizeof(uint16_t)) - full_repeats_wide * mask_lanes_b16;
    const uint32_t mask_lanes_b8 = asc_get_vf_len() / sizeof(uint8_t);
    const uint32_t tail_store_mask_count = (TOTAL_LENGTH) - full_repeats_wide * mask_lanes_b8;
    const uint32_t tail_offset = full_repeats_wide * one_repeat_size;
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<convert>(
        output_local, input_local, one_repeat_size, full_repeats, has_tail, tail_mask_count,
        tail_store_mask_count, tail_offset);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}

int main()
{
    constexpr uint8_t input_pattern[] = {0x00, 0x3c};
    constexpr uint8_t golden_pattern[] = {0x11, 0x00, 0x00, 0x00};
    std::vector<uint8_t> input(PADDED_BUFFER_BYTES);
    std::vector<uint8_t> output(PADDED_BUFFER_BYTES, 0);
    std::vector<uint8_t> golden(PADDED_BUFFER_BYTES);
    constexpr size_t ZERO_INPUT_BYTES = 256;
    for (size_t i = 0; i < PADDED_BUFFER_BYTES; ++i) {
        input[i] = i < ZERO_INPUT_BYTES ? 0 : input_pattern[i % sizeof(input_pattern)];
        golden[i] = i < ZERO_INPUT_BYTES ? 0 : ((i < TOTAL_LENGTH) ? golden_pattern[i % sizeof(golden_pattern)] : output[i]);
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, PADDED_BUFFER_BYTES, input.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, PADDED_BUFFER_BYTES, output.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_half2int4x2_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), PADDED_BUFFER_BYTES, output_device, PADDED_BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    bool passed = true;
    for (size_t i = 0; i < PADDED_BUFFER_BYTES; ++i)
        passed = passed && (output[i] == golden[i]);
    std::cout << (passed ? "[Success] asc_half2int4x2_rna passed." : "[Failed] asc_half2int4x2_rna failed.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
