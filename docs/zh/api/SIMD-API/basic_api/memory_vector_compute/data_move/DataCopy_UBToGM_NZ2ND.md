---
type: API
title: DataCopy
description: 软仿接口，支持从UB到GM搬运过程中进行NZ到ND格式的转换。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.programming_model.execution_unit.vector
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopy_UBToGM_NZ2ND.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-10-20T07:46:54Z'
platforms:
- '950'
- a2
- a3
- 310p
source_headers:
- include/basic_api/kernel_operator_data_copy_intf.h
---

# DataCopy（UBToGM随路转换NZ2ND搬运）<a name="ZH-CN_TOPIC_0000002391805265"></a>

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
<!-- npu="x90" id9 -->
- Kirinx90处理器系列产品：支持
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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopy_UBToGM_NZ2ND_res.md#id1 -->

## 功能说明<a name="section12840195813362"></a>

头文件路径为：`"basic_api/kernel_operator_data_copy_intf.h"`。

该接口为软仿接口，从易用性角度出发进行设计，支持在从Unified Buffer（UB）到Global Memory的数据搬运过程中进行NZ到ND格式的转换。

具体支持的数据通路为（以[逻辑位置TPosition](../../aux_data_structures/TPosition.md)表示）：

- UB -> Global Memory
    - VECOUT -> GM
    <!-- npu="310p" id13 -->
    - CO2 -> GM（仅Atlas推理系列产品AI Core支持）
    <!-- end id13 -->

<!-- npu="960,950" id14 -->
针对<!-- npu="960" id15 -->Ascend 960DT系列产品、<!-- end id15 -->Ascend 950PR&950DT系列产品，该接口支持通过PCIe（Peripheral Component Interconnect Express，快捷外围部件互连标准）访问Host端内存。经PCIe访问Host端内存时，[SetL2CacheHint](../../data_structures/GlobalTensor/SetL2CacheHint.md)设置的L2 Cache模式将被忽略。

通过UB -> GM通路写入经PCIe访问的Host端内存时，仅支持普通写入，不支持原子写入，因此本接口不能与数据搬运随路原子操作接口（如[SetAtomicAdd](../../atomic_operations/SetAtomicAdd.md)、[SetAtomicMax(ISASI)](../../atomic_operations/SetAtomicMax_ISASI.md)、[SetAtomicMin(ISASI)](../../atomic_operations/SetAtomicMin_ISASI.md)）配合使用。
<!-- end id14 -->

## 函数原型<a name="section1792117555586"></a>

```cpp
template <typename T>
__aicore__ inline void DataCopy(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const Nz2NdParamsFull& intriParams)
```

<!-- npu="960,950" id16 -->
- 支持以下硬件指针重载（Ascend 960DT系列产品、Ascend 950PR&950DT系列产品支持）：

```cpp
template <typename T>
__aicore__ inline void DataCopy(__gm__ T* dst, __ubuf__ T* src, const Nz2NdParamsFull& intriParams)
```
<!-- end id16 -->

## 参数说明<a name="section14983445508"></a>

**表1**  模板参数说明

| 参数名 | 描述 |
| :--- | :--- |
| T | 源操作数或者目的操作数的数据类型。支持的数据类型请参考[数据类型](#section4219135304818)。 |

**表2**  接口参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :---: | :--- |
| dst | 输出 | 目的操作数，类型为[GlobalTensor](../../data_structures/GlobalTensor/GlobalTensor_intro.md)。<!-- npu="960" id17 -->对于Ascend 960DT系列产品，硬件指针入参时，dst为__gm__ T*。<!-- end id17 --><!-- npu="950" id18 -->对于Ascend 950PR&950DT系列产品，硬件指针入参时，dst为__gm__ T*。<!-- end id18 --> |
| src | 输入 | 源操作数，类型为[LocalTensor](../../data_structures/LocalTensor/LocalTensor_intro.md)。<!-- npu="960" id19 -->对于Ascend 960DT系列产品，硬件指针入参时，src为__ubuf__ T*。<!-- end id19 --><!-- npu="950" id20 -->对于Ascend 950PR&950DT系列产品，硬件指针入参时，src为__ubuf__ T*。<!-- end id20 --> |
| intriParams | 输入 | 搬运参数，类型为Nz2NdParamsFull，具体参数请参考[表3](#table_nz2nd_3)。<br>具体定义请参考`${INSTALL_DIR}/asc/include/basic_api/kernel_struct_data_copy.h`，`${INSTALL_DIR}`请替换为CANN软件安装后文件存储路径。 |

**表3**  Nz2NdParamsFull结构体内参数定义<a name="table_nz2nd_3"></a>

| 参数名 | 描述 |
| :--- | :--- |
| ndNum | 传输NZ矩阵的数目，取值范围：ndNum∈[0, 4095]。 |
| nValue | NZ矩阵的行数，取值范围：nValue∈[1, 8192]。 |
| dValue | NZ矩阵的列数，取值范围：dValue∈[1, 8192]。dValue必须为16的倍数。 |
| srcNdMatrixStride | 源相邻NZ矩阵的偏移（头与头），取值范围：srcNdMatrixStride∈[1, 512]，单位256（16 \* 16）个元素。 |
| srcNStride | 源同一NZ矩阵的相邻Z排布的偏移（头与头），取值范围：srcNStride∈[0, 4096]，单位16个元素。 |
| dstDStride | 目的ND矩阵的相邻行的偏移（头与头），取值范围：dstDStride∈[1, 65535]，单位为元素。 |
| dstNdMatrixStride | 目的ND矩阵中，来自源相邻NZ矩阵的偏移（头与头），取值范围：dstNdMatrixStride∈[1, 65535]，单位为元素。 |

以half数据类型为例，NZ2ND转换示意图如下，样例中参数设置值和解释说明如下：

- ndNum = 2，表示源NZ矩阵的数目为2（NZ矩阵1为A1\~A4 + B1\~B4，NZ矩阵2为C1\~C4 + D1\~D4）。
- nValue = 4，NZ矩阵的行数，也就是矩阵的高度为4。
- dValue = 32，NZ矩阵的列数，也就是矩阵的宽度为32个元素。
- srcNdMatrixStride = 1，表达相邻NZ矩阵起始地址间的偏移，即为A1\~C1的距离，即为256个元素（16个DataBlock \* 16个元素）。
- srcNStride = 4，表示同一个源NZ矩阵的相邻Z排布的偏移，即为A1到B1的距离，即为64个元素（4个DataBlock \* 16个元素）。
- dstDStride = 160，表达一个目的ND矩阵的相邻行之间的偏移，即A1和A2之间的距离，即为10个DataBlock，即10 \* 16 = 160个元素。
- dstNdMatrixStride = 48，表达dst中第x个目的ND矩阵的起点和第x+1个目的ND矩阵的起点的偏移，即A1和C1之间的距离，即为3个DataBlock，3 \* 16 = 48个元素。

**图1**  NZ2ND转换示意图（half数据类型）<a name="fig15851251122815"></a>  
![](../../../../figures/nz2nd_conversion_half.png "NZ2ND转换示意图（half数据类型）")

以float数据类型为例，NZ2ND转换示意图如下，样例中参数设置值和解释说明如下：

- ndNum = 2，表示源NZ矩阵的数目为2（NZ矩阵1为A1\~A8 + B1\~B8，NZ矩阵2为C1\~C8 + D1\~D8）。
- nValue = 4，NZ矩阵的行数，也就是矩阵的高度为4。
- dValue = 32，NZ矩阵的列数，也就是矩阵的宽度为32个元素。
- srcNdMatrixStride = 1，表达相邻NZ矩阵起始地址间的偏移，即A1到C1的距离，为256个元素（32个DataBlock \* 8个元素）。
- srcNStride = 4，表示同一个源NZ矩阵的相邻Z排布的偏移，即A1到B1的距离，为64个元素（8个DataBlock \* 8个元素）。
- dstDStride = 144，表示一个目的ND矩阵的相邻行之间的偏移，即A1和A3之间的距离，为18个DataBlock，即18 \* 8 = 144个元素。
- dstNdMatrixStride = 40，表示dst中第x个目的ND矩阵的起点和第x+1个目的ND矩阵的起点的偏移，即A1和C1之间的距离，为5个DataBlock，5 \* 8 = 40个元素。

**图2**  NZ2ND转换示意图（float数据类型）<a name="fig5586175192811"></a>  
![](../../../../figures/nz2nd_conversion_float.png "NZ2ND转换示意图（float数据类型）")

## 数据类型<a name="section4219135304818"></a>

<!-- npu="960" id21 -->
- Ascend 960DT系列产品，支持的数据类型为：bool、int8_t、uint8_t、hifloat8_t、fp8_e8m0_t、fp8_e5m2_t、fp8_e4m3fn_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、complex32、int64_t、uint64_t、double、complex64。
<!-- end id21 -->

<!-- npu="950" id22 -->
- Ascend 950PR&950DT系列产品，支持的数据类型为：bool、int8_t、uint8_t、hifloat8_t、fp8_e8m0_t、fp8_e5m2_t、fp8_e4m3fn_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、complex32、int64_t、uint64_t、double、complex64。
<!-- end id22 -->

<!-- npu="A3" id23 -->
- Atlas A3系列产品，支持的数据类型为：int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float。
<!-- end id23 -->

<!-- npu="910b" id24 -->
- Atlas A2系列产品，支持的数据类型为：int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float。
<!-- end id24 -->

<!-- npu="310p" id25 -->
- Atlas推理系列产品AI Core，支持的数据类型为：int16_t、uint16_t、half、int32_t、uint32_t、float。
<!-- end id25 -->
<!-- npu="x90,9020,9030,9050" id26 -->
- KirinX90、Kirin9020、Kirin9030、Kirin9050处理器系列产品，支持的数据类型为：b16、b32。
<!-- end id26 -->

## 返回值说明<a name="section129001927113216"></a>

无

## 约束说明<a name="section830051273220"></a>

- 该接口为软仿接口，从易用性角度出发进行设计。
- Nz2NdParamsFull结构体参数的值需在取值范围内：

    **表4**  Nz2NdParamsFull结构体参数取值范围

    | 参数名 | 取值范围 |
    | --- | --- |
    | ndNum | [0, 4095] |
    | nValue | [1, 8192] |
    | dValue | [1, 8192] |
    | srcNdMatrixStride | [1, 512] |
    | srcNStride | [0, 4096] |
    | dstDStride | [1, 65535] |
    | dstNdMatrixStride | [1, 65535] |

## 调用示例<a name="section2409153316111"></a>

intriParams参数解析请参考[图1](#fig15851251122815)。

```cpp
// srcLocal为half类型的LocalTensor，dstGlobal为half类型的GlobalTensor。
AscendC::Nz2NdParamsFull intriParams{1, 32, 32, 1, 32, 32, 1};
// Local Memory -> Global Memory
AscendC::DataCopy(dstGlobal, srcLocal, intriParams);
```

结果示例：

```text
输入数据(srcLocal): [1 2 3 ... 1024]
输出数据(dstGlobal):[1 2 ... 15 16 513 514 ... 527 528 17 18 ... 31 32 529 530 ... 543 544 ...497 498 ...  511 512  1009 1010... 1023 1024]
```

## 另见

| 接口 | 描述 |
| --- | --- |
| [DataCopyPad（UBToGM非对齐数据搬运）](DataCopyPad_UBToGM.md) | 若输入已采用所需格式，但每块搬运长度不满足32字节对齐，可使用DataCopyPad。Unified Buffer（UB）侧源地址仍需32字节对齐。 |
