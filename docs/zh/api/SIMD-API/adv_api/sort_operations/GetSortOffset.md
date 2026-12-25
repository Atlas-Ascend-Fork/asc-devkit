---
type: API
title: GetSortOffset
description: 根据元素位置，获取Sort数据中的对应偏移量（单位为字节）。
tags:
- task.lookup
- topic.implementation.api_layer.high_level_api
- topic.compute.ordering
status: draft
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/adv_api/sort_operations/GetSortOffset.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-10-20T07:46:54Z'
platforms: []
---

# GetSortOffset

## 功能说明

根据元素位置，获取Sort数据中的对应偏移量（单位为字节）。

## 函数原型

```cpp
template <typename T>
__aicore__ inline uint32_t GetSortOffset(const uint32_t elemOffset)
```

## 参数说明

**表1**  模板参数说明

| 参数名 | 描述 |
| --- | --- |
| T | 操作数的数据类型。支持的数据类型为：half、float。 |

**表2**  接口参数列表

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| elemOffset | 输入 | 元素的位置。 |

## 返回值说明

Sort数据中的对应偏移量。

## 约束说明

无

## 调用示例

```cpp
AscendC::GetSortOffset<half>(128);
```
