---
okftype: reference.api
description: "将两个矢量数据寄存器交织后从当前UB目的地址连续搬出，每次写入512字节，不支持掩码。写入完成后按步长自动更新目的指针。"
tag:
  - roles: [data_movement]
  - operations: [interleave, store]
  - traits: [aligned_transfer, post_update]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/type/data_type_definition.md
    kind: related
    condition: "矢量数据寄存器的定义"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/overview.md
    kind: constrained_by
    condition: "适用Reg矢量计算C API通用约束"
  - path: docs/zh/api/SIMD-API/c_api/reg_compute/reg_sync/asc_mem_bar.md
    kind: requires
    condition: "与其他指令存在UB数据依赖时用于保证执行顺序"
version: ">=9.3.0"
version_changes: []
---
# asc_storealign_intlv_postupdate

## 产品支持情况

<!-- npu="950" id1 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3系列产品：不支持
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2系列产品：不支持
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas训练系列产品：不支持
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/reg_compute/store/asc_storealign_intlv_postupdate_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/reg_compute/store/storealign.h"`。

将两个矢量数据寄存器中的数据按元素顺序交织后连续对齐搬出到Unified Buffer（UB）。从0开始编号，`src0`的元素写入偶数下标位置，`src1`的元素写入奇数下标位置。单次搬出量为`2 × VL`（共512字节），不支持配置掩码。搬运过程中数据格式与内容保持不变。启用Post Update模式，搬运完成后自动更新目的地址，便于硬件循环内连续多次调用时无需手动维护目的地址。

目的操作数为UB地址。本接口为Reg矢量搬运接口，仅在AIV上生效。

## 函数原型

```c
// 占位符形式
__simd_callee__ inline void asc_storealign_intlv_postupdate(__ubuf__ <dtype>*& dst,
                                                            vector_<dtype> src0,
                                                            vector_<dtype> src1,
                                                            int32_t offset)
```

### dtype支持数据类型

<!-- npu="950" id8 -->
Ascend 950PR&950DT系列产品支持的数据类型如下：
`dtype`取值为：`int4b_t`、`int8_t`、`uint8_t`、`fp4x2_e2m1_t`、`fp4x2_e1m2_t`、`hifloat8_t`、`fp8_e8m0_t`、`fp8_e5m2_t`、`fp8_e4m3fn_t`、`int16_t`、`uint16_t`、`half`、`bfloat16_t`、`int32_t`、`uint32_t`、`float`。
<!-- end id8 -->

对应矢量寄存器类型`vector_<dtype>`，`int4b_t`对应`vector_int4x2_t`。

对于`int4b_t`、`fp4x2_e2m1_t`和`fp4x2_e1m2_t`，每两个4 bit值共用1个字节，接口以字节为存储单元进行搬运。

### 函数原型典型示例

```c
__simd_callee__ inline void asc_storealign_intlv_postupdate(__ubuf__ int8_t*& dst,
                                                            vector_int8_t src0,
                                                            vector_int8_t src1,
                                                            int32_t offset)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
|---|---|---|
| dst | 输入/输出 | 目的操作数（矢量）的起始地址，按指针引用传入（`__ubuf__ <dtype>*&`）。起始地址需32字节对齐，每次搬出范围需位于可用UB空间内。搬出完成后该指针由硬件自动更新。 |
| src0 | 输入 | 源操作数0（矢量数据寄存器），提供交织结果中偶数下标位置的数据。`dtype`须与`dst`一致。 |
| src1 | 输入 | 源操作数1（矢量数据寄存器），提供交织结果中奇数下标位置的数据。`dtype`须与`dst`一致。 |
| offset | 输入 | 地址偏移量，类型为`int32_t`，搬运完成后用于更新目的地址。`offset`的单位为元素。对于`int4b_t`、`fp4x2_e2m1_t`和`fp4x2_e1m2_t`，每个存储单元占1个字节，包含两个4 bit值，`offset`以该存储单元为单位。 |

矢量数据寄存器的详细说明请参见[reg数据类型定义](../../defs/type/data_type_definition.md)。

## 返回值说明

无

## 约束说明

### 通用约束

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
<!-- npu="950" id9 -->
- 针对Ascend 950PR&950DT系列产品，UB容量上限为256KB，用户可用容量随编译选项与编程场景变化（默认预留6KB SIMD VF栈和2KB Ascend C预留空间，可用248KB；SIMD+SIMT混编时再划分32KB ~ 128KB作为Data Cache，可用容量进一步减少）。每次搬出的写入范围和Post Update后的地址不可超过实际可用容量，否则会报错。
<!-- end id9 -->
- 如果本指令与其他指令存在数据依赖，需要插入同步指令[asc_mem_bar](../reg_sync/asc_mem_bar.md)，保证多个指令串行化，防止出现异常数据。

### 指令约束

- 每次搬出的起始地址需32字节对齐，Post Update后的`dst`新地址仍需32字节对齐，否则下一次调用本接口会报错。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="950" id10 -->
以Ascend 950PR&950DT系列产品（对应NPU架构为`dav-3510`）为例，编译运行命令如下：

```bash
bisheng example.asc -o main --npu-arch=dav-3510 && ./main
```
<!-- end id10 -->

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
constexpr uint32_t INPUT_ELEMENTS = 2 * ELEMENTS_PER_REGISTER;
constexpr uint32_t OUTPUT_ELEMENTS = 2 * INPUT_ELEMENTS;
constexpr uint32_t INPUT_BYTES = INPUT_ELEMENTS * sizeof(uint16_t);
constexpr uint32_t OUTPUT_BYTES = OUTPUT_ELEMENTS * sizeof(uint16_t);

__simd_vf__ inline void store_intlv_postupdate_vf(
    __ubuf__ uint16_t* dst, __ubuf__ uint16_t* input0, __ubuf__ uint16_t* input1, uint16_t one_repeat_size,
    uint16_t repeat_time)
{
    vector_uint16_t src0;
    vector_uint16_t src1;
    for (uint16_t i = 0; i < repeat_time; ++i) {
        asc_loadalign(src0, input0 + i * one_repeat_size);
        asc_loadalign(src1, input1 + i * one_repeat_size);
        asc_storealign_intlv_postupdate(dst, src0, src1, 2 * one_repeat_size);
    }
}

__global__ __vector__ void store_intlv_postupdate_kernel(
    __gm__ uint16_t* output, __gm__ uint16_t* input0, __gm__ uint16_t* input1)
{
    asc_init();
    __ubuf__ uint16_t output_local[OUTPUT_ELEMENTS];
    __ubuf__ uint16_t input0_local[INPUT_ELEMENTS];
    __ubuf__ uint16_t input1_local[INPUT_ELEMENTS];

    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(input0_local, input0, INPUT_BYTES);
    asc_copy_gm2ub_align(input1_local, input1, INPUT_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    uint16_t one_repeat_size = static_cast<uint16_t>(asc_get_vf_len() / sizeof(uint16_t));
    uint16_t repeat_time = static_cast<uint16_t>(AscendC::Std::ceil_div(INPUT_ELEMENTS, one_repeat_size));
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<store_intlv_postupdate_vf>(output_local, input0_local, input1_local, one_repeat_size, repeat_time);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(output, output_local, OUTPUT_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}

bool CheckAcl(aclError status, const char* operation)
{
    if (status != ACL_SUCCESS) {
        std::cerr << operation << " failed: " << status << '\n';
        return false;
    }
    return true;
}

bool CheckOutput(
    const std::vector<uint16_t>& output, const std::vector<uint16_t>& input0, const std::vector<uint16_t>& input1,
    uint16_t one_repeat_size)
{
    for (uint32_t i = 0; i < OUTPUT_ELEMENTS; ++i) {
        const uint32_t segment = i / (2 * one_repeat_size);
        const uint32_t relative = i % (2 * one_repeat_size);
        const uint32_t input_index = segment * one_repeat_size + relative / 2;
        // 偶数位置来自input0，奇数位置来自input1。
        const uint16_t expected = relative % 2 == 0 ? input0[input_index] : input1[input_index];
        if (output[i] != expected) {
            std::cerr << "Output mismatch at index " << i << '\n';
            return false;
        }
    }
    return true;
}
} // namespace

int main()
{
    std::vector<uint16_t> input0(INPUT_ELEMENTS);
    std::vector<uint16_t> input1(INPUT_ELEMENTS);
    std::vector<uint16_t> output(OUTPUT_ELEMENTS);
    for (uint32_t i = 0; i < INPUT_ELEMENTS; ++i) {
        input0[i] = static_cast<uint16_t>(i + 1);
        input1[i] = static_cast<uint16_t>(i + 1001);
    }

    if (!CheckAcl(aclInit(nullptr), "aclInit")) {
        return 1;
    }
    if (!CheckAcl(aclrtSetDevice(0), "aclrtSetDevice")) {
        aclFinalize();
        return 1;
    }

    void* buffer = nullptr;
    bool passed =
        CheckAcl(aclrtMalloc(&buffer, 2 * INPUT_BYTES + OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST), "aclrtMalloc");
    if (passed) {
        auto* input0_device = static_cast<uint16_t*>(buffer);
        auto* input1_device = input0_device + INPUT_ELEMENTS;
        auto* output_device = input1_device + INPUT_ELEMENTS;

        passed = CheckAcl(
                     aclrtMemcpy(input0_device, INPUT_BYTES, input0.data(), INPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE),
                     "Copy input0 to device") &&
                 CheckAcl(
                     aclrtMemcpy(input1_device, INPUT_BYTES, input1.data(), INPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE),
                     "Copy input1 to device");
        if (passed) {
            store_intlv_postupdate_kernel<<<1, 0>>>(output_device, input0_device, input1_device);
            passed =
                CheckAcl(aclrtSynchronizeDevice(), "aclrtSynchronizeDevice") &&
                CheckAcl(
                    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST),
                    "Copy output to host") &&
                CheckOutput(output, input0, input1, ELEMENTS_PER_REGISTER);
        }
        passed = CheckAcl(aclrtFree(buffer), "aclrtFree") && passed;
    }

    passed = CheckAcl(aclrtResetDevice(0), "aclrtResetDevice") && passed;
    passed = CheckAcl(aclFinalize(), "aclFinalize") && passed;
    if (passed) {
        std::cout << "[Success] asc_storealign_intlv_postupdate completed." << '\n';
    }
    return passed ? 0 : 1;
}
```

第一段交织结果以`[1, 1001, 2, 1002, …]`开头，第二段以`[129, 1129, 130, 1130, …]`开头。程序逐元素校验两段交织结果，通过时输出以下内容。

```text
[Success] asc_storealign_intlv_postupdate completed.
```
