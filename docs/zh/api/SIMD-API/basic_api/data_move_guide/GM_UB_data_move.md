---
type: API
title: GmUbDataMove
description: 提供Global Memory与Unified Buffer间数据搬运接口概述，支持连续搬运、高维切分、切片搬运、格式转换及非对齐搬运等场景。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.data_movement.data_copy
status: draft
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/data_move_guide/GM_UB_data_move.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-10-20T07:46:54Z'
platforms: []
---

# GM与UB数据搬运<a name="ZH-CN_TOPIC_0000002573902833"></a>

## 总体说明<a name="ZH-CN_TOPIC_0000002543422566"></a>

Global Memory（GM）与Unified Buffer（UB）之间的数据搬运提供了多样化的接口，支持丰富的数据搬运场景（见[表1](#zh-cn_topic_0000002565937657_table12546123753110)）。为实现高效的向量（Vector）计算，系统支持将数据从GM搬运至UB，供Vector计算单元进行向量计算；计算完成后，再将结果从UB搬回GM，完成数据闭环。开发者能够通过灵活配置结构体参数，精确控制数据块数量、每个地址长度及地址间隔等关键属性，实现连续和非连续数据搬运（高维切分数据搬运），充分释放硬件的数据搬运与计算协同能力，显著提升向量算子的执行效率与整体性能。

**表 1**  GM与UB数据搬运接口概述

<a name="zh-cn_topic_0000002565937657_table12546123753110"></a>

| 数据通路 | 功能 | 描述 |
| :---: | :--- | :--- |
| GM->UB | 连续数据搬运(DataCopy) | 提供基础的数据搬运能力，数据在传输过程中保持原始格式和内容不变，支持连续数据搬运。 |
| UB->GM | 连续数据搬运(DataCopy) | 提供基础的数据搬运能力，数据在传输过程中保持原始格式和内容不变，支持连续数据搬运。 |
| GM->UB | 高维切分数据搬运(DataCopy) | 提供基础的数据搬运能力，数据在传输过程中保持原始格式和内容不变，支持连续和非连续的数据搬运。 |
| UB->GM | 高维切分数据搬运(DataCopy) | 提供基础的数据搬运能力，数据在传输过程中保持原始格式和内容不变，支持连续和非连续的数据搬运。 |
| GM->UB | 切片数据搬运(DataCopy) | 该接口为软仿接口，支持数据的切片搬运，提取多维Tensor数据的子集进行搬运。 |
| UB->GM | 切片数据搬运(DataCopy) | 该接口为软仿接口，支持数据的切片搬运，提取多维Tensor数据的子集进行搬运。 |
| GM->UB | 随路转换ND2NZ搬运(DataCopy) | 该接口为软仿接口，支持在从Global Memory到UB的数据搬运过程中进行ND到NZ格式的转换。 |
| UB->GM | 随路转换[NZ2ND](../memory_vector_compute/data_move/DataCopy_UBToGM_NZ2ND.md)搬运(DataCopy) | 该接口为软仿接口，支持在从UB到Global Memory的数据搬运过程中进行NZ到ND格式的转换。 |
| GM->UB | 多维数据搬运NDDMA(DataCopy) | 多维数据搬运接口，相比于基础数据搬运接口，可更加自由配置搬入的维度信息以及对应的Stride。 |
| GM->UB | 非对齐数据搬运(DataCopyPad) | 支持数据的非对齐搬运，搬运到UB时可以自行填充数据。 |
| UB->GM | 非对齐数据搬运(DataCopyPad) | 支持数据的非对齐搬运。 |

<!-- npu="960" id1 -->
针对Ascend 960DT系列产品，额外支持以下接口：

| 数据通路 | 功能 | 描述 |
| :---: | :--- | :--- |
| GM->UB | 聚合数据搬运([GatherDataCopy](#gather-data-copy)) | 该接口支持将Global Memory中的数据聚集写到Unified Buffer上。 |
| UB->GM | 远程数据搬运([RemoteDataCopy](#remote-data-copy)) | 将Unified Buffer中的数据远程搬运至Global Memory。可以启用RSW（Remote Sync Write）、4KB大包搬运等特殊搬运能力。 |
| UB->GM | 离散数据搬运([ScatterDataCopy](#scatter-data-copy)) | 该接口支持将Unified Buffer中的数据离散写到Global Memory。 |
<!-- end id1 -->

## DataCopy（GM与UB连续数据搬运）<a name="ZH-CN_TOPIC_0000002382908021"></a>

支持Global Memory与UB之间的连续数据搬运，数据在传输过程中保持原始格式和内容不变。

具体支持的数据通路为（以[逻辑位置TPosition](../../basic_api/aux_data_structures/TPosition.md)表示）：

- Global Memory -> UB
    - GM -> VECIN
- UB -> Global Memory
    - VECOUT -> GM
    <!-- npu="310p" id2 -->
    - CO2 -> GM（仅Atlas推理系列产品AI Core支持）
    <!-- end id2 -->

搬运的数据用于[矢量计算](../memory_vector_compute/memory_vector_compute.md)，具体的接口请参考：[DataCopy（GM与UB连续数据搬运）](../memory_vector_compute/data_move/DataCopy_GMAndUB_continuous.md)。

src和dst分别为源操作数和目的操作数；count为连续搬运的元素个数。

- Global Memory -> UB

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(const LocalTensor<T>& dst, const GlobalTensor<T>& src, const uint32_t count)
    ```

    <!-- npu="960,950" id3 -->
    以下接口支持如下产品：

    <!-- npu="960" id4 -->
    - Ascend 960DT系列产品
    <!-- end id4 -->

    <!-- npu="950" id5 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id5 -->

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(__ubuf__ T* dst, __gm__ T* src, const uint32_t count)
    ```
    <!-- end id3 -->
- UB -> Global Memory

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const uint32_t count)
    ```

    <!-- npu="960,950" id6 -->
    以下接口支持如下产品：

    <!-- npu="960" id7 -->
    - Ascend 960DT系列产品
    <!-- end id7 -->

    <!-- npu="950" id8 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id8 -->

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(__gm__ T* dst, __ubuf__ T* src, const uint32_t count)
    ```
    <!-- end id6 -->

## DataCopy（GM与UB高维切分数据搬运）<a name="ZH-CN_TOPIC_00000023829080211"></a>

支持Global Memory与UB之间的高维切分数据搬运，数据在传输过程中保持原始格式和内容不变。

高维切分数据搬运可通过配置数据块个数、单个数据块长度、地址偏移等搬运参数，同时支持非连续和连续的数据搬运。

具体支持的数据通路为（以[逻辑位置TPosition](../../basic_api/aux_data_structures/TPosition.md)表示）：

- Global Memory -> UB
    - GM -> VECIN
- UB -> Global Memory
    - VECOUT -> GM
    <!-- npu="310p" id9 -->
    - CO2 -> GM（仅Atlas推理系列产品AI Core支持）
    <!-- end id9 -->

搬运的数据用于[矢量计算](../memory_vector_compute/memory_vector_compute.md)，具体的接口请参考：[DataCopy（GM与UB高维切分数据搬运）](../memory_vector_compute/data_move/DataCopy_GMAndUB_highdim_split.md)。

src和dst分别为源操作数和目的操作数；repeatParams为DataCopyParams类型的搬运参数，通过该参数可配置搬运的数据块大小、个数、间隔等信息，同时支持非连续和连续搬运。

- Global Memory -> UB

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(const LocalTensor<T>& dst, const GlobalTensor<T>& src, const DataCopyParams& repeatParams)
    ```

    <!-- npu="960,950" id10 -->
    以下接口支持如下产品：

    <!-- npu="960" id11 -->
    - Ascend 960DT系列产品
    <!-- end id11 -->

    <!-- npu="950" id12 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id12 -->

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(__ubuf__ T* dst, __gm__ T* src, const DataCopyParams& repeatParams)
    ```
    <!-- end id10 -->
- UB -> Global Memory

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const DataCopyParams& repeatParams)
    ```

    <!-- npu="960,950" id13 -->
    以下接口支持如下产品：

    <!-- npu="960" id14 -->
    - Ascend 960DT系列产品
    <!-- end id14 -->

    <!-- npu="950" id15 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id15 -->

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(__gm__ T* dst, __ubuf__ T* src, const DataCopyParams& repeatParams)
    ```
    <!-- end id13 -->

## DataCopy（GM与UB切片数据搬运）<a name="ZH-CN_TOPIC_0000002568770166"></a>

该接口为软仿接口，从易用性角度出发进行设计，支持数据的切片搬运，提取多维Tensor数据的子集进行搬运。

具体支持的数据通路为（以[逻辑位置TPosition](../../basic_api/aux_data_structures/TPosition.md)表示）：

- Global Memory -> UB
    - GM -> VECIN
- UB -> Global Memory
    - VECOUT -> GM
    <!-- npu="310p" id16 -->
    - CO2 -> GM（仅Atlas推理系列产品AI Core支持）
    <!-- end id16 -->

搬运的数据用于[矢量计算](../memory_vector_compute/memory_vector_compute.md)，具体的接口请参考：[DataCopy（GM与UB切片数据搬运）](../memory_vector_compute/data_move/DataCopy_GMAndUB_slice.md)。

src和dst分别为源操作数和目的操作数；dstSliceInfo和srcSliceInfo分别为目的和源操作数的切片信息，类型为SliceInfo；dimValue为操作数维度信息。

- Global Memory -> UB

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(const LocalTensor<T>& dst, const GlobalTensor<T>& src, const SliceInfo dstSliceInfo[], const SliceInfo srcSliceInfo[], const uint32_t dimValue = 1)
    ```

    <!-- npu="960,950" id17 -->
    以下接口支持如下产品：

    <!-- npu="960" id18 -->
    - Ascend 960DT系列产品
    <!-- end id18 -->

    <!-- npu="950" id19 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id19 -->

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(__ubuf__ T* dst, __gm__ T* src, const SliceInfo dstSliceInfo[], const SliceInfo srcSliceInfo[], const uint32_t dimValue = 1)
    ```
    <!-- end id17 -->
- UB -> Global Memory

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(const GlobalTensor<T> &dst, const LocalTensor<T> &src, const SliceInfo dstSliceInfo[], const SliceInfo srcSliceInfo[], const uint32_t dimValue = 1)
    ```

    <!-- npu="960,950" id20 -->
    以下接口支持如下产品：

    <!-- npu="960" id21 -->
    - Ascend 960DT系列产品
    <!-- end id21 -->

    <!-- npu="950" id22 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id22 -->

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(__gm__ T* dst, __ubuf__ T* src, const SliceInfo dstSliceInfo[], const SliceInfo srcSliceInfo[], const uint32_t dimValue = 1)
    ```
    <!-- end id20 -->

## DataCopy（GM -> UB随路转换ND2NZ搬运）<a name="ZH-CN_TOPIC_0000002349187356"></a>

该接口为软仿接口，从易用性角度出发进行设计，支持在从Global Memory到UB的数据搬运过程中进行ND到NZ格式的转换。

具体支持的数据通路为（以[逻辑位置TPosition](../../basic_api/aux_data_structures/TPosition.md)表示）：

- Global Memory -> UB
    - GM -> VECIN

搬运的数据用于[矢量计算](../memory_vector_compute/memory_vector_compute.md)。该类接口在不同产品上的支持情况不同，具体的接口请参考：[DataCopy（GM -> UB随路转换ND2NZ搬运）](../memory_vector_compute/data_move/DataCopy_GMToUB_ND2NZ.md)。

src和dst分别为源操作数和目的操作数；intriParams为Nd2NzParams类型的搬运参数，配置ND到NZ格式转换信息。

- 不含`enableSmallC0`模板参数的原型

    Tensor重载：

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopy(const LocalTensor<T>& dst, const GlobalTensor<T>& src, const Nd2NzParams& intriParams)
    ```

- 带`enableSmallC0`模板参数的原型，GM到UB的ND2NZ搬运不支持SmallC0模式，该参数必须保持默认值`false`，C0_SIZE固定为32字节。调用时可以省略`enableSmallC0`模板实参，此时使用默认值`false`。

    Tensor重载：

    ```cpp
    template <typename T, bool enableSmallC0 = false>
    __aicore__ inline void DataCopy(const LocalTensor<T>& dst, const GlobalTensor<T>& src, const Nd2NzParams& intriParams)
    ```

    硬件指针重载：

    ```cpp
    template <typename T, bool enableSmallC0 = false>
    __aicore__ inline void DataCopy(__ubuf__ T* dst, __gm__ T* src, const Nd2NzParams& intriParams)
    ```

## DataCopy（UB -> GM随路转换NZ2ND搬运）<a name="ZH-CN_TOPIC_0000002391805265"></a>

该接口为软仿接口，从易用性角度出发进行设计，支持在从UB到Global Memory的数据搬运过程中进行NZ到ND格式的转换。

具体支持的数据通路为（以[逻辑位置TPosition](../../basic_api/aux_data_structures/TPosition.md)表示）：

- UB -> Global Memory
    - VECOUT -> GM
    <!-- npu="310p" id29 -->
    - CO2 -> GM（仅Atlas推理系列产品AI Core支持）
    <!-- end id29 -->

搬运的数据用于[矢量计算](../memory_vector_compute/memory_vector_compute.md)，具体的接口请参考：[DataCopy（UB->GM随路转换NZ2ND搬运）](../memory_vector_compute/data_move/DataCopy_UBToGM_NZ2ND.md)。

src和dst分别为源操作数和目的操作数；intriParams为Nz2NdParamsFull类型的搬运参数，配置NZ到ND格式转换信息。

```cpp
template <typename T>
__aicore__ inline void DataCopy(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const Nz2NdParamsFull& intriParams)
```

<!-- npu="960,950" id30 -->
以下接口支持如下产品：

<!-- npu="960" id31 -->
- Ascend 960DT系列产品
<!-- end id31 -->

<!-- npu="950" id32 -->
- Ascend 950PR&950DT系列产品
<!-- end id32 -->

```cpp
template <typename T>
__aicore__ inline void DataCopy(__gm__ T* dst, __ubuf__ T* src, const Nz2NdParamsFull& intriParams)
```
<!-- end id30 -->

## DataCopy（GM -> UB多维数据搬运NDDMA）<a name="ZH-CN_TOPIC_0000002544407954"></a>

多维数据搬运接口，相比于基础数据搬运接口，可更加自由配置搬入的维度信息以及对应的Stride。

具体支持的数据通路为（以[逻辑位置TPosition](../../basic_api/aux_data_structures/TPosition.md)表示）：

- Global Memory -> UB
    - GM -> VECIN

搬运的数据用于[矢量计算](../memory_vector_compute/memory_vector_compute.md)，具体的接口请参考：[DataCopy（GM -> UB多维数据搬运NDDMA）](../memory_vector_compute/data_move/DataCopy_GMToUB_NDDMA.md)。

src和dst分别为源操作数和目的操作数；params为NdDmaParams类型的搬运参数，配置多维度搬运信息。

- Global Memory -> UB，支持多维度搬运

    ```cpp
    template <typename T, uint8_t dim, const NdDmaConfig& config = kDefaultNdDmaConfig>
    __aicore__ inline void DataCopy(const LocalTensor<T>& dst, const GlobalTensor<T>& src, const NdDmaParams<T, dim>& params)
    ```

    <!-- npu="960,950" id33 -->
    以下接口支持如下产品：

    <!-- npu="960" id34 -->
    - Ascend 960DT系列产品
    <!-- end id34 -->

    <!-- npu="950" id35 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id35 -->

    ```cpp
    template <typename T, uint8_t dim, const NdDmaConfig& config = kDefaultNdDmaConfig>
    __aicore__ inline void DataCopy(__ubuf__ T* dst, __gm__ T* src, const NdDmaParams<T, dim>& params)
    ```
    <!-- end id33 -->
- NDDMA Cache刷新

    ```cpp
    __aicore__ inline void NdDmaDci()
    ```

## DataCopyPad（GM -> UB非对齐数据搬运）<a name="ZH-CN_TOPIC_0000001894460401"></a>

该接口提供将数据从Global Memory非对齐搬运至UB的功能，可以根据开发者的需要自行填充数据。当每个搬运的数据块长度（blockLen）非32字节对齐时，每一个数据块都需要填充数据至32字节对齐。

<!-- npu="960" id36 -->
特别地，针对Ascend 960DT系列产品，支持Compact模式，该模式支持单个数据块非32字节对齐，将所有数据块合并成一个连续数据块，在该数据块右侧填充数据至32字节对齐。
<!-- end id36 -->

<!-- npu="950" id37 -->
特别地，针对Ascend 950PR&950DT系列产品，支持Compact模式，该模式支持单个数据块非32字节对齐，将所有数据块合并成一个连续数据块，在该数据块右侧填充数据至32字节对齐。
<!-- end id37 -->

具体支持的数据通路为（以[逻辑位置TPosition](../../basic_api/aux_data_structures/TPosition.md)表示）：

- Global Memory -> UB
    - GM -> VECIN
    - GM -> VECOUT
    <!-- npu="950,960" id38 -->
    - GM -> VECCALC（Ascend 950PR&950DT系列产品支持<!-- npu="960" id39 -->、Ascend 960DT系列产品支持 <!-- end id39 -->）
    <!-- end id38 -->

搬运的数据用于[矢量计算](../memory_vector_compute/memory_vector_compute.md)，具体的接口请参考：[DataCopyPad（GM -> UB非对齐数据搬运）](../memory_vector_compute/data_move/DataCopyPad_GMToUB.md)。

src和dst分别为源操作数和目的操作数；dataCopyParams为DataCopyExtParams类型的搬运参数；padParams为DataCopyPadExtParams类型的填充控制参数。

- 不支持配置设置数据搬运模式mode

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopyPad(const LocalTensor<T>& dst, const GlobalTensor<T>& src, const DataCopyExtParams& dataCopyParams, const DataCopyPadExtParams<T>& padParams)
    ```

    <!-- npu="950,960" id40 -->
    以下接口支持如下产品：
    <!-- npu="960" id41 -->
    - Ascend 960DT系列产品
    <!-- end id41 -->

    <!-- npu="950" id42 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id42 -->

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopyPad(__ubuf__ T* dst, __gm__ T* src, const DataCopyExtParams& dataCopyParams, const DataCopyPadExtParams<T>& padParams)
    ```
    <!-- end id40 -->

<!-- npu="960,950" id43 -->
- 支持通过模板参数mode配置数据搬运模式

    以下接口支持如下产品：
    <!-- npu="960" id44 -->
    - Ascend 960DT系列产品
    <!-- end id44 -->

    <!-- npu="950" id45 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id45 -->

    ```cpp
    template <typename T, PaddingMode mode = PaddingMode::Normal>
    __aicore__ inline void DataCopyPad(const LocalTensor<T>& dst, const GlobalTensor<T>& src, const DataCopyExtParams& dataCopyParams, const DataCopyPadExtParams<T>& padParams)
    template <typename T, PaddingMode mode = PaddingMode::Normal>
    __aicore__ inline void DataCopyPad(__ubuf__ T* dst, __gm__ T* src, const DataCopyExtParams& dataCopyParams, const DataCopyPadExtParams<T>& padParams)
    ```
<!-- end id43 -->

## DataCopyPad（UB -> GM非对齐数据搬运）<a name="ZH-CN_TOPIC_0000001894460502"></a>

该接口提供将数据从UB非对齐搬运至Global Memory的功能。

对于非32字节对齐的场景，在读取UB数据时会填入dummy假数据对齐到32B，搬入Global Memory时会将dummy空数据丢弃，从而实现UB到Global Memory的非对齐搬运。

具体支持的数据通路为（以[逻辑位置TPosition](../../basic_api/aux_data_structures/TPosition.md)表示）：

- UB -> Global Memory
    - VECIN -> GM
    - VECOUT -> GM

搬运的数据用于[矢量计算](../memory_vector_compute/memory_vector_compute.md)，具体的接口请参考：[DataCopyPad（UB -> GM非对齐数据搬运）](../memory_vector_compute/data_move/DataCopyPad_UBToGM.md)。

src和dst分别为源操作数和目的操作数；dataCopyParams为DataCopyExtParams类型的搬运参数。

- 不支持配置设置数据搬运模式mode

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopyPad(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const DataCopyExtParams& dataCopyParams)
    ```

    <!-- npu="950,960" id46 -->
    以下接口支持如下产品：
    <!-- npu="960" id47 -->
    - Ascend 960DT系列产品
    <!-- end id47 -->

    <!-- npu="950" id48 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id48 -->

    ```cpp
    template <typename T>
    __aicore__ inline void DataCopyPad(__gm__ T* dst, __ubuf__ T* src, const DataCopyExtParams& dataCopyParams)
    ```
    <!-- end id46 -->

<!-- npu="960,950" id49 -->
- 支持通过模板参数mode配置数据搬运模式

    以下接口支持如下产品：
    <!-- npu="960" id50 -->
    - Ascend 960DT系列产品
    <!-- end id50 -->

    <!-- npu="950" id51 -->
    - Ascend 950PR&950DT系列产品
    <!-- end id51 -->

    ```cpp
    template <typename T, PaddingMode mode = PaddingMode::Normal>
    __aicore__ inline void DataCopyPad(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const DataCopyExtParams& dataCopyParams)
    template <typename T, PaddingMode mode = PaddingMode::Normal>
    __aicore__ inline void DataCopyPad(__gm__ T* dst, __ubuf__ T* src, const DataCopyExtParams& dataCopyParams)
    ```
<!-- end id49 -->

<!-- npu="960" id52 -->
## GatherDataCopy（聚合数据搬运）<a id="gather-data-copy"></a>

该接口可以将Global Memory中的数据聚集写到Unified Buffer上。支持普通填充模式和紧凑填充模式。

具体支持的数据通路为（以[逻辑位置TPosition](../../basic_api/aux_data_structures/TPosition.md)表示）：

- Global Memory -> Unified Buffer
    - GM -> VECOUT

搬运的数据用于[矢量计算](../memory_vector_compute/memory_vector_compute.md)，具体的接口请参考：[GatherDataCopy](../memory_vector_compute/data_move/GatherDataCopy.md)。

src和dst分别为源操作数和目的操作数；offset为每个块在src中对应的地址偏移；gatherParam是GatherParams类型的搬运参数；gatherPadParam是GatherPadParams类型的搬运参数。

以下接口支持如下产品：
<!-- npu="960" id53 -->
- Ascend 960DT系列产品
<!-- end id53 -->

```cpp
template <typename T, typename U>
__aicore__ inline void GatherDataCopy(const LocalTensor<T>& dst, const GlobalTensor<T>& src, const LocalTensor<U>& offset, const GatherParams& gatherParam, const GatherPadParams<T>& gatherPadParam)
```

## RemoteDataCopy（远程数据搬运）<a id="remote-data-copy"></a>

该接口支持将Unified Buffer中的数据远程搬运至Global Memory。搬运时可启用RSW（Remote Sync Write）、4KB大包搬运等特殊能力。

具体支持的数据通路为（以[逻辑位置TPosition](../../basic_api/aux_data_structures/TPosition.md)表示）：

- Unified Buffer -> Global Memory
    - VECIN -> GM
    - VECOUT -> GM

搬运的数据用于[矢量计算](../memory_vector_compute/memory_vector_compute.md)，具体的接口请参考：[RemoteDataCopy](../memory_vector_compute/data_move/RemoteDataCopy.md)。

src和dst分别为源操作数和目的操作数；calCount为参与搬运的元素个数；dataCopyParams是DataCopyExtParams类型的搬运参数；remoteParams是RemoteDataCopyParams类型的搬运参数。

- 连续搬运

    以下接口支持如下产品：
    <!-- npu="960" id54 -->
    - Ascend 960DT系列产品
    <!-- end id54 -->

    ```cpp
    template <typename T>
    __aicore__ inline void RemoteDataCopy(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const uint32_t calCount, const RemoteDataCopyParams& remoteParams);
    ```

- 同时支持非连续搬运和连续搬运

    以下接口支持如下产品：
    <!-- npu="960" id55 -->
    - Ascend 960DT系列产品
    <!-- end id55 -->

    ```cpp
    template <typename T>
    __aicore__ inline void RemoteDataCopy(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const DataCopyExtParams& dataCopyParams, const RemoteDataCopyParams& remoteParams);
    ```

## ScatterDataCopy（离散数据搬运）<a id="scatter-data-copy"></a>

该接口支持将Unified Buffer中的数据离散写到Global Memory上。支持普通填充模式和紧凑填充模式。

具体支持的数据通路为（以[逻辑位置TPosition](../../basic_api/aux_data_structures/TPosition.md)表示）：

- Unified Buffer -> Global Memory
    - VECOUT -> GM

搬运的数据用于[矢量计算](../memory_vector_compute/memory_vector_compute.md)，具体的接口请参考：[ScatterDataCopy](../memory_vector_compute/data_move/ScatterDataCopy.md)。

src和dst分别为源操作数和目的操作数；offset为每个块在dst中对应的地址偏移；scatterParams是ScatterParams类型的搬运参数。

以下接口支持如下产品：
<!-- npu="960" id56 -->
- Ascend 960DT系列产品
<!-- end id56 -->

```cpp
template <typename T, typename U>
__aicore__ inline void ScatterDataCopy(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const LocalTensor<U>& offset, const ScatterParams& scatterParams);
```

<!-- end id52 -->
