---
okftype: reference.api
description: "把float矢量按rd、rn、rna、ru、rz舍入与饱和或非饱和模式转换为bfloat16_t，并按dst_pos标签写入目的寄存器偶数或奇数索引位置、其余位置清零，结果也可作为返回值，仅在AIV生效。"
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
    condition: "使用饱和或非饱和模式前需通过asc_set_saturation_flag接口配置。采用USE_GLOBAL且需要修改CAST全局饱和状态时，必须执行该配置。（saturation_mode取FLOAT）"
version: ">=9.0.0"
version_changes:
  - since: "9.2.0"
    kind: parameter_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "新增显式编译期位置标签dst_pos（std::integral_constant<asc_position_mode, EVEN/ODD>），2:1位宽比下选择写入目的寄存器偶数或奇数索引位置、其他位置清零；原位置后缀形式自9.2.0起废弃，见deprecated_interface对应页。"
  - since: "9.2.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "新增通过函数返回值返回结果的重载（返回vector_bfloat16_t），9.2.0两形式合计40条声明（5种舍入×饱和与非饱和×2个位置×2种结果形式）。"
---
# asc_float2bfloat16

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/asc_float2bfloat16_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/reg_convert.h"`。

根据`mask`将`src`中的每个`float`类型数据转换成`bfloat16_t`类型，支持多种舍入模式、饱和/非饱和模式与清零/合并模式，结果写入`dst`或通过函数返回值返回。
由于源操作数与目的操作数类型位宽比为2:1，每个`float`元素独立转换为一个16bit值。`dst`以每2个存储单元（4Byte）为一组，参数`dst_pos`在每组中选取1个存储单元的索引位置写入转换结果，具体为组内第0个（`ASC_POSITION_EVEN`，对应存储单元索引0、2、4、…）或第1个（`ASC_POSITION_ODD`，对应存储单元索引1、3、5、…）。以清零模式为例，伪代码如下：

```python
# dst按16bit元素索引，src按float元素索引；VL表示矢量数据寄存器位宽，取值256字节。
def asc_float2bfloat16_rn(dst, src, mask, dst_pos):
    offset = 0 if dst_pos == ASC_POSITION_EVEN else 1
    dst[:] = 0
    for i in range(VL // 4):
        if mask[i]:
            dst[2 * i + offset] = bfloat16(src[i])  # float -> bfloat16，RINT舍入
```

<!-- npu="960" id9 -->
Ascend 960DT系列产品支持合并转换模式，该模式下对于不写入的位置保留`dst`的原值。例如对`dst`存储单元序列`[1, -7, 1, -7]`在存储单元索引为0、2的位置进行类型转换，合并转换模式未启用时，得到的`dst`为`[1, 0, 1, 0]`，索引为非0、2位置的`-7`清零；合并模式启用时，得到的`dst`为`[1, -7, 1, -7]`，索引为非0、2位置的`-7`保留。以合并转换模式为例，伪代码如下：

```python
# dst按16bit元素索引，src按float元素索引；VL表示矢量数据寄存器位宽，取值256字节。
def asc_float2bfloat16_rn_merge(dst, src, mask, dst_pos):
    offset = 0 if dst_pos == ASC_POSITION_EVEN else 1
    for i in range(VL // 4):
        if mask[i]:
            # 合并模式不写入的位置保留dst原值，因此无需清零
            dst[2 * i + offset] = bfloat16(src[i])
```
<!-- end id9 -->

`mask`为b32掩码，长度为256bit，每个`float`元素对应4个掩码位，仅最低位有效（有效位位于第0、4、8、…位）。每个`float`元素独立转换为一个16bit值写入`dst`。`mask`中某个元素对应的掩码位为0时，清零模式下该元素的转换结果清零，合并模式下保留`dst`中的原值。

关于舍入模式的详细说明，请参见[舍入模式与饱和模式](rounding_mode.md)。

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```c
// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_float2bfloat16_<round_mode><sat_mode><merge_mode>(vector_bfloat16_t& dst,
                                                                      vector_float src,
                                                                      vector_bool mask,
                                                                      std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

__simd_callee__ inline void asc_float2bfloat16_<round_mode><sat_mode><merge_mode>(vector_bfloat16_t& dst,
                                                                      vector_float src,
                                                                      vector_bool mask,
                                                                      std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)

// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_bfloat16_t asc_float2bfloat16_<round_mode><sat_mode>(vector_float src,
                                                                      vector_bool mask,
                                                                      std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)

__simd_callee__ inline vector_bfloat16_t asc_float2bfloat16_<round_mode><sat_mode>(vector_float src,
                                                                      vector_bool mask,
                                                                      std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)
```

- `<round_mode>`表示支持的舍入模式，支持`rd`（`FLOOR`）、`rn`（`RINT`）、`rna`（`ROUND`）、`ru`（`CEIL`）和`rz`（`TRUNC`）。
- `<sat_mode>`表示饱和/非饱和模式，为空时表示非饱和模式，取值为`_sat`时表示饱和模式。
- `<merge_mode>`表示掩码未选中元素的处理模式：为空时表示清零模式，`mask`未选中的元素和未写入结果的位置清零；取值为`_merge`时表示合并模式，`mask`未选中的元素和未写入结果的位置保留`dst`中原值。
  <!-- npu="960" id10 -->
  - Ascend 960DT系列产品支持合并模式。
  <!-- end id10 -->
  <!-- npu="950" id11 -->
  - Ascend 950PR&950DT系列产品不支持合并模式。
  <!-- end id11 -->

### 函数原型典型示例

```c
// RINT舍入模式，非饱和模式，清零模式，数据写入索引为偶数的位置
__simd_callee__ inline void asc_float2bfloat16_rn(vector_bfloat16_t& dst,
                                                  vector_float src,
                                                  vector_bool mask,
                                                  std::integral_constant<asc_position_mode, asc_position_mode::EVEN> dst_pos)
```

<!-- npu="960" id12 -->

```c
// TRUNC舍入模式，饱和模式，合并模式，数据写入索引为奇数的位置
__simd_callee__ inline void asc_float2bfloat16_rz_sat_merge(vector_bfloat16_t& dst,
                                                            vector_float src,
                                                            vector_bool mask,
                                                            std::integral_constant<asc_position_mode, asc_position_mode::ODD> dst_pos)
```

<!-- end id12 -->

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| ------ | --------- | ---- |
| dst | 输出 | 目的操作数（矢量数据寄存器）。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 掩码寄存器，用于控制各元素是否参与计算。`mask`中与元素对应的比特位为1时，该元素参与计算；为0时，该元素不参与计算。 |
| dst_pos | 输入 | 位置选择标签（编译期标签分发，通过编译期重载选择对应实现），类型为`std::integral_constant<asc_position_mode, asc_position_mode::EVEN>`或`std::integral_constant<asc_position_mode, asc_position_mode::ODD>`。取`ASC_POSITION_EVEN`时选择将结果写入目的操作数索引为偶数的位置，其他位置清零；取`ASC_POSITION_ODD`时选择将结果写入目的操作数索引为奇数的位置，其他位置清零。 |
<!-- npu="960" id13 -->
**表2** 参数说明

| 参数名 | 输入/输出 | 描述 |
| ------ | --------- | ---- |
| dst | 输入/输出 | 目的操作数（矢量数据寄存器）。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 掩码寄存器，用于控制各元素是否参与计算。`mask`中与元素对应的比特位为1时，该元素参与计算；为0时，该元素不参与计算。 |
| dst_pos | 输入 | 位置选择标签（编译期标签分发，通过编译期重载选择对应实现），类型为`std::integral_constant<asc_position_mode, asc_position_mode::EVEN>`或`std::integral_constant<asc_position_mode, asc_position_mode::ODD>`。取`ASC_POSITION_EVEN`时，结果写入`dst`的偶数索引位置；取`ASC_POSITION_ODD`时，结果写入奇数索引位置。`dst`中未选中的位置在清零模式下置为0，在合并模式下保留原值。 |
<!-- end id13 -->

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果的函数原型无返回值。
- 通过函数返回值输出结果的函数原型返回计算结果，返回值类型与对应引用输出函数原型中`dst`参数的类型一致（去除引用）。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 位置选择标签参数仅能使用编译期常量，编译器据此在编译期分发至对应的重载。
- 位置选择标签选择目的操作数的写入地址，其他位置视模式清零或保留原值。
- `src`与`dst`的数据类型需要与函数原型匹配。
- 清零模式下，`mask`掩码位为0的元素清零，结果写入奇数索引位置时偶数索引位置清零，写入偶数索引位置时奇数索引位置清零；合并模式下，上述元素保留`dst`原值。
- 合并模式调用接口前必须初始化`dst`，否则未被写入的元素值未定义。
- 饱和模式的配置策略分为全局与单指令（单指令指带后缀`_sat`的重载），配置策略及方式详见[asc_set_saturation_strategy](../../spr/asc_set_saturation_strategy.md)。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[__NPU_ARCH__](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id14 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```

<!-- end id14 -->

<!-- npu="960" id15 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-9201 && ./main
```

<!-- end id15 -->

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
    vector_float src;
    vector_bfloat16_t dst;
    vector_bool mask = asc_create_mask_b32(PAT_ALL);
    // 先用不同于预期结果的0xa5填充目的寄存器；若转换调用未执行，结果检查应失败。
    asc_loadalign(dst, reinterpret_cast<__ubuf__ bfloat16_t*>(output));
    asc_loadalign(src, reinterpret_cast<__ubuf__ float*>(input));
    asc_float2bfloat16_rn(dst, src, mask, ASC_POSITION_EVEN);
    // 存储完整目的寄存器，同时核对未选中位置的清零行为。
    vector_bool store_mask = asc_create_mask_b8(PAT_ALL);
    asc_storealign(reinterpret_cast<__ubuf__ bfloat16_t*>(output), dst, store_mask);
}

__global__ __vector__ void asc_float2bfloat16_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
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
}
} // namespace

int main()
{
    std::vector<uint8_t> input(REGISTER_BYTES, 0);
    std::vector<uint8_t> golden(REGISTER_BYTES, 0);
    std::vector<uint8_t> output(REGISTER_BYTES, 0xa5);
    for (size_t i = 0; i < REGISTER_BYTES / 4; ++i) {
        const uint64_t sign = i % 2;
        write_bits(input, 4 * i, 0x3f800000ULL | (sign << 31), 4);
        write_bits(golden, 4 * i, 0x3f80ULL | (sign << 15), 2);
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), REGISTER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), REGISTER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, REGISTER_BYTES, input.data(), REGISTER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, REGISTER_BYTES, output.data(), REGISTER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_float2bfloat16_kernel<<<1, 0>>>(output_device, input_device);
    const bool synchronized = aclrtSynchronizeDevice() == ACL_SUCCESS;
    const bool copied = aclrtMemcpy(output.data(), REGISTER_BYTES, output_device, REGISTER_BYTES,
        ACL_MEMCPY_DEVICE_TO_HOST) == ACL_SUCCESS;
    const bool passed = synchronized && copied && output == golden;
    std::cout << (passed ? "[Success] asc_float2bfloat16_rn passed." : "[Failed] asc_float2bfloat16_rn failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
