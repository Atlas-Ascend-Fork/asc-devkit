---
okftype: reference.api
description: "比较各 32 字节 DataBlock 的首元素并检查 NaN 标志，将最小值和由块起始下标与块内索引相加得到的全局索引写入目的矢量的前两个元素，其余元素置零。"
tag:
  - roles: [compute]
  - operations: [minimum, reduction]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: requires
    condition: "矢量数据寄存器与掩码寄存器的类型定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "Reg 矢量计算 C API 通用约束"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_reduce/asc_datablock_reduce_min_stride.md
    kind: related
    condition: "生成包含块内极值、索引和 NaN 标志的输入布局"
version: ">=9.3.0"
version_changes: []
---
# asc_reduce_min_last_elem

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

头文件路径为：`"c_api/reg_compute/compute/reg_reduce.h"`。

从`src`的每个`DataBlock`（32字节）中取第0个元素（块首元素）进行比较，选出最小值。若多个块的块首元素均为最小值，则选择块号最小的块。

每个块的第1个元素以原始位模式存放块内索引，第2个元素的最低位存放`isNaN`标志。若某个块的`isNaN`为1，或其块首元素为NaN，则结果为NaN（饱和处理前），并选择满足任一条件且块号最小的块。可使用[asc_datablock_reduce_min_stride](asc_datablock_reduce_min_stride.md)生成这种布局的输入。

将结果值写入`dst`的第0个元素。将选中块的起始元素下标与其块内索引相加，得到全局索引，并以原始位模式写入`dst`的第1个元素。`dst`的其余元素置0。结果的存放方式如[图1](#fig-reduce-min-last-elem)所示。

**图1** asc_reduce_min_last_elem示意图<a id="fig-reduce-min-last-elem"></a>

![asc_reduce_min_last_elem示意图](../../../../figures/svg/asc_reduce_min_last_elem.drawio.svg)

参考伪代码（`apply_saturation`仅在写入结果值时按[约束说明](#约束说明)应用饱和规则，`enable_saturation`表示是否开启浮点饱和模式）：

```python
def asc_reduce_min_last_elem(src, dtype, enable_saturation):
    elements_per_block = 32 // sizeof(dtype)
    block_starts = range(0, len(src), elements_per_block)
    is_nan = False
    for base in block_starts:
        flag = read_uint_bits(src, base + 2) & 1
        if flag or isnan(src[base]):
            is_nan = True
            break
    if not is_nan:
        # min_key按数值比较，-0小于+0；并列时min保留第一个块。
        base = min(block_starts, key=lambda b: min_key(src[b]))
    local_index = read_uint_bits(src, base + 1)
    dst = [0] * len(src)
    value = float("nan") if is_nan else src[base]
    dst[0] = apply_saturation(value, dtype, enable_saturation)
    write_uint_bits(dst, 1, base + local_index)
    return dst
```

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```c
// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_reduce_min_last_elem(vector_<dtype> src)

// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_reduce_min_last_elem(vector_<dtype>& dst,
                                                     vector_<dtype> src)
```

### dtype支持数据类型

`dtype`取值为：`int16_t`、`uint16_t`、`half`、`int32_t`、`uint32_t`、`float`。

### 函数原型典型示例

```c
// 示例：对half矢量数据寄存器执行归约最小值
__simd_callee__ inline void asc_reduce_min_last_elem(vector_half& dst,
                                                     vector_half src)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| ------ | --------- | ---------------------------------------- |
| dst | 输出 | 目的操作数（矢量数据寄存器），存放归约值和全局索引。 |
| src | 输入 | 源操作数（矢量数据寄存器），按DataBlock存放块内归约结果。 |

矢量数据寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果：归约结果写入`dst`。
- 通过函数返回值返回结果：返回归约结果，类型为矢量数据寄存器，与`src`的数据类型一致。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 块内索引必须在`[0, 每块元素个数 - 1]`范围内。16位数据类型的取值范围为`[0, 15]`，32位数据类型的取值范围为`[0, 7]`。超出范围可能得到错误结果。
- 浮点饱和模式通过[asc_set_saturation_flag](../../spr/asc_set_saturation_flag.md)接口配置。对于`half`，饱和模式下，结果值为NaN时写为`+0`，为`+inf`或`-inf`时分别写为`+65504`或`-65504`；非饱和模式下不做上述转换。`float`的结果值不受该配置影响。饱和处理在选定块后执行，不改变选中的块或输出的全局索引。
- 浮点数比较时遵循`min(-0, +0) = -0`。

## 关键特性

**读取全局索引**：

全局索引从0开始，以原始位模式存放，不能将`dst`第1个元素的数值直接转换为整数。读取时，16位数据类型按`uint16_t`解释原始位，32位数据类型按`uint32_t`解释原始位。如果分多轮归约，每轮索引均相对当前源寄存器的起点，不包含该轮在原始数据中的偏移。

## 调用示例

将以下代码保存为`example.asc`后，可通过`bisheng`命令编译运行。其中，`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="960" id9 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-9201 && ./main
```
<!-- end id9 -->

以下示例先执行块内归约，再合并各块的结果，并分别读取每轮的归约值和索引。

```cpp
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <vector>

#include "c_api/asc_simd.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;
constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t TOTAL_LENGTH = 133;
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = PADDED_ELEMENT_COUNT * sizeof(float);

__simd_vf__ inline void compute(__ubuf__ float* dst, __ubuf__ float* src)
{
    uint32_t remaining = TOTAL_LENGTH;
    vector_bool store_mask = asc_create_mask_b32(PAT_ALL);
    for (uint32_t i = 0; i < REPEAT_COUNT; ++i) {
        const uint32_t offset = i * ELEMENTS_PER_REGISTER;
        vector_float src_reg, block_result, dst_reg;
        vector_bool mask = asc_update_mask_b32(remaining);
        asc_loadalign(src_reg, src + offset);
        // 第一级生成各块的最小值、块内索引和isNaN标志。
        asc_datablock_reduce_min_stride(block_result, src_reg, mask);
        // 第二级合并同一个寄存器内的各块结果。
        asc_reduce_min_last_elem(dst_reg, block_result);
        asc_storealign(dst + offset, dst_reg, store_mask);
    }
}

__global__ __vector__ void asc_reduce_min_last_elem_kernel(__gm__ float* dst, __gm__ float* src)
{
    asc_init();
    __ubuf__ float src_local[PADDED_ELEMENT_COUNT];
    __ubuf__ float dst_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src_local, src, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<compute>(dst_local, src_local);
    asc_unlock(PIPE_V, MUTEX_ID);
    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    // 尾部补齐区填入较小的值，验证第一级掩码能将其排除。
    std::vector<float> src(PADDED_ELEMENT_COUNT, -100.0f);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        src[i] = static_cast<float>(i % 16);
    }
    src[17] = src[25] = std::numeric_limits<float>::quiet_NaN();

    aclInit(nullptr);
    aclrtSetDevice(0);
    float* src_device = nullptr;
    float* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src_device, BUFFER_BYTES, src.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_reduce_min_last_elem_kernel<<<1, 0>>>(dst_device, src_device);
    aclrtSynchronizeDevice();
    std::vector<uint32_t> output(PADDED_ELEMENT_COUNT);
    aclrtMemcpy(output.data(), BUFFER_BYTES, dst_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    bool passed = true;
    for (uint32_t offset = 0; offset < TOTAL_LENGTH; offset += ELEMENTS_PER_REGISTER) {
        float expected = src[offset];
        uint32_t index = 0;
        for (uint32_t j = 1; j < ELEMENTS_PER_REGISTER && offset + j < TOTAL_LENGTH; ++j) {
            if (std::isnan(expected)) {
                break;
            }
            const float value = src[offset + j];
            if (std::isnan(value) || value < expected) {
                expected = value;
                index = j;
            }
        }
        // 只将第0个元素按float读取；第1个元素直接读取无符号整数位模式。
        float actual;
        std::memcpy(&actual, &output[offset], sizeof(actual));
        const bool value_matches = std::isnan(expected) ? std::isnan(actual) : actual == expected;
        passed = passed && value_matches && output[offset + 1] == index;
        for (uint32_t j = 2; j < ELEMENTS_PER_REGISTER; ++j) {
            passed = passed && output[offset + j] == 0;
        }
    }
    std::cout << (passed ? "[Success] asc_reduce_min_last_elem passed."
                         : "[Failed] asc_reduce_min_last_elem failed.") << std::endl;
    aclrtFree(dst_device);
    aclrtFree(src_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```

## 另见

| 接口 | 描述 |
| --- | --- |
| [asc_datablock_reduce_min_stride](asc_datablock_reduce_min_stride.md) | 对每个DataBlock独立归约，生成块内归约值、块内索引和`isNaN`标志，供本接口合并。 |
| [asc_reduce_min](asc_reduce_min.md) | 直接对原始源寄存器中参与计算的元素归约，不要求输入预先按块存放归约结果。 |
