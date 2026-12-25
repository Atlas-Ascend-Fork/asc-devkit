---
type: API
title: SetInputStartPosition
description: 设置单核上特征矩阵Input载入数据的起始位置。
tags:
- task.lookup
- topic.implementation.api_layer.high_level_api
- topic.compute.neighborhood.convolution
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/adv_api/convolution_compute/Conv3D_Kernel/SetInputStartPosition.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-09-08T03:31:04Z'
platforms:
- a2
- a3
source_headers:
- include/adv_api/conv/conv3d/conv3d_intf.h
---

# SetInputStartPosition

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：不支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：不支持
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
- Atlas推理系列产品Vector Core：不支持
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas训练系列产品：不支持
<!-- end id7 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/adv_api/convolution_compute/Conv3D_Kernel/SetInputStartPosition_res.md#id1 -->

## 功能说明

设置单核上特征矩阵Input载入数据的起始位置。

## 函数原型

```cpp
__aicore__ inline void SetInputStartPosition(int64_t diStartPos, int64_t mStartPos)
```

## 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| diStartPos | 输入 | 单核上Din方向起始位置。 |
| mStartPos | 输入 | 单核上M方向起始位置。 |

## 返回值说明

无

## 约束说明

无

## 调用示例

```cpp
conv3dApi.SetInputStartPosition(diIdxStart, mIdxStart);
```
