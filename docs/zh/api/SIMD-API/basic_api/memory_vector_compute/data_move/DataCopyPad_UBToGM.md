---
type: API
title: DataCopyPad
description: 将数据从UB非对齐搬运至GM。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.programming_model.execution_unit.vector
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopyPad_UBToGM.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-11-03T03:31:27Z'
platforms:
- '950'
- a2
- a3
- 310b
source_headers:
- include/basic_api/kernel_operator_data_copy_intf.h
---

# DataCopyPad（UBToGM非对齐数据搬运）<a name="ZH-CN_TOPIC_0000001894460401"></a>

## 产品支持情况<a name="section1550532418810"></a>

### 不支持数据搬运模式mode的原型

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持硬件指针重载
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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopyPad_UBToGM_res.md#id1 -->

### 支持数据搬运模式mode的原型

<!-- npu="960" id13 -->
- Ascend 960DT系列产品：支持Tensor重载，不支持硬件指针重载
<!-- end id13 -->
<!-- npu="950" id14 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id14 -->
<!-- npu="A3" id15 -->
- Atlas A3系列产品：不支持
<!-- end id15 -->
<!-- npu="910b" id16 -->
- Atlas A2系列产品：不支持
<!-- end id16 -->
<!-- npu="310b" id17 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id17 -->
<!-- npu="310p" id18 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id18 -->
<!-- npu="310p" id19 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id19 -->
<!-- npu="910" id20 -->
- Atlas训练系列产品：不支持
<!-- end id20 -->
<!-- npu="x90" id21 -->
- KirinX90处理器系列产品：支持
<!-- end id21 -->
<!-- npu="9020" id22 -->
- Kirin9020处理器系列产品：支持
<!-- end id22 -->
<!-- npu="9030" id23 -->
- Kirin9030处理器系列产品：支持
<!-- end id23 -->
<!-- npu="9050" id24 -->
- Kirin9050处理器系列产品：支持
<!-- end id24 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopyPad_UBToGM_res.md#id2 -->

## 功能说明<a name="section618mcpsimp"></a>

头文件路径为：`"basic_api/kernel_operator_data_copy_intf.h"`。

该接口提供将数据从Unified Buffer（UB）非对齐搬运至Global Memory的功能。

具体支持的数据通路为（以[逻辑位置TPosition](../../aux_data_structures/TPosition.md)表示）：

- UB -> Global Memory
    - VECIN -> GM
    - VECOUT -> GM

Normal模式下，每个数据块在UB中按32字节对齐布局。如[图1](#fig_datacopypad3)和[图2](#fig_datacopypad4)所示，无论blockLen是否满足32字节对齐，写入Global Memory时每块均只写入blockLen指定的有效字节数，块尾用于对齐的dummy不写入Global Memory。

<!-- npu="960,950" id25 -->
针对<!-- npu="960" id26 -->Ascend 960DT系列产品、<!-- end id26 -->Ascend 950PR&950DT系列产品，还支持Compact模式。该模式下，所有有效数据块在UB中紧密排列，源UB空间按有效数据总字节数向上对齐到32字节准备；整段数据末尾用于对齐的dummy不写入Global Memory，详见[图3](#fig_datacopypad_ub2gm_compact)。
<!-- end id25 -->

<!-- npu="960,950" id27 -->
针对<!-- npu="960" id28 -->Ascend 960DT系列产品、<!-- end id28 -->Ascend 950PR&950DT系列产品，该接口支持通过PCIe（Peripheral Component Interconnect Express，快捷外围部件互连标准）访问Host端内存。经PCIe访问Host端内存时，[SetL2CacheHint](../../data_structures/GlobalTensor/SetL2CacheHint.md)设置的L2 Cache模式将被忽略。

通过UB -> GM通路写入经PCIe访问的Host端内存时，仅支持普通写入，不支持原子写入，因此本接口不能与数据搬运随路原子操作接口（如[SetAtomicAdd](../../atomic_operations/SetAtomicAdd.md)、[SetAtomicMax(ISASI)](../../atomic_operations/SetAtomicMax_ISASI.md)、[SetAtomicMin(ISASI)](../../atomic_operations/SetAtomicMin_ISASI.md)）配合使用。
<!-- end id27 -->

## 函数原型<a name="section620mcpsimp"></a>

- 不支持配置数据搬运模式mode

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopyPad(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const DataCopyExtParams& dataCopyParams)
    ```

    <!-- npu="960" id29 -->
    以下硬件指针重载支持Ascend 960DT系列产品。

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopyPad(__gm__ T* dst, __ubuf__ T* src, const DataCopyExtParams& dataCopyParams)
    ```
    <!-- end id29 -->

<!-- npu="960,950" id30 -->
- 支持配置数据搬运模式mode（Ascend 960DT系列产品、Ascend 950PR&950DT系列产品支持）

    ```cpp
    template <typename T, PaddingMode mode = PaddingMode::Normal>
    __aicore__ inline void DataCopyPad(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const DataCopyExtParams& dataCopyParams)
    ```

    <!-- npu="950" id31 -->
    以下硬件指针重载支持Ascend 950PR&950DT系列产品。

    ```cpp
    template <typename T, PaddingMode mode = PaddingMode::Normal>
    __aicore__ inline void DataCopyPad(__gm__ T* dst, __ubuf__ T* src, const DataCopyExtParams& dataCopyParams)
    ```
    <!-- end id31 -->
<!-- end id30 -->

## 参数说明<a name="section622mcpsimp"></a>

**表1**  模板参数说明

| 参数名 | 描述 |
| :--- | :--- |
| T | 操作数的数据类型。各产品支持的数据类型请参考[数据类型](#section4219135304818)。 |
| mode | 配置数据搬运模式。PaddingMode类型，定义如下：<br>enum class PaddingMode : uint8_t {<br>    Normal = 0,  // 默认模式，与原有数据搬运格式保持一致，每次数据搬运都会补齐至32字节对齐<br>    Compact,     // 紧凑模式，允许单次搬运不对齐，统一在整块数据末尾补齐至32字节对齐<br>}; |

**表2**  接口参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :---: | :--- |
| dst | 输出 | 目的操作数，类型为[GlobalTensor](../../data_structures/GlobalTensor/GlobalTensor_intro.md)。<br>起始地址无地址对齐约束。<!-- npu="960,950" id32 -->硬件指针入参时，dst为__gm__ T*，对齐要求与GlobalTensor相同。<!-- end id32 --> |
| src | 输入 | 源操作数，类型为[LocalTensor](../../data_structures/LocalTensor/LocalTensor_intro.md)。<br>起始地址需要保证32字节对齐。<!-- npu="960,950" id33 -->硬件指针入参时，src为__ubuf__ T*，对齐要求与LocalTensor相同。<!-- end id33 --> |
| dataCopyParams | 输入 | 搬运参数，DataCopyExtParams类型，具体参数说明见下文。 |

下文表格中列出的结构体参数定义请参考`${INSTALL_DIR}/asc/include/basic_api/kernel_struct_data_copy.h`，`${INSTALL_DIR}`请替换为CANN软件安装后文件存储路径。

<!-- npu="960,950" id34 -->

针对下列产品，DataCopyExtParams结构体参数定义请参考[表3](#table_ub2gm_pad_3)。

**表3**  DataCopyExtParams结构体参数定义（<!-- npu="960" id35 -->Ascend 960DT系列产品、<!-- end id35 -->Ascend 950PR&950DT系列产品）<a name="table_ub2gm_pad_3"></a>

| 参数名 | 描述 |
| :--- | :--- |
| blockCount | 指定该指令包含的连续传输数据块个数，数据类型为uint16_t，取值范围：blockCount∈[0, 65535]。 |
| blockLen | 指定该指令每个连续传输数据块长度，数据类型为uint32_t，取值范围：blockLen∈[0, $2^{21}−1$]，单位：1B。<br>**注：blockLen必须是sizeof(T)的整数倍，需要注意不要超过UB空间大小**。 |
| srcStride | 源操作数，相邻连续数据块的间隔（即前一个数据块完成32字节对齐后的**结束地址**与后一个数据块**起始地址**的差值）。<br>源操作数的逻辑位置为VECIN/VECOUT，单位为dataBlock（32字节）。<br>数据类型为int64_t，取值范围为[0, 65535]。<br>Compact模式下该参数不生效，数据块在UB中紧密排列，设置为0即可。 |
| dstStride | 目的操作数，相邻连续数据块间的间隔（即前一个数据块**结束地址**与后一个数据块**起始地址**的差值）。<br>目的操作数的逻辑位置为GM，单位为字节。<br>数据类型为int64_t，取值范围为[0, $2^{40}−1$]。 |
| rsv | 预留参数，当前需设置为0。 |

<!-- end id34 -->

<!-- npu="A3,910b,310b" id36 -->

针对如下型号，DataCopyExtParams结构体参数定义请参考[表4](#table_ub2gm_pad_4)：

<!-- npu="A3" id37 -->
- Atlas A3系列产品
<!-- end id37 -->
<!-- npu="910b" id38 -->
- Atlas A2系列产品
<!-- end id38 -->
<!-- npu="310b" id39 -->
- Atlas 200I/500 A2推理产品
<!-- end id39 -->

**表4**  DataCopyExtParams结构体参数定义<a name="table_ub2gm_pad_4"></a>

| 参数名 | 描述 |
| :--- | :--- |
| blockCount | 指定该指令包含的连续传输数据块个数，数据类型为uint16_t，取值范围：blockCount∈[0, 4095]。 |
| blockLen | 指定该指令每个连续传输数据块长度，数据类型为uint32_t，取值范围：blockLen∈[0, $2^{21}−1$]，单位：1B。<br>**注：blockLen必须是sizeof(T)的整数倍，需要注意不要超过UB空间大小**。 |
| srcStride | 源操作数，相邻连续数据块的间隔（即前一个数据块完成32字节对齐后的**结束地址**与后一个数据块**起始地址**的差值）。<br>源操作数的逻辑位置为VECIN/VECOUT，单位为dataBlock（32字节）。<br>数据类型为uint32_t，取值范围为[0, $2^{32}−1$]。 |
| dstStride | 目的操作数，相邻连续数据块间的间隔（即前一个数据块**结束地址**与后一个数据块**起始地址**的差值）。<br>目的操作数的逻辑位置为GM，单位为字节。<br>数据类型为uint32_t，取值范围为[0, $2^{32}−1$]。 |
| rsv | 预留参数，当前需设置为0。 |

<!-- end id36 -->

以下配置示例的数据类型均为uint8_t，每个元素占1字节。blockLen与GM端dstStride的单位为字节，UB端srcStride的单位为dataBlock（32字节）；图中B表示字节。

- 32字节对齐场景<a name="32字节对齐场景"></a>

    如[图1](#fig_datacopypad3)所示，blockLen为64，每个连续传输数据块包含64字节；srcStride为1，源操作数的逻辑位置为VECIN/VECOUT，srcStride的单位为dataBlock（32字节），即源操作数相邻数据块之间间隔1个dataBlock；dstStride为1，目的操作数的逻辑位置为GM，dstStride的单位为字节，即目的操作数相邻数据块之间间隔1字节。

    每个数据块只将blockLen指定的64字节有效数据写入Global Memory，srcStride对应的32字节块间间隙不写出。

    **图1**  blockLen为32字节对齐时UB到Global Memory的非对齐搬运示意图<a name="fig_datacopypad3"></a><br>
    ![Normal模式下64字节数据块从UB搬出到GM](../../../../figures/svg/datacopypad_ub2gm_aligned_ticks.drawio.svg)

- 非32字节对齐场景<a name="非32字节对齐场景"></a>

    如[图2](#fig_datacopypad4)所示，blockLen为47，每个连续传输数据块包含47字节，不满足32字节对齐；srcStride为1，表示源操作数相邻数据块之间间隔1个dataBlock；dstStride为1，表示目的操作数相邻数据块之间间隔1字节。

    每个47字节的有效数据块在UB中按32字节对齐要求布局，块尾17字节为dummy，合计占64字节；srcStride为1表示在该对齐区之后，再间隔32字节放置下一块。写入Global Memory时，每块只写47字节，dummy及块间间隙均不写出。

    **图2**  blockLen不满足32字节对齐时UB到Global Memory的非对齐搬运示意图<a name="fig_datacopypad4"></a><br>
    ![Normal模式下47字节数据块的对齐与GM写入范围](../../../../figures/svg/datacopypad_ub2gm_unaligned_ticks.drawio.svg)

<!-- npu="960,950" id40 -->
- Compact模式

    该模式仅支持以下产品：
    <!-- npu="960" id41 -->
    - Ascend 960DT系列产品
    <!-- end id41 -->
    <!-- npu="950" id64 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id64 -->

    如[图3](#fig_datacopypad_ub2gm_compact)所示，blockCount为3，blockLen为48，srcStride为1，dstStride为8，共搬出144字节有效数据。示例采用非零步长，以展示Compact模式下srcStride被忽略、dstStride生效。两种模式要求的源UB布局不同：

    - Normal模式：每个48字节数据块按32字节对齐布局，srcStride为1使相邻数据块之间再间隔32字节，起始偏移为0、96、192字节，源UB空间需覆盖256字节。每块16字节的dummy及32字节的块间间隙均不写入GM。
    - Compact模式：即使srcStride设为1，三个有效数据块仍在UB中紧密排列，起始偏移为0、48、96字节，源UB空间需覆盖整体向上对齐后的160字节。仅在144字节有效数据末尾处理16字节的dummy，该dummy不写入GM。

    两种模式下dstStride均生效。dstStride为8时，GM中三个数据块的起始偏移均为0、56、112字节，目的空间需覆盖160字节。其中只写入144字节有效数据，两处8字节的块间间隙保持原值。

    **图3**  Normal与Compact模式下UB源布局及GM搬出结果对比<a name="fig_datacopypad_ub2gm_compact"></a><br>
    ![三块48字节数据在Normal和Compact模式下的UB布局及GM输出](../../../../figures/svg/datacopypad_ub2gm_modes_dimensions.drawio.svg)
<!-- end id40 -->

## 数据类型<a name="section4219135304818"></a>

<!-- npu="960" id42 -->

- Ascend 960DT系列产品，支持的数据类型为：bool、int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、complex32、int64_t、uint64_t、double、complex64。

<!-- end id42 -->

<!-- npu="950" id43 -->

- Ascend 950PR&950DT系列产品，支持的数据类型为：bool、int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、complex32、int64_t、uint64_t、double、complex64。

<!-- end id43 -->

<!-- npu="A3" id44 -->

- Atlas A3系列产品，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、int64_t、uint64_t、double。

<!-- end id44 -->

<!-- npu="910b" id45 -->

- Atlas A2系列产品，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、int64_t、uint64_t、double。

<!-- end id45 -->

<!-- npu="310b" id46 -->

- Atlas 200I/500 A2推理产品，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float。

<!-- end id46 -->

<!-- npu="x90" id47 -->

- Kirinx90处理器系列产品，支持的数据类型为：b8、b16、b32。

<!-- end id47 -->

<!-- npu="9020" id48 -->

- Kirin9020处理器系列产品，支持的数据类型为：b8、b16、b32。

<!-- end id48 -->

<!-- npu="9030" id49 -->

- Kirin9030处理器系列产品，支持的数据类型为：b8、b16、b32。

<!-- end id49 -->

<!-- npu="9050" id50 -->

- Kirin9050处理器系列产品，支持的数据类型为：b8、b16、b32。

<!-- end id50 -->

## 返回值说明<a name="section640mcpsimp"></a>

无

## 约束说明<a name="section633mcpsimp"></a>

- 位于UB的源地址必须32字节对齐，位于Global Memory的目的地址必须1字节对齐。
<!-- npu="960,950" id51 -->
- 针对下列产品，DataCopyExtParams结构体参数的数据类型和取值范围如下：

    **表5**  DataCopyExtParams结构体参数的数据类型和取值范围（<!-- npu="960" id52 -->Ascend 960DT系列产品、<!-- end id52 -->Ascend 950PR&950DT系列产品）

    | 参数名 | 数据类型 | 取值范围 |
    | --- | --- | --- |
    | blockCount | uint16_t | [0, 65535] |
    | blockLen | uint32_t | [0, $2^{21}−1$] |
    | srcStride | int64_t | [0, 65535] |
    | dstStride | int64_t | [0, $2^{40}−1$] |

<!-- end id51 -->
<!-- npu="A3,910b,310b" id53 -->
- 针对如下型号，DataCopyExtParams结构体参数的数据类型和取值范围如下：
  <!-- npu="A3" id54 -->
  - Atlas A3系列产品
  <!-- end id54 -->
  <!-- npu="910b" id55 -->
  - Atlas A2系列产品
  <!-- end id55 -->
  <!-- npu="310b" id56 -->
  - Atlas 200I/500 A2推理产品
  <!-- end id56 -->

    **表6**  DataCopyExtParams结构体参数的数据类型和取值范围

    | 参数名 | 数据类型 | 取值范围 |
    | --- | --- | --- |
    | blockCount | uint16_t | [0, 4095] |
    | blockLen | uint32_t | [0, $2^{21}−1$] |
    | srcStride | uint32_t | [0, $2^{32}−1$] |
    | dstStride | uint32_t | [0, $2^{32}−1$] |

<!-- end id53 -->

<!-- npu="960,950,A3,910b" id57 -->
- 当DataCopyExtParams结构体参数blockCount、blockLen任意一个值为0时，该接口将被视为NOP（空操作）。该说明针对如下型号生效：
  <!-- npu="960" id58 -->
  - Ascend 960DT系列产品
  <!-- end id58 -->

  <!-- npu="950" id59 -->
  - Ascend 950PR&950DT系列产品
  <!-- end id59 -->
  <!-- npu="A3" id60 -->
  - Atlas A3系列产品
  <!-- end id60 -->
  <!-- npu="910b" id61 -->
  - Atlas A2系列产品
  <!-- end id61 -->
<!-- end id57 -->

## 调用示例<a name="section177231425115410"></a>

Normal模式调用示例如下：

```cpp
AscendC::DataCopyExtParams copyParams{1, dstTotalLength * sizeof(T), 0, 0, 0};
AscendC::DataCopyPad(dstGlobal, srcLocal, copyParams);
```

<!-- npu="960,950" id62 -->
- Compact模式调用示例

    该示例仅支持以下产品：
    <!-- npu="960" id63 -->
    - Ascend 960DT系列产品
    <!-- end id63 -->
    <!-- npu="950" id65 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id65 -->

    该示例对应[图3](#fig_datacopypad_ub2gm_compact)。

    ```cpp
    // srcLocal为LocalTensor<uint8_t>，UB基地址32字节对齐，已分配至少160字节。
    // 三块48字节有效数据已连续写入偏移0、48、96处，并已完成写入到MTE3读取的同步。
    // srcStride=1（1个dataBlock，即32字节）在Compact模式下被忽略；dstStride=8表示GM块间间隔8字节，仍生效。
    // dstGlobal为GlobalTensor<uint8_t>，GM目的空间至少为160字节。
    // 三块有效数据写入GM偏移0、56、112处，两处8字节间隙保持原值。
    // 尾部16字节dummy仅用于UB读取对齐，不写入GM。
    AscendC::DataCopyExtParams copyParams{3, 48, 1, 8, 0};
    AscendC::DataCopyPad<uint8_t, AscendC::PaddingMode::Compact>(dstGlobal, srcLocal, copyParams);
    ```
<!-- end id62 -->

完整样例请参考[DataCopyPad样例](../../../../../../../examples/01_simd_cpp_api/03_basic_api/00_data_movement/data_copy_pad_gm2ub_ub2gm)。

## 另见

| 接口 | 描述 |
| --- | --- |
| [DataCopy（UBToGM随路转换NZ2ND搬运）](DataCopy_UBToGM_NZ2ND.md) | 搬出到Global Memory时需要将NZ转换为ND格式，可使用此DataCopy重载。 |
| [DataCopy（GM与UB连续数据搬运）](DataCopy_GMAndUB_continuous.md) | 对齐条件满足且数据连续时，可用DataCopy将数据搬出到Global Memory，并保持格式不变。 |
