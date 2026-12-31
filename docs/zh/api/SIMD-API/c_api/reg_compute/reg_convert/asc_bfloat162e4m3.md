---
okftype: reference.api
description: "根据mask将src中参与计算的bfloat16_t类型元素按RINT舍入模式转换为fp8_e4m3fn_t类型，根据dst_pos将结果写入dst中索引为偶数或奇数的位置，仅在AIV生效。"
tag:
  - roles: [compute]
  - operations: [conversion]
  - traits: [elementwise, rounding_mode, saturation_mode]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: requires
    condition: "矢量数据寄存器与掩码寄存器的类型定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/rounding_mode.md
    kind: related
    condition: "舍入模式说明"
version: ">=9.3.0"
version_changes:
  - since: "9.3.0"
    kind: overload_added
    scope: "page"
    scope_basis: kind_default
    note: "Ascend 960DT系列产品支持将bfloat16_t类型转换为fp8_e4m3fn_t类型。"
---

# asc_bfloat162e4m3

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：不支持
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

## 功能说明

头文件路径为：`"c_api/reg_compute/reg_convert.h"`。

根据`mask`将`src`中的每个参与计算的`bfloat16_t`类型元素转换为`fp8_e4m3fn_t`类型，引用输出重载将结果写入`dst`，返回值重载直接返回结果，二者均使用目的寄存器的奇偶布局。由于源操作数与目的操作数类型位宽比为2:1，写入数据时需要将一个`VL`大小的数据分为两部分，根据参数`dst_pos`选择写入`dst`索引为偶数的位置或奇数的位置。

关于舍入模式和饱和/非饱和模式的详细说明，请参见[舍入模式与饱和模式](rounding_mode.md)。

Ascend 960DT系列产品支持合并模式（MODE_MERGING），该模式下对于不写入的位置保留`dst`的原值。例如，设`src`为`[1, 1]`，初始`dst`为`[-7, -7, -7, -7]`，`mask`选中两个输入元素，且`dst_pos`取偶数位置。未启用合并模式时，输出`dst`为`[1, 0, 1, 0]`，未写入位置清零；启用合并模式时，输出`dst`为`[1, -7, 1, -7]`，未写入位置保留初始`dst`中的`-7`。

```python
# 以下仅用于说明语义，实际接口形式以函数原型为准。
# mode、convert_to_e4m3 和 result 是伪代码中的辅助概念。
# mask[i] 表示第 i 个输入元素是否参与计算，不表示 vector_bool 的物理位索引。
# return result 仅用于展示输出，实际合并模式接口通过引用参数 dst 输出结果。
def asc_bfloat162e4m3(dst, src, mask, dst_pos, mode):
    # 位置参数仅用于说明接口语义，实际为编译期常量。
    offset = 0 if dst_pos == ASC_POSITION_EVEN else 1
    result = list(dst) if mode == MODE_MERGING else [0] * len(dst)
    for i, value in enumerate(src):
        dst_index = 2 * i + offset
        if mask[i]:
            result[dst_index] = convert_to_e4m3(value)
    return result
```

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```cpp
// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_bfloat162e4m3_<round_mode><sat_mode><merge_mode>(vector_fp8_e4m3fn_t& dst,
                                                                                 vector_bfloat16_t src,
                                                                                 vector_bool mask,
                                                                                 std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

__simd_callee__ inline void asc_bfloat162e4m3_<round_mode><sat_mode><merge_mode>(vector_fp8_e4m3fn_t& dst,
                                                                                 vector_bfloat16_t src,
                                                                                 vector_bool mask,
                                                                                 std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)

// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_fp8_e4m3fn_t asc_bfloat162e4m3_<round_mode><sat_mode>(vector_bfloat16_t src,
                                                                                    vector_bool mask,
                                                                                    std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

__simd_callee__ inline vector_fp8_e4m3fn_t asc_bfloat162e4m3_<round_mode><sat_mode>(vector_bfloat16_t src,
                                                                                    vector_bool mask,
                                                                                    std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)
```

**占位符说明如下：**

- `<round_mode>`支持`rn`（RINT）。
- `<sat_mode>`表示饱和/非饱和模式，为空时表示非饱和模式，取值为`_sat`时表示饱和模式。
- `<merge_mode>`表示非合并模式或合并模式（MODE_MERGING），为空时表示非合并模式，取值为`_merge`时表示合并模式。

### 函数原型典型示例

```cpp
// 通过引用参数输出结果
__simd_callee__ inline void asc_bfloat162e4m3_rn(vector_fp8_e4m3fn_t& dst,
                                                 vector_bfloat16_t src,
                                                 vector_bool mask,
                                                 std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

// 通过函数返回值返回结果
__simd_callee__ inline vector_fp8_e4m3fn_t asc_bfloat162e4m3_rn(vector_bfloat16_t src,
                                                                vector_bool mask,
                                                                std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)
```

## 参数说明

<!-- npu="960" id9 -->
**表** 参数说明（Ascend 960DT系列产品）

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| dst | 输入/输出  | 目的操作数（矢量数据寄存器）。非合并模式下为输出；合并模式（MODE_MERGING）下为输入和输出，调用前须初始化。|
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 掩码寄存器，用于控制各元素是否参与计算。`mask`中与元素对应的比特位为1时，该元素参与计算；为0时，该元素不参与计算。|
| dst_pos | 输入 | 位置选择标签（编译期标签分发，通过编译期重载选择对应实现），类型为`std::integral_constant<asc_position_mode, asc_position_mode::EVEN>`或`std::integral_constant<asc_position_mode, asc_position_mode::ODD>`。取`ASC_POSITION_EVEN`时选择将结果写入目的操作数索引为偶数的位置，其他位置在非合并模式中清零，在合并模式中保留原值；取`ASC_POSITION_ODD`时选择将结果写入目的操作数索引为奇数的位置，其他位置在非合并模式中清零，在合并模式中保留原值。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。
<!-- end id9 -->

## 返回值说明

<!-- npu="960" id10 -->
- 通过引用参数输出结果的函数原型无返回值。
- 合并模式函数原型无返回值。
- 通过函数返回值输出结果的函数原型返回计算结果，返回值类型与对应引用输出函数原型中`dst`参数的类型一致（去除引用）。
<!-- end id10 -->

## 约束说明

<!-- npu="960" id11 -->
- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 位置选择标签参数仅能使用编译期常量，编译器据此在编译期分发至对应的重载。
- 位置选择标签选择目的操作数的写入地址，非合并模式下，其他位置清零；合并模式下，其他位置保留原值。
- 非合并模式下，当数据写入目的操作数索引为奇数的位置，索引为偶数位置的数值清零。反之亦然。
- 合并模式下，当数据写入目的操作数索引为奇数的位置，索引为偶数位置的数值保留原值。反之亦然。
- 饱和模式的配置策略分为全局与单指令（单指令指带后缀`_sat`的重载），配置策略及方式详见[asc_set_saturation_strategy](../../spr/asc_set_saturation_strategy.md)。
- `mask`掩码位为0时，非合并模式下，`dst`对应元素清零；合并模式下，`dst`对应元素保留原值。
- 合并模式调用接口前必须初始化`dst`，否则未被写入的元素值未定义。
<!-- end id11 -->

## 调用示例

<!-- npu="960" id12 -->
将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-9201 && ./main
```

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
    for (size_t i = 0; i < count; ++i) std::cout << ' ' << +values[i];
    if (values.size() > count) std::cout << " ...";
    std::cout << std::endl;
}

template <typename T>
bool compare_data(const std::vector<T>& actual, const std::vector<T>& expected)
{
    if (actual.size() != expected.size()) return false;
    for (size_t i = 0; i < actual.size(); ++i) {
        if (actual[i] != expected[i]) return false;
    }
    return true;
}

constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
constexpr uint32_t DATA_BYTES = 260;
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint8_t);
constexpr uint32_t REPEAT_COUNT =
    (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_BUFFER_BYTES = REPEAT_COUNT * ELEMENTS_PER_REGISTER;

__simd_vf__ inline void convert(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input,
    uint16_t one_repeat_size, uint16_t repeat_time)
{
    uint32_t remaining_length = TOTAL_LENGTH / sizeof(bfloat16_t);
    uint32_t remaining_length_store = TOTAL_LENGTH;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        vector_bool store_mask = asc_update_mask_b8(remaining_length_store);
        vector_fp8_e4m3fn_t dst;
        vector_bfloat16_t src;
        asc_loadalign(dst, reinterpret_cast<__ubuf__ fp8_e4m3fn_t*>(output + offset));
        asc_loadalign(src, reinterpret_cast<__ubuf__ bfloat16_t*>(input + offset));
        asc_bfloat162e4m3_rn(dst, src, mask, ASC_POSITION_EVEN);
        asc_storealign(reinterpret_cast<__ubuf__ fp8_e4m3fn_t*>(output + offset), dst, store_mask);
    }
}

__global__ __vector__ void asc_bfloat162e4m3_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t output_local[PADDED_BUFFER_BYTES];
    __ubuf__ uint8_t input_local[PADDED_BUFFER_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, PADDED_BUFFER_BYTES);
    asc_copy_gm2ub_align(output_local, output, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    constexpr uint16_t one_repeat_size = static_cast<uint16_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(TOTAL_LENGTH, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<convert>(output_local, input_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    constexpr uint8_t input_pattern[] = {0x80, 0x3f};
    constexpr uint8_t golden_pattern[] = {0x38, 0x00};
    std::vector<uint8_t> input(PADDED_BUFFER_BYTES);
    std::vector<uint8_t> output(PADDED_BUFFER_BYTES, 0x55);
    std::vector<uint8_t> golden(PADDED_BUFFER_BYTES);
    for (size_t i = 0; i < PADDED_BUFFER_BYTES; ++i) {
        input[i] = input_pattern[i % sizeof(input_pattern)];
        golden[i] = (i < TOTAL_LENGTH) ? golden_pattern[i % sizeof(golden_pattern)] : output[i];
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, PADDED_BUFFER_BYTES, input.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, PADDED_BUFFER_BYTES, output.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_bfloat162e4m3_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), PADDED_BUFFER_BYTES, output_device, PADDED_BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    const bool passed = compare_data(output, golden);
    std::cout << "Conversion: vector_bfloat16_t -> vector_fp8_e4m3fn_t" << std::endl;
    print_data("Input 1.0 (raw bytes)", input);
    print_data("Output (raw bytes)", output);
    print_data("Golden 1.0 (raw bytes)", golden);
    std::cout << (passed ? "[Success] asc_bfloat162e4m3_rn passed." : "[Failed] asc_bfloat162e4m3_rn failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
<!-- end id12 -->
