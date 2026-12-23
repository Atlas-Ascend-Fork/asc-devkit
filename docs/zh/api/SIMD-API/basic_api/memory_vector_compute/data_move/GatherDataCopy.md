# GatherDataCopy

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/GatherDataCopy_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/kernel_operator_vec_gather_intf.h"`。

该接口支持将Global Memory中的数据聚集写到Unified Buffer上。支持两种填充模式：Normal填充模式和Compact填充模式。

### Normal填充模式

搬入时目的数据块填充至32B对齐，并允许数据块之间有间隔，称为Normal填充模式。如[图1](#fig-normal)所示。

该模式下**dstStride必须32B对齐，且大于等于burstLen**。

**图1** GatherDataCopy的Normal填充模式<a id="fig-normal"></a>

![Normal填充模式](../../../../figures/gather_data_copy_normal.png)

### Compact填充模式

搬入时所有目的数据块无间隔紧凑排列，对紧凑排列后的完整数据块填充至32B对齐，称为Compact填充模式。如[图2](#fig-compact)所示。

该模式下**dstStride非32B对齐，且等于burstLen**。

**图2** GatherDataCopy的Compact填充模式<a id="fig-compact"></a>

![Compact填充模式](../../../../figures/gather_data_copy_compact.png)

## 函数原型

```cpp
template <typename T, typename U>
__aicore__ inline void GatherDataCopy(const LocalTensor<T>& dst, const GlobalTensor<T>& src, const LocalTensor<U>& offset, const GatherParams& gatherParam, const GatherPadParams<T>& gatherPadParam)
```

## 参数说明

**表1** 模板参数说明

| 参数名 | 描述 |
| --- | --- |
| T | 源操作数和目的操作数的数据类型。|
| U | 地址偏移的数据类型。|

**表2** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| dst | 输出 | 目的操作数，类型为[LocalTensor](../../data_structures/LocalTensor/LocalTensor.md)。<br>LocalTensor的起始地址需要保证32字节对齐。 |
| src | 输入 | 源操作数，类型为[GlobalTensor](../../data_structures/GlobalTensor/GlobalTensor.md)。硬件基础对齐要求为1字节，起始地址还必须是`sizeof(T)`的整数倍。 |
| offset | 输入 | 类型为[LocalTensor](../../data_structures/LocalTensor/LocalTensor.md)，起始地址须32字节对齐。第i个偏移值以字节为单位，从0开始编号。若`offset[i] >= 0`，源块起始地址为src的起始地址加上`offset[i]`字节，目的块起始地址为dst的起始地址加上`i * dstStride`字节。若`offset[i] < 0`，则跳过该块，对应的目的区域保持原值。 |
| gatherParam | 输入 | 搬运参数，详见[表3](#gather-params)。 |
| gatherPadParam | 输入 | 填充参数，详见[表4](#gather-pad-params)。 |

**表3** GatherParams结构体参数定义<a id="gather-params"></a>

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| offsetNum | 输入 | 偏移值的个数，数据类型为uint16_t。 |
| burstLen | 输入 | 每个数据块的长度，单位为字节，数据类型为uint32_t。 |
| dstStride | 输入 | 目的端相邻两个数据块起始地址之间的字节距离。数据类型为uint32_t，与burstLen的取值关系见[约束说明](#约束说明)。 |

**表4** GatherPadParams结构体参数定义<a id="gather-pad-params"></a>

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| padSel | 输入 | 填充值的选取方式。<ul><li>GatherPaddingMode::FIRST_ELEM_EVERY_BRUST（默认值），填充数据为数据块的第一个元素。</li><li>GatherPaddingMode::CONSTANT_PADDING_MODE，填充数据为常量，由paddingValue指定。</li></ul> |
| paddingValue | 输入 | 常量填充值，默认为0。源操作数和目的操作数T的数据类型为fp8_e4m3fn_t时，paddingValue的类型为uint8_t；其余情况下，paddingValue的类型和源操作数、目的操作数类型T保持一致。该参数仅在padSel设置为GatherPaddingMode::CONSTANT_PADDING_MODE时生效。 |

## 数据类型

<!-- npu="960" id9 -->

Ascend 960DT系列产品支持以下数据类型：

- T（源操作数和目的操作数）：int8_t、uint8_t、fp8_e4m3fn_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、int64_t、uint64_t。
- U（地址偏移）：int32_t、int64_t。

<!-- end id9 -->

## 返回值说明

无返回值。

## 流水类型

PIPE_V

## 约束说明

- 操作数地址须满足[通用地址对齐约束](../../../general_description_and_constraints.md#通用地址对齐约束)。GM中src的基础对齐要求为1字节，实际起始地址还必须是`sizeof(T)`的整数倍。UB中dst和offset的起始地址均须32字节对齐。
- 操作数地址须满足[通用地址重叠约束](../../../general_description_and_constraints.md#通用地址重叠约束)。offset与目的数据块的地址范围不得重叠。
- burstLen和offset中的每个非负偏移值都必须是`sizeof(T)`的整数倍。
- 为避免相邻目的数据块相互覆盖，必须满足`dstStride >= burstLen`。根据dstStride是否为32字节的整数倍，仅支持以下两种组合：
    - Normal填充模式：dstStride是32字节的整数倍，且`dstStride >= burstLen`。
    - Compact填充模式：dstStride不是32字节的整数倍，且`dstStride == burstLen`。
- 每个源数据块的读取范围不得超出src可用的GM空间。
- 根据GatherParams计算的目的数据占用空间（含间隔和填充）不得超过为dst分配的UB空间。
- dst和offset占用的UB空间总和不得超过可用UB空间。

## 调用示例

dstLocal为Unified Buffer上的目的操作数，srcGlobal为Global Memory上的源操作数，offsetLocal为Unified Buffer上的偏移量操作数。

- 场景1：Normal填充模式

    ```cpp
    // GatherParams参数：offsetNum=2, burstLen=32, dstStride=64。
    // 2个数据块从GlobalTensor聚集写入LocalTensor，每块32字节，
    // 相邻数据块在目的端间隔64字节，源端由offsetLocal指定离散地址。
    // GatherPadParams使用默认构造，采用默认padding模式与填充值。
    AscendC::GatherParams gatherParams{2, 32, 64};
    AscendC::GatherPadParams<T> gatherPadParams;
    AscendC::GatherDataCopy(dstLocal, srcGlobal, offsetLocal, gatherParams, gatherPadParams);
    ```

- 场景2：Compact填充模式

    ```cpp
    // GatherParams参数：offsetNum=2, burstLen=12, dstStride=12。
    // 2个数据块从GlobalTensor聚集写入LocalTensor，每块12字节，
    // 相邻数据块在目的端间隔12字节，源端由offsetLocal指定离散地址。
    // burstLen等于dstStride，数据块在目的端紧密排列。
    // GatherPadParams配置为常量填充模式，填充值由paddingValue指定为0。
    AscendC::GatherParams gatherParams{2, 12, 12};
    AscendC::GatherPadParams<int8_t> gatherPadParams;
    gatherPadParams.padSel = AscendC::GatherPaddingMode::CONSTANT_PADDING_MODE;
    gatherPadParams.paddingValue = (int8_t)0;
    AscendC::GatherDataCopy(dstLocal, srcGlobal, offsetLocal, gatherParams, gatherPadParams);
    ```
