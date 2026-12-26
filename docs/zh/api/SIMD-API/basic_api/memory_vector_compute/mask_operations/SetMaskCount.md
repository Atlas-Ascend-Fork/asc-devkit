---
type: API
title: SetMaskCount
description: 设置Mask模式为Counter模式，直接传入计算数据量，实际迭代次数由Vector计算单元自动推断。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.implementation.masking
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/mask_operations/SetMaskCount.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-11-03T03:31:27Z'
platforms:
- '950'
- a2
- a3
- 310p
- 310b
- kirin_x90
- kirin_9030
source_headers:
- include/basic_api/kernel_common.h
---

# SetMaskCount<a name="ZH-CN_TOPIC_0000001790047006"></a>

## 产品支持情况<a name="section1550532418810"></a>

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
- Atlas 200I/500 A2推理产品：支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品AI Core：支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas训练系列产品：不支持
<!-- end id8 -->
<!-- npu="x90" id9 -->
- KirinX90处理器系列产品：支持
<!-- end id9 -->
<!-- npu="9020" id10 -->
- Kirin9020处理器系列产品：支持
<!-- end id10 -->
<!-- npu="9030" id11 -->
- Kirin9030处理器系列产品：支持
<!-- end id11 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/mask_operations/SetMaskCount_res.md#id1 -->

## 功能说明<a name="section618mcpsimp"></a>

头文件路径为：`"basic_api/kernel_common.h"`。

设置Mask模式为Counter模式。该模式下，不需要开发者去感知迭代次数、处理非对齐的尾块等操作，可直接传入计算数据量，实际迭代次数由Vector计算单元自动推断。本接口推荐配合API中isSetMask模板参数使用，当isSetMask为false时，支持用户调用本接口手动管理Counter模式，并通过[SetVectorMask](SetVectorMask.md)设置Counter模式下参与计算的元素个数。

## 函数原型<a name="section620mcpsimp"></a>

```cpp
__aicore__ inline void SetMaskCount()
```

## 参数说明<a name="section622mcpsimp"></a>

无

## 返回值说明<a name="section640mcpsimp"></a>

无

## 约束说明<a name="section633mcpsimp"></a>

- 本接口推荐配合API中IsSetMask模板参数使用，当IsSetMask为false时，支持用户调用本接口手动管理Counter模式并通过[SetVectorMask](SetVectorMask.md)设置Counter模式下参与计算的元素个数。

- 设置为Counter模式的场景，需要在矢量计算使用完之后调用[SetMaskNorm](SetMaskNorm.md)将Mask模式恢复为Normal模式，以避免影响后续计算。

<!-- npu="950,960" id12 -->
- 针对如下型号，Mask为软仿实现，Tensor前n个数据计算接口内部不会将Mask模式切换为Normal模式。
    <!-- npu="960" id13 -->
    - Ascend 960DT系列产品
    <!-- end id13 -->
    <!-- npu="950" id14 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id14 -->
  若当前场景已通过本接口设置为Counter模式，接口调用后仍为Counter模式；后续计算需要使用Normal模式时，需手动调用[SetMaskNorm](SetMaskNorm.md)进行设置。
<!-- end id12 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/mask_operations/SetMaskCount_res.md#id2 -->

## 调用示例<a name="section837496171220"></a>

请参考[Counter模式调用示例](SetVectorMask.md#section837496171220)。
