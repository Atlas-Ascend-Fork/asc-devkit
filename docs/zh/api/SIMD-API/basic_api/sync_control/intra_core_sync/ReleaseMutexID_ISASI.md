---
type: API
title: ReleaseMutexID
description: 从框架释放一个MutexID，与AllocMutexID配合使用，防止MutexID耗尽。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.implementation.synchronization
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/sync_control/intra_core_sync/ReleaseMutexID_ISASI.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-09-08T03:31:04Z'
platforms:
- '950'
source_headers:
- include/basic_api/kernel_common.h
---

# ReleaseMutexID \(ISASI\)<a name="ZH-CN_TOPIC_0000002406521145"></a>

## 产品支持情况<a name="section1550532418810"></a>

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/sync_control/intra_core_sync/ReleaseMutexID_ISASI_res.md#id1 -->

## 功能说明<a name="section1386110162210"></a>

头文件路径为：`"basic_api/kernel_common.h"`。

释放通过[AllocMutexID](AllocMutexID_ISASI.md)从框架获取的MutexID。采用静态Tensor编程范式时，MutexID必须由开发者自行规划和管理，不可以调用本接口；相关约束请参见[Mutex说明](Mutex_ISASI.md)。

## 函数原型<a name="section620mcpsimp"></a>

```cpp
__aicore__ inline void ReleaseMutexID(MutexID id)
```

## 参数说明<a name="section622mcpsimp"></a>

**表1**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| id | 输入 | MutexID类型，应传入调用AllocMutexID获得的MutexID。 |

## 返回值说明<a name="section640mcpsimp"></a>

无

## 约束说明<a name="section633mcpsimp"></a>

MutexID有数量限制，使用结束后应立即调用[ReleaseMutexID](ReleaseMutexID_ISASI.md)释放，防止MutexID耗尽。

## 调用示例<a name="section837496171220"></a>

示例请参考[Lock调用示例](Lock.md#section123275308128)。
