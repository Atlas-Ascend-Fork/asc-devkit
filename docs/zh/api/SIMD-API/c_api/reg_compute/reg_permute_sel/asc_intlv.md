---
okftype: reference.api
description: "将两个矢量或掩码寄存器交织，分别输出低半和高半的结果。Ascend 960DT 还可用 asc_intlv_half_low 或 asc_intlv_half_high 单独输出其中一半。"
tag:
  - roles: [compute]
  - operations: [interleave]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: requires
    condition: "矢量数据寄存器与掩码寄存器的类型定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "Reg 矢量计算 C API 通用约束"
version: ">=9.0.0"
version_changes:
  - since: "9.2.0"
    kind: header_reorganized
    scope: "page"
    scope_basis: kind_default
    note: "声明位置由 include/c_api/reg_compute/reg_vector.h（9.1.0 及更早）统一到 include/c_api/reg_compute/compute/reg_permute_sel.h（9.2.0 起）；本页只有引用输出形式，无返回值重载增减。"
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增 Ascend 960DT 系列产品支持（架构 9201）。"
---
# asc_intlv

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_permute_sel/asc_intlv_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/compute/reg_permute_sel.h"`。

将两个源操作数矢量数据寄存器中的数据交织后分别写入两个目的矢量数据寄存器。根据操作数类型，本接口提供两种功能模式：

- **操作数为矢量数据寄存器：** 以元素为单位进行交织。`src0`和`src1`前半部分的元素依次交替写入`dst0`，后半部分的元素依次交替写入`dst1`。以`int8_t`类型为例，交织过程如下图所示。
- **操作数为掩码寄存器：** 根据接口后缀指定的粒度进行交织。`asc_intlv_b8`以1bit为一组，`asc_intlv_b16`以2bit为一组，`asc_intlv_b32`以4bit为一组。

**图 1** int8_t类型交织过程<a id="fig-intlv"></a>

![](../../../../figures/asc_intlv.png)

<!-- npu="960" id9 -->
Ascend 960DT系列产品额外支持 asc_intlv_half_low 和 asc_intlv_half_high 接口，提供单输出dst：

- asc_intlv_half_low的输出dst等价于asc_intlv输出的dst0，即对src0和src1的低一半元素进行交织，对应[图1](#fig-intlv)中的lower part。
- asc_intlv_half_high的输出dst等价于asc_intlv输出的dst1，即对src0和src1的高一半元素进行交织，对应[图1](#fig-intlv)中的higher part。
<!-- end id9 -->

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

### 矢量数据寄存器交织模式

```c
// 占位符形式
__simd_callee__ inline void asc_intlv(vector_<dtype>& dst0,
                                      vector_<dtype>& dst1,
                                      vector_<dtype> src0,
                                      vector_<dtype> src1)
```

<!-- npu="960" id10 -->
```c
// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_intlv_half_low(vector_<dtype> src0,
                                                         vector_<dtype> src1)

// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_intlv_half_low(vector_<dtype>& dst,
                                               vector_<dtype> src0,
                                               vector_<dtype> src1)

// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_intlv_half_high(vector_<dtype> src0,
                                                          vector_<dtype> src1)

// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_intlv_half_high(vector_<dtype>& dst,
                                                vector_<dtype> src0,
                                                vector_<dtype> src1)
```
<!-- end id10 -->

#### dtype支持数据类型

<!-- npu="950" id11 -->
Ascend 950PR&950DT系列产品的`dtype`取值为：`int8_t`、`uint8_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`。
<!-- end id11 -->

<!-- npu="960" id12 -->
Ascend 960DT系列产品的`dtype`取值为：`int8_t`、`uint8_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e6m2_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`。
<!-- end id12 -->

#### 函数原型典型示例

```c
__simd_callee__ inline void asc_intlv(vector_int8_t& dst0,
                                      vector_int8_t& dst1,
                                      vector_int8_t src0,
                                      vector_int8_t src1)
```

### 掩码寄存器交织模式

```c
__simd_callee__ inline void asc_intlv_b8(vector_bool& dst0,
                                         vector_bool& dst1,
                                         vector_bool src0,
                                         vector_bool src1)
__simd_callee__ inline void asc_intlv_b16(vector_bool& dst0,
                                          vector_bool& dst1,
                                          vector_bool src0,
                                          vector_bool src1)
__simd_callee__ inline void asc_intlv_b32(vector_bool& dst0,
                                          vector_bool& dst1,
                                          vector_bool src0,
                                          vector_bool src1)
```

<!-- npu="960" id13 -->
```c
// 通过函数返回值返回结果
__simd_callee__ inline vector_bool asc_intlv_half_low_b8(vector_bool src0, vector_bool src1)
__simd_callee__ inline vector_bool asc_intlv_half_low_b16(vector_bool src0, vector_bool src1)
__simd_callee__ inline vector_bool asc_intlv_half_low_b32(vector_bool src0, vector_bool src1)

// 通过引用参数输出结果
__simd_callee__ inline void asc_intlv_half_low_b8(vector_bool& dst, vector_bool src0, vector_bool src1)
__simd_callee__ inline void asc_intlv_half_low_b16(vector_bool& dst, vector_bool src0, vector_bool src1)
__simd_callee__ inline void asc_intlv_half_low_b32(vector_bool& dst, vector_bool src0, vector_bool src1)

// 通过函数返回值返回结果
__simd_callee__ inline vector_bool asc_intlv_half_high_b8(vector_bool src0, vector_bool src1)
__simd_callee__ inline vector_bool asc_intlv_half_high_b16(vector_bool src0, vector_bool src1)
__simd_callee__ inline vector_bool asc_intlv_half_high_b32(vector_bool src0, vector_bool src1)

// 通过引用参数输出结果
__simd_callee__ inline void asc_intlv_half_high_b8(vector_bool& dst, vector_bool src0, vector_bool src1)
__simd_callee__ inline void asc_intlv_half_high_b16(vector_bool& dst, vector_bool src0, vector_bool src1)
__simd_callee__ inline void asc_intlv_half_high_b32(vector_bool& dst, vector_bool src0, vector_bool src1)
```
<!-- end id13 -->

## 参数说明

### 矢量数据寄存器交织模式

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst0 | 输出 | 目的操作数（矢量数据寄存器），用于保存交织后的低半部分数据。数据类型须与`src0`、`src1`一致。 |
| dst1 | 输出 | 目的操作数（矢量数据寄存器），用于保存交织后的高半部分数据。数据类型须与`src0`、`src1`一致。 |
| src0 | 输入 | 源操作数（矢量数据寄存器）。 |
| src1 | 输入 | 源操作数（矢量数据寄存器）。数据类型须与`src0`一致。 |

### 掩码寄存器交织模式

**表2** 参数说明

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst0 | 输出 | 目的操作数（掩码寄存器），用于保存交织后的低半部分数据。 |
| dst1 | 输出 | 目的操作数（掩码寄存器），用于保存交织后的高半部分数据。 |
| src0 | 输入 | 源操作数（掩码寄存器）。 |
| src1 | 输入 | 源操作数（掩码寄存器）。 |

<!-- npu="960" id14 -->
>[!NOTE] 说明
> asc_intlv_half_low中的dst与上表中的dst0的含义相同，asc_intlv_half_high中的dst与上表中的dst1含义相同。
<!-- end id14 -->

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

<!-- npu="960" id15 -->
通过函数返回值返回结果的函数原型返回交织结果，返回值类型与`src0`、`src1`一致。
<!-- end id15 -->

## 约束说明

### 通用约束

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 源操作数和目的操作数为矢量数据寄存器或掩码寄存器。
<!-- npu="960" id16 -->
- `asc_intlv` 接口在Ascend 960DT系列产品上硬件指令已下线，改用软仿实现；软仿会额外占用 1 个矢量寄存器。若该开销使寄存器用量超出硬件上限，编译器会改用 UB 溢出保证功能，性能下降；溢出量超过 6KB 时编译失败。请预留寄存器余量。
<!-- end id16 -->

### 寄存器约束

- `src0`和`src1`可以为同一个矢量数据寄存器或掩码寄存器。
- `dst0`和`dst1`不能为同一个矢量数据寄存器或掩码寄存器。
- 源操作数和目的操作数可以使用同一个矢量数据寄存器或掩码寄存器，例如`asc_intlv(src0, src1, src0, src1)`。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id19 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id19 -->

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
constexpr uint32_t MAX_LENGTH = 641;
constexpr uint8_t OUTPUT_SENTINEL = 0xA5;
// 缓冲区容量按完整寄存器块向上取整。
constexpr uint32_t PADDED_ELEMENT_COUNT =
    ((MAX_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER) * ELEMENTS_PER_REGISTER;
constexpr uint32_t HALF_COUNT = ELEMENTS_PER_REGISTER / 2;
constexpr uint32_t PADDED_BUFFER_BYTES = PADDED_ELEMENT_COUNT * sizeof(uint8_t);

__simd_vf__ inline void intlv_vf(__ubuf__ uint8_t* output0, __ubuf__ uint8_t* output1, __ubuf__ uint8_t* input0,
    __ubuf__ uint8_t* input1, uint32_t one_repeat_size, uint16_t full_repeats, uint16_t has_tail, uint32_t tail_offset,
    uint32_t tail_output0_length, uint32_t tail_output1_length)
{
    vector_uint8_t src0, src1, dst0, dst1;
    const auto full_mask = asc_create_mask_b8(PAT_ALL);
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg offset = asc_update_addr_reg_b8(one_repeat_size);
        asc_loadalign(src0, input0, offset);
        asc_loadalign(src1, input1, offset);
        asc_intlv(dst0, dst1, src0, src1);
        asc_storealign(output0, dst0, offset, full_mask);
        asc_storealign(output1, dst1, offset, full_mask);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        uint32_t output0_length = tail_output0_length;
        uint32_t output1_length = tail_output1_length;
        const auto output0_mask = asc_update_mask_b8(output0_length);
        const auto output1_mask = asc_update_mask_b8(output1_length);
        asc_loadalign(src0, input0 + tail_offset);
        asc_loadalign(src1, input1 + tail_offset);
        asc_intlv(dst0, dst1, src0, src1);
        asc_storealign(output0 + tail_offset, dst0, output0_mask);
        asc_storealign(output1 + tail_offset, dst1, output1_mask);
    }
}

__global__ __vector__ void asc_intlv_kernel(
    __gm__ uint8_t* output0, __gm__ uint8_t* output1, __gm__ uint8_t* input0, __gm__ uint8_t* input1,
    uint32_t total_length)
{
    const uint32_t one_repeat_size = asc_get_vf_len() / sizeof(uint8_t);
    const uint32_t full_repeats_wide = total_length / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint32_t tail_count = total_length % one_repeat_size;
    const uint16_t has_tail = tail_count != 0;
    const uint32_t tail_offset = total_length - tail_count;
    const uint32_t half_count = one_repeat_size / 2;
    const uint32_t tail_output0_length = tail_count < half_count ? tail_count * 2 : one_repeat_size;
    const uint32_t tail_output1_length = tail_count > half_count ? (tail_count - half_count) * 2 : 0;

    asc_init();
    __ubuf__ uint8_t output0_local[PADDED_ELEMENT_COUNT];
    __ubuf__ uint8_t output1_local[PADDED_ELEMENT_COUNT];
    __ubuf__ uint8_t input0_local[PADDED_ELEMENT_COUNT];
    __ubuf__ uint8_t input1_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input0_local, input0, PADDED_BUFFER_BYTES);
    asc_copy_gm2ub_align(input1_local, input1, PADDED_BUFFER_BYTES);
    // 将 Host 设置的哨兵实际搬入输出 UB，才能检查掩码未选位置保持不变。
    asc_copy_gm2ub_align(output0_local, output0, PADDED_BUFFER_BYTES);
    asc_copy_gm2ub_align(output1_local, output1, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<intlv_vf>(output0_local, output1_local, input0_local, input1_local, one_repeat_size, full_repeats,
        has_tail, tail_offset, tail_output0_length, tail_output1_length);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output0, output0_local, PADDED_BUFFER_BYTES);
    asc_copy_ub2gm_align(output1, output1_local, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}

bool RunCase(uint32_t total_length)
{
    if (total_length > MAX_LENGTH) {
        return false;
    }
    std::vector<uint8_t> input0(PADDED_ELEMENT_COUNT, 0);
    std::vector<uint8_t> input1(PADDED_ELEMENT_COUNT, 0);
    std::vector<uint8_t> output0(PADDED_ELEMENT_COUNT, OUTPUT_SENTINEL);
    std::vector<uint8_t> output1(PADDED_ELEMENT_COUNT, OUTPUT_SENTINEL);
    std::vector<uint8_t> golden0(PADDED_ELEMENT_COUNT, OUTPUT_SENTINEL);
    std::vector<uint8_t> golden1(PADDED_ELEMENT_COUNT, OUTPUT_SENTINEL);
    for (uint32_t i = 0; i < total_length; ++i) {
        input0[i] = static_cast<uint8_t>(i % 251 + 1);
        input1[i] = static_cast<uint8_t>(250 - i % 251);
        // 按逐元素交织顺序生成预期结果。
        const uint32_t block = i / ELEMENTS_PER_REGISTER;
        const uint32_t lane = i % ELEMENTS_PER_REGISTER;
        const uint32_t dst_offset = block * ELEMENTS_PER_REGISTER + (lane % HALF_COUNT) * 2;
        std::vector<uint8_t>& golden = lane < HALF_COUNT ? golden0 : golden1;
        golden[dst_offset] = input0[i];
        golden[dst_offset + 1] = input1[i];
    }

    uint8_t* input0_device = nullptr;
    uint8_t* input1_device = nullptr;
    uint8_t* output0_device = nullptr;
    uint8_t* output1_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input0_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&input1_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output0_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output1_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input0_device, PADDED_BUFFER_BYTES, input0.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(input1_device, PADDED_BUFFER_BYTES, input1.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output0_device, PADDED_BUFFER_BYTES, output0.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output1_device, PADDED_BUFFER_BYTES, output1.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_intlv_kernel<<<1, 0>>>(output0_device, output1_device, input0_device, input1_device, total_length);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output0.data(), PADDED_BUFFER_BYTES, output0_device, PADDED_BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    aclrtMemcpy(output1.data(), PADDED_BUFFER_BYTES, output1_device, PADDED_BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    const bool passed = output0 == golden0 && output1 == golden1;
    std::cout << (passed ? "[Success]" : "[Failed]") << " asc_intlv length=" << total_length << std::endl;
    aclrtFree(input0_device);
    aclrtFree(input1_device);
    aclrtFree(output0_device);
    aclrtFree(output1_device);
    return passed;
}
} // namespace

int main()
{
    aclInit(nullptr);
    aclrtSetDevice(0);
    // 557 的尾长为 45；641 的尾长为 129，可覆盖第二输出的两个有效尾字节。
    const bool passed557 = RunCase(557);
    const bool passed641 = RunCase(641);
    aclrtResetDevice(0);
    aclFinalize();
    return passed557 && passed641 ? 0 : 1;
}
```

## 另见

| 接口 | 描述 |
| --- | --- |
| [asc_deintlv](asc_deintlv.md) | 需要从交织结果中分离矢量数据时，使用asc_deintlv。该接口也提供掩码解交织模式。 |
