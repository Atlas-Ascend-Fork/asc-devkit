---
okftype: reference.api
description: "不经过DCache直接从Global Memory读取整型标量数据，用于多核访问无法按Cache Line对齐的GM地址、避免Cache Line粒度覆盖的场景。"
tag:
  - roles: [data_movement]
  - operations: [load]
  - traits: [scalar_operand, unaligned_transfer]
dependencies:
  - path: docs/zh/api/SIMD-API/c_api/cache_ctrl/asc_dcci.md
    kind: related
    condition: "与其他通路共用GM地址时需清理/失效Cache Line"
version: ">=9.2.0"
version_changes:
  - since: "9.3.0"
    kind: arch_support_extended
    scope: "page"
    scope_basis: kind_default
    note: "新增对 Ascend 960DT 系列产品（NPU 架构版本 9201）的支持。"
---
# asc_load_dev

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
<!-- npu="910" id5 -->
- Atlas训练系列产品：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="310b" id8 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id8 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/c_api/scalar_compute/scalar_load/asc_load_dev_res.md#id1 -->

## 功能说明

头文件路径为：`"c_api/scalar_compute/scalar_load.h"`。

不经过DCache直接从GM地址读取整型数据。
当多核操作GM地址且数据无法对齐到Cache Line时，经过DCache读写可能引入Cache Line粒度的数据覆盖。此时，可使用本接口绕过DCache读取GM数据。

## 函数原型

```cpp
__aicore__ inline int8_t asc_load_dev(__gm__ int8_t* addr)

__aicore__ inline uint8_t asc_load_dev(__gm__ uint8_t* addr)

__aicore__ inline int16_t asc_load_dev(__gm__ int16_t* addr)

__aicore__ inline uint16_t asc_load_dev(__gm__ uint16_t* addr)

__aicore__ inline int32_t asc_load_dev(__gm__ int32_t* addr)

__aicore__ inline uint32_t asc_load_dev(__gm__ uint32_t* addr)

__aicore__ inline int64_t asc_load_dev(__gm__ int64_t* addr)

__aicore__ inline uint64_t asc_load_dev(__gm__ uint64_t* addr)
```

## 参数说明

**表1** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| addr | 输入 | 源GM地址。支持的数据类型为`int8_t`、`uint8_t`、`int16_t`、`uint16_t`、`int32_t`、`uint32_t`、`int64_t`、`uint64_t`。 |

## 返回值说明

从GM读取的数据，返回值的数据类型与`addr`指向的数据类型一致。

## 流水类型

PIPE_S

## 约束说明

- 仅支持整型数据，不支持浮点类型。
- 本接口访问GM时绕过DCache，不维护缓存一致性。若其他核或其他通路通过缓存访问同一GM地址，可能读到旧值；需由经缓存访问该地址的核调用[asc_dcci](../../cache_ctrl/asc_dcci.md)清理或失效对应Cache Line，并使用[asc_sync_data_barrier](../../sync/intra_core_sync/asc_sync_data_barrier.md)保证访存顺序和数据可见性。

## 调用示例

具体调用示例请参考[asc_sync_data_barrier调用示例](../../sync/intra_core_sync/asc_sync_data_barrier.md)。
