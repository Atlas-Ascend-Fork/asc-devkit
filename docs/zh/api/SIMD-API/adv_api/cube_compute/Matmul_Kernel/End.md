---
type: API
title: 矩阵计算End
description: 多个Matmul对象之间切换计算时，必须调用一次End函数，用于释放Matmul计算资源，防止多个Matmul对象的计算资源冲突。
tags:
- task.lookup
- topic.implementation.api_layer.high_level_api
- topic.programming_model.execution_unit.cube
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/adv_api/cube_compute/Matmul_Kernel/End.md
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
---

# End

## 产品支持情况

<!-- npu="960" id9 -->
- Ascend 960DT系列产品：支持
<!-- end id9 -->
<!-- npu="950" id3 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id3 -->
<!-- npu="A3" id4 -->
- Atlas A3系列产品：支持
<!-- end id4 -->
<!-- npu="910b" id5 -->
- Atlas A2系列产品：支持
<!-- end id5 -->
<!-- npu="310b" id6 -->
- Atlas 200I/500 A2推理产品：支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas推理系列产品AI Core：支持
- Atlas推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas训练系列产品：不支持
<!-- end id8 -->
<!-- npu="x90" id1 -->
- KirinX90处理器系列产品：支持
<!-- end id1 -->
<!-- npu="9030" id2 -->
- Kirin9030处理器系列产品：支持
<!-- end id2 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/adv_api/cube_compute/Matmul_Kernel/End_res.md#id1 -->

## 功能说明

End用于释放Matmul计算资源，防止多个Matmul对象的计算资源冲突。多个Matmul对象之间切换计算时，必须调用一次End函数。

## 函数原型

```cpp
__aicore__ inline void End()
```

## 参数说明

无

## 返回值说明

无

## 约束说明

无

## 调用示例

```cpp
mm1.IterateAll(gm_c1);
mm1.End();
mm2.IterateAll(gm_c2);
mm2.End();
```
