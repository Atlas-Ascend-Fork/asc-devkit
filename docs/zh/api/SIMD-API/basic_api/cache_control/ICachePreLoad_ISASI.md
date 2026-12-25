---
type: API
title: ICachePreLoad
description: 从指令所在GM地址预加载指令到ICache中，支持配置预取长度，提升指令读取效率。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.data_movement.memory_access
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/cache_control/ICachePreLoad_ISASI.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-10-20T07:46:54Z'
platforms:
- '950'
- a2
- a3
- 310p
source_headers:
- include/basic_api/kernel_operator_cache_intf.h
---

# ICachePreLoad\(ISASI\)<a name="ZH-CN_TOPIC_0000001834752537"></a>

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
- Atlas 200I/500 A2推理产品：不支持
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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/cache_control/ICachePreLoad_ISASI_res.md#id1 -->

## 功能说明<a name="section618mcpsimp"></a>

头文件路径为：`"basic_api/kernel_operator_cache_intf.h"`。

开发者手动调用ICachePreLoad接口，能够从指令所在GM地址预加载指令到ICache中。

## 函数原型<a name="section620mcpsimp"></a>

```cpp
template <UnitSize size = UnitSize::UNIT_2048_BYTES>
__aicore__ inline void ICachePreLoad(const int64_t preFetchLen)
```

## 参数说明<a name="section622mcpsimp"></a>

**表1** 模板参数说明

| 参数名 | 描述 |
|--------|------|
| size | preFetchLen参数单位。<br> &bull; UNIT_2048_BYTES：preFetchLen参数单位为2K Byte。<!-- npu="960" id9 --> <br> &bull; UNIT_512_BYTES：preFetchLen参数单位为512 Byte。<!-- end id9 --> |

**表2**  参数说明

| 参数名 | 输入/输出 | 描述 |
|--------|-----------|------|
| preFetchLen | 输入 | 预取长度。|

<!-- npu="960" id10 -->
针对Ascend 960DT系列产品：

size支持传入UNIT_2048_BYTES、UNIT_512_BYTES。取值满足如下要求：

$$
\text{preFetchLen}< \dfrac{\text{ICache的大小}}{\text{size}}
$$

<!-- end id10 -->

<!-- npu="950,A3,910b" id11 -->
针对如下型号：

<!-- npu="950" id12 -->
- Ascend 950PR&950DT系列产品
<!-- end id12 -->

<!-- npu="A3" id13 -->
- Atlas A3系列产品
<!-- end id13 -->

<!-- npu="910b" id14 -->
- Atlas A2系列产品
<!-- end id14 -->

size支持传入UNIT_2048_BYTES。取值满足如下要求：

$$
\text{preFetchLen}< \dfrac{\text{ICache的大小}}{2K}
$$

<!-- end id11 -->

<!-- npu="310p" id15 -->
针对Atlas推理系列产品AI Core：

- 传入该参数无效，预取长度均为128 Byte。
<!-- end id15 -->

针对所有产品：

- AIC和AIV的ICache大小分别为32KB和16KB。

## 返回值说明<a name="section640mcpsimp"></a>

无

## 约束说明<a name="section633mcpsimp"></a>

无

## 调用示例<a name="section837496171220"></a>

```cpp
int64_t preFetchLen = 2; // 预取指令长度。
AscendC::ICachePreLoad(preFetchLen);
```
