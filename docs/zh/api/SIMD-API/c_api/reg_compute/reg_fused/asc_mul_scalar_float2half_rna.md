---
okftype: reference.api
description: "将float矢量元素与标量相乘后转换为half并按dst_pos写入偶数或奇数索引位置的Reg融合接口，未写入位置置0，支持返回值与dst引用两种形式，仅在AIV上生效。"
tag:
  - roles: [compute]
  - operations: [conversion, multiply]
  - traits: [rounding_mode]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: related
    condition: "矢量数据寄存器与掩码寄存器的类型定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "Reg矢量计算C API通用约束见该页通用约束节"
  - path: docs/zh/guide/programming_guide/language_extension/simd_builtin_keywords.md
    kind: related
    condition: "产品型号与NPU架构映射说明"
version: ">=9.3.0"
version_changes: []
---
# asc_mul_scalar_float2half_rna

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_fused/asc_mul_scalar_float2half_rna_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/compute/reg_fused.h"`。

`_rna`后缀表示ROUND舍入模式。此命名与实际舍入行为保持一致；乘法、类型转换、掩码和奇偶位置语义不变。

根据`mask`将源操作数`src`（float类型）按元素与标量`value`相乘后，按照ROUND舍入模式转换为half类型，得到计算结果。计算公式如下：

$$
dst_i = round\_to\_half(src_i \times value)
$$

由于源操作数与目的操作数类型的位宽比为2:1，写入数据时需要将一个VL大小的数据分为两部分，通过`dst_pos`参数指定结果写入`dst`中索引为偶数或奇数的位置，未写入的位置置0。

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```cpp
// 通过函数返回值返回结果，数据写入索引为偶数的位置
__simd_callee__ inline vector_half asc_mul_scalar_float2half_rna(vector_float src,
                                                                float value,
                                                                vector_bool mask,
                                                                std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

// 通过函数返回值返回结果，数据写入索引为奇数的位置
__simd_callee__ inline vector_half asc_mul_scalar_float2half_rna(vector_float src,
                                                                float value,
                                                                vector_bool mask,
                                                                std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)

// 通过引用参数输出结果，数据写入索引为偶数的位置
__simd_callee__ inline void asc_mul_scalar_float2half_rna(vector_half& dst,
                                                         vector_float src,
                                                         float value,
                                                         vector_bool mask,
                                                         std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

// 通过引用参数输出结果，数据写入索引为奇数的位置
__simd_callee__ inline void asc_mul_scalar_float2half_rna(vector_half& dst,
                                                         vector_float src,
                                                         float value,
                                                         vector_bool mask,
                                                         std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| -------- | --------- | -------------------------------------------------------------------------------------------------------------------------------------------------------- |
| dst | 输出 | 目的操作数（矢量数据寄存器，half类型）。 |
| src | 输入 | 源操作数（矢量数据寄存器，float类型）。 |
| value | 输入 | 源操作数（标量，float类型）。 |
| mask | 输入 | 掩码寄存器，用于控制各元素是否参与计算。`mask`中与元素对应的比特位为1时，该元素参与计算；为0时，该元素不参与计算。 |
| dst_pos | 输入 | 数据写入位置模式，取值为`ASC_POSITION_EVEN`（偶数位置）或`ASC_POSITION_ODD`（奇数位置）。选择偶数位置时，奇数位置置0；选择奇数位置时，偶数位置置0。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果：计算结果写入`dst`。
- 通过函数返回值返回结果：返回计算结果，类型为`vector_half`。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- `mask`掩码位为0时，结果对应元素置0。
- 当`dst_pos`为`ASC_POSITION_EVEN`时，结果写入`dst`的偶数索引位置，奇数索引位置置0；当`dst_pos`为`ASC_POSITION_ODD`时，结果写入`dst`的奇数索引位置，偶数索引位置置0。

## 调用示例

将以下代码保存为`example.asc`后，可通过`bisheng`命令编译运行。其中，`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id9 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id9 -->

```cpp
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
constexpr uint32_t DATA_BYTES = 133 * sizeof(half);
// 统一记录实际处理长度，用于计算迭代次数并限制尾轮的有效范围。
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(half);
// 按单轮处理能力向上取整，确保非整寄存器长度的尾块也被处理。
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// 按完整寄存器块扩展UB容量，避免尾轮整寄存器访问越界；有效范围仍由掩码控制。
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr float SCALAR_VALUE = 2.0f;

__simd_vf__ inline void compute(
    __ubuf__ half* dst, __ubuf__ float* src, uint16_t one_repeat_size, uint32_t dst_repeat_size,
    uint16_t full_repeats, uint16_t has_tail, uint32_t tail_mask_count, uint32_t tail_src_offset,
    uint32_t tail_dst_offset)
{
    vector_bool mask_b16_all = asc_create_mask_b16(PAT_ALL);
    const auto full_mask = asc_create_mask_b32(PAT_ALL);
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg src_address = asc_update_addr_reg_b32(one_repeat_size);
        const addr_reg dst_address = asc_update_addr_reg_b16(dst_repeat_size);
        vector_half dst_reg;
        vector_float src_reg;
        asc_loadalign(src_reg, src, src_address);
        asc_mul_scalar_float2half_rna(dst_reg, src_reg, SCALAR_VALUE, full_mask, ASC_POSITION_EVEN);
        asc_storealign(dst, dst_reg, dst_address, mask_b16_all);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        // 尾轮写回一个完整结果向量。
        uint32_t output_remaining = dst_repeat_size;
        const auto tail_output_mask = asc_update_mask_b16(output_remaining);
        vector_half dst_reg;
        vector_float src_reg;
        uint32_t remaining_length = tail_mask_count;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_loadalign(src_reg, src + tail_src_offset);
        asc_mul_scalar_float2half_rna(dst_reg, src_reg, SCALAR_VALUE, mask, ASC_POSITION_EVEN);
        asc_storealign(dst + tail_dst_offset, dst_reg, tail_output_mask);
    }
}

__global__ __vector__ void asc_mul_scalar_float2half_rna_kernel(__gm__ half* dst, __gm__ float* src)
{
    asc_init();
    __ubuf__ half dst_local[PADDED_ELEMENT_COUNT * 2];
    __ubuf__ float src_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src_local, src, PADDED_ELEMENT_COUNT * sizeof(float));
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    constexpr uint16_t one_repeat_size = static_cast<uint16_t>(asc_get_vf_len() / sizeof(float));
    const uint32_t mask_lanes_b32 = asc_get_vf_len() / sizeof(uint32_t);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint16_t has_tail = static_cast<uint16_t>(TOTAL_LENGTH % one_repeat_size != 0);
    const uint32_t tail_mask_count = (TOTAL_LENGTH) - full_repeats_wide * mask_lanes_b32;
    const uint32_t dst_repeat_size = asc_get_vf_len() / sizeof(half);
    const uint32_t tail_src_offset = full_repeats_wide * one_repeat_size;
    const uint32_t tail_dst_offset = full_repeats_wide * dst_repeat_size;
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<compute>(
        dst_local, src_local, one_repeat_size, dst_repeat_size, full_repeats, has_tail, tail_mask_count,
        tail_src_offset, tail_dst_offset);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, PADDED_ELEMENT_COUNT * sizeof(float));
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<float> src(PADDED_ELEMENT_COUNT, 0.0f);
    std::vector<half> output(PADDED_ELEMENT_COUNT * 2, half(0));
    std::vector<half> golden(PADDED_ELEMENT_COUNT * 2, half(0));
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        src[i] = (static_cast<int>(i) - 16) * 0.25f;
    }
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        golden[2 * i] = static_cast<half>(src[i] * SCALAR_VALUE);
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    float* src_device = nullptr;
    aclrtMalloc(
        reinterpret_cast<void**>(&src_device), (PADDED_ELEMENT_COUNT) * sizeof(float), ACL_MEM_MALLOC_HUGE_FIRST);
    half* dst_device = nullptr;
    aclrtMalloc(
        reinterpret_cast<void**>(&dst_device), (PADDED_ELEMENT_COUNT * 2) * sizeof(half), ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(
        src_device, src.size() * sizeof(float), src.data(), src.size() * sizeof(float), ACL_MEMCPY_HOST_TO_DEVICE);
    asc_mul_scalar_float2half_rna_kernel<<<1, 0>>>(dst_device, src_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(
        output.data(), output.size() * sizeof(half), dst_device, output.size() * sizeof(half),
        ACL_MEMCPY_DEVICE_TO_HOST);
    bool passed = true;
    for (uint32_t i = 0; i < TOTAL_LENGTH * 2; ++i) {
        passed = passed && compare_data(std::vector<half>{output[i]}, std::vector<half>{golden[i]}, 1e-3);
    }
    std::cout << (passed ? "[Success] asc_mul_scalar_float2half_rna passed." :
                           "[Failed] asc_mul_scalar_float2half_rna failed.")
              << std::endl;
    aclrtFree(dst_device);
    aclrtFree(src_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
