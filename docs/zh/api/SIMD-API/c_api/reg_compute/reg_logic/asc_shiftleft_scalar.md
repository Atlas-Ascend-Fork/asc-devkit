---
okftype: reference.api
description: "按掩码逐元素左移，未选中位置置零。Ascend 950PR&950DT 使用有符号标量移位量，Ascend 960DT 使用无符号标量移位量，并通过软仿支持 64 位数据。"
tag:
  - roles: [compute]
  - operations: [bitwise_shift]
  - traits: [scalar_operand]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: related
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "需遵守 Reg 矢量计算 C API 通用约束"
version: ">=9.0.0"
version_changes:
  - since: "9.2.0"
    kind: parameter_changed
    scope: "param:shift"
    scope_basis: resolved
    note: "标量位移参数名由 value 改为 shift（9.0.0 与 9.1.0 的 include/c_api/reg_compute/reg_vector.h 声明为 int16_t value，9.2.0 起 reg_logic.h 声明为 int16_t shift），类型与语义不变；history_probe 显示 int16_t value 形式在 9.2.0 起不再出现。"
  - since: "9.2.0"
    kind: overload_added
    scope: "section:函数原型"
    scope_basis: resolved
    note: "补充函数返回值形式的重载（返回 vector_<dtype>），引用参数输出形式保留；history_probe 显示 vector_int8_t asc_shiftleft_scalar(vector_int8_t src, int16_t shift, vector_bool mask) 最早出现于 9.2.0 的 impl/c_api/reg_base_impl/reg_logic_intf_impl.h:130。"
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增 Ascend 960DT 系列产品支持（架构 9201）。"
---
# asc_shiftleft_scalar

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/reg_logic/asc_shiftleft_scalar_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/compute/reg_logic.h"`。

根据掩码将源操作数矢量数据寄存器中的元素左移，左移位数由标量立即数指定，并将结果通过函数返回值返回或写入目的操作数。掩码对应位置为1的元素参与计算，为0的元素在输出结果中置零。计算公式如下：

$$
dst_i = src_i \ll shift
$$

根据源操作数的数据类型，左移操作分为以下两种情况：

- **无符号整数：执行逻辑左移。** 逻辑左移会将二进制数整体向左移动指定的位数，最高位被丢弃，最低位用0填充。例如，二进制数1010101010101010（`uint16_t`类型）逻辑左移1位后，结果为0101010101010100。
- **有符号整数：执行算术左移。** 算术左移会将二进制数整体向左移动指定的位数，最高位被丢弃（符号位会被丢弃），最低位用0填充。例如，二进制数1010101010101010（`int16_t`类型）算术左移1位后，结果为0101010101010100；算术左移3位后，结果为0101010101010000。

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

<!-- npu="960" id9 -->
Ascend 960DT系列产品的函数原型如下：

```c
// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype0> asc_shiftleft_scalar(vector_<dtype0> src,
                                                           <dtype1> shift,
                                                           vector_bool mask)

// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_shiftleft_scalar(vector_<dtype0>& dst,
                                                 vector_<dtype0> src,
                                                 <dtype1> shift,
                                                 vector_bool mask)
```
<!-- end id9 -->

<!-- npu="950" id10 -->
Ascend 950PR&950DT系列产品的函数原型如下：

```c
// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_shiftleft_scalar(vector_<dtype> src,
                                                           int16_t shift,
                                                           vector_bool mask)

// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_shiftleft_scalar(vector_<dtype>& dst,
                                                 vector_<dtype> src,
                                                 int16_t shift,
                                                 vector_bool mask)
```
<!-- end id10 -->

### dtype支持数据类型

<!-- npu="960" id11 -->
Ascend 960DT系列产品`dtype0`为源操作数数据类型，`dtype1`为位移量数据类型，对应关系如下（64bit 类型为软仿实现）：

| `dtype0` | `dtype1` |
|---|---|
| `int8_t` | `uint8_t` |
| `uint8_t` | `uint8_t` |
| `int16_t` | `uint16_t` |
| `uint16_t` | `uint16_t` |
| `int32_t` | `uint32_t` |
| `uint32_t` | `uint32_t` |
| `int64_t` | `uint32_t` |
| `uint64_t` | `uint32_t` |
<!-- end id11 -->

<!-- npu="950" id12 -->
Ascend 950PR&950DT系列产品`dtype`取值为：`int8_t`、`uint8_t`、`int16_t`、`uint16_t`、`int32_t`、`uint32_t`。
<!-- end id12 -->

### 函数原型典型示例

<!-- npu="960" id13 -->
Ascend 960DT系列产品的函数原型典型示例如下：

```c
// 通过函数返回值返回结果
__simd_callee__ inline vector_int8_t asc_shiftleft_scalar(vector_int8_t src,
                                                          uint8_t shift,
                                                          vector_bool mask)

// 通过引用参数输出结果
__simd_callee__ inline void asc_shiftleft_scalar(vector_int8_t& dst,
                                                 vector_int8_t src,
                                                 uint8_t shift,
                                                 vector_bool mask)
```
<!-- end id13 -->

<!-- npu="950" id14 -->
Ascend 950PR&950DT系列产品的函数原型典型示例如下：

```c
// 通过函数返回值返回结果
__simd_callee__ inline vector_int8_t asc_shiftleft_scalar(vector_int8_t src,
                                                          int16_t shift,
                                                          vector_bool mask)

// 通过引用参数输出结果
__simd_callee__ inline void asc_shiftleft_scalar(vector_int8_t& dst,
                                                 vector_int8_t src,
                                                 int16_t shift,
                                                 vector_bool mask)
```
<!-- end id14 -->

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst | 输出 | 目的操作数（矢量数据寄存器）。仅无返回值类型接口包含该参数，数据类型须与`src`一致。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| shift | 输入 | 位移量（标量）。 |
| mask | 输入 | 源操作数掩码（掩码寄存器），用于指示参与计算的元素。对应位置为1时参与计算，为0时不参与计算且输出结果对应元素置零。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

对于返回值类型接口，返回保存左移结果的矢量数据寄存器，数据类型与`src`保持一致。

## 约束说明

### 通用约束

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 掩码位为0的元素位置不参与左移运算，输出结果对应位置写0。

### 位移约束

<!-- npu="950" id15 -->
- Ascend 950PR&950DT系列产品，当`shift`设置为负数时，将对源操作数执行右移操作，右移规则取决于源操作数的数据类型：
    - 源操作数为无符号整型：执行逻辑右移，高位补`0`。
    - 源操作数为有符号整型：执行算术右移，高位补符号位。
- Ascend 950PR&950DT系列产品，当`shift`为负数，且绝对值大于`src`的数据类型位宽时，输出结果取决于源操作数的数据类型：
    - 源操作数为无符号整型：结果为 `0`；
    - 源操作数为有符号整型：结果收敛至符号位，源操作数为正数或`0`得到 `0`，为负数得到 `-1`。
<!-- end id15 -->

<!-- npu="960" id16 -->
- Ascend 960DT系列产品，`shift`不支持设置为负数，负数行为未定义。
<!-- end id16 -->
- 当`shift`为正数，且值大于`src`的数据类型位宽时，输出结果中的有效元素置`0`。

<!-- npu="960" id17 -->
### 64bit（B64）形式约束

`dtype0`为`int64_t` / `uint64_t`时为软仿实现，除通用约束外还需注意：

- 软仿实现会额外占用 2 个矢量寄存器：若因此超出寄存器上限，编译器会改用 UB 溢出保证功能，性能下降；溢出量超过 6KB 时编译失败，请预留寄存器余量。
- 64bit 形式的`shift`为`uint32_t`。
- 掩码仅偶数位生效（第 0、2、4…位依次对应各元素）；全选直接用`asc_create_mask_b32(PAT_ALL)`。
<!-- end id17 -->

<!-- npu="950" id18 -->
## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id19 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id19 -->

以下调用示例代码仅Ascend 950PR&950DT系列产品支持。

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;

constexpr uint32_t ELEMENTS_PER_REGISTER = 128;
constexpr uint32_t DATA_BYTES = 257 * sizeof(uint16_t);
// 统一记录实际处理长度，用于计算迭代次数并限制尾轮的有效范围。
constexpr uint32_t TOTAL_LENGTH = DATA_BYTES / sizeof(uint16_t);
// 按单轮处理能力向上取整，确保非整寄存器长度的尾块也被处理。
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// 按完整寄存器块扩展UB容量，避免尾轮整寄存器访问越界；有效范围仍由掩码控制。
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = TOTAL_LENGTH * sizeof(uint16_t);

__simd_vf__ inline void shiftleft_scalar_vf(
    __ubuf__ uint16_t* output, __ubuf__ uint16_t* input, uint32_t one_repeat_size, uint16_t full_repeats,
    uint16_t has_tail, uint32_t tail_mask_count, uint32_t tail_offset)
{
    vector_uint16_t src;
    const auto full_mask = asc_create_mask_b16(PAT_ALL);
    for (uint16_t i = 0; i < full_repeats; ++i) {
        const addr_reg address = asc_update_addr_reg_b16(one_repeat_size);
        asc_loadalign(src, input, address);
        vector_uint16_t dst = asc_shiftleft_scalar(src, 1, full_mask);
        asc_storealign(output, dst, address, full_mask);
    }
    for (uint16_t i = 0; i < has_tail; ++i) {
        const uint32_t offset = tail_offset;
        uint32_t remaining_length = tail_mask_count;
        vector_bool mask = asc_update_mask_b16(remaining_length);
        asc_loadalign(src, input + offset);
        vector_uint16_t dst = asc_shiftleft_scalar(src, 1, mask);
        asc_storealign(output + offset, dst, mask);
    }
}

__global__ __vector__ void asc_shiftleft_scalar_kernel(__gm__ uint16_t* output, __gm__ uint16_t* input)
{
    asc_init();
    __ubuf__ uint16_t output_local[PADDED_ELEMENT_COUNT];
    __ubuf__ uint16_t input_local[PADDED_ELEMENT_COUNT];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint32_t one_repeat_size = static_cast<uint32_t>(asc_get_vf_len() / sizeof(uint16_t));
    const uint32_t mask_lanes_b16 = asc_get_vf_len() / sizeof(uint16_t);
    const uint32_t full_repeats_wide = TOTAL_LENGTH / one_repeat_size;
    const uint16_t full_repeats = static_cast<uint16_t>(full_repeats_wide);
    const uint16_t has_tail = static_cast<uint16_t>(TOTAL_LENGTH % one_repeat_size != 0);
    const uint32_t tail_mask_count = (TOTAL_LENGTH) - full_repeats_wide * mask_lanes_b16;
    const uint32_t tail_offset = full_repeats_wide * one_repeat_size;
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<shiftleft_scalar_vf>(
        output_local, input_local, one_repeat_size, full_repeats, has_tail, tail_mask_count, tail_offset);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint16_t> input(TOTAL_LENGTH);
    std::vector<uint16_t> output(TOTAL_LENGTH, 0);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        input[i] = static_cast<uint16_t>(i);
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    uint16_t* input_device = nullptr;
    uint16_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, BUFFER_BYTES, input.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_shiftleft_scalar_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BUFFER_BYTES, output_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    bool passed = true;
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        const uint16_t expected = static_cast<uint16_t>(input[i] << 1);
        if (output[i] != expected) {
            passed = false;
            break;
        }
    }
    std::cout << (passed ? "[Success] asc_shiftleft_scalar completed." :
                           "[Failed] asc_shiftleft_scalar output mismatch.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}

```
<!-- end id18 -->