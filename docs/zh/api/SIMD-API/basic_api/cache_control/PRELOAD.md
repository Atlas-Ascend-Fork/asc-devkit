---
type: API
title: PRELOAD
description: 头文件路径为："utils/base/sys_macros.h"。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/cache_control/PRELOAD.md
  role: primary
created_at: '2026-09-12T03:09:26Z'
updated_at: '2026-10-20T07:46:54Z'
platforms:
- '950'
- a2
- a3
- 310p
source_headers:
- include/utils/base/sys_macros.h
---

# PRELOAD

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
<!-- npu="910" id5 -->
- Atlas训练系列产品：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品AI Core：支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="310b" id8 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id8 -->

## 功能说明

头文件路径为：`"utils/base/sys_macros.h"`。

从当前指令所在的GM地址开始，将后续指令预加载到ICache中。

## 函数原型

```cpp
#define PRELOAD(len)
```

## 参数说明

**表 1**  参数说明

| 参数名 | 输入/输出 | 描述 |
|--------|-----------|------|
| len | 输入 | 预取长度。 |

<!-- npu="960,950,A3,910b" id9 -->
针对如下型号：
<!-- npu="960" id10 -->
- Ascend 960DT系列产品
<!-- end id10 -->

<!-- npu="950" id11 -->
- Ascend 950PR&950DT系列产品
<!-- end id11 -->

<!-- npu="A3" id12 -->
- Atlas A3系列产品
<!-- end id12 -->
<!-- npu="910b" id13 -->
- Atlas A2系列产品
<!-- end id13 -->

`len`的单位为2K Byte，取值应小于ICache大小除以2K。其中，AIC和AIV的ICache大小分别为32KB和16KB。
<!-- end id9 -->

<!-- npu="310p" id14 -->
- 针对Atlas推理系列产品AI Core，`len`不控制预取长度，预取长度固定为128Byte。
<!-- end id14 -->

## 返回值说明

无

## 约束说明

仅支持在核函数（Kernel）侧调用。

## 调用示例

```cpp
// 从当前指令地址开始预加载4个单位的指令。
PRELOAD(4);
```

## 另见

| 接口 | 描述 |
| --- | --- |
| [ICachePreLoad(ISASI)](ICachePreLoad_ISASI.md) | 需要指定指令预取的起始地址时，使用ICachePreLoad。PRELOAD从当前指令所在地址开始预取。 |
