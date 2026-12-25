---
type: API
title: SetIpcReg
description: 头文件路径为："basic_api/kernel_operator_scalar_intf.h"。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
status: draft
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/special_register_access/SetIpcReg.md
  role: primary
created_at: '2026-12-24T12:38:36Z'
updated_at: '2026-12-24T12:38:36Z'
platforms: []
source_headers:
- include/basic_api/kernel_operator_scalar_intf.h
---

# SetIpcReg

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
<!-- npu="x90" id9 -->
- KirinX90处理器系列产品：不支持
<!-- end id9 -->
<!-- npu="9030" id10 -->
- Kirin9030处理器系列产品：不支持
<!-- end id10 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/special_register_access/SetIpcReg_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/kernel_operator_scalar_intf.h"`。

该接口用于将`value`写入模板参数`id`指定的IPC寄存器。可与[GetIpcReg](GetIpcReg.md)配合使用。

## 函数原型

```cpp
template <uint8_t id>
__aicore__ inline void SetIpcReg(uint64_t value)
```

## 参数说明

**表1** 模板参数说明

| 参数名 | 描述 |
| --- | --- |
| id | IPC寄存器编号，取值范围为[0, 7]。 |

**表2** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| value | 输入 | 写入IPC寄存器的值。 |

## 返回值说明

无。

## 约束说明

无。

## 调用示例

以下示例向0号IPC寄存器写入数值1。

```cpp
AscendC::SetIpcReg<0>(1);
```
