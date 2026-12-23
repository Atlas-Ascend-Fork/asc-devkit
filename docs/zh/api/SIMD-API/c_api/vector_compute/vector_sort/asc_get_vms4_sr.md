---
okftype: reference.api
description: "获取asc_mrgsort4操作后4个队列各自已处理的Region Proposal个数，结果按队列顺序写入长度为4的数组，需将asc_mrgsort4的if_exhausted_suspension配置为true，并在同步后调用。"
tag:
  - roles: [query]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/vector_compute/vector_sort/asc_mrgsort4.md
    kind: requires
    condition: "需与该归并接口配合使用，且其if_exhausted_suspension需配置为true"
version: ">=8.5.0"
version_changes: []
---
# asc_get_vms4_sr

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3系列产品：支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2系列产品：支持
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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/vector_compute/vector_sort/asc_get_vms4_sr_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/vector_compute/compute/vector_sort.h"`。

asc_get_vms4_sr接口需与[asc_mrgsort4](asc_mrgsort4.md)接口配合使用。当asc_mrgsort4接口中的`if_exhausted_suspension`参数设置为`true`时，若某个输入队列中的数据耗尽，asc_mrgsort4会停止执行。此时，可调用asc_get_vms4_sr接口来获取4个队列里已经处理过的[Region Proposal](../../../basic_api/memory_vector_compute/sort_and_merge_ISASI/overview.md)个数，并依次存储在`sorted_num[0]`～`sorted_num[3]`中。

## 函数原型

```cpp
__aicore__ inline void asc_get_vms4_sr(uint16_t sorted_num[4])
```

## 参数说明

**表1** 参数说明

|参数名|输入/输出|描述|
|---|---|---|
| sorted_num | 输出 | 长度为4的uint16_t数组，依次存储4个队列中已经处理过的Region Proposal个数。<br>`sorted_num[0]`～`sorted_num[3]`分别对应asc_mrgsort4的`src[0]`～`src[3]`队列。 |

## 返回值说明

无

## 流水类型

PIPE_S

## 约束说明

- 需和[asc_mrgsort4](asc_mrgsort4.md)操作配合使用，且asc_mrgsort4中的`if_exhausted_suspension`参数必须配置为`true`。
- 需通过同步操作确保[asc_mrgsort4](asc_mrgsort4.md)执行完成后再调用本接口获取结果。可使用[asc_sync_notify](../../sync/intra_core_sync/asc_sync_notify.md)与[asc_sync_wait](../../sync/intra_core_sync/asc_sync_wait.md)进行PIPE_V到PIPE_S同步（见[调用示例](#调用示例)）。

## 调用示例

```cpp
// 4条队列，每条队列包含32个Region Proposal，每个Region Proposal占8字节
constexpr uint16_t element_length = 32;
constexpr uint16_t array_length = element_length * 2;
__ubuf__ float src_workspace[array_length * ASC_C_API_MRGSORT_ELEMENT_LEN];
__ubuf__ float* src[ASC_C_API_MRGSORT_ELEMENT_LEN];
__ubuf__ float dst[array_length * ASC_C_API_MRGSORT_ELEMENT_LEN];

src[0] = &src_workspace[0];
src[1] = &src_workspace[1 * array_length];
src[2] = &src_workspace[2 * array_length];
src[3] = &src_workspace[3 * array_length];

// if_exhausted_suspension配置为true，某条队列耗尽后asc_mrgsort4停止执行
asc_mrgsort4(dst, src, 1, element_length, element_length, element_length, element_length, true, 0b1111);
// 等待asc_mrgsort4执行完成后再读取结果
asc_sync_notify(PIPE_V, PIPE_S, EVENT_ID0);
asc_sync_wait(PIPE_V, PIPE_S, EVENT_ID0);

uint16_t sorted_num[ASC_C_API_MRGSORT_ELEMENT_LEN];
asc_get_vms4_sr(sorted_num);
// sorted_num[0]～sorted_num[3]分别为队列0～队列3已处理的Region Proposal个数
```
