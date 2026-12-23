---
okftype: reference.api
description: "按掩码将矢量数据寄存器中的int32_t元素转换为int16_t元素，支持饱和/非饱和模式，按 dst_pos 选择写入位置。"
tag:
  - roles: [compute]
  - operations: [conversion]
  - traits: [elementwise, saturation_mode]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/rounding_mode.md
    kind: related
    condition: "舍入与饱和模式说明"
version: ">=9.0.0"
version_changes: []
---
# asc_int322int16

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/asc_int322int16_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/reg_convert.h"`。

根据`mask`将`src`中的每个`int32_t`类型元素转换为`int16_t`类型，支持饱和/非饱和模式，结果写入`dst`。由于源操作数与目的操作数类型位宽比为2:1，写入数据时需要将一个`VL`大小的数据分为两部分，根据参数`dst_pos`选择写入`dst`索引为偶数的位置或奇数的位置。参考伪代码如下：

```python
# 位置判断仅用于说明接口语义，实际位置参数为编译期常量。
# VL表示矢量数据寄存器位宽，取值256字节。
def asc_int322int16(dst, src, mask, dst_pos):
    offset = 0 if dst_pos == ASC_POSITION_EVEN else 1
    for i in range(VL // 4):
        dst[2 * i] = 0
        dst[2 * i + 1] = 0
        if mask[i]:
            dst[2 * i + offset] = int16(src[i])  # int32 -> int16
```

关于舍入模式和饱和/非饱和模式的详细说明，请参见[舍入模式与饱和模式](rounding_mode.md)。

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```c
// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_int322int16<sat_mode>(vector_int16_t& dst,
                                                      vector_int32_t src,
                                                      vector_bool mask,
                                                      std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

__simd_callee__ inline void asc_int322int16<sat_mode>(vector_int16_t& dst,
                                                      vector_int32_t src,
                                                      vector_bool mask,
                                                      std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)

// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_int16_t asc_int322int16<sat_mode>(vector_int32_t src,
                                                                vector_bool mask,
                                                                std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

__simd_callee__ inline vector_int16_t asc_int322int16<sat_mode>(vector_int32_t src,
                                                                vector_bool mask,
                                                                std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)
```

**占位符说明如下：**

- `<sat_mode>`表示饱和/非饱和模式，为空时表示非饱和模式，取值为`_sat`时表示饱和模式。

### 函数原型典型示例

```c
// 非饱和模式，数据写入索引为偶数的位置
__simd_callee__ inline void asc_int322int16(vector_int16_t& dst,
                                            vector_int32_t src,
                                            vector_bool mask,
                                            std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| ------ | --------- | ------------------------------------------------------------------------------------------------------------------ |
| dst | 输出 | 目的操作数（矢量数据寄存器）。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 掩码寄存器，用于控制各元素是否参与计算。`mask`中与元素对应的比特位为1时，该元素参与计算；为0时，该元素不参与计算。 |
| dst_pos | 输入 | 位置选择标签（编译期标签分发，通过编译期重载选择对应实现），类型为`std::integral_constant<asc_position_mode, asc_position_mode::EVEN>`或`std::integral_constant<asc_position_mode, asc_position_mode::ODD>`。取`ASC_POSITION_EVEN`时选择将结果写入目的操作数索引为偶数的位置，其他位置清零；取`ASC_POSITION_ODD`时选择将结果写入目的操作数索引为奇数的位置，其他位置清零。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果的函数原型无返回值。
- 通过函数返回值输出结果的函数原型返回计算结果，返回值类型与对应引用输出函数原型中`dst`参数的类型一致（去除引用）。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 位置选择标签参数仅能使用编译期常量，编译器据此在编译期分发至对应的重载。
- 位置选择标签选择目的操作数的写入地址，其他位置清零。
- `src`与`dst`的数据类型需要与函数原型匹配。
- `mask`掩码位为0时，`dst`对应元素置0。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id9 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id9 -->

```c
#include <cstdint>
#include <iostream>
#include <vector>
#include "acl/acl.h"
#include "c_api/asc_simd.h"

namespace {
constexpr uint32_t REGISTER_BYTES = 256;
constexpr uint8_t MUTEX_ID = 0;

// Host按小端位表示构造输入和golden，不调用被测转换接口。
void write_bits(std::vector<uint8_t>& bytes, size_t offset, uint64_t value, size_t width)
{
    for (size_t j = 0; j < width; ++j) {
        bytes[offset + j] = static_cast<uint8_t>(value >> (8 * j));
    }
}

__simd_vf__ inline void convert(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input)
{
    vector_int32_t src;
    vector_int16_t dst;
    vector_bool mask = asc_create_mask_b32(PAT_ALL);
    // 先用不同于预期结果的0xa5填充目的寄存器；若转换调用未执行，结果检查应失败。
    asc_loadalign(dst, reinterpret_cast<__ubuf__ int16_t*>(output));
    asc_loadalign(src, reinterpret_cast<__ubuf__ int32_t*>(input));
    asc_int322int16(dst, src, mask, ASC_POSITION_EVEN);
    // 存储完整目的寄存器，同时核对未选中位置的清零行为。
    vector_bool store_mask = asc_create_mask_b8(PAT_ALL);
    asc_storealign(reinterpret_cast<__ubuf__ int16_t*>(output), dst, store_mask);
}

__global__ __vector__ void asc_int322int16_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    // 按API的非饱和策略截断，避免全局CAST饱和状态影响预期结果。
    const asc_override_strategy old_strategy = asc_get_saturation_strategy();
    asc_set_saturation_strategy(asc_override_strategy::USE_API);
    __ubuf__ uint8_t output_local[REGISTER_BYTES];
    __ubuf__ uint8_t input_local[REGISTER_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, REGISTER_BYTES);
    asc_copy_gm2ub_align(output_local, output, REGISTER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<convert>(output_local, input_local);
    asc_unlock(PIPE_V, MUTEX_ID);
    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, REGISTER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
    asc_set_saturation_strategy(old_strategy);
}
} // namespace

int main()
{
    std::vector<uint8_t> input(REGISTER_BYTES, 0);
    std::vector<uint8_t> golden(REGISTER_BYTES, 0);
    std::vector<uint8_t> output(REGISTER_BYTES, 0xa5);
    for (size_t i = 0; i < REGISTER_BYTES / 4; ++i) {
        const int64_t value = 0x11234 + i;
        write_bits(input, 4 * i, static_cast<uint64_t>(value), 4);
        write_bits(golden, 4 * i, static_cast<uint64_t>(value), 2);
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), REGISTER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), REGISTER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, REGISTER_BYTES, input.data(), REGISTER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, REGISTER_BYTES, output.data(), REGISTER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_int322int16_kernel<<<1, 0>>>(output_device, input_device);
    const bool synchronized = aclrtSynchronizeDevice() == ACL_SUCCESS;
    const bool copied = aclrtMemcpy(output.data(), REGISTER_BYTES, output_device, REGISTER_BYTES,
        ACL_MEMCPY_DEVICE_TO_HOST) == ACL_SUCCESS;
    const bool passed = synchronized && copied && output == golden;
    std::cout << (passed ? "[Success] asc_int322int16 passed." : "[Failed] asc_int322int16 failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
