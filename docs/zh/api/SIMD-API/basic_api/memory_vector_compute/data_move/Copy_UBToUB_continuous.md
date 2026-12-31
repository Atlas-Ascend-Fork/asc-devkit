---
type: API
title: Copy
description: 支持UB之间的连续数据搬运，数据搬运时格式和内容保持不变。
tags:
- task.lookup
- topic.implementation.api_layer.basic_api
- topic.programming_model.execution_unit.vector
status: stable
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/Copy_UBToUB_continuous.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-10-20T07:46:54Z'
platforms:
- '950'
source_headers:
- include/basic_api/kernel_operator_data_copy_intf.h
---

# Copy（UBToUB连续数据搬运）<a name="ZH-CN_TOPIC_0000002575088175"></a>

## 产品支持情况<a name="zh-cn_topic_0000002567699435_section796754519912"></a>

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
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
- KirinX90处理器系列产品：不支持
<!-- end id9 -->
<!-- npu="9020" id10 -->
- Kirin9020处理器系列产品：不支持
<!-- end id10 -->
<!-- npu="9030" id11 -->
- Kirin9030处理器系列产品：不支持
<!-- end id11 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/data_move/Copy_UBToUB_continuous_res.md#id1 -->

## 功能说明<a name="zh-cn_topic_0000002567699435_section106841136114319"></a>

头文件路径为：`"basic_api/kernel_operator_data_copy_intf.h"`。

支持Unified Buffer（UB）内部的连续数据搬运，数据搬运时格式和内容保持不变。

具体支持的数据通路为（以[逻辑位置TPosition](../../aux_data_structures/TPosition.md)表示）：

- UB -> UB
    - VECIN -> VECCALC
    - VECIN -> VECOUT
    - VECCALC -> VECIN
    - VECCALC -> VECOUT
    - VECOUT -> VECIN
    - VECOUT -> VECCALC

## 函数原型<a name="zh-cn_topic_0000002567699435_section82039854412"></a>

```cpp
template <typename T, bool isSetMask = true>
__aicore__ inline void Copy(const LocalTensor<T>& dst, const LocalTensor<T>& src, const uint32_t count)
```

<!-- npu="960,950" id12 -->
- 针对Ascend 960DT系列产品、Ascend 950PR&950DT系列产品，`dst`和`src`可独立传入`__ubuf__ T*`或`LocalTensor`，至少一个操作数为指针。

```cpp
template <
    typename T = Detail::VecDefault, bool isSetMask = true, typename Operand0, typename Operand1,
    Detail::EnableVecSame<T, Operand0, Operand1> = 0>
__aicore__ inline __inout_pipe__(V) void Copy(Operand0 dst, Operand1 src, const uint32_t count);
```

其中`Operand0`、`Operand1`由实参自动推导（最后一个未命名模板参数仅用于类型与可写性检查，用户无需指定）。使用约束请参见[SIMD计算说明中的指针与LocalTensor操作数](../SIMD_compute/overview.md#指针与localtensor操作数)。
<!-- end id12 -->

## 参数说明<a name="zh-cn_topic_0000002567699435_section16128134420472"></a>

**表1**  模板参数说明

| 参数名 | 描述 |
| --- | --- |
| T | 源操作数或者目的操作数的数据类型。<!-- npu="960,950" id13 -->硬件指针入参时默认从`Operand0`推导；显式指定时须与源、目的元素类型一致。<!-- end id13 -->支持的数据类型请参考[数据类型](#zh-cn_topic_0000002567699435_section42191353048181)。 |
| isSetMask | 参数不生效，保持默认值true即可。 |

**表2**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| dst | 输出 | 目的操作数。<br>类型为[LocalTensor](../../data_structures/LocalTensor/LocalTensor_intro.md)，支持的TPosition为VECIN/VECCALC/VECOUT。起始地址需要保证32字节对齐。<!-- npu="960,950" id14 --><br>硬件指针入参时，`dst`为可写的`__ubuf__ T*`，存储位置及对齐要求与LocalTensor相同。<!-- end id14 --> |
| src | 输入 | 源操作数。<br>类型为LocalTensor，支持的TPosition为VECIN/VECCALC/VECOUT。起始地址需要保证32字节对齐。<br>源操作数的数据类型需要与目的操作数保持一致。<!-- npu="960,950" id15 --><br>硬件指针入参时，`src`为`__ubuf__ T*`，存储位置及对齐要求与LocalTensor相同。<!-- end id15 --> |
| count | 输入 | 参与搬运的元素个数。 |

## 数据类型<a name="zh-cn_topic_0000002567699435_section42191353048181"></a>

源操作数和目的操作数支持的数据类型保持一致。
<!-- npu="960" id16 -->
Ascend 960DT系列产品，支持的数据类型为：int8_t、uint8_t、fp4x2_e2m1_t、fp4x2_e1m2_t、hifloat8_t、fp8_e8m0_t、fp8_e5m2_t、fp8_e4m3fn_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、int64_t、uint64_t。
<!-- end id16 -->

<!-- npu="950" id17 -->
Ascend 950PR&950DT系列产品，支持的数据类型为：int8_t、uint8_t、fp4x2_e2m1_t、fp4x2_e1m2_t、hifloat8_t、fp8_e8m0_t、fp8_e5m2_t、fp8_e4m3fn_t、int16_t、uint16_t、half、bfloat16_t、int32_t、uint32_t、float、int64_t、uint64_t。
<!-- end id17 -->

## 返回值说明

无

## 约束说明<a name="zh-cn_topic_0000002567699435_section2045914466492"></a>

- 位于UB的地址必须32字节对齐。
- 操作数地址重叠约束请参考[通用地址重叠约束](../../../general_description_and_constraints.md#通用地址重叠约束)。
- isSetMask参数不生效，保持默认值true即可。

## 调用示例<a name="zh-cn_topic_0000002567699435_section088124295117"></a>

```cpp
AscendC::Copy(dstLocal, srcLocal, 512);
```

<!-- npu="950" id18 -->
### 指针调用示例

以Ascend 950PR&950DT系列产品为例。

```cpp
// dstLocal/srcLocal为按本页要求分配并同步的UB缓冲区，容量至少为64个float。
__ubuf__ float* dstPtr = (__ubuf__ float*)dstLocal.GetPhyAddr();
__ubuf__ float* srcPtr = (__ubuf__ float*)srcLocal.GetPhyAddr();
// 三种组合为可选的独立调用示例。
AscendC::Copy(dstPtr, srcLocal, uint32_t(64));
AscendC::PipeBarrier<PIPE_V>();
AscendC::Copy(dstLocal, srcPtr, uint32_t(64));
AscendC::PipeBarrier<PIPE_V>();
AscendC::Copy<float>(dstPtr, srcPtr, uint32_t(64));
```
<!-- end id18 -->

## 另见

| 接口 | 描述 |
| --- | --- |
| [DataCopy（UBToUB连续数据搬运）](DataCopy_UBToUB_continuous.md) | 连续搬运可按DataCopy支持的类型和对齐约束改用该重载。Copy的count按元素个数指定。 |
| [DataCopy（UBToUB高维切分数据搬运）](DataCopy_UBToUB_highdim_split.md) | 需要按块搬运并分别指定源和目的块间隔时，使用此DataCopy重载。 |
