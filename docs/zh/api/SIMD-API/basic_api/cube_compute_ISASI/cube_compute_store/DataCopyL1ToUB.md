---
type: API
title: DataCopyL1ToUB（L1到UB数据搬运）
description: 提供从L1 Buffer搬运数据到Unified Buffer的基础能力，数据在传输过程中保持原始格式和内容不变，支持连续和非连续的数据搬运。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.programming_model.execution_unit.cube
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/cube_compute_ISASI/cube_compute_store/DataCopyL1ToUB.md
  role: primary
created_at: '2026-09-03T08:52:46Z'
updated_at: '2026-10-20T07:46:54Z'
platforms:
- '950'
---

# DataCopyL1ToUB（L1到UB数据搬运）

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：不支持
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
<!-- npu="x90" id9 -->
- KirinX90处理器系列产品：支持
<!-- end id9 -->
<!-- npu="9020" id10 -->
- Kirin9020处理器系列产品：支持
<!-- end id10 -->
<!-- npu="9030" id11 -->
- Kirin9030处理器系列产品：支持
<!-- end id11 -->
<!-- npu="9050" id12 -->
- Kirin9050处理器系列产品：支持
<!-- end id12 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/cube_compute_ISASI/cube_compute_store/DataCopyL1ToUB_res.md#id1 -->

## 功能说明

提供从L1 Buffer搬运数据到Unified Buffer（UB）的基础能力，数据在传输过程中保持原始格式和内容不变，支持连续和非连续的数据搬运。

<!-- npu="960" id13 -->
Ascend 960DT系列产品已废弃该接口，调用时编译器会发出废弃告警。
<!-- end id13 -->

## 函数原型

```cpp
// 连续搬运
template <typename T, uint8_t subBlockId = 0>
__aicore__ inline void DataCopyL1ToUB(const LocalTensor<T>& dst, const LocalTensor<T>& src, const uint32_t count)

// 同时支持非连续搬运和连续搬运
template <typename T, uint8_t subBlockId = 0>
__aicore__ inline void DataCopyL1ToUB(const LocalTensor<T>& dst, const LocalTensor<T>& src, const DataCopyParams& repeatParams)
```

<!-- npu="950" id14 -->
以下接口仅支持Ascend 950PR&950DT系列产品。

```cpp
// 连续搬运
template <typename T, uint8_t subBlockId = 0>
__aicore__ inline void DataCopyL1ToUB(__ubuf__ T* dst, __cbuf__ T* src, const uint32_t count)

// 同时支持非连续搬运和连续搬运
template <typename T, uint8_t subBlockId = 0>
__aicore__ inline void DataCopyL1ToUB(__ubuf__ T* dst, __cbuf__ T* src, const DataCopyParams& repeatParams)
```
<!-- end id14 -->

## 参数说明

**表1** 模板参数说明

| 参数名 | 描述 |
| :--- | :--- |
| T | 操作数的数据类型。 |
| subBlockId | AI Core上的Vector核ID。<!-- npu="960" id15 --><br>针对Ascend 960DT系列产品，Tensor入参时该参数不用于选择目标Vector核。<!-- end id15 --><!-- npu="950" id16 --><br>针对Ascend 950PR&950DT系列产品，按该ID选择目标UB。<!-- end id16 --> |

**表2** 参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :--- | :--- |
| dst | 输出 | 目的操作数，类型为LocalTensor。起始地址要求32字节对齐。<!-- npu="950" id17 -->硬件指针入参时，dst为__ubuf__ T*，对齐要求与LocalTensor相同。<!-- end id17 --> |
| src | 输入 | 源操作数，类型为LocalTensor。起始地址要求32字节对齐。<!-- npu="950" id18 -->硬件指针入参时，src为__cbuf__ T*，对齐要求与LocalTensor相同。<!-- end id18 --> |
| repeatParams | 输入 | 搬运参数，[DataCopyParams](#参数说明)类型。通过该参数可配置搬运的数据块大小、个数、间隔等信息，同时支持非连续和连续搬运。具体定义请参考`${INSTALL_DIR}/asc/include/basic_api/kernel_struct_data_copy.h`，`${INSTALL_DIR}`请替换为CANN软件安装后文件存储路径。 |
| count | 输入 | 参与搬运的元素个数。<br>**注：count * sizeof(T)需要32字节对齐，若未对齐，搬运量会向下取整到32字节对齐。** |

**表3** DataCopyParams结构体参数定义

| 参数名 | 描述 |
| :--- | :--- |
| blockCount | 待搬运的连续传输数据块个数。uint16_t类型，取值范围：blockCount∈[1, 4095]。 |
| blockLen | 待搬运的每个连续传输数据块的长度，单位为DataBlock（32字节）。uint16_t类型，取值范围：blockLen∈[1, 65535]。 |
| srcGap | 源操作数相邻连续数据块的间隔（前面一个数据块的尾与后面一个数据块的头的间隔），单位为DataBlock（32字节）。uint16_t类型，srcGap不要超出该数据类型的取值范围。 |
| dstGap | 目的操作数相邻连续数据块的间隔（前面一个数据块的尾与后面一个数据块的头的间隔），单位为DataBlock（32字节）。uint16_t类型，dstGap不要超出该数据类型的取值范围。 |

## 数据类型

<!-- npu="9050" id19 -->
Kirin9050处理器系列产品，支持数据类型为：b8、b16。
<!-- end id19 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/cube_compute_ISASI/cube_compute_store/DataCopyL1ToUB_res.md#id2 -->
## 返回值说明

无

## 约束说明

- 该接口仅适用于Mix算子场景，且仅支持Cube核数与Vector核数比例为**1:2**的配置。在该场景下，subBlockId仅支持取值**0**或**1**。

- 如果需要执行多个DataCopyL1ToUB指令，且DataCopyL1ToUB的目的地址存在重叠，需要通过调用[PipeBarrier\(ISASI\)](../../sync_control/intra_core_sync/PipeBarrier_ISASI.md)来插入同步指令，保证多个DataCopyL1ToUB指令的串行化，防止出现异常数据。

## 调用示例

```cpp
// srcLocal、dstLocal为half类型的LocalTensor
// 使用传入count参数的搬运接口，完成连续搬运
AscendC::DataCopyL1ToUB(dstLocal, srcLocal, 512);
// 使用传入DataCopyParams参数的搬运接口，支持连续和非连续搬运
DataCopyParams intriParams;
intriParams.blockCount = 1; // 连续数据块个数为1
intriParams.blockLen = 512 * sizeof(half) / 32; // 连续数据块长度，单位为DataBlock，此处长度为512个half元素
intriParams.srcGap = 0; // 源操作数做连续搬运
intriParams.dstGap = 0; // 目的操作数连续排布
AscendC::DataCopyL1ToUB(dstLocal, srcLocal, intriParams);
```
