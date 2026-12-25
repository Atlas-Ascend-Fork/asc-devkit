---
type: API
title: DataCopyPad
description: 将数据从GM非对齐搬运至UB，可根据需要自行填充数据。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.programming_model.execution_unit.vector
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopyPad_GMToUB.md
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

# DataCopyPad（GMToUB非对齐数据搬运）<a name="ZH-CN_TOPIC_0000001894460401"></a>

## 产品支持情况<a name="section1550532418810"></a>

### 不含mode模板参数的函数原型

<!-- npu="950" id1 -->
- Ascend 950PR&950DT系列产品：不支持
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3系列产品：支持
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2系列产品：支持
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2推理产品：支持
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas训练系列产品：不支持
<!-- end id7 -->
<!-- npu="x90" id49 -->
- Kirinx90处理器系列产品：支持
<!-- end id49 -->
<!-- npu="9020" id52 -->
- Kirin9020处理器系列产品：支持
<!-- end id52 -->
<!-- npu="9030" id50 -->
- Kirin9030处理器系列产品：支持
<!-- end id50 -->
<!-- npu="9050" id51 -->
- Kirin9050处理器系列产品：支持
<!-- end id51 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopyPad_GMToUB_res.md#id1 -->

### 含mode模板参数的函数原型

<!-- npu="950" id8 -->
- Ascend 950PR&950DT系列产品：支持
<!-- end id8 -->
<!-- npu="A3" id9 -->
- Atlas A3系列产品：不支持
<!-- end id9 -->
<!-- npu="910b" id10 -->
- Atlas A2系列产品：不支持
<!-- end id10 -->
<!-- npu="310b" id11 -->
- Atlas 200I/500 A2推理产品：不支持
<!-- end id11 -->
<!-- npu="310p" id12 -->
- Atlas推理系列产品AI Core：不支持
<!-- end id12 -->
<!-- npu="310p" id13 -->
- Atlas推理系列产品Vector Core：不支持
<!-- end id13 -->
<!-- npu="910" id14 -->
- Atlas训练系列产品：不支持
<!-- end id14 -->
<!-- npu="x90" id42 -->
- KirinX90处理器系列产品：支持
<!-- end id42 -->
<!-- npu="9020" id43 -->
- Kirin9020处理器系列产品：支持
<!-- end id43 -->
<!-- npu="9030" id44 -->
- Kirin9030处理器系列产品：支持
<!-- end id44 -->
<!-- npu="9050" id45 -->
- Kirin9050处理器系列产品：支持
<!-- end id45 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/DataCopyPad_GMToUB_res.md#id2 -->

## 功能说明<a name="section618mcpsimp"></a>

头文件路径为：`"basic_api/kernel_operator_data_copy_intf.h"`。

该接口提供将数据从Global Memory非对齐搬运至Unified Buffer（UB）的功能，可以根据开发者的需要自行填充数据。

当每个搬运的数据块长度（blockLen）非32字节对齐时，每一个数据块都需要填充数据至32字节对齐。

<!-- npu="950" id15 -->
特别地，针对Ascend 950PR&950DT系列产品，支持Compact模式，该模式支持单个数据块非32字节对齐，将所有数据块合并成一个连续数据块，在该数据块右侧填充数据至32字节对齐。
<!-- end id15 -->

具体支持的数据通路为（以[逻辑位置TPosition](../../aux_data_structures/TPosition.md)表示）：

- Global Memory -> UB
    - GM -> VECIN
    - GM -> VECOUT
    <!-- npu="950" id16 -->
    - GM -> VECCALC（仅Ascend 950PR&950DT系列产品支持）
    <!-- end id16 -->

填充的数据有两种配置方式：

- 配置结构体[DataCopyPadExtParams](#table_gm2ub_pad_5)的参数paddingValue，此时DataCopyPadExtParams的参数isPad需要设置为true。
- 使用寄存器配置接口[SetPadValue](../data_move_aux_config/SetPadValue_ISASI.md)在接口外部设置需要填充的数据，此时DataCopyPadExtParams的参数isPad需要设置为false。


<!-- npu="950" id57 -->
针对Ascend 950PR&950DT系列产品，该接口含mode参数的函数原型支持通过PCIe（Peripheral Component Interconnect Express，快捷外围部件互连标准）访问Host端内存。经PCIe访问Host端内存时，[SetL2CacheHint](../../data_structures/GlobalTensor/SetL2CacheHint.md)设置的L2 Cache模式将被忽略。
<!-- end id57 -->

## 函数原型<a name="section620mcpsimp"></a>

- 不支持配置设置数据搬运模式mode

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopyPad(const LocalTensor<T>& dst, const GlobalTensor<T>& src, const DataCopyExtParams& dataCopyParams, const DataCopyPadExtParams<T>& padParams)
    ```

    <!-- npu="950" id56 -->
    以下接口仅支持Ascend 950PR&950DT系列产品。

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopyPad(__ubuf__ T* dst, __gm__ T* src, const DataCopyExtParams& dataCopyParams, const DataCopyPadExtParams<T>& padParams)
    ```
    <!-- end id56 -->

<!-- npu="950" id17 -->

- 支持配置设置数据搬运模式mode（仅Ascend 950PR&950DT系列产品支持）

    ```cpp
    // 该函数原型仅支持Ascend 950PR&950DT系列产品
    template <typename T, PaddingMode mode = PaddingMode::Normal>
    __aicore__ inline void DataCopyPad(const LocalTensor<T>& dst, const GlobalTensor<T>& src, const DataCopyExtParams& dataCopyParams, const DataCopyPadExtParams<T>& padParams)
    ```

    <!-- npu="950" id53 -->
    以下接口仅支持Ascend 950PR&950DT系列产品。

    ```cpp
    // 该函数原型仅支持Ascend 950PR&950DT系列产品
    template <typename T, PaddingMode mode = PaddingMode::Normal>
    __aicore__ inline void DataCopyPad(__ubuf__ T* dst, __gm__ T* src, const DataCopyExtParams& dataCopyParams, const DataCopyPadExtParams<T>& padParams)
    ```
    <!-- end id53 -->

<!-- end id17 -->

## 参数说明<a name="section622mcpsimp"></a>

**表1**  模板参数说明

| 参数名 | 描述 |
| :--- | :--- |
| T | 操作数以及paddingValue（待填充数据值）的数据类型。各产品支持的数据类型请参考[数据类型](#section4219135304818)。 |
| mode | 配置数据搬运模式。PaddingMode类型，定义如下：<br>enum class PaddingMode : uint8_t {<br>    Normal = 0,  // 默认模式，与原有数据搬运格式保持一致，每次数据搬运都会补齐至32字节对齐<br>    Compact,     // 紧凑模式，允许单次搬运不对齐，统一在整块数据末尾补齐至32字节对齐<br>}; |

**表2**  接口参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :---: | :--- |
| dst | 输出 | 目的操作数，类型为[LocalTensor](../../data_structures/LocalTensor/LocalTensor_intro.md)，存储位置为UB，目的地址需要32字节对齐。<!-- npu="950" id54 -->硬件指针入参时，dst为__ubuf__ T*，对齐要求与LocalTensor相同。<!-- end id54 --> |
| src | 输入 | 源操作数，类型为[GlobalTensor](../../data_structures/GlobalTensor/GlobalTensor_intro.md)，存储位置为Global Memory，源地址需要1字节对齐。<!-- npu="950" id55 -->硬件指针入参时，src为__gm__ T*，对齐要求与GlobalTensor相同。<!-- end id55 --> |
| dataCopyParams | 输入 | 搬运参数。DataCopyExtParams类型，具体参数说明见下文。 |
| padParams | 输入 | 从Global Memory搬运数据至Local Memory时，可以根据开发者需要，在搬运数据左边或右边填充数据。padParams是用于控制数据填充过程的参数。DataCopyPadExtParams类型，具体参数请参考[表5](#table_gm2ub_pad_5)。 |

下文表格中列出的结构体参数定义请参考`${INSTALL_DIR}/asc/include/basic_api/kernel_struct_data_copy.h`，`${INSTALL_DIR}`请替换为CANN软件安装后文件存储路径。

<!-- npu="950" id30 -->

针对Ascend 950PR&950DT系列产品，DataCopyExtParams结构体参数定义请参考[表3](#table_gm2ub_pad_3)。

**表3**  DataCopyExtParams结构体参数定义<a name="table_gm2ub_pad_3"></a>

| 参数名 | 描述 |
| :--- | :--- |
| blockCount | 搬运的数据块个数，数据类型为uint16_t，取值范围：blockCount∈[0, 65535]，默认值为1。 |
| blockLen | 搬运的每个数据块长度，数据类型为uint32_t，取值范围：blockLen∈[0, $2^{21}−1$]，单位：1B。<br>**注：blockLen必须是sizeof(T)的整数倍，需要注意不要超过UB空间大小。** |
| srcStride | 源操作数相邻数据块之间的间隔（即前一个数据块**结束地址**与后一个数据块**起始地址**的差值），数据类型为int64_t，取值范围：srcStride∈[-blockLen, $2^{40}−1$]，单位：1B。当srcStride = -blockLen时，表示每次传输的连续数据块均为同一块，即重复搬运第一个数据块。 |
| dstStride | 目的操作数相邻数据块之间的间隔（即前一个数据块完成左右填充及32字节对齐后的**结束地址**与后一个数据块**起始地址**的差值），数据类型为int64_t，取值范围：dstStride∈[0, 65535]，单位：dataBlock（32B）。若PaddingMode为Compact模式，该参数无效，默认值为0，取默认值即可。<br>**注：需要注意不要超过UB空间大小**。 |
| rsv | 预留参数，当前需设置为0。 |

<!-- end id30 -->

<!-- npu="A3,910b,310b" id31 -->

针对如下型号，DataCopyExtParams结构体参数定义请参考[表4](#table_gm2ub_pad_4)：

<!-- npu="A3" id33 -->
- Atlas A3系列产品
<!-- end id33 -->
<!-- npu="910b" id34 -->
- Atlas A2系列产品
<!-- end id34 -->
<!-- npu="310b" id35 -->
- Atlas 200I/500 A2推理产品
<!-- end id35 -->

**表4**  DataCopyExtParams结构体参数定义<a name="table_gm2ub_pad_4"></a>

| 参数名 | 描述 |
| :--- | :--- |
| blockCount | 搬运的数据块个数，数据类型为uint16_t，取值范围：blockCount∈[0, 4095]，默认值为1。 |
| blockLen | 搬运的每个数据块长度，数据类型为uint32_t，取值范围：blockLen∈[0, $2^{21}−1$]，单位：1B。<br>**注：blockLen必须是sizeof(T)的整数倍，需要注意不要超过UB空间大小。** |
| srcStride | 源操作数相邻数据块之间的间隔（即前一个数据块**结束地址**与后一个数据块**起始地址**的差值），数据类型为uint32_t，取值范围：srcStride∈[0, $2^{32}−1$]，单位：1B。 |
| dstStride | 目的操作数相邻数据块之间的间隔（即前一个数据块完成左右填充及32字节对齐后的**结束地址**与后一个数据块**起始地址**的差值），数据类型为uint32_t，取值范围：dstStride∈[0, $2^{32}−1$]，单位：dataBlock（32B）。若PaddingMode为Compact模式，该参数无效，默认值为0，取默认值即可。<br>**注：需要注意不要超过UB空间大小**。 |
| rsv | 预留参数，当前需设置为0。 |

<!-- end id31 -->

**表5**  DataCopyPadExtParams&lt;T&gt;结构体参数定义<a name="table_gm2ub_pad_5"></a>

| 参数名 | 描述 |
| :--- | :--- |
| isPad | 是否通过DataCopyPadExtParams结构体中的paddingValue字段设置填充值。<br>true：使用paddingValue字段作为填充值。<br>false：不使用paddingValue字段，填充规则如下：<br>&bull;Normal模式下，若leftPadding和rightPadding至少一项非零，左右填充区域及尾部补齐的dummy使用当前有效的填充值，可通过寄存器配置接口`SetPadValue`配置。没有有效配置时，填充值不保证。<br>&bull;Normal模式下，若leftPadding和rightPadding均为0，需要对齐时，在**每个数据块右侧**使用该数据块的第一个元素值补齐dummy至32字节对齐，不受`SetPadValue`配置影响。<br>&bull;Compact模式下，leftPadding和rightPadding无效，需要对齐时，仅在**连续搬运数据的末尾**使用连续搬运数据的第一个元素值补齐dummy至32字节对齐，不受`SetPadValue`配置影响。 |
| leftPadding | 连续搬运数据块左侧需要补充的元素个数，对应字节数为`leftPadding * sizeof(T)`。<br>若PaddingMode为Compact模式，该参数无效，只会在**最后一个数据块右侧**填充数据。<br>**左侧填充的字节数不能超过32字节，即`leftPadding * sizeof(T) <= 32`。** |
| rightPadding | 连续搬运数据块右侧需要补充的元素个数，对应字节数为`rightPadding * sizeof(T)`。<br>若PaddingMode为Compact模式，该参数无效，只会在**最后一个数据块右侧**填充数据。<br>**右侧填充的字节数不能超过32字节，即`rightPadding * sizeof(T) <= 32`。** |
| paddingValue | 左右两侧需要填充的数据值，需要保证在数据占用字节范围内。<br>数据类型和源操作数保持一致，数据类型为模板参数T。<br>**当数据类型长度为64位时，该参数只能设置为0。** |

- GM -> VECIN/VECOUT配置示例<a name="li73127579197"></a>

    通过如下示例展示DataCopyPad在GM -> VECIN/VECOUT通路上的不同配置场景。以下示例的数据类型均为uint8_t，每个元素占1字节；图中LP、RP分别表示左右填充区域，B表示字节。示例1演示32字节对齐场景下的数据搬运，示例2演示非32字节对齐时的dummy填充机制<!-- npu="950" id39 -->，示例3（仅Ascend 950PR&950DT系列产品支持）演示负stride实现重复搬运同一数据块的场景<!-- end id39 -->。

    - 参数解释
        - blockLen的单位为字节，leftPadding和rightPadding的单位为元素个数。Normal模式下，每个数据块在补齐dummy前的长度为`blockLen + (leftPadding + rightPadding) * sizeof(T)`字节；该长度不满足32字节对齐时，硬件在数据块右侧补齐dummy。
        - 若leftPadding和rightPadding均为0且isPad为false，需要对齐时使用待搬运数据块的第一个元素值补齐dummy。
        - 若leftPadding和rightPadding至少一项非零，左右填充区域和尾部dummy使用相同的填充值。isPad为true时使用paddingValue；isPad为false时使用寄存器中已配置的填充值。没有有效配置时，填充值不保证。

    - 示例1：32字节对齐场景

        blockLen为64，每个连续传输数据块包含64字节；srcStride为1，因为源操作数的逻辑位置为GM，srcStride的单位为字节，即源操作数中前一个数据块**结束地址**与后一个数据块**起始地址**的差值为1字节；dstStride为1，因为目的操作数的逻辑位置为VECIN/VECOUT，dstStride的单位为DataBlock数量（每DataBlock为32字节），即目的操作数相邻数据块之间间隔1个dataBlock。

        leftPadding和rightPadding均为0且isPad为false时，64字节数据块已对齐，无需填充。

        若leftPadding和rightPadding至少一项非零，且加上左右填充的字节数后仍不满足32字节对齐，硬件会在右侧继续补齐dummy。左右填充区域及dummy的填充值见[表5](#table_gm2ub_pad_5)中isPad参数说明。

        ![](../../../../figures/svg/datacopypad_gm2ub_aligned_ticks.drawio.svg)

    - 示例2：非32字节对齐场景

        blockLen为47，每个连续传输数据块包含47字节；srcStride为1，表示源操作数中前一个数据块**结束地址**与后一个数据块**起始地址**的差值为1字节；dstStride为1，表示目的操作数相邻数据块之间间隔1个dataBlock。

        leftPadding和rightPadding均为0且isPad为false时，dummy使用待搬运数据块的第一个元素值。

        若leftPadding和rightPadding至少一项非零，左右填充区域及尾部dummy的填充值见[表5](#table_gm2ub_pad_5)中isPad参数说明。

        ![](../../../../figures/svg/datacopypad_gm2ub_unaligned_ticks.drawio.svg)

    <!-- npu="950" id18 -->

    - 示例3：负stride重复搬运场景（仅Ascend 950PR&950DT系列产品支持）

        blockLen为48，每个连续传输数据块包含48字节；srcStride为-48，表示源操作数中前一个数据块**结束地址**与后一个数据块**起始地址**的差值为-48字节（一个连续数据块长度为48字节），相当于每次传输的连续数据块都是同一块；dstStride为1，表示目的操作数相邻数据块之间间隔1个dataBlock。

        leftPadding和rightPadding均为0且isPad为false时，dummy使用待搬运数据块的第一个元素值。

        若leftPadding和rightPadding至少一项非零，左右填充区域及尾部dummy的填充值见[表5](#table_gm2ub_pad_5)中isPad参数说明。

        ![](../../../../figures/svg/datacopypad_gm2ub_repeat_ticks.drawio.svg)

    <!-- end id18 -->

<!-- npu="950" id19 -->
- 搬运模式的配置示例（仅Ascend 950PR&950DT系列产品支持）

    下面通过两个示例展示Ascend 950PR&950DT系列产品上Normal和Compact两种搬运模式的区别。两个示例的数据类型均为uint8_t，每个元素占1字节；均配置blockCount为3、blockLen为48、srcStride为8、dstStride为1，以展示Compact模式下srcStride生效、dstStride被忽略。

    - 示例1：Normal模式

        blockLen为48，每个连续传输数据块包含48字节；srcStride为8，表示GM中相邻数据块之间间隔8字节，三个数据块的起始偏移为0、56、112字节；dstStride为1，表示UB中相邻数据块在完成填充及对齐后，再间隔1个dataBlock（32字节）。

        leftPadding为0，表示左侧不填充；rightPadding为16，表示右侧填充16个uint8_t元素，对应`16 * sizeof(uint8_t) = 16`字节。每块有效数据与右侧填充共`48 + 16 = 64`字节，满足32字节对齐，无需补齐dummy。三个数据块在UB中的起始偏移为0、96、192字节，目的UB空间需覆盖256字节，其中两处32字节的块间间隙不写入。填充值由isPad及对应的填充值配置决定。

    - 示例2：Compact模式

        blockLen为48，srcStride为8，GM中三个源数据块的起始偏移仍为0、56、112字节。Compact模式忽略dstStride、leftPadding和rightPadding，即使本例将dstStride设为1，UB中三个有效数据块仍紧密排列，起始偏移为0、48、96字节。

        三个数据块共144字节，在连续数据的末尾补齐16字节的dummy后满足32字节对齐。目的操作数的总长度为160字节。

        ![](../../../../figures/svg/datacopypad_gm2ub_modes_dimensions.drawio.svg)
<!-- end id19 -->

## 数据类型<a name="section4219135304818"></a>

<!-- npu="950" id20 -->

- Ascend 950PR&950DT系列产品，支持的数据类型为：bool、int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、complex32、int64_t、uint64_t、double、complex64。

<!-- end id20 -->

<!-- npu="A3" id21 -->

- Atlas A3系列产品，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、int64_t、uint64_t、double。

<!-- end id21 -->

<!-- npu="910b" id22 -->

- Atlas A2系列产品，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、int64_t、uint64_t、double。

<!-- end id22 -->

<!-- npu="310b" id23 -->

- Atlas 200I/500 A2推理产品，支持的数据类型为：int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float。

<!-- end id23 -->

<!-- npu="x90" id46 -->

- KirinX90处理器系列产品，支持的数据类型为：b8、b16、b32。

<!-- end id46 -->

<!-- npu="9020" id41 -->

- Kirin9020处理器系列产品，支持的数据类型为：b8、b16、b32。

<!-- end id41 -->

<!-- npu="9030" id47 -->

- Kirin9030处理器系列产品，支持的数据类型为：b8、b16、b32。

<!-- end id47 -->

<!-- npu="9050" id48 -->

- Kirin9050处理器系列产品，支持的数据类型为：b8、b16、b32。

<!-- end id48 -->

## 返回值说明<a name="section640mcpsimp"></a>

无

## 约束说明<a name="section633mcpsimp"></a>

- 结构体DataCopyPadExtParams的参数取值范围需要考虑不要超过UB空间大小。
<!-- npu="A3,910b,950" id27 -->
- 当DataCopyExtParams结构体参数blockCount、blockLen任意一个值为0时，该接口将被视为NOP（空操作）。该说明针对如下型号生效：
  <!-- npu="A3" id24 -->
  - Atlas A3系列产品
  <!-- end id24 -->
  <!-- npu="910b" id25 -->
  - Atlas A2系列产品
  <!-- end id25 -->
  <!-- npu="950" id26 -->
  - Ascend 950PR&950DT系列产品
  <!-- end id26 -->
<!-- end id27 -->
<!-- npu="950" id28 -->

- 针对Ascend 950PR&950DT系列产品，若PaddingMode为Compact模式，则参数dstStride、leftPadding、rightPadding无效。

<!-- end id28 -->

- 位于Global Memory的源地址必须1字节对齐，位于UB的目的地址必须32字节对齐。
- leftPadding、rightPadding的单位为元素个数，各自与sizeof(T)相乘后的字节数均不能超过32B。
- blockLen必须是sizeof\(T\)的整数倍。
- 结构体DataCopyPadExtParams的参数paddingValue数据类型和源操作数保持一致。当数据类型为b64时，paddingValue只能设置为0。
<!-- npu="950" id29 -->
- 针对Ascend 950PR&950DT系列产品，DataCopyExtParams结构体参数的数据类型和取值范围如下：

    **表6**  DataCopyExtParams结构体参数的数据类型和取值范围

    | 参数名 | 数据类型 | 取值范围 |
    | --- | --- | --- |
    | blockCount | uint16_t | [0, 65535] |
    | blockLen | uint32_t | [0, $2^{21}−1$] |
    | srcStride | int64_t | [-blockLen, $2^{40}−1$] |
    | dstStride | int64_t | [0, 65535] |

<!-- end id29 -->
<!-- npu="A3,910b,310b" id32 -->
- 针对如下型号，DataCopyExtParams结构体参数的数据类型和取值范围如下：
  <!-- npu="A3" id36 -->
  - Atlas A3系列产品
  <!-- end id36 -->
  <!-- npu="910b" id37 -->
  - Atlas A2系列产品
  <!-- end id37 -->
  <!-- npu="310b" id38 -->
  - Atlas 200I/500 A2推理产品
  <!-- end id38 -->

    **表7**  DataCopyExtParams结构体参数的数据类型和取值范围

    | 参数名 | 数据类型 | 取值范围 |
    | --- | --- | --- |
    | blockCount | uint16_t | [0, 4095] |
    | blockLen | uint32_t | [0, $2^{21}−1$] |
    | srcStride | uint32_t | [0, $2^{32}−1$] |
    | dstStride | uint32_t | [0, $2^{32}−1$] |

<!-- end id32 -->

## 调用示例<a name="section177231425115410"></a>

- 场景1：使用SetPadValue进行自定义填充

    ```cpp
    // 以T=half、srcCols=20、dstCols=32为例，每个元素占2字节。
    // DataCopyExtParams参数：blockCount=1, blockLen=20*sizeof(half)=40字节, srcStride=0, dstStride=0, rsv=0
    // DataCopyPadExtParams参数：isPad=false, leftPadding=0, rightPadding=12个half元素，即24字节。
    // SetPadValue设置填充值为1，配合isPad=false使用。
    AscendC::DataCopyExtParams copyParams{1, srcCols * sizeof(T), 0, 0, 0};
    AscendC::DataCopyPadExtParams<T> padParams;
    padParams.isPad = false;
    padParams.leftPadding = 0;
    padParams.rightPadding = dstCols - srcCols;

    AscendC::SetPadValue((T)1);
    AscendC::DataCopyPad(srcLocal, srcGlobal, copyParams, padParams);
    ```

- 场景2：使用rightPadding进行默认填充

    ```cpp
    // 以T=float、srcRows=32、srcCols=59、dstCols=64为例，每个元素占4字节。
    // DataCopyExtParams参数：blockCount=32, blockLen=59*sizeof(float)=236字节, srcStride=0, dstStride=0, rsv=0
    // DataCopyPadExtParams参数：isPad=true, leftPadding=0, rightPadding=5个float元素，即20字节。
    // isPad=true时填充值为0，不使用SetPadValue。
    AscendC::DataCopyExtParams copyParams{srcRows, srcCols * sizeof(float), 0, 0, 0};
    AscendC::DataCopyPadExtParams<T> padParams;
    padParams.isPad = true;
    padParams.leftPadding = 0;
    padParams.rightPadding = dstCols - srcCols;

    AscendC::DataCopyPad(srcLocal, srcGlobal, copyParams, padParams);
    ```

<!-- npu="950" id40 -->
- 场景3：使用Compact模式进行紧凑填充（仅支持Ascend 950PR&950DT系列产品）

    ```cpp
    // srcGlobal为GlobalTensor<uint8_t>，GM源空间至少为160字节。
    // 三块48字节有效数据分别位于GM偏移0、56、112处，块间间隔8字节。
    // srcLocal为LocalTensor<uint8_t>，UB基地址32字节对齐，已分配至少160字节。
    // dstStride=1（1个dataBlock，即32字节）及rightPadding=16（16个uint8_t元素）在Compact模式下被忽略。
    // UB有效数据位于偏移0、48、96处，整体末尾补16字节dummy，填充值为0。
    AscendC::DataCopyExtParams copyParams{3, 48, 8, 1, 0};
    AscendC::DataCopyPadExtParams<uint8_t> padParams{true, 0, 16, 0};

    AscendC::DataCopyPad<uint8_t, AscendC::PaddingMode::Compact>(srcLocal, srcGlobal, copyParams, padParams);
    ```

- 场景4：使用SetLoopModePara使能loop mode进行数据搬运（仅支持Ascend 950PR&950DT系列产品）

    ```cpp
    // Compact模式：每次内层循环搬运80字节，末尾补齐16字节dummy，总长96字节，满足32字节对齐。
    // padding值设为-1
    AscendC::DataCopyExtParams copyParams{BLOCK_COUNT, BLOCK_LEN, 0, 0, 0};
    AscendC::DataCopyPadExtParams<T> padParams{true, 0, 0, -1};

    AscendC::LoopModeParams loopParam2Ub {LOOP1_SIZE, LOOP2_SIZE, LOOP1_SRC_STRIDE, LOOP1_DST_STRIDE, LOOP2_SRC_STRIDE, LOOP2_DST_STRIDE};
    AscendC::SetLoopModePara(loopParam2Ub, AscendC::DataCopyMVType::OUT_TO_UB);
    AscendC::DataCopyPad<int8_t, AscendC::PaddingMode::Compact>(srcLocal, srcGlobal, copyParams, padParams);
    AscendC::ResetLoopModePara(AscendC::DataCopyMVType::OUT_TO_UB);
    ```

- 场景5：使用SetLoopModePara使能loop mode进行数据搬运（仅支持Ascend 950PR&950DT系列产品）

    ```cpp
    // Normal模式：每个block搬运40字节后补齐24字节dummy，总长64字节，满足32字节对齐。
    // padding值设为-1
    AscendC::DataCopyExtParams copyParams{BLOCK_COUNT, BLOCK_LEN, 0, 0, 0};
    AscendC::DataCopyPadExtParams<T> padParams{true, 0, 0, -1};

    AscendC::LoopModeParams loopParam2Ub {LOOP1_SIZE, LOOP2_SIZE, LOOP1_SRC_STRIDE, LOOP1_DST_STRIDE, LOOP2_SRC_STRIDE, LOOP2_DST_STRIDE};
    AscendC::SetLoopModePara(loopParam2Ub, AscendC::DataCopyMVType::OUT_TO_UB);
    AscendC::DataCopyPad<int8_t>(srcLocal, srcGlobal, copyParams, padParams);
    AscendC::ResetLoopModePara(AscendC::DataCopyMVType::OUT_TO_UB);
    ```

- 场景6：五维数据搬运（仅支持Ascend 950PR&950DT系列产品）

    ```cpp
    // Global Memory[2, 4, 3, 128, 126]int8 -> UB[512, 128]int8
    // Normal模式，使用loop mode
    // 搬运规格：[2, 2, 2, 64, 126]，每个126字节补2字节padding到128字节。
    // 最终UB连续存放为[512, 128]。

    // Stride参数说明：
    // - loop1SrcStride=128*126：第2维stride，每次loop1源地址跳过128*126字节。
    // - loop1DstStride=64*128：每次loop1目的地址跳过64*128字节（64行×128字节/行）。
    // - loop2SrcStride=3*128*126：第1维stride，每次loop2源地址跳过3*128*126字节。
    // - loop2DstStride=2*64*128：每次loop2目的地址跳过2*64*128字节。

    AscendC::LoopModeParams loopParam2Ub {
        2,  // loop1Size=2（第2维搬运2次）
        2,  // loop2Size=2（第1维搬运2次）
        128 * 126,  // loop1SrcStride（第2维stride）
        64 * 128,   // loop1DstStride
        3 * 128 * 126,  // loop2SrcStride（第1维stride）
        2 * 64 * 128    // loop2DstStride
    };
    AscendC::SetLoopModePara(loopParam2Ub, AscendC::DataCopyMVType::OUT_TO_UB);

    AscendC::DataCopyExtParams copyParams{
        64,  // blockCount=64（第3维搬运64次）
        126,  // blockLen=126（第4维搬运126字节，padding到128）
        0, 0, 0  // srcStride=0, dstStride=0, rsv=0
    };
    AscendC::DataCopyPadExtParams<int8_t> padParams{true, 0, 0, 0};

    // 第0维for循环搬运2次。
    for (uint32_t dim0 = 0; dim0 < 2; dim0++) {
        constexpr uint32_t dim0SrcStride = 4 * 3 * 128 * 126;  // 第0维源stride
        constexpr uint32_t dim0DstStride = 2 * 2 * 64 * 128;   // 第0维目的stride
        uint32_t srcOffset = dim0 * dim0SrcStride;
        uint32_t dstOffset = dim0 * dim0DstStride;

        AscendC::DataCopyPad<int8_t>(srcLocal[dstOffset], srcGlobal[srcOffset], copyParams, padParams);
    }

    AscendC::ResetLoopModePara(AscendC::DataCopyMVType::OUT_TO_UB);
    ```
<!-- end id40 -->

完整样例请参考[DataCopyPad样例](../../../../../../../examples/01_simd_cpp_api/03_basic_api/00_data_movement/data_copy_pad_gm2ub_ub2gm)。
