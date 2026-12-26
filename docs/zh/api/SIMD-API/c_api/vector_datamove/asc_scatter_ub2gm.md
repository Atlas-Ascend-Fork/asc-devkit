---
okftype: reference.api
description: "在Ascend 960DT的AIV上按偏移列表将UB中的数据离散写入GM。src_stride控制Normal或Compact排布，读取UB时按32字节补齐，写入GM时丢弃补齐数据。"
tag:
  - roles: [data_movement]
  - operations: [scatter]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/defs/enum/asc_store_l2_cache_mode.md
    kind: related
  - path: docs/zh/api/SIMD-API/c_api/sync/overview.md
    kind: related
version: ">=9.3.0"
version_changes: []
---
# asc_scatter_ub2gm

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/vector_datamove/asc_scatter_ub2gm_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/vector_datamove/vector_datamove.h"`。

本接口支持通过偏移列表将Unified Buffer（UB）中的数据离散搬运到Global Memory（GM）上。

若搬运数据长度非32字节对齐，硬件在读取UB数据时补充dummy假数据，将搬运数据补齐至32字节对齐。写入GM时会丢弃补充的dummy假数据。可通过配置参数`src_stride`选择Normal模式或Compact模式：

- Normal模式：将`src_stride`设置为大于`burst_len`且满足32字节对齐的值，每个数据块单独进行32字节对齐处理。
    - 若`burst_len`为32字节对齐，不会读取dummy假数据，从UB读取的所有数据都会写入GM。
    - 若`burst_len`非32字节对齐，读取UB数据时会补充dummy假数据至32字节对齐，写入GM时会丢弃补充的dummy假数据。
- Compact模式：将`src_stride`设置为`burst_len`。多个数据块在UB中紧密排列，在32字节补齐处理上被视为一个整体；若所有数据块的总长度非32字节对齐，则仅在整体末尾补充dummy假数据至32字节对齐，写入GM时会丢弃补充的dummy假数据。

例如，搬运3个长度为48字节的数据块时：

- Normal模式下将`src_stride`设置为64，各数据块在UB中的起始偏移依次为0、64、128，每个数据块分别补充16字节dummy假数据。
- Compact模式下将`src_stride`设置为48，各数据块在UB中的起始偏移依次为0、48、96，仅在144字节有效数据的末尾补充16字节dummy假数据。

**图1**  Normal模式32字节补齐示意图
![Normal模式32字节补齐示意图](../../../figures/svg/asc_scatter_ub2gm_normal_padding.drawio.svg)

**图2**  Compact模式32字节补齐示意图
![Compact模式32字节补齐示意图](../../../figures/svg/asc_scatter_ub2gm_compact_padding.drawio.svg)

本接口仅在AIV上生效。

## 函数原型

```cpp
// 占位符形式
__aicore__ inline void asc_scatter_ub2gm(__gm__ <dtype>* dst,
                                         __ubuf__ <dtype>* src,
                                         uint8_t offset_type,
                                         __ubuf__ void* offset_addr,
                                         asc_store_l2_cache_mode l2_cache_mode,
                                         uint32_t burst_len,
                                         uint32_t src_stride,
                                         uint32_t offset_num)
```

### dtype支持数据类型

`dtype`取值为：`uint8_t`、`uint16_t`、`uint32_t`、`uint64_t`。

### 函数原型典型示例

```cpp
// 示例：源与目的数据类型为uint32_t
__aicore__ inline void asc_scatter_ub2gm(__gm__ uint32_t* dst,
                                         __ubuf__ uint32_t* src,
                                         uint8_t offset_type,
                                         __ubuf__ void* offset_addr,
                                         asc_store_l2_cache_mode l2_cache_mode,
                                         uint32_t burst_len,
                                         uint32_t src_stride,
                                         uint32_t offset_num)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :--- | :--- |
| dst | 输出 | 目的GM的起始地址。需要与dtype对齐。 |
| src | 输入 | 源UB的起始地址。需要32字节对齐。 |
| offset_type | 输入 | 地址偏移的数据类型。取值说明如下：<br>&bull; `0`：int32_t。 <br>&bull; `1`：int64_t。 |
| offset_addr | 输入 | 偏移列表在UB的起始地址，需要32字节对齐。偏移列表中的值为每个数据块在dst中对应的地址偏移量，该偏移量相对于dst的起始基地址而言，偏移量需满足dtype字节对齐。如果某个值为负数，那么其对应的数据块不会被写入目标地址。 |
| l2_cache_mode | 输入 | [asc_store_l2_cache_mode](../defs/enum/asc_store_l2_cache_mode.md)类型的枚举值，配置数据在L2 Cache中的管理策略。 |
| burst_len | 输入 | 待搬运的每个连续传输数据块的长度，单位为字节，需要与dtype对齐。取值范围：[1, $2^{21}−1$]。 |
| src_stride | 输入 | 源操作数相邻连续数据块的距离（前面一个数据块的头与后面一个数据块的头的间隔），单位为字节，用于选择数据搬运模式。取值范围：[0, $2^{21}−1$]。<br>&bull; 等于`burst_len`：Compact模式，源数据块在UB中紧密排列，`src_stride`支持字节对齐。<br>&bull; 大于`burst_len`：Normal模式，`src_stride`需要满足32字节对齐要求。 |
| offset_num | 输入 | 偏移列表的元素个数。取值范围：[1, $2^{21}−1$]。 |

## 返回值说明

无

## 流水类型

PIPE_MTE3

## 约束说明

### 通用约束

- 本接口在非AIV上调用直接返回。
- 各存储单元的空间大小和对齐要求请参考[存储单元说明](../general_description_and_constraints.md#存储单元说明)。
- 如果本指令与其他指令存在数据依赖，需要插入[同步指令](../sync/overview.md)，保证多个指令串行化，防止出现异常数据。
- `dst`需满足dtype字节对齐：dtype为b16时需为2的倍数，dtype为b32时需为4的倍数，dtype为b64时需为8的倍数。
- `burst_len`需满足dtype字节对齐。
- 偏移列表中的地址偏移量需满足dtype字节对齐。
- `src_stride`应该设置为大于或等于`burst_len`的值，否则可能会出现**硬件未定义行为**。

## 调用示例

将代码保存为`example.asc`后，可通过`bisheng`命令编译运行，其中`--npu-arch`参数需根据实际产品型号指定对应的NPU架构，具体产品与NPU架构的映射关系请参考[\_\_NPU\_ARCH\_\_](../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md#npu-arch)。

<!-- npu="960" id9 -->
本示例使用`asc_copy_gm2ub_align`的三参数重载，将源数据和偏移列表连续搬入UB。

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

constexpr uint32_t INPUT_BYTES = 128;
constexpr uint32_t INPUT_ELEMENTS = INPUT_BYTES / sizeof(uint32_t);
constexpr uint32_t OUTPUT_BYTES = 256;
constexpr uint32_t OUTPUT_ELEMENTS = OUTPUT_BYTES / sizeof(uint32_t);
constexpr uint32_t OFFSET_NUM = 4;
constexpr uint32_t OFFSET_BYTES = OFFSET_NUM * sizeof(int32_t);
constexpr uint32_t OFFSET_LOCAL_BYTES = 32;
constexpr uint32_t BURST_BYTES = 24;
constexpr uint32_t SRC_STRIDE_BYTES = 32;

__global__ __vector__ void asc_scatter_ub2gm_kernel(
    __gm__ uint32_t* output, __gm__ uint32_t* input, __gm__ int32_t* offsets)
{
    __ubuf__ uint32_t src_local[INPUT_ELEMENTS];
    __ubuf__ int32_t offset_local[OFFSET_LOCAL_BYTES / sizeof(int32_t)];
    asc_copy_gm2ub_align(src_local, input, INPUT_BYTES);
    // 偏移列表需位于UB且32字节对齐，先将其从GM搬入UB。
    asc_copy_gm2ub_align(offset_local, offsets, OFFSET_BYTES);
    // PIPE_MTE3等待PIPE_MTE2完成源数据和偏移列表的搬入。
    asc_sync_notify(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE3, EVENT_ID0);
    // 每块写入24字节，源步长为32字节，补齐读取的8字节不会写入GM。
    asc_scatter_ub2gm(output, src_local, 0, offset_local,
        asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM, BURST_BYTES, SRC_STRIDE_BYTES, OFFSET_NUM);
    asc_sync();
}

void print_data(const char* name, const std::vector<uint32_t>& data)
{
    std::cout << name << ":";
    const uint32_t count = data.size() < 64 ? data.size() : 64;
    for (uint32_t i = 0; i < count; ++i) std::cout << ' ' << data[i];
    if (data.size() > count) std::cout << " ...";
    std::cout << std::endl;
}
} // namespace

int main()
{
    std::vector<uint32_t> input(INPUT_ELEMENTS);
    std::vector<uint32_t> output(OUTPUT_ELEMENTS, 0);
    std::vector<uint32_t> golden(OUTPUT_ELEMENTS, 0);
    const std::vector<int32_t> offsets = {0, 64, 128, 192};
    for (uint32_t i = 0; i < input.size(); ++i) input[i] = i + 1;
    for (uint32_t block = 0; block < OFFSET_NUM; ++block) {
        const uint32_t src_begin = block * SRC_STRIDE_BYTES / sizeof(uint32_t);
        const uint32_t dst_begin = offsets[block] / sizeof(uint32_t);
        for (uint32_t i = 0; i < BURST_BYTES / sizeof(uint32_t); ++i) {
            golden[dst_begin + i] = input[src_begin + i];
        }
    }
    aclInit(nullptr);
    aclrtSetDevice(0);
    uint32_t *input_device = nullptr, *output_device = nullptr;
    int32_t* offsets_device = nullptr;
    aclrtMalloc(reinterpret_cast<void**>(&input_device), INPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&output_device), OUTPUT_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc(reinterpret_cast<void**>(&offsets_device), OFFSET_BYTES, ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(input_device, INPUT_BYTES, input.data(), INPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(output_device, OUTPUT_BYTES, output.data(), OUTPUT_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(offsets_device, OFFSET_BYTES, offsets.data(), OFFSET_BYTES, ACL_MEMCPY_HOST_TO_DEVICE);
    asc_scatter_ub2gm_kernel<<<1, 0>>>(output_device, input_device, offsets_device);
    aclrtSynchronizeDevice();
    aclrtMemcpy(output.data(), OUTPUT_BYTES, output_device, OUTPUT_BYTES, ACL_MEMCPY_DEVICE_TO_HOST);
    print_data("Input", input);
    print_data("Output", output);
    print_data("Golden", golden);
    const bool passed = output == golden;
    std::cout << (passed ? "[Success] asc_scatter_ub2gm passed."
                        : "[Failed] asc_scatter_ub2gm failed.") << std::endl;
    aclrtFree(input_device);
    aclrtFree(output_device);
    aclrtFree(offsets_device);
    aclrtResetDevice(0);
    aclFinalize();
    return passed ? 0 : 1;
}
```
