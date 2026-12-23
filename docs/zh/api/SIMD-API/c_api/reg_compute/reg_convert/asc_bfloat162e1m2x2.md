---
okftype: reference.api
description: "把bfloat16_t矢量按舍入模式转换为fp4x2_e1m2_t并写入目的寄存器或作为返回值，结果按离散四分之一位置写入索引0、4、8或1、5、9等位置，其余位置清零，支持rd、rn、rna、ru、rz五种舍入。"
tag:
  - roles: [compute]
  - operations: [conversion]
  - traits: [elementwise, rounding_mode]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: related
    condition: "矢量数据寄存器与掩码寄存器定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "需遵循Reg矢量计算C API通用约束"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/rounding_mode.md
    kind: related
    condition: "舍入模式说明"
version: ">=9.0.0"
version_changes:
  - since: "9.1.0"
    kind: parameter_changed
    scope: "param:dst"
    scope_basis: resolved
    note: "引用输出原型的目的寄存器类型名称由vector_f4e1m2x2修正为vector_fp4x2_e1m2_t。"
  - since: "9.2.0"
    kind: parameter_added
    scope: "param:dst_quarter_pos"
    scope_basis: resolved
    note: "位置控制由函数名后缀 _v2/_v3/_v4（对应 deprecated_interface/asc_bfloat162e1m2x2_deprecated.md）改为显式编译期标签参数 dst_quarter_pos：std::integral_constant<asc_position_quarter_mode, DISPERSE_FIRST/SECOND/THIRD/FOURTH_QUARTER>；旧三参同名重载自 9.2.0 起标记 ASC_DEPRECATED（reg_convert.h:4191 起，计划移除日期 2027/09/07），CANN_9_2_0 Release Notes 增强节同源。"
  - since: "9.2.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "新增通过函数返回值输出结果的重载（返回 vector_fp4x2_e1m2_t，参数为 src、mask、dst_quarter_pos）；9.2.0 起两形式合计 40 条声明（5 种舍入 × 4 个离散位置 × 2 种结果形式），对应 CANN_9_2_0 Release Notes「为…类型转换…接口补充函数返回值形式的重载」。"
---
# asc_bfloat162e1m2x2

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/asc_bfloat162e1m2x2_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/reg_convert.h"`。

根据`mask`将`src`中参与计算的`bfloat16_t`类型元素转换为`fp4x2_e1m2_t`类型，结果写入`dst`或通过函数返回值返回。
由于源操作数与目的操作数的类型位宽比为4:1，指令以每2个`bfloat16_t`元素为一对进行读写，两个连续的4bit转换结果按输入顺序打包到同一个`fp4x2_e1m2_t`存储单元（1Byte）中。`dst`以每4个存储单元（4Byte，即8个4bit元素）为一组，参数`dst_quarter_pos`在每组中选取1个存储单元的索引位置写入转换结果，具体为组内第0、第1、第2或第3个存储单元（对应存储单元索引0、4、8、…，索引1、5、9、…，索引2、6、10、…或索引3、7、11、…）。以清零模式为例，伪代码如下：

```python
# dst按4bit元素索引，src按bfloat16_t元素索引；VL表示矢量数据寄存器位宽，取值256字节。
def asc_bfloat162e1m2x2_rn(dst, src, mask, dst_quarter_pos):
    # ASC_DISPERSE_FIRST_QUARTER、ASC_DISPERSE_SECOND_QUARTER、ASC_DISPERSE_THIRD_QUARTER和
    # ASC_DISPERSE_FOURTH_QUARTER分别对应offset取0、1、2、3
    offset = {ASC_DISPERSE_FIRST_QUARTER: 0, ASC_DISPERSE_SECOND_QUARTER: 1,
              ASC_DISPERSE_THIRD_QUARTER: 2, ASC_DISPERSE_FOURTH_QUARTER: 3}[dst_quarter_pos]
    dst[:] = 0
    for g in range(VL // 4):
        # 每4个存储单元（8个4bit元素）为一组，每2个连续的源元素打包进同一个存储单元
        for j in range(2):
            idx = 2 * g + j
            if mask[idx]:
                dst[8 * g + 2 * offset + j] = fp4x2_e1m2(src[idx])  # bfloat16 -> fp4x2_e1m2_t，RINT舍入
```

<!-- npu="960" id9 -->
Ascend 960DT系列产品支持合并转换模式，该模式下对于不写入的位置保留`dst`的原值。例如对`dst`存储单元序列`[1, -7, -7, -7, 1, -7, -7, -7]`在存储单元索引为0、4的位置进行类型转换，合并转换模式未启用时，得到的`dst`为`[1, 0, 0, 0, 1, 0, 0, 0]`，索引为非0、4位置的`-7`清零；合并模式启用时，得到的`dst`为`[1, -7, -7, -7, 1, -7, -7, -7]`，索引为非0、4位置的`-7`保留。以合并转换模式为例，伪代码如下：

```python
# dst按4bit元素索引，src按bfloat16_t元素索引；VL表示矢量数据寄存器位宽，取值256字节。
def asc_bfloat162e1m2x2_rn_merge(dst, src, mask, dst_quarter_pos):
    # ASC_DISPERSE_FIRST_QUARTER、ASC_DISPERSE_SECOND_QUARTER、ASC_DISPERSE_THIRD_QUARTER和
    # ASC_DISPERSE_FOURTH_QUARTER分别对应offset取0、1、2、3
    offset = {ASC_DISPERSE_FIRST_QUARTER: 0, ASC_DISPERSE_SECOND_QUARTER: 1,
              ASC_DISPERSE_THIRD_QUARTER: 2, ASC_DISPERSE_FOURTH_QUARTER: 3}[dst_quarter_pos]
    for g in range(VL // 4):
        # 每4个存储单元（8个4bit元素）为一组，每2个连续的源元素打包进同一个存储单元
        for j in range(2):
            idx = 2 * g + j
            if mask[idx]:
                # 合并模式不写入的位置保留dst原值，因此无需清零
                dst[8 * g + 2 * offset + j] = fp4x2_e1m2(src[idx])
```
<!-- end id9 -->

`src`中的每两个`bfloat16_t`元素为一对进行读写，`mask`有效位以偶数位为准（b16掩码中每个元素对应2bit，仅最低位有效）。两个连续的`bfloat16_t`类型元素转换为两个连续的4bit浮点值，转换结果按输入顺序打包到同一个`fp4x2_e1m2_t`存储单元中，共占用1Byte。`mask`中某个元素对应的掩码位为0时，清零模式下该元素的4bit转换结果清零，合并模式下保留`dst`中的原值。

关于舍入模式和饱和/非饱和模式的详细说明，请参见[舍入模式与饱和模式](rounding_mode.md)。

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```c
// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_bfloat162e1m2x2_<round_mode><merge_mode>(vector_fp4x2_e1m2_t& dst,
                                     vector_bfloat16_t src,
                                     vector_bool mask,
                                     std::integral_constant<asc_position_quarter_mode, <quarter_pos>> dst_quarter_pos)

// 通过函数返回值返回结果
__simd_callee__ inline vector_fp4x2_e1m2_t asc_bfloat162e1m2x2_<round_mode>(vector_bfloat16_t src,
                                     vector_bool mask,
                                     std::integral_constant<asc_position_quarter_mode, <quarter_pos>> dst_quarter_pos)
```

**占位符说明如下：**

- `<round_mode>`表示支持的舍入模式，支持`rd`（FLOOR）、`rn`（RINT）、`rna`（ROUND）、`ru`（CEIL）和`rz`（TRUNC）。
- `<merge_mode>`表示掩码未选中元素的处理模式：为空时表示清零模式，`mask`未选中的元素和组内未写入结果的位置置0；取值为`_merge`时表示合并模式，`mask`未选中的元素和组内未写入结果的位置保留`dst`中原值。
  <!-- npu="960" id10 -->
  - Ascend 960DT系列产品支持合并模式。
  <!-- end id10 -->
  <!-- npu="950" id11 -->
  - Ascend 950PR&950DT系列产品不支持合并模式。
  <!-- end id11 -->
- `<quarter_pos>`支持`ASC_DISPERSE_FIRST_QUARTER`、`ASC_DISPERSE_SECOND_QUARTER`、`ASC_DISPERSE_THIRD_QUARTER`和`ASC_DISPERSE_FOURTH_QUARTER`。

### 函数原型典型示例

```c
// 通过引用参数输出结果
__simd_callee__ inline void asc_bfloat162e1m2x2_rn(vector_fp4x2_e1m2_t& dst,
                                                   vector_bfloat16_t src,
                                                   vector_bool mask,
                                                   std::integral_constant<asc_position_quarter_mode, asc_position_quarter_mode::DISPERSE_FIRST_QUARTER> dst_quarter_pos)

// 通过函数返回值返回结果
__simd_callee__ inline vector_fp4x2_e1m2_t asc_bfloat162e1m2x2_rn(vector_bfloat16_t src,
                                                                  vector_bool mask,
                                                                  std::integral_constant<asc_position_quarter_mode, asc_position_quarter_mode::DISPERSE_FIRST_QUARTER> dst_quarter_pos)
```

<!-- npu="960" id12 -->

```c
// RINT舍入模式，合并模式，数据写入每4个存储单元中索引为3（第4个）的位置
__simd_callee__ inline void asc_bfloat162e1m2x2_rn_merge(vector_fp4x2_e1m2_t& dst,
                                                         vector_bfloat16_t src,
                                                         vector_bool mask,
                                                         std::integral_constant<asc_position_quarter_mode, asc_position_quarter_mode::DISPERSE_FOURTH_QUARTER>
                                                             dst_quarter_pos)
```

<!-- end id12 -->

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| ------ | --------- | ---- |
| dst | 输出 | 目的操作数（矢量数据寄存器）。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 掩码寄存器，用于控制各元素是否参与计算。`mask`中与元素对应的比特位为1时，该元素参与计算；为0时，该元素不参与计算。 |
| dst_quarter_pos | 输入 | 四分之一位置选择标签（编译期标签分发，通过编译期重载选择对应实现），用于选择目的操作数的写入地址，其他位置清零。 |

<!-- npu="960" id13 -->
**表2** 参数说明

| 参数名 | 输入/输出 | 描述 |
| ------ | --------- | ---- |
| dst | 输入/输出 | 目的操作数（矢量数据寄存器）。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 掩码寄存器，用于控制各元素是否参与计算。`mask`中与元素对应的比特位为1时，该元素参与计算；为0时，该元素不参与计算。 |
| dst_quarter_pos | 输入 | 四分之一位置选择标签（编译期标签分发，通过编译期重载选择对应实现），用于指定转换结果在`dst`中的写入位置。`dst`中未选中的位置在清零模式下置为0，在合并模式下保留原值。 |
<!-- end id13 -->

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果的函数原型无返回值。
- 通过函数返回值输出结果的函数原型返回计算结果，返回值类型与对应引用输出函数原型中`dst`参数的类型一致（去除引用）。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 位置选择标签参数仅能使用编译期常量，编译器据此在编译期分发至对应的重载。
- 位置选择标签选择目的操作数的写入地址，其他位置视模式清零或保留原值。
- 清零模式下，`mask`掩码位为0的元素和组内未写入结果的位置清零；合并模式下保留`dst`原值。
- 合并模式调用接口前必须初始化`dst`，否则未被写入的元素值未定义。
<!-- npu="960" id14 -->
- 由于`bfloat16_t`与`fp4x2_e1m2_t`位宽不同，在转换时超过 ±1.75（含Inf和`bfloat16_t`最大有限值）一律钳到 ±1.75，NaN → +0且不保留符号。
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
    vector_bfloat16_t src;
    vector_fp4x2_e1m2_t dst;
    vector_bool mask = asc_create_mask_b16(PAT_ALL);
    // 先用不同于预期结果的0xa5填充目的寄存器；若转换调用未执行，结果检查应失败。
    asc_loadalign(dst, reinterpret_cast<__ubuf__ fp4x2_e1m2_t*>(output));
    asc_loadalign(src, reinterpret_cast<__ubuf__ bfloat16_t*>(input));
    asc_bfloat162e1m2x2_rn(dst, src, mask, ASC_DISPERSE_FIRST_QUARTER);
    // 存储完整目的寄存器，同时核对未选中位置的清零行为。
    vector_bool store_mask = asc_create_mask_b8(PAT_ALL);
    asc_storealign(reinterpret_cast<__ubuf__ fp4x2_e1m2_t*>(output), dst, store_mask);
}

__global__ __vector__ void asc_bfloat162e1m2x2_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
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
    for (size_t i = 0; i < REGISTER_BYTES / 2; ++i) {
        const uint64_t sign = i % 2;
        write_bits(input, 2 * i, 0x3f80ULL | (sign << 15), 2);
        // 相邻两个bf16结果打包到同一字节的低、高半字节。
        golden[4 * (i / 2)] |= static_cast<uint8_t>((0x4ULL | (sign << 3)) << (4 * (i % 2)));
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), REGISTER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), REGISTER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, REGISTER_BYTES, input.data(), REGISTER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, REGISTER_BYTES, output.data(), REGISTER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_bfloat162e1m2x2_kernel<<<1, 0>>>(output_device, input_device);
    const bool synchronized = aclrtSynchronizeDevice() == ACL_SUCCESS;
    const bool copied = aclrtMemcpy(output.data(), REGISTER_BYTES, output_device, REGISTER_BYTES,
        ACL_MEMCPY_DEVICE_TO_HOST) == ACL_SUCCESS;
    const bool passed = synchronized && copied && output == golden;
    std::cout << (passed ? "[Success] asc_bfloat162e1m2x2_rn passed." : "[Failed] asc_bfloat162e1m2x2_rn failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
