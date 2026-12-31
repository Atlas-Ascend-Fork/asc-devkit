---
type: API
title: DataCopy
description: 支持UB之间的连续数据搬运，数据传输过程中保持原始格式和内容不变。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.programming_model.execution_unit.vector
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopy_UBToUB_continuous.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-10-20T07:46:54Z'
platforms:
- '950'
- a2
- a3
- 310p
- '910'
source_headers:
- include/basic_api/kernel_operator_data_copy_intf.h
---

# DataCopy（UBToUB连续数据搬运）<a name="ZH-CN_TOPIC_0000002382908021"></a>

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
- Atlas训练系列产品：支持
<!-- end id8 -->
<!-- npu="x90" id9 -->
- KirinX90处理器系列产品：支持
<!-- end id9 -->
<!-- npu="9030" id10 -->
- Kirin9030处理器系列产品：支持
<!-- end id10 -->
<!-- npu="9050" id11 -->
- Kirin9050处理器系列产品：支持
<!-- end id11 -->
<!-- npu="kirin1" id12 -->
- KirinDev0001处理器系列产品：支持
<!-- end id12 -->
<!-- npu="kirin2" id13 -->
- KirinDev0002处理器系列产品：支持
<!-- end id13 -->
<!-- npu="kirin3" id14 -->
- KirinDev0003处理器系列产品：支持
<!-- end id14 -->
<!-- npu="x90" id15 -->
- Kirinx90处理器系列产品：支持
<!-- end id15 -->
<!-- npu="9020" id16 -->
- Kirin9020处理器系列产品：支持
<!-- end id16 -->
<!-- npu="9030" id17 -->
- Kirin9030处理器系列产品：支持
<!-- end id17 -->
<!-- npu="9050" id18 -->
- Kirin9050处理器系列产品：支持
<!-- end id18 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopy_UBToUB_continuous_res.md#id1 -->

## 功能说明<a name="section474617392321"></a>

头文件路径为：`"basic_api/kernel_operator_data_copy_intf.h"`。

支持Unified Buffer（UB）内部的连续数据搬运，数据在传输过程中保持原始格式和内容不变。

具体支持的数据通路为（以[逻辑位置TPosition](../../aux_data_structures/TPosition.md)表示）：

- UB -> UB
    - VECIN -> VECCALC
    - VECCALC -> VECOUT

## 函数原型<a name="section1954364615315"></a>

```cpp
template <typename T>
__aicore__ inline void DataCopy(const LocalTensor<T>& dst, const LocalTensor<T>& src, const uint32_t count)
```

<!-- npu="960,950" id19 -->
- 支持以下硬件指针重载（Ascend 960DT系列产品、Ascend 950PR&950DT系列产品支持）：

```cpp
template <typename T>
__aicore__ inline void DataCopy(__ubuf__ T* dst, __ubuf__ T* src, const uint32_t count)
```
<!-- end id19 -->

## 参数说明<a name="section622mcpsimp"></a>

**表1**  模板参数说明

| 参数名 | 描述 |
| :--- | :--- |
| T | 操作数的数据类型。支持的数据类型请参考[数据类型](#section4219135304818)。 |

**表2**  参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :---: | :--- |
| dst | 输出 | 目的操作数。类型为[LocalTensor](../../data_structures/LocalTensor/LocalTensor_intro.md)，存储位置为UB，目的地址需要32字节对齐。<!-- npu="960" id20 -->对于Ascend 960DT系列产品，硬件指针入参时，dst为__ubuf__ T*，对齐要求与LocalTensor相同。<!-- end id20 --><!-- npu="950" id21 -->对于Ascend 950PR&950DT系列产品，硬件指针入参时，dst为__ubuf__ T*，对齐要求与LocalTensor相同。<!-- end id21 --> |
| src | 输入 | 源操作数。类型为LocalTensor，存储位置为UB，源地址需要32字节对齐。<!-- npu="960" id22 -->对于Ascend 960DT系列产品，硬件指针入参时，src为__ubuf__ T*，对齐要求与LocalTensor相同。<!-- end id22 --><!-- npu="950" id23 -->对于Ascend 950PR&950DT系列产品，硬件指针入参时，src为__ubuf__ T*，对齐要求与LocalTensor相同。<!-- end id23 --> |
| count | 输入 | 参与搬运的元素个数。<br>**注：count * sizeof(T)需要32字节对齐，若未对齐，搬运量会向下取整到32字节对齐。** |

以half数据类型为例，源操作数的shape为1 \* 128。当count = 128时，[图1](#zh-cn_topic_0000002567699425_fig13481537531)将源操作数中128个元素连续搬运至目的操作数。

**图1**  连续搬运示意图<a name="zh-cn_topic_0000002567699425_fig13481537531"></a>  
![](../../../../figures/continuous_data_copy_diagram.png "连续搬运示意图")

## 数据类型<a name="section4219135304818"></a>

源操作数和目的操作数支持的数据类型保持一致，具体如下：

<!-- npu="960" id24 -->
- Ascend 960DT系列产品，支持的数据类型为：bool、int8_t、uint8_t、hifloat8_t、fp8_e8m0_t、fp8_e5m2_t、fp8_e4m3fn_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、complex32、int64_t、uint64_t、double、complex64。
<!-- end id24 -->

<!-- npu="950" id25 -->
- Ascend 950PR&950DT系列产品，支持的数据类型为：bool、int8_t、uint8_t、hifloat8_t、fp8_e8m0_t、fp8_e5m2_t、fp8_e4m3fn_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、complex32、int64_t、uint64_t、double、complex64。
<!-- end id25 -->

<!-- npu="A3" id26 -->
- Atlas A3系列产品，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、int64_t、uint64_t、double。
<!-- end id26 -->

<!-- npu="910b" id27 -->
- Atlas A2系列产品，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、int64_t、uint64_t、double。
<!-- end id27 -->

<!-- npu="310p" id28 -->
- Atlas推理系列产品AI Core，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、int32_t、uint32_t、float、int64_t、uint64_t、double。
<!-- end id28 -->

<!-- npu="910" id29 -->
- Atlas训练系列产品，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、int32_t、uint32_t、float、int64_t、uint64_t、double。
<!-- end id29 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopy_UBToUB_continuous_res.md#id2 -->

<!-- npu="9050" id30 -->
- Kirin9050处理器系列产品，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、int32_t、uint32_t、float。
<!-- end id30 -->
<!-- npu="kirin1" id31 -->
- KirinDev0001处理器系列产品，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、int32_t、uint32_t、float。
<!-- end id31 -->
<!-- npu="kirin2" id32 -->
- KirinDev0002处理器系列产品，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、int32_t、uint32_t、float。
<!-- end id32 -->
<!-- npu="kirin3" id33 -->
- KirinDev0003处理器系列产品，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、int32_t、uint32_t、float。
<!-- end id33 -->
<!-- npu="x90" id34 -->
- KirinX90处理器系列产品，支持的数据类型为：b8、b16、b32。
<!-- end id34 -->
<!-- npu="9020" id35 -->
- Kirin9020处理器系列产品，支持的数据类型为：b8、b16、b32。
<!-- end id35 -->
<!-- npu="9030" id36 -->
- Kirin9030处理器系列产品，支持的数据类型为：b8、b16、b32。
<!-- end id36 -->
<!-- npu="9050" id37 -->
- Kirin9050处理器系列产品，支持的数据类型为：b8、b16、b32。
<!-- end id37 -->

## 返回值说明<a name="section44801012174220"></a>

无

## 约束说明<a name="section633mcpsimp"></a>

- 位于UB的地址必须32字节对齐。
- 调用连续搬运接口时，count \* sizeof\(T\)需要32字节对齐，若未对齐，则搬运量会向下取整到32字节对齐。
<!-- npu="A3,910b" id38 -->
- 针对如下产品型号：
    - Atlas A2系列产品
    - Atlas A3系列产品

    在跨卡通信算子开发场景，DataCopy类接口支持跨卡数据搬运，仅支持HCCS物理链路，不支持其他通路；开发者开发过程中，需要关注涉及卡间通信的物理通路，可通过`npu-smi info -t topo`命令查询HCCS物理链路。
<!-- end id38 -->

## 调用示例<a name="section122101199486"></a>

```cpp
// srcLocal、dstLocal为half类型的LocalTensor。
// 使用传入count参数的搬运接口，完成连续搬运。
AscendC::DataCopy(dstLocal, srcLocal, 512);
```

结果示例：

```text
输入数据srcLocal：[1 2 3 ... 512]
输出数据dstLocal：[1 2 3 ... 512]
```
