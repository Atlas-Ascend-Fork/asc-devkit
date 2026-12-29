---
okftype: reference.api
description: "按掩码对矢量数据寄存器中的half/bfloat16_t/float（同类型）元素执行TRUNC（向零截断），1:1（类型与元素数量不变），支持引用参数与函数返回值两种输出形式。"
tag:
  - roles: [compute]
  - operations: [conversion]
  - traits: [elementwise, rounding_mode]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/rounding_mode.md
    kind: related
    condition: "舍入与饱和模式说明"
version: ">=9.0.0"
version_changes: []
---
# asc_trunc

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_convert/asc_trunc_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/reg_convert.h"`。

将`src`中的浮点数元素按照TRUNC（向零方向截断）截断到整数值，结果仍保持原浮点数据类型。接口支持通过函数返回值返回结果，也支持通过引用和参数输出结果：前者直接返回截断结果，后者将截断结果写入`dst`。截断规则等价于C标准库`trunc`语义：向零方向舍入，即丢弃小数部分取整，正数向0方向取整（如1.7 -> 1.0），负数向0方向取整（如-1.7 -> -1.0），整数值保持不变。未被`mask`筛选的元素置零。

关于舍入模式的详细说明，请参见[舍入模式与饱和模式](rounding_mode.md)。

计算公式如下：

$$
dst[i] = trunc(src[i])
$$

<!-- npu="960" id9 -->
### 9201架构下的负零结果

在Ascend 960DT系列产品（NPU架构版本9201）上，`bfloat16_t`输入位于`(-1, 0)`区间时，`asc_trunc`向零截断后的结果为`-0`；在3510架构上结果为`+0`。两者数值相等，但符号位不同，可能影响按位判断、符号位判断或后续除法等对零符号敏感的逻辑。

如果算子需要保持`+0`结果，请在`asc_trunc`之后使用[asc_add_scalar](../reg_arith/asc_add_scalar.md)加`+0`进行归一化。该操作会增加一次矢量计算，性能敏感场景请评估其影响。

```cpp
vector_bfloat16_t dst;
asc_trunc(dst, src, mask);
asc_add_scalar(dst, dst, static_cast<bfloat16_t>(0), mask); // 将 -0 归一化为 +0
```
<!-- end id9 -->

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```cpp
// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_trunc(vector_<dtype> src,
                                                vector_bool mask)

// 通过引用和参数输出结果（占位符形式）
__simd_callee__ inline void asc_trunc(vector_<dtype>& dst,
                                      vector_<dtype> src,
                                      vector_bool mask)
```

### dtype支持数据类型

`dtype`取值为：`half`、`bfloat16_t`、`float`。

### 函数原型典型示例

```cpp
// 通过函数返回值返回结果
__simd_callee__ inline vector_half asc_trunc(vector_half src,
                                             vector_bool mask)

// 通过引用和参数输出结果
__simd_callee__ inline void asc_trunc(vector_half& dst,
                                      vector_half src,
                                      vector_bool mask)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| dst | 输出 | 目的矢量数据寄存器，dtype须与src一致，掩码为真位置写入向零方向截断结果（仍以原浮点类型表示整数），掩码为假位置清零。 |
| src | 输入 | 源矢量数据寄存器，dtype须与dst一致，提供待截断的浮点元素。 |
| mask | 输入 | 源掩码寄存器，用于指示在计算过程中哪些元素参与计算。对应位置为1时参与计算，为0时不参与计算。`mask`未筛选的元素在输出中置零。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过函数返回值返回结果：返回`vector_half`、`vector_bfloat16_t`或`vector_float`类型的矢量数据寄存器，保存舍入结果。
- 通过引用和参数输出结果：无返回值，舍入结果写入`dst`。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- `dst`与`mask`为矢量数据寄存器/掩码寄存器。
- float类型只支持不饱和模式。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id10 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510&& ./main
```
<!-- end id10 -->

```cpp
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
    vector_half src;
    vector_half dst;
    vector_bool mask = asc_create_mask_b16(PAT_ALL);
    // 先用不同于预期结果的0xa5填充目的寄存器；若转换调用未执行，结果检查应失败。
    asc_loadalign(dst, reinterpret_cast<__ubuf__ half*>(output));
    asc_loadalign(src, reinterpret_cast<__ubuf__ half*>(input));
    dst = asc_trunc(src, mask);
    // 存储完整目的寄存器，同时核对未选中位置的清零行为。
    vector_bool store_mask = asc_create_mask_b8(PAT_ALL);
    asc_storealign(reinterpret_cast<__ubuf__ half*>(output), dst, store_mask);
}

__global__ __vector__ void asc_trunc_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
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
        write_bits(input, 2 * i, (i % 2 == 0) ? 0x3e00 : 0xbe00, 2);
        write_bits(golden, 2 * i, (i % 2 == 0) ? 0x3c00 : 0xbc00, 2);
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), REGISTER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), REGISTER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, REGISTER_BYTES, input.data(), REGISTER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, REGISTER_BYTES, output.data(), REGISTER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_trunc_kernel<<<1, 0>>>(output_device, input_device);
    const bool synchronized = aclrtSynchronizeDevice() == ACL_SUCCESS;
    const bool copied = aclrtMemcpy(output.data(), REGISTER_BYTES, output_device, REGISTER_BYTES,
        ACL_MEMCPY_DEVICE_TO_HOST) == ACL_SUCCESS;
    const bool passed = synchronized && copied && output == golden;
    std::cout << (passed ? "[Success] asc_trunc passed." : "[Failed] asc_trunc failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
