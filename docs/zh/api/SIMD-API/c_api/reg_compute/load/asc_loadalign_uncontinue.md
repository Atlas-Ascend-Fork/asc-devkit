---
okftype: reference.api
description: "从32字节对齐的UB地址按DataBlock步长非连续搬入8个32字节块到矢量数据寄存器，repeat_stride指定本次起始偏移；掩码按块控制读取，无效块对应寄存器位置置零，源指针不更新。"
tag:
  - roles: [data_movement]
  - operations: [load]
  - traits: [aligned_transfer, datablock_granularity]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: related
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/load/asc_loadalign_datablock_strided.md
    kind: related
    condition: "需要通过函数返回值取得非连续搬入结果时"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "遵循Reg矢量计算C API通用约束"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_mask/asc_create_mask.md
    kind: requires
    condition: "dtype为int64_t时先生成b32掩码"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_permute_sel/asc_unpack.md
    kind: requires
    condition: "dtype为int64_t时使用asc_unpack_lower将b32掩码展开为b64掩码"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_sync/asc_mem_bar.md
    kind: requires
    condition: "与其他指令存在数据依赖时需要插入同步指令"
version: ">=9.0.0"
version_changes:
  - since: "9.1.0"
    kind: overload_added
    scope: "overload:asc_loadalign__Rvi4x2_PUi4x2_u16_u16_vb"
    scope_basis: resolved
    note: "新增int4b_t数据与vector_int4x2_t目的寄存器的非连续对齐搬入重载。"
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增 Ascend 960DT 系列产品支持（架构 9201）。"
---
# asc_loadalign（非连续对齐搬入）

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

## 功能说明

头文件路径为：`"c_api/reg_compute/load/loadalign.h"`。

从Unified Buffer（UB）中32字节对齐的起始地址非连续搬入8个`DataBlock`，并写入目的矢量数据寄存器。每个`DataBlock`的数据量为32字节，支持配置相邻数据块之间的地址步长和本次搬入的起始读取位置。

通过函数返回值返回非连续对齐搬入结果时，请使用[asc_loadalign_datablock_strided](asc_loadalign_datablock_strided.md)。

本接口为Reg矢量搬运接口，仅在AIV上生效。

## 函数原型

```c
__simd_callee__ inline void asc_loadalign(vector_<dtype>& dst,
                                          __ubuf__ <dtype>* src,
                                          uint16_t block_stride,
                                          uint16_t repeat_stride,
                                          vector_bool mask)
```

### dtype支持数据类型

`dtype`取值为：`int4b_t`、`int8_t`、`uint8_t`、`fp4x2_e2m1_t`、`fp4x2_e1m2_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`、`int64_t`。当`dtype`为`int4b_t`时，dst的实际类型为`vector_int4x2_t`。

### 函数原型典型示例

```c
// 示例：float类型。
__simd_callee__ inline void asc_loadalign(vector_float& dst,
                                          __ubuf__ float* src,
                                          uint16_t block_stride,
                                          uint16_t repeat_stride,
                                          vector_bool mask)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst | 输出 | 目的矢量数据寄存器。dtype必须与`src`一致，搬入VL长度数据。本模式不支持`vector_bool`目的寄存器。 |
| src | 输入 | 源UB地址，实际读取地址必须按32字节对齐。 |
| block_stride | 输入 | 源操作数相邻`DataBlock`之间起始地址的步长，单位为32字节。 |
| repeat_stride | 输入 | 本次搬入的起始读取地址相对`src`的偏移，单位为32字节。实际起始读取地址为`src`偏移`repeat_stride × 32`字节。 |
| mask | 输入 | 掩码寄存器，用于指示在计算过程中哪些元素参与计算。该接口以`DataBlock`为数据搬运单元。<br>&bull; 当`DataBlock`中的任意一个元素被`mask`筛选成有效元素时，该`DataBlock`中所有数据都会搬入至矢量数据寄存器。<br>&bull; 当`DataBlock`中所有元素都被`mask`筛选成无效元素时，该`DataBlock`中的数据不会搬入到矢量数据寄存器，对应位置的元素设置为0，即使UB越界也不会报错。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

无

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- 实际读取地址必须按32字节对齐，否则会报错。
<!-- npu="960" id9 -->
- 对于Ascend 960DT系列产品，UB总容量为384KB，用户可用容量随编译选项与编程场景变化（默认预留6KB SIMD VF栈 + 2KB Ascend C预留，可用376KB；SIMD+SIMT混编时再划分32KB～128KB作Data Cache，可用容量进一步减少）。实际参与读取的有效`DataBlock`，其读取范围必须位于实际可用UB空间内，否则会报错。
<!-- end id9 -->

<!-- npu="950" id10 -->
- 对于Ascend 950PR&950DT系列产品，UB总容量为256KB，用户可用容量随编译选项与编程场景变化（默认预留6KB SIMD VF栈 + 2KB Ascend C预留，可用248KB；SIMD+SIMT混编时再划分32KB～128KB作Data Cache，可用容量进一步减少）。实际参与读取的有效`DataBlock`，其读取范围必须位于实际可用UB空间内，否则会报错。
<!-- end id10 -->
- 当一个`DataBlock`中的元素全部被`mask`设置为无效时，该块不参与读取，对应寄存器位置的元素设置为0，即使该块地址越界也不会报错。
- 如果本指令与其他指令存在数据依赖，需要插入同步指令[asc_mem_bar](../reg_sync/asc_mem_bar.md)，保证多个指令串行化，防止出现异常数据。
- 当dtype为`int64_t`时，由于掩码创建接口不支持b64模式，需要先通过[asc_create_mask_b32](../reg_mask/asc_create_mask.md)生成b32掩码，再通过[asc_unpack_lower](../reg_permute_sel/asc_unpack.md)将其展开为适用于b64数据的掩码后传入本接口。展开后的掩码以连续8个bit为一组，仅每组最低位的bit有效，用于控制对应的一个b64元素。

    ```cpp
    vector_int64_t dst_reg;
    vector_bool mask_b32 = asc_create_mask_b32(PAT_ALL);
    vector_bool mask_b64;
    asc_unpack_lower(mask_b64, mask_b32);
    asc_loadalign(dst_reg, input, 1, 0, mask_b64);
    ```

## 调用示例

本示例采用非连续搬入和非连续搬出，以2个DataBlock为步长搬运512字节有效数据。起始地址偏移32字节，每轮处理256字节，共执行两轮；包含间隙的缓冲区大小为1056字节。Host侧逐字节校验有效数据，以及未写入区域保持0xff。

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id11 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id11 -->

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "c_api/asc_simd.h"
#include "utils/std/cmath.h"
#include "acl/acl.h"

namespace {
constexpr uint8_t MUTEX_ID = 0;
constexpr uint32_t DATA_BLOCK_BYTES = 32;
constexpr uint32_t REGISTER_BYTES = 256;
constexpr uint32_t BLOCKS_PER_REGISTER = REGISTER_BYTES / DATA_BLOCK_BYTES;
constexpr uint16_t BLOCK_STRIDE = 2;
constexpr uint16_t START_BLOCK = 1;
constexpr uint32_t DATA_BYTES = 512;
constexpr uint16_t REPEAT_COUNT = DATA_BYTES / REGISTER_BYTES;
constexpr uint16_t REPEAT_STRIDE = BLOCKS_PER_REGISTER * BLOCK_STRIDE;
constexpr uint32_t STRIDED_REPEAT_BYTES = REPEAT_STRIDE * DATA_BLOCK_BYTES;
constexpr uint32_t BUFFER_BYTES = START_BLOCK * DATA_BLOCK_BYTES + REPEAT_COUNT * STRIDED_REPEAT_BYTES;

__simd_vf__ inline void noncontinuous_vf(__ubuf__ uint8_t* output, __ubuf__ uint8_t* input, uint16_t repeat_time)
{
    input += START_BLOCK * DATA_BLOCK_BYTES;
    output += START_BLOCK * DATA_BLOCK_BYTES;
    vector_bool mask = asc_create_mask_b8(PAT_ALL);
    for (uint16_t i = 0; i < repeat_time; ++i) {
        vector_uint8_t reg;
        asc_loadalign(reg, input + i * STRIDED_REPEAT_BYTES, BLOCK_STRIDE, 0, mask);
        asc_storealign(output + i * STRIDED_REPEAT_BYTES, reg, BLOCK_STRIDE, 0, mask);
    }
}

__global__ __vector__ void noncontinuous_kernel(__gm__ uint8_t* output, __gm__ uint8_t* input)
{
    asc_init();
    __ubuf__ uint8_t input_local[BUFFER_BYTES], output_local[BUFFER_BYTES];
    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input_local, input, BUFFER_BYTES);
    // 目的缓冲区预先填充0xff，用于校验未写入区域保持原值。
    asc_copy_gm2ub_align(output_local, output, BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    constexpr uint16_t one_repeat_size = static_cast<uint16_t>(asc_get_vf_len() / sizeof(uint8_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(DATA_BYTES, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<noncontinuous_vf>(output_local, input_local, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<uint8_t> input(BUFFER_BYTES), output(BUFFER_BYTES, 0xff);
    std::vector<uint8_t> expected(BUFFER_BYTES, 0xff);
    for (uint32_t i = 0; i < BUFFER_BYTES; ++i)
        input[i] = static_cast<uint8_t>(i % 251);
    // 两轮共搬运512字节：每隔一个DataBlock搬运32字节。
    // 头部、块间间隙和尾部未被写入的位置应继续保持0xff。
    for (uint32_t i = 0; i < DATA_BYTES; ++i) {
        const uint32_t offset = START_BLOCK * DATA_BLOCK_BYTES +
                                (i / DATA_BLOCK_BYTES) * BLOCK_STRIDE * DATA_BLOCK_BYTES + i % DATA_BLOCK_BYTES;
        expected[offset] = input[offset];
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint8_t* input_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    uint8_t* output_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&output_device), BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, BUFFER_BYTES, input.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, BUFFER_BYTES, output.data(), BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    noncontinuous_kernel<<<1, 0>>>(output_device, input_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), BUFFER_BYTES, output_device, BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    const bool passed = expected == output;
    if (!passed) {
        for (uint32_t i = 0; i < BUFFER_BYTES; ++i) {
            if (output[i] != expected[i]) {
                std::cout << "Mismatch at byte " << i << ": expected " << +expected[i] << ", got " << +output[i]
                          << std::endl;
                break;
            }
        }
    }
    std::cout << (passed ? "[Success] Noncontinuous copy completed." : "[Failed] Noncontinuous copy output mismatch.")
              << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
