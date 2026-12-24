---
okftype: reference.api
description: "按索引寄存器把源矢量寄存器元素分散搬出到UB，掩码为1的元素写入对应索引位置、为0则保留目的地址原数据，目的为b8类型时仅偶数位置源元素有效。"
tag:
  - roles: [data_movement]
  - operations: [scatter]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: related
    condition: "正文据此说明矢量数据寄存器与掩码寄存器"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: related
    condition: "正文据此引用 Reg 矢量计算通用约束"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_sync/asc_mem_bar.md
    kind: related
    condition: "与其他指令存在数据依赖时插入同步指令串行化"
version: ">=9.0.0"
version_changes:
  - since: "9.1.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "新增9组目的UB地址在前、源矢量寄存器在后的重载（int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float），CANN 9.1.0 Release Notes 逐项记载；本页函数原型即该组重载，include/c_api/reg_compute/scatter/ub_scatter.h 中9条 @override_id 与之一一对应。原「源矢量寄存器在前、目的UB地址在后」的重载在 9.1.0 进入废弃期，其说明与原型由 deprecated_interface/asc_scatter_deprecated.md 承载，故不在本页重复登记 deprecated 事件。"
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增 Ascend 960DT 系列产品支持（架构 9201）。"
---
# asc_scatter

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/scatter/asc_scatter_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/scatter/ub_scatter.h"`。

根据索引寄存器中的索引值，将源矢量数据寄存器中的元素分散搬出到Unified Buffer（UB）。`mask`用于指示参与搬出的元素，掩码为1的源元素写入`dst`中对应索引位置，掩码为0的源元素不写入目的地址，保留目的地址原数据。搬运过程中数据格式与内容保持不变。

分散搬出过程如下图所示。

**图1** 分散搬出数据

![](../../../../figures/reg_scatter.png)

本接口为Reg矢量搬运接口，仅在AIV上生效。

## 函数原型

```c
// 占位符形式
__simd_callee__ inline void asc_scatter(__ubuf__ <dtype>* dst,
                                        vector_<dtype> src,
                                        vector_<index_dtype> index,
                                        vector_bool mask)
```

### dtype支持数据类型

<!-- npu="960" id9 -->
**表1** Ascend 960DT系列产品dtype和index_dtype对应关系

| dtype | index_dtype |
|---|---|
| `int8_t` | `uint16_t` |
| `uint8_t` | `uint16_t` |
| `fp8_e8m0_t` | `uint16_t`|
| `fp8_e6m2_t` | `uint16_t`|
| `int16_t` | `uint16_t` |
| `uint16_t` | `uint16_t` |
| `half` | `uint16_t` |
| `bfloat16_t` | `uint16_t` |
| `int32_t` | `uint32_t` |
| `uint32_t` | `uint32_t` |
| `float` | `uint32_t` |

<!-- end id9 -->

<!-- npu="950" id10 -->
**表2** Ascend 950PR&950DT系列产品dtype和index_dtype对应关系

| dtype | index_dtype |
|---|---|
| `int8_t` | `uint16_t` |
| `uint8_t` | `uint16_t` |
| `fp8_e8m0_t` | `uint16_t`|
| `int16_t` | `uint16_t` |
| `uint16_t` | `uint16_t` |
| `half` | `uint16_t` |
| `bfloat16_t` | `uint16_t` |
| `int32_t` | `uint32_t` |
| `uint32_t` | `uint32_t` |
| `float` | `uint32_t` |

<!-- end id10 -->
### 函数原型典型示例

```c
__simd_callee__ inline void asc_scatter(__ubuf__ int8_t* dst,
                                        vector_int8_t src,
                                        vector_uint16_t index,
                                        vector_bool mask)
```

## 参数说明

**表3** 参数说明

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst | 输出 | 目的操作数在UB中的起始地址，类型为`__ubuf__ <dtype>*`，起始地址需32字节对齐。 |
| src | 输入 | 源操作数（矢量数据寄存器），数据类型须与`dst`指向的数据类型一致。 |
| index | 输入 | 数据索引（矢量数据寄存器），单位为元素。 |
| mask | 输入 | 源操作数掩码（掩码寄存器），用于指示在计算过程中哪些元素参与搬运。对应位置为1时参与计算，为0时不参与计算，保留目的地址原数据。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

无

## 约束说明

### 通用约束

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 源操作数和索引为矢量数据寄存器，目的操作数为UB地址。
- `dst`起始地址需32字节对齐。
<!-- npu="960" id11 -->
- 针对Ascend 960DT系列产品，UB总容量为384KB，用户可用容量随编译选项与编程场景变化（默认预留6KB SIMD VF栈和2KB Ascend C预留空间，可用376KB；SIMD与SIMT混合编程时再划分32KB～128KB作为Data Cache，可用容量进一步减少）。`index`索引后的实际写入地址不可超过实际可用容量。
<!-- end id11 -->

<!-- npu="950" id12 -->
- 针对Ascend 950PR&950DT系列产品，UB总容量为256KB，用户可用容量随编译选项与编程场景变化（默认预留6KB SIMD VF栈和2KB Ascend C预留空间，可用248KB；SIMD与SIMT混合编程时再划分32KB～128KB作为Data Cache，可用容量进一步减少）。`index`索引后的实际写入地址不可超过实际可用容量。
<!-- end id12 -->
- 如果本指令与其他指令存在数据依赖，需要插入同步指令[asc_mem_bar](../reg_sync/asc_mem_bar.md)，保证多个指令串行化，防止出现异常数据。

### 分散搬出约束

- `mask`比特位为0的源元素不参与搬运，其对应目的地址中的原数据保持不变。
- 当`dst`为`int8_t`或`uint8_t`数据类型时，源操作数中仅偶数位置的元素有效，即`src`中位置为0、2、4、...、252、254的元素会被分散搬出到目的操作数中。
- `index`中的有效索引值必须唯一。若存在重复的有效索引值，系统仅保留其中一个索引值对应的数据，其余数据将被忽略，且无法确定具体保留的数据。
- `index`索引后的实际写入地址需落在UB有效地址范围内。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id13 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id13 -->

```c
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;

constexpr uint32_t ELEMENTS_PER_REGISTER = 128;
constexpr uint32_t ELEMENT_COUNT = 133;
constexpr uint32_t REPEAT_TIMES = 3;
// 掩码不限制asc_loadalign的读取范围，输入和索引均按完整寄存器块分配。
constexpr uint32_t INPUT_CAPACITY =
    ((ELEMENT_COUNT + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER) * ELEMENTS_PER_REGISTER;
// 每行存储跨度为144个uint16_t元素。
constexpr uint32_t ALIGNMENT_ELEMENTS = 32 / sizeof(uint16_t);
constexpr uint32_t OUTPUT_STRIDE =
    ((ELEMENT_COUNT + ALIGNMENT_ELEMENTS - 1) / ALIGNMENT_ELEMENTS) * ALIGNMENT_ELEMENTS;
constexpr uint32_t OUTPUT_COUNT = REPEAT_TIMES * OUTPUT_STRIDE;
constexpr uint16_t SENTINEL = 0xffff;
constexpr uint32_t INPUT_BYTES = INPUT_CAPACITY * sizeof(uint16_t);
constexpr uint32_t OUTPUT_BYTES = OUTPUT_COUNT * sizeof(uint16_t);

__simd_vf__ inline void scatter_vf(
    __ubuf__ uint16_t* output, __ubuf__ uint16_t* input, __ubuf__ uint16_t* indices, uint32_t total_length,
    uint32_t one_repeat_size, uint32_t output_stride, uint16_t row_count, uint16_t full_repeats,
    uint16_t has_tail, uint32_t tail_offset, uint32_t tail_count)
{
    vector_uint16_t src;
    vector_uint16_t index;
    const auto full_mask = asc_create_mask_b16(PAT_ALL);
    for (uint16_t repeat = 0; repeat < row_count; ++repeat) {
        for (uint16_t i = 0; i < full_repeats; ++i) {
            // 输入和索引按内层块步长读取，每行重新遍历。
            const addr_reg input_addr = asc_update_addr_reg_b16(one_repeat_size);
            asc_loadalign(src, input, input_addr);
            asc_loadalign(index, indices, input_addr);
            // 目的地址由行起点和块内偏移确定。
            asc_scatter(output + repeat * output_stride + i * one_repeat_size, src, index, full_mask);
        }
        for (uint16_t i = 0; i < has_tail; ++i) {
            uint32_t remaining_length = tail_count;
            const auto mask = asc_update_mask_b16(remaining_length);
            asc_loadalign(src, input + tail_offset);
            asc_loadalign(index, indices + tail_offset);
            asc_scatter(output + repeat * output_stride + tail_offset, src, index, mask);
        }
    }
}

__global__ __vector__ void asc_scatter_kernel(__gm__ uint16_t* output, __gm__ uint16_t* input, __gm__ uint16_t* indices)
{
    asc_init();
    __ubuf__ uint16_t output_local[OUTPUT_COUNT];
    __ubuf__ uint16_t input_local[INPUT_CAPACITY];
    __ubuf__ uint16_t index_local[INPUT_CAPACITY];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(output_local, output, OUTPUT_BYTES);
    asc_copy_gm2ub_align(input_local, input, INPUT_BYTES);
    asc_copy_gm2ub_align(index_local, indices, INPUT_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    constexpr uint32_t one_repeat_size = asc_get_vf_len() / sizeof(uint16_t);
    constexpr uint32_t repeat_count = AscendC::Std::ceil_div(ELEMENT_COUNT, one_repeat_size);
    const uint16_t repeat_time = static_cast<uint16_t>(repeat_count);
    const uint16_t row_count = static_cast<uint16_t>(REPEAT_TIMES);
    const uint16_t full_repeats = static_cast<uint16_t>(ELEMENT_COUNT / one_repeat_size);
    const uint32_t tail_count = ELEMENT_COUNT % one_repeat_size;
    const uint16_t has_tail = static_cast<uint16_t>(tail_count != 0);
    const uint32_t tail_offset = ELEMENT_COUNT - tail_count;
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<scatter_vf>(
        output_local, input_local, index_local, ELEMENT_COUNT, one_repeat_size, OUTPUT_STRIDE, row_count,
        full_repeats, has_tail, tail_offset, tail_count);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, OUTPUT_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint16_t> input(INPUT_CAPACITY, 0);
    std::vector<uint16_t> indices(INPUT_CAPACITY, 0);
    std::vector<uint16_t> output(OUTPUT_COUNT, SENTINEL);
    for (uint32_t i = 0; i < ELEMENT_COUNT; ++i) {
        input[i] = static_cast<uint16_t>(i + 1);
        const uint32_t block_count =
            (i < ELEMENTS_PER_REGISTER) ? ELEMENTS_PER_REGISTER : ELEMENT_COUNT - ELEMENTS_PER_REGISTER;
        indices[i] = static_cast<uint16_t>((i * 3) % block_count);
    }

    if (aclInit(nullptr) != ACL_SUCCESS || aclrtSetDevice(0) != ACL_SUCCESS)
        return 1;
    uint16_t* input_device = nullptr;
    uint16_t* index_device = nullptr;
    uint16_t* output_device = nullptr;
    if (aclrtMalloc(reinterpret_cast<void**>(&input_device), INPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST) != ACL_SUCCESS ||
        aclrtMalloc(reinterpret_cast<void**>(&index_device), INPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST) != ACL_SUCCESS ||
        aclrtMalloc(reinterpret_cast<void**>(&output_device), OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST) != ACL_SUCCESS) {
        return 1;
    }
    if (aclrtMemcpy(input_device, INPUT_BYTES, input.data(), INPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE) != ACL_SUCCESS ||
        aclrtMemcpy(index_device, INPUT_BYTES, indices.data(), INPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE) != ACL_SUCCESS ||
        aclrtMemcpy(output_device, OUTPUT_BYTES, output.data(), OUTPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE) !=
            ACL_SUCCESS) {
        return 1;
    }

    asc_scatter_kernel<<<1, 0>>>(output_device, input_device, index_device);
    if (aclrtSynchronizeDevice() != ACL_SUCCESS ||
        aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST) !=
            ACL_SUCCESS) {
        return 1;
    }

    bool passed = true;
    for (uint32_t repeat = 0; repeat < REPEAT_TIMES && passed; ++repeat) {
        for (uint32_t i = 0; i < ELEMENT_COUNT; ++i) {
            const uint16_t expected = input[i];
            const uint32_t block_offset = (i / ELEMENTS_PER_REGISTER) * ELEMENTS_PER_REGISTER;
            const uint32_t position = repeat * OUTPUT_STRIDE + block_offset + indices[i];
            if (output[position] != expected) {
                std::cerr << "Mismatch at output[" << position << "]: expected " << expected << ", actual "
                          << output[position] << std::endl;
                passed = false;
                break;
            }
        }
        // 尾轮仅写有效的5个元素，行尾对齐填充区必须保持哨兵值。
        for (uint32_t i = ELEMENT_COUNT; i < OUTPUT_STRIDE && passed; ++i) {
            const uint32_t position = repeat * OUTPUT_STRIDE + i;
            if (output[position] != SENTINEL) {
                std::cerr << "Padding overwritten at output[" << position << "]" << std::endl;
                passed = false;
            }
        }
    }

    aclrtFree(input_device);
    aclrtFree(index_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    std::cout << (passed ? "[Success] asc_scatter passed." : "[Failed] asc_scatter failed.") << std::endl;
    return passed ? 0 : 1;
}
```
