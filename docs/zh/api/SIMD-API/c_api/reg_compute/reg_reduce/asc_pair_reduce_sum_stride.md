---
okftype: reference.api
description: "按掩码对相邻元素两两求和。half 结果每四个位置依次存放两个和与两个零，float 结果每两个位置存放一个和与一个零。"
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
# asc_pair_reduce_sum_stride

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

根据`mask`将源操作数`src`中每两个相邻元素相加，得到计算结果。结果按顺序间隔存放在目的操作数`dst`中，未存放求和结果的元素置0。对于不同的数据类型，结果的存放方式如下：

- `half`：从下标0开始，每4个元素为一组。每组前两个元素依次存放两个求和结果，后两个元素置0，如[图1](#fig-pair-reduce-sum-stride-half)所示。
- `float`：从下标0开始，每2个元素为一组。每组第一个元素存放一个求和结果，第二个元素置0，如[图2](#fig-pair-reduce-sum-stride-float)所示。

**图1** half类型相邻元素求和及结果存放示意图<a id="fig-pair-reduce-sum-stride-half"></a>

![half类型相邻元素求和及结果存放示意图](../../../../figures/svg/asc_pair_reduce_sum_stride_half.drawio.svg)

**图2** float类型相邻元素求和及结果存放示意图<a id="fig-pair-reduce-sum-stride-float"></a>

![float类型相邻元素求和及结果存放示意图](../../../../figures/svg/asc_pair_reduce_sum_stride_float.drawio.svg)

设$N$为`src`中的元素个数，$mask_k$为第$k$个源元素对应的掩码位。第$i$对相邻元素（$0 \le i < N/2$）的求和结果$r_i$计算如下：

$$
r_i = \sum_{k \in S_i} src_k,
\qquad S_i = \{k \in \{2i, 2i+1\} \mid mask_k = 1\}
$$

若一对相邻元素均不参与计算，则该对元素的求和结果为0。

本接口为Reg矢量计算接口，仅在AIV上生效。

## 函数原型

```c
// 通过函数返回值返回结果（占位符形式）
__simd_callee__ inline vector_<dtype> asc_pair_reduce_sum_stride(vector_<dtype> src,
                                                                vector_bool mask)

// 通过引用参数输出结果（占位符形式）
__simd_callee__ inline void asc_pair_reduce_sum_stride(vector_<dtype>& dst,
                                                       vector_<dtype> src,
                                                       vector_bool mask)
```

### dtype支持数据类型

`dtype`取值为：`half`、`float`。

### 函数原型典型示例

```c
// 示例：对half矢量数据寄存器执行相邻元素相加
__simd_callee__ inline void asc_pair_reduce_sum_stride(vector_half& dst,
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

- 通过引用参数输出结果：计算结果写入`dst`。
- 通过函数返回值返回结果：返回计算结果，类型为矢量数据寄存器，与`src`的数据类型一致。

## 约束说明

- Reg矢量计算C API通用约束请参见[通用约束](../overview.md#通用约束)。
- `dst`与`src`的数据类型需要保持一致。
- `mask`应按`src`的元素位宽构造：`half`使用b16掩码（如`asc_create_mask_b16`），`float`使用b32掩码（如`asc_create_mask_b32`）。
- `mask`指定源操作数是否参与计算，不参与计算的元素被当作0进行累加。例如：
  - 若连续两个元素a、b均不参与计算，目的操作数结果为0。
  - 若连续两个元素a、b仅元素a参与计算，目的操作数结果为a。
  - 若连续两个元素a、b仅元素b参与计算，目的操作数结果为b。
- 当所有元素均不参与计算（`mask`全为0）时，`dst`中的所有元素均为+0。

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
constexpr uint32_t TOTAL_LENGTH = 137;
constexpr uint32_t REPEAT_COUNT = (TOTAL_LENGTH + ELEMENTS_PER_REGISTER - 1) / ELEMENTS_PER_REGISTER;
// 尾轮也按整寄存器分配空间，避免整寄存器读写越界。
constexpr uint32_t PADDED_ELEMENT_COUNT = REPEAT_COUNT * ELEMENTS_PER_REGISTER;
constexpr uint32_t PADDED_BUFFER_BYTES = PADDED_ELEMENT_COUNT * sizeof(float);

__simd_vf__ inline void compute(__ubuf__ float* dst, __ubuf__ float* src, uint32_t one_repeat_size,
                               uint32_t repeat_count)
{
    uint32_t remaining_length = TOTAL_LENGTH;
    vector_bool store_mask = asc_create_mask_b32(PAT_ALL);
    for (uint32_t i = 0; i < repeat_count; ++i) {
        const uint32_t offset = i * one_repeat_size;
        vector_float src_reg;
        vector_float dst_reg;
        vector_bool mask = asc_update_mask_b32(remaining_length);
        asc_loadalign(src_reg, src + offset);
        asc_pair_reduce_sum_stride(dst_reg, src_reg, mask);
        // 保留间隔布局，连同指令写入的零一起搬出。
        asc_storealign(dst + offset, dst_reg, store_mask);
    }
}

__global__ __vector__ void asc_pair_reduce_sum_stride_kernel(__gm__ float* dst, __gm__ float* src)
{
    asc_init();
    __ubuf__ float src_local[PADDED_ELEMENT_COUNT];
    __ubuf__ float dst_local[PADDED_ELEMENT_COUNT];

    asc_lock(PIPE_MTE2, MUTEX_ID);
    asc_copy_gm2ub_align(src_local, src, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE2, MUTEX_ID);

    const uint32_t one_repeat_size = asc_get_vf_len() / sizeof(float);
    const uint32_t repeat_count = (TOTAL_LENGTH + one_repeat_size - 1) / one_repeat_size;
    asc_lock(PIPE_V, MUTEX_ID);
    asc_vf_call<compute>(dst_local, src_local, one_repeat_size, repeat_count);
    asc_unlock(PIPE_V, MUTEX_ID);

    asc_lock(PIPE_MTE3, MUTEX_ID);
    asc_copy_ub2gm_align(dst, dst_local, PADDED_BUFFER_BYTES);
    asc_unlock(PIPE_MTE3, MUTEX_ID);
    asc_sync();
}
} // namespace

int main()
{
    std::vector<float> src(PADDED_ELEMENT_COUNT, 0.0f);
    std::vector<float> output(PADDED_ELEMENT_COUNT, 0.0f);
    std::vector<float> golden(PADDED_ELEMENT_COUNT, 0.0f);
    for (uint32_t i = 0; i < TOTAL_LENGTH; ++i) {
        src[i] = static_cast<float>(i + 1) * 0.25f;
    }
    // float的和值写入偶数下标元素，奇数下标元素置0。
    for (uint32_t i = 0; i < TOTAL_LENGTH; i += 2) {
        golden[i] = src[i] + (i + 1 < TOTAL_LENGTH ? src[i + 1] : 0.0f);
    }

    aclInit(nullptr);
    aclrtSetDevice(0);
    float* src_device = nullptr;
    float* dst_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&src_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&dst_device), PADDED_BUFFER_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(src_device, PADDED_BUFFER_BYTES, src.data(), PADDED_BUFFER_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);

    asc_pair_reduce_sum_stride_kernel<<<1, 0>>>(dst_device, src_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), PADDED_BUFFER_BYTES, dst_device, PADDED_BUFFER_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);

    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_pair_reduce_sum_stride passed."
                         : "[Failed] asc_pair_reduce_sum_stride failed.") << std::endl;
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
| [asc_pair_reduce_sum](asc_pair_reduce_sum.md) | 需要将相邻元素的求和结果连续存放在目的寄存器的低半部分时，使用`asc_pair_reduce_sum`。本接口将结果间隔存放。 |
