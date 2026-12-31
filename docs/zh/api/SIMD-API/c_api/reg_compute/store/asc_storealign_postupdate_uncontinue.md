---
okftype: reference.api
description: "将矢量数据寄存器中的8个32字节DataBlock按步长非连续写入32字节对齐的UB地址，按掩码选择写入元素并保留未选位置的原数据，搬出后按repeat_stride自动更新目的指针。"
tag:
  - roles: [data_movement]
  - operations: [store]
  - traits: [aligned_transfer, datablock_granularity, post_update]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: related
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "遵循Reg矢量计算C API通用约束"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_sync/asc_mem_bar.md
    kind: requires
    condition: "与其他指令存在数据依赖时需要插入同步指令"
version: ">=9.0.0"
version_changes:
  - since: "9.1.0"
    kind: behavior_fixed
    scope: "page"
    scope_basis: kind_default
    note: "需要自动更新的UB目的指针参数修正为指针引用，使调用后的地址更新对调用方可见。"
  - since: "9.2.0"
    kind: behavior_fixed
    scope: "page"
    scope_basis: kind_default
    note: "修复UB目的地址按值传递的问题，确保非连续搬出后的地址更新可回写调用方。"
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增 Ascend 960DT 系列产品支持（架构 9201）。"
---
# asc_storealign_postupdate（非连续对齐搬出）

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

头文件路径为：`"c_api/reg_compute/store/storealign.h"`。

将矢量数据寄存器中的数据非连续对齐搬出到Unified Buffer（UB），启用Post Update模式在搬出后自动累加目的地址指针，便于硬件循环内连续多次调用时无需手动维护目的地址。单次搬出量为VL（256字节），支持配置掩码用于指示参与搬出的元素，掩码为1的元素写入目的地址，掩码为0的元素保留目的地址原数据。搬运过程中数据格式与内容保持不变。目的操作数为UB地址。

单条指令搬运8个DataBlock，一个DataBlock数据量为32字节。通过参数配置相邻DataBlock的步长。搬出完成后基于立即数累加目的地址指针，单位为32字节。

本接口为Reg矢量搬运接口，仅在AIV上生效。

## 函数原型

```cpp
// 占位符形式
__simd_callee__ inline void asc_storealign_postupdate(__ubuf__ <dtype>*& dst,
                                                       vector_<dtype> src,
                                                       uint16_t block_stride,
                                                       uint16_t repeat_stride,
                                                       vector_bool mask)
```

### dtype支持数据类型

`dtype`取值为：`int8_t`、`uint8_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`。

### 函数原型典型示例

```cpp
__simd_callee__ inline void asc_storealign_postupdate(__ubuf__ int8_t*& dst,
                                                      vector_int8_t src,
                                                      uint16_t block_stride,
                                                      uint16_t repeat_stride,
                                                      vector_bool mask)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst | 输入/输出 | 目的操作数（矢量）的起始地址，按指针引用传入（`__ubuf__ <dtype>*&`）。dtype须与src一致，起始地址需32字节对齐。搬出完成后该指针由硬件自动更新。 |
| src | 输入 | 源操作数（矢量数据寄存器）。dtype须与dst一致。 |
| block_stride | 输入 | 目的操作数相邻数据块之间起始地址的步长，类型为`uint16_t`，单位为32字节。 |
| repeat_stride | 输入 | 目的地址Post Update后更新的偏移量，类型为`uint16_t`，单位为32字节。 |
| mask | 输入 | 源操作数掩码（掩码寄存器），用于指示参与搬出的元素。对应位置为1时参与搬出，为0时不参与搬出。当一个`DataBlock`中的元素全部被`mask`设置为无效时，该块不参与写入，即使该块地址越界也不会报错。 |

矢量数据寄存器和掩码寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

无

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- dst起始地址需32字节对齐，否则会报错。
- UB容量上限为256KB，用户可用容量随编译选项与编程场景变化（默认预留6KB SIMD VF栈+2KB Ascend C预留，可用248KB；SIMD+SIMT混编时再划分32KB~128KB作Data Cache，可用容量进一步减少）。实际参与写入的`DataBlock`，其访问范围必须位于实际可用UB空间内，否则会报错。
- 如果本指令与其他指令存在数据依赖，需要插入同步指令[asc_mem_bar](../reg_sync/asc_mem_bar.md)，保证多个指令串行化，防止出现异常数据。
- mask比特位为0的位置采用保持模式：dst对应位置保持原值不变，不写入src数据。
- 当一个`DataBlock`中的元素全部被`mask`设置为无效时，该块不参与写入，即使该块地址越界也不会报错。
- 本次搬出的各`DataBlock`写入地址由当前`dst`和`block_stride`确定，且须32字节对齐。`repeat_stride`用于搬出后更新`dst`，更新后用于下一次搬出的地址仍须32字节对齐，否则会报错。

## 调用示例

本示例采用非连续搬入和非连续搬出，以2个DataBlock为步长搬运512字节有效数据。起始地址偏移32字节，每轮处理256字节，共执行两轮；包含间隙的缓冲区大小为1056字节。Host侧逐字节校验有效数据，以及未写入区域保持0xff。Post Update每轮自动将目的指针增加16个DataBlock（512字节）。

将代码保存为`examples.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id9 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng examples.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id9 -->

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
        asc_loadalign_postupdate(reg, input, BLOCK_STRIDE, REPEAT_STRIDE, mask);
        asc_storealign_postupdate(output, reg, BLOCK_STRIDE, REPEAT_STRIDE, mask);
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
