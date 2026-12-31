---
okftype: reference.api
description: "按掩码对每个 32 字节 DataBlock 独立求和，将和写入对应目的块的首元素，其余位置置零。16 位整数输入扩展为同符号的 32 位整数输出。"
tag:
  - roles: [compute]
  - operations: [reduction]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: requires
    condition: "矢量数据寄存器与掩码寄存器的类型定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "Reg 矢量计算 C API 通用约束"
version: ">=9.3.0"
version_changes: []
---
# asc_datablock_reduce_sum_stride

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

根据`mask`对源操作数`src`的每个`DataBlock`（32B）求块内和。块内求和结果写入`dst`对应块的第0个元素，其余元素置0。

参考伪代码（`mask[i]`表示当前寄存器第`i`个源元素是否参与计算。`sum`仅表示求和，不指定累加顺序，也不模拟饱和、截断或舍入）：

```python
def asc_datablock_reduce_sum_stride(src, mask, src_dtype, dst_dtype):
    src_elems_per_block = 32 // sizeof(src_dtype)
    dst_elems_per_block = 32 // sizeof(dst_dtype)
    dst = [0] * (256 // sizeof(dst_dtype))
    for b in range(8):
        start = b * src_elems_per_block
        lanes = range(start, start + src_elems_per_block)
        dst[b * dst_elems_per_block] = sum(src[i] if mask[i] else 0 for i in lanes)
    return dst
```

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```c
// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dst_dtype> asc_datablock_reduce_sum_stride(vector_<src_dtype> src,
                                                                          vector_bool mask)

// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_datablock_reduce_sum_stride(vector_<dst_dtype>& dst,
                                                             vector_<src_dtype> src,
                                                             vector_bool mask)
```

### src_dtype与dst_dtype支持数据类型

| `src_dtype` | `dst_dtype` |
| ----------- | ----------- |
| `int16_t` | `int32_t` |
| `uint16_t` | `uint32_t` |
| `half` | `half` |
| `int32_t` | `int32_t` |
| `uint32_t` | `uint32_t` |
| `float` | `float` |

### 函数原型典型示例

```c
// 示例：对half矢量数据寄存器执行DataBlock归约求和
__simd_callee__ inline void asc_datablock_reduce_sum_stride(vector_half& dst,
                                                            vector_half src,
                                                            vector_bool mask)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| ------ | --------- | ---------------------------------------- |
| dst | 输出 | 目的操作数（矢量数据寄存器）。 |
| src | 输入 | 源操作数（矢量数据寄存器）。 |
| mask | 输入 | 掩码寄存器，用于控制各元素是否参与计算。`mask`中与元素对应的比特位为1时，该元素参与计算；为0时，该元素不参与计算。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

- 通过引用参数输出结果：归约结果写入`dst`。
- 通过函数返回值返回结果：返回归约结果，类型为`vector_<dst_dtype>`。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 未被`mask`选中的元素按0处理。如果一个`DataBlock`内所有元素均未被选中，则该块的和值为0（浮点类型为`+0`）。
- `half`的浮点饱和模式通过[asc_set_saturation_flag](../../spr/asc_set_saturation_flag.md)的`FLOAT`模式配置。开启后，中间加法结果为NaN时转换为`+0`，为`+inf`或`-inf`时分别转换为`+65504`或`-65504`，再参与后续累加。关闭时不做上述转换。`float`不受此配置影响。
- `int32_t`和`uint32_t`的块内累加遵循[asc_set_saturation_flag](../../spr/asc_set_saturation_flag.md)中`INT`模式的饱和与截断规则。
- `int16_t`和`uint16_t`输入分别扩宽为`int32_t`和`uint32_t`进行计算。块内和值不会超出对应32位类型的表示范围，饱和与截断模式的结果相同。

## 流水类型

本接口适用于PIPE_V。

## 调用示例

将以下代码保存为`example.asc`后，可通过`bisheng`命令编译运行。其中，`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="960" id9 -->
以Ascend 960DT系列产品（对应NPU架构为`dav-9201`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-9201 && ./main
```
<!-- end id9 -->

```cpp
#include <cstdint>
#include <iostream>
#include <vector>

#include "c_api/asc_simd.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;
constexpr uint32_t ELEMENTS_PER_REGISTER = 64;
constexpr uint32_t ELEMENTS_PER_BLOCK = 32 / sizeof(uint32_t);
constexpr uint32_t TOTAL_LENGTH = 133;
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t BUFFER_BYTES = PADDED_ELEMENT_COUNT * sizeof(uint32_t);

__simd_vf__ inline void compute(__ubuf__ uint32_t* dst, __ubuf__ uint32_t* src)
{
    uint32_t remaining = TOTAL_LENGTH;
    vector_bool store_mask = asc_create_mask_b32(PAT_ALL);
    for (uint32_t i = 0; i < REPEAT_COUNT; ++i) {
        const uint32_t offset = i * ELEMENTS_PER_REGISTER;
        vector_uint32_t src_reg;
        vector_uint32_t dst_reg;
        vector_bool mask = asc_update_mask_b32(remaining);
        asc_loadalign(src_reg, src + offset);
        asc_datablock_reduce_sum_stride(dst_reg, src_reg, mask);
        // 连同各块的补零元素一起搬出，保留块间布局。
        asc_storealign(dst + offset, dst_reg, store_mask);
    }
}

__global__ __vector__ void asc_datablock_reduce_sum_stride_kernel(__gm__ uint32_t* dst, __gm__ uint32_t* src)
{
    asc_init();
    __ubuf__ uint32_t src_local[PADDED_ELEMENT_COUNT];
    __ubuf__ uint32_t dst_local[PADDED_ELEMENT_COUNT];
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
    // 补齐区填入非零值，用于验证掩码能排除尾部元素。
    std::vector<uint32_t> src(PADDED_ELEMENT_COUNT, 1);
    std::vector<uint32_t> output(PADDED_ELEMENT_COUNT);
    std::vector<uint32_t> golden(PADDED_ELEMENT_COUNT, 0);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        src[i] = i + 1;
        const uint32_t block_start = i / ELEMENTS_PER_BLOCK * ELEMENTS_PER_BLOCK;
        golden[block_start] += src[i];
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    uint32_t* src_device = nullptr;
    uint32_t* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src_device, BUFFER_BYTES, src.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);

    asc_datablock_reduce_sum_stride_kernel<<<1, 0>>>(dst_device, src_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BUFFER_BYTES, dst_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_datablock_reduce_sum_stride passed."
                         : "[Failed] asc_datablock_reduce_sum_stride failed.") << std::endl;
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
| [asc_reduce_sum_datablock](asc_reduce_sum_datablock.md) | 同样按DataBlock求和，但将各块的和值连续存放在`dst`低位。 |
| [asc_reduce_sum_last_elem](asc_reduce_sum_last_elem.md) | 对各DataBlock的第0个元素继续求和，得到整个矢量数据寄存器的归约结果。 |
