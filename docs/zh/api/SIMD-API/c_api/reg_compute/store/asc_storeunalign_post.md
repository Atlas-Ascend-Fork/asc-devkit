---
okftype: reference.api
description: "把非对齐寄存器中暂存的尾块写入UB用于连续非对齐搬出收尾，提供立即数偏移与地址寄存器偏移两种模式。"
tag:
  - roles: [data_movement]
  - operations: [store]
  - traits: [unaligned_transfer]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: related
    condition: "正文据此说明矢量数据寄存器与非对齐寄存器"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: related
    condition: "正文据此引用 Reg 矢量计算通用约束"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_addr_reg/asc_update_addr_reg.md
    kind: related
    condition: "地址寄存器偏移模式必须先调用它生成偏移"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_sync/asc_mem_bar.md
    kind: related
    condition: "与其他指令存在数据依赖时插入同步指令串行化"
version: ">=9.0.0"
version_changes:
  - since: "9.1.0"
    kind: capability_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增 int4b_t、vector_int4x2_t 数据重载：CANN 9.1.0 Release Notes 明确列出 asc_storeunalign_post 新增低精度重载，对应正文 dtype 列表中的 int4b_t。"
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增 Ascend 960DT 系列产品支持（架构 9201）。"
---
# asc_storeunalign_post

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/store/asc_storeunalign_post_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/store/storeunalign.h"`。

将非对齐寄存器中暂存的尾块写入Unified Buffer（UB），用于连续非对齐搬运收尾。本接口提供以下两种模式：

- **立即数偏移搬出模式**：通过立即数指定相对目的起始地址的偏移，单位为元素。对于`int4b_t`、`fp4x2_e2m1_t`和`fp4x2_e1m2_t`，每个存储单元占1个字节，包含两个4 bit值，`offset`以该存储单元为单位。用户可选择手动更新偏移或更新目的地址，用于配合前序非对齐搬出接口[asc_storeunalign](asc_storeunalign.md)或[asc_storeunalign_postupdate掩码寄存器搬出模式](asc_storeunalign_postupdate.md)收尾。
- **地址寄存器偏移搬出模式**：通过地址寄存器指定相对目的起始地址的偏移，常用于Hardware Loop内偏移随循环计数变化的搬出场景。需要与[asc_update_addr_reg](../reg_addr_reg/asc_update_addr_reg.md)配合使用。用于配合前序非对齐搬出接口[asc_storeunalign_postupdate地址寄存器偏移搬出模式](asc_storeunalign_postupdate.md)收尾。

本接口为Reg矢量搬运接口，仅在AIV上生效。

## 函数原型

### 立即数偏移搬出模式

```c
// 占位符形式
__simd_callee__ inline void asc_storeunalign_post(__ubuf__ <dtype>* dst,
                                                  vector_store_unalign src,
                                                  int32_t offset)
```

#### dtype支持数据类型

<!-- npu="960" id9 -->
Ascend 960DT系列产品支持的数据类型如下：
`dtype`取值为：`int4b_t`、`int8_t`、`uint8_t`、`fp4x2_e2m1_t`、`fp4x2_e1m2_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e6m2_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`、`int64_t`。
<!-- end id9 -->

<!-- npu="950" id10 -->
Ascend 950PR&950DT系列产品支持的数据类型如下：
`dtype`取值为：`int4b_t`、`int8_t`、`uint8_t`、`fp4x2_e2m1_t`、`fp4x2_e1m2_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`、`int64_t`。
<!-- end id10 -->

#### 函数原型典型示例

```c
__simd_callee__ inline void asc_storeunalign_post(__ubuf__ uint8_t* dst,
                                                  vector_store_unalign src,
                                                  int32_t offset)
```

### 地址寄存器偏移搬出模式

```c
// 占位符形式
__simd_callee__ inline void asc_storeunalign_post(__ubuf__ <dtype>* dst,
                                                  vector_store_unalign src,
                                                  addr_reg offset)
```

#### dtype支持数据类型

<!-- npu="960" id11 -->
Ascend 960DT系列产品支持的数据类型如下：
`dtype`取值为：`int4b_t`、`int8_t`、`uint8_t`、`fp4x2_e2m1_t`、`fp4x2_e1m2_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e6m2_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`、`int64_t`。
<!-- end id11 -->

<!-- npu="950" id12 -->
Ascend 950PR&950DT系列产品支持的数据类型如下：
`dtype`取值为：`int4b_t`、`int8_t`、`uint8_t`、`fp4x2_e2m1_t`、`fp4x2_e1m2_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`、`int64_t`。
<!-- end id12 -->

#### 函数原型典型示例

```c
__simd_callee__ inline void asc_storeunalign_post(__ubuf__ uint8_t* dst,
                                                  vector_store_unalign src,
                                                  addr_reg offset)
```

## 参数说明

### 立即数偏移搬出模式

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst | 输出 | 目的操作数在UB中的基地址，类型为`__ubuf__ <dtype>*`。地址无需32字节对齐，但须按`sizeof(dtype)`字节对齐。 |
| src | 输入 | 非对齐寄存器，类型为`vector_store_unalign`，长度为32字节。须与前序主搬出接口使用同一个寄存器。 |
| offset | 输入 | 目的操作数结束地址的偏移，类型为`int32_t`，单位为元素。对于`int4b_t`、`fp4x2_e2m1_t`和`fp4x2_e1m2_t`，每个存储单元占1个字节，包含两个4 bit值，`offset`以该存储单元为单位。 |

### 地址寄存器偏移搬出模式

**表2** 参数说明

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst | 输出 | 目的操作数在UB中的基地址，类型为`__ubuf__ <dtype>*`。地址无需32字节对齐，但须按`sizeof(dtype)`字节对齐。 |
| src | 输入 | 非对齐寄存器，类型为`vector_store_unalign`，长度为32字节。须与前序主搬出接口使用同一个寄存器。 |
| offset | 输入 | 目的操作数结束地址的偏移，类型为`addr_reg`。须与前序主搬出接口使用同一个寄存器。对于`int4b_t`、`fp4x2_e2m1_t`和`fp4x2_e1m2_t`，每个存储单元占1个字节，包含两个4 bit值，该偏移以该存储单元为单位。 |

非对齐寄存器和地址寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

无

## 约束说明

### 通用约束

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 需要保证目的操作数的地址加上`offset`对应的偏移地址，访问范围须位于实际可用UB范围内。
- 该接口中的目的地址不需要32B对齐，但数据类型为`dtype`的`dst`需要`sizeof(dtype)`字节对齐。
<!-- npu="960" id13 -->
- 针对Ascend 960DT系列产品，UB总容量为384KB，用户可用容量随编译选项与编程场景变化（默认预留6KB SIMD VF栈+2KB Ascend C预留，可用376KB；SIMD+SIMT混编时再划分32KB~128KB作Data Cache，可用容量进一步减少）。目的操作数地址不可超过实际可用容量，否则会报错。
<!-- end id13 -->

<!-- npu="950" id14 -->
- 针对Ascend 950PR&950DT系列产品，UB总容量为256KB，用户可用容量随编译选项与编程场景变化（默认预留6KB SIMD VF栈+2KB Ascend C预留，可用248KB；SIMD+SIMT混编时再划分32KB~128KB作Data Cache，可用容量进一步减少）。目的操作数地址不可超过实际可用容量，否则会报错。
<!-- end id14 -->
- 如果本指令与其他指令存在数据依赖，需要插入同步指令[asc_mem_bar](../reg_sync/asc_mem_bar.md)，保证多个指令串行化，防止出现异常数据。

### 立即数偏移搬出模式

- 与[asc_storeunalign](asc_storeunalign.md)或[asc_storeunalign_postupdate](asc_storeunalign_postupdate.md)的**掩码寄存器搬出模式**配套使用，需要复用同一个`src`。
- 需要保证目的地址加上偏移后的地址，等于[asc_storeunalign](asc_storeunalign.md)或[asc_storeunalign_postupdate](asc_storeunalign_postupdate.md)的**掩码寄存器搬出模式**搬运的结束地址，否则无法正确收尾。

### 地址寄存器偏移搬出模式

- 与[asc_storeunalign_postupdate](asc_storeunalign_postupdate.md)的**地址寄存器偏移搬出模式**配套使用，需要复用同一个非对齐寄存器`src`及地址寄存器。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id15 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id15 -->

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;

constexpr uint32_t ELEMENTS_PER_REGISTER = 256;
constexpr uint32_t DATA_BYTES = 260 * sizeof(uint8_t);
// 统一记录实际处理长度，用于计算迭代次数并限制尾轮的有效范围。
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint8_t);
// 按单轮处理能力向上取整，确保非整寄存器长度的尾块也被处理。
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// 按完整寄存器块扩展UB容量，避免尾轮整寄存器访问越界；有效范围仍由掩码控制。
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t START_OFFSET = 8;
constexpr uint32_t OUTPUT_BYTES = START_OFFSET + TOTAL_LENGTH;
constexpr uint32_t PADDED_OUTPUT_BYTES = START_OFFSET + PADDED_ELEMENT_COUNT + 32;

__simd_vf__ inline void storeunalign_post_vf(
    __ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint16_t one_repeat_size, uint16_t full_repeats,
    uint16_t has_tail, uint32_t tail_offset, uint32_t tail_count)
{
    vector_store_unalign unalign_reg;
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const uint32_t offset = uint32_t(i) * one_repeat_size;
        const addr_reg input_offset = asc_update_addr_reg_b8(one_repeat_size);
        vector_uint8_t src;
        asc_loadalign(src, input, input_offset);
        asc_storeunalign(output + START_OFFSET + offset, unalign_reg, src, one_repeat_size);
        asc_storeunalign_post(output + START_OFFSET + offset, unalign_reg, one_repeat_size);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        vector_uint8_t src;
        asc_loadalign(src, input + tail_offset);
        asc_storeunalign(output + START_OFFSET + tail_offset, unalign_reg, src, tail_count);
        asc_storeunalign_post(output + START_OFFSET + tail_offset, unalign_reg, tail_count);
    }
}

__global__ __vector__ void storeunalign_post_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    const uint16_t one_repeat_size = asc_get_vf_len() / sizeof(uint8_t);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint32_t tail_count = TOTAL_LENGTH % one_repeat_size;
    const uint16_t has_tail = tail_count != 0;
    const uint32_t tail_offset = TOTAL_LENGTH - tail_count;

    asc_init();
    __ubuf__ uint8_t output_local[PADDED_OUTPUT_BYTES];
    __ubuf__ uint8_t input_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, PADDED_ELEMENT_COUNT);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<storeunalign_post_vf>(
        output_local, input_local, one_repeat_size, full_repeats, has_tail, tail_offset, tail_count);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, OUTPUT_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint8_t> input(PADDED_ELEMENT_COUNT, 0);
    std::vector<uint8_t> output(OUTPUT_BYTES, 0);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i)
        input[i] = static_cast<uint8_t>((i % 251) + 1);
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), PADDED_ELEMENT_COUNT, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, PADDED_ELEMENT_COUNT, input.data(), PADDED_ELEMENT_COUNT, ACL_MEMCPY_HOST_TO_DEVICE);
    storeunalign_post_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    bool passed = true;
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i)
        passed = passed && output[START_OFFSET + i] == input[i];
    std::cout << (passed ? "[Success] asc_storeunalign_post completed." :
                           "[Failed] asc_storeunalign_post output mismatch.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
