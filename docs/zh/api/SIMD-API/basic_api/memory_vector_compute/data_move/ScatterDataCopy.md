# ScatterDataCopy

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/ScatterDataCopy_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/kernel_operator_vec_scatter_intf.h"`。

该接口支持将Unified Buffer中的数据离散写到Global Memory上。支持两种填充模式：Normal填充模式和Compact填充模式。

### Normal填充模式

源数据块之间允许留有间隔，搬出时只读取每个数据块的有效数据，如[图1](#fig-normal)所示。

**图1** ScatterDataCopy的Normal填充模式<a id="fig-normal"></a>

![Normal填充模式](../../../../figures/scatter_data_copy_normal.png)

### Compact填充模式

源数据块紧密排列，相邻数据块之间没有间隔，如[图2](#fig-compact)所示。

**图2** ScatterDataCopy的Compact填充模式<a id="fig-compact"></a>

![Compact填充模式](../../../../figures/scatter_data_copy_compact.png)

## 函数原型

```cpp
template <typename T, typename U>
__aicore__ inline void ScatterDataCopy(const GlobalTensor<T>& dst, const LocalTensor<T>& src, const LocalTensor<U>& offset, const ScatterParams& scatterParams)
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
| dst | 输出 | GM中的目的操作数，类型为[GlobalTensor](../../data_structures/GlobalTensor/GlobalTensor.md)。地址对齐要求见[约束说明](#约束说明)。 |
| src | 输入 | UB中的源操作数，类型为[LocalTensor](../../data_structures/LocalTensor/LocalTensor.md)。地址对齐要求见[约束说明](#约束说明)。 |
| offset | 输入 | UB中的目的地址偏移数组，类型为[LocalTensor](../../data_structures/LocalTensor/LocalTensor.md)。从0开始编号，第i个源数据块对应偏移值`offset[i]`，单位为字节。若`offset[i] >= 0`，目的块的起始地址为dst的起始地址加上`offset[i]`字节；若`offset[i] < 0`，则不写入该数据块。 |
| scatterParams | 输入 | 搬运参数，详见[表3](#scatter-params)。 |

**表3** ScatterParams结构体参数定义<a id="scatter-params"></a>

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| offsetNum | 输入 | 源数据块的个数，也是从offset中读取的偏移值个数，数据类型为uint16_t。 |
| burstLen | 输入 | 每个数据块的长度，单位为字节，数据类型为uint32_t。 |
| srcStride | 输入 | 源端相邻两个数据块起始地址之间的字节距离，数据类型为uint32_t。与burstLen的取值关系见[约束说明](#约束说明)。 |

## 数据类型

<!-- npu="960" id9 -->

Ascend 960DT系列产品支持以下数据类型：

- T（源操作数和目的操作数）：int8_t、uint8_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、int64_t、uint64_t。
- U（地址偏移）：int32_t、int64_t。

<!-- end id9 -->

## 返回值说明

无返回值。

## 流水类型

PIPE_V

## 约束说明

- 操作数地址须满足[通用地址对齐约束](../../../general_description_and_constraints.md#通用地址对齐约束)。UB中src的起始地址须32字节对齐。GM中dst的基础对齐要求为1字节，实际起始地址还必须是`sizeof(T)`的整数倍。
- 操作数地址须满足[通用地址重叠约束](../../../general_description_and_constraints.md#通用地址重叠约束)。
- burstLen和offset中的每个非负偏移值都必须是`sizeof(T)`的整数倍。
- srcStride与burstLen仅支持以下两种组合：
    - Normal填充模式：srcStride是32字节的整数倍，且`srcStride >= burstLen`。
    - Compact填充模式：srcStride不是32字节的整数倍，且`srcStride == burstLen`。
- 当`offsetNum > 0`时，第i个源数据块相对于src起始地址的字节偏移为`i * srcStride`。从首块起始位置到末块结束位置共占用`(offsetNum - 1) * srcStride + burstLen`字节，不得超过src的可用空间。
- offset至少包含offsetNum个U类型的元素，占用空间不少于`offsetNum * sizeof(U)`字节。src和offset占用的空间总和不得超过可用UB空间。
- 对于每个非负偏移值，从dst起始地址偏移`offset[i]`字节后写入的burstLen字节不得超出dst可用的GM空间。

## 调用示例

dstGlobal为Global Memory上的目的操作数，srcLocal为Unified Buffer上的源操作数。

- 场景1：Normal填充模式

```cpp
// ScatterParams参数：offsetNum=2、burstLen=32、srcStride=64。
// 两个源数据块分别从字节偏移0和64开始，每块32字节。
AscendC::ScatterParams scatterParams{2, 32, 64};
AscendC::ScatterDataCopy(dstGlobal, srcLocal, offsetLocal, scatterParams);
```

- 场景2：Compact填充模式

```cpp
// ScatterParams参数：offsetNum=2、burstLen=12、srcStride=12。
// 两个源数据块分别从字节偏移0和12开始，每块12字节。
AscendC::ScatterParams scatterParams{2, 12, 12};
AscendC::ScatterDataCopy(dstGlobal, srcLocal, offsetLocal, scatterParams);
```
