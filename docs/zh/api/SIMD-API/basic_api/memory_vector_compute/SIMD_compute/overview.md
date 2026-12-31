---
type: API
title: SIMD计算概述
description: 矢量计算通过Vector计算单元完成，矢量计算的源操作数和目的操作数均通过Unified Buffer（UB）来进行存储。
tags:
- task.lookup
- topic.programming_model.execution_unit.vector
status: draft
sources:
- resource: cann-docs-raw/asc-devkit/docs/zh/api/SIMD-API/basic_api/memory_vector_compute/SIMD_compute/overview.md
  role: primary
created_at: '2026-08-18T14:51:00Z'
updated_at: '2026-09-12T03:09:26Z'
platforms: []
---

# 概述

矢量计算通过Vector计算单元完成，矢量计算的源操作数和目的操作数均通过Unified Buffer（UB）来进行存储。

Memory矢量计算提供[连续计算](continuous_compute.md#连续计算)和[高维切分](high_dim_split.md#高维切分)两种计算模式，并可通过[掩码](mask.md#掩码)实现数据选择性参与计算。

以Add接口为例，两种计算模式的调用方式示意图如下。其中，连续计算简单直观，适合一维Tensor连续数据处理；高维切分计算灵活可控，支持迭代执行和地址间隔配置。开发者可根据实际业务需求选择合适的计算方式。

![](../../../../figures/multi_level_vector_api.png)

## 指针与LocalTensor操作数

<!-- npu="950,960" id1 -->
本节内容仅适用于以下产品：
<!-- npu="960" id2 -->
- Ascend 960DT系列产品
<!-- end id2 -->

<!-- npu="950" id3 -->
- Ascend 950PR&950DT系列产品
<!-- end id3 -->

Memory矢量计算接口支持直接使用指向Unified Buffer（UB）的硬件指针（`__ubuf__ T*`），或与[LocalTensor](../../data_structures/LocalTensor/LocalTensor_intro.md)混合传参。

各数据操作数可独立传入`__ubuf__ T*`或`LocalTensor`：当至少一个数据操作数为指针时，自动匹配指针重载；全部传入`LocalTensor`时沿用原`LocalTensor`接口。数值计算、掩码、步长、舍入模式和工作空间等行为与原接口保持一致。使用指针操作数时，头文件包含方式与原接口完全一致（按需包含对应接口头文件或`"kernel_operator.h"`），无需额外包含其他头文件。各接口具体支持的数据类型、计算模式、参数取值及硬件约束请参见对应API参考页面。

支持指针与`LocalTensor`混合调用的Memory矢量计算接口分类如下：

| 分类 | 接口名称 |
| --- | --- |
| 数据搬运 | Copy |
| 基础算术 | Abs、AbsSub、Add、AddDeqRelu、AddRelu、Adds、Axpy、Div、Divs、Exp、ExpSub、FusedAbsSub、FusedExpSub、FusedMulAdd、FusedMulAddRelu、LeakyRelu、Ln、Max、Maxs、Min、Mins、Mul、MulAddDst、MulAddRelu、Mull、Muls、Neg、Prelu、Reciprocal、Relu、Rsqrt、Sqrt、Sub、SubRelu、Subs |
| 逻辑计算 | And、Ands、Not、Or、Ors、ShiftLeft、ShiftRight |
| 比较与选择 | Compare、Compares、CompareScalar、GetCmpMask、Select、SetCmpMask |
| 归约计算 | ReduceDataBlock、ReduceMax、ReduceMin、ReducePairElem、ReduceRepeat、ReduceSum |
| 数据转换 | AddReluCast、Cast、CastDeq、CastDequant、MulCast、MulsCast、SetDeqScale、SubReluCast、Truncate |
| 索引、广播与重排 | Brcb、CreateVecIndex、DeInterleave、Duplicate、Gather、GatherMask、Gatherb、Interleave、Scatter |
| 转置与格式转换 | TransDataTo5HD、Transpose |
| 排序与合并排序 | MrgSort、Sort |
| 数值边界 | DeNormMin、Infinity、Lowest、NegativeInfinity、QuietNaN、SignalingNaN |

以下以`Add`的连续计算模式为例说明指针与`LocalTensor`混合调用的通用函数原型与参数规则（掩码数组、掩码连续模式及其他矢量计算接口遵循相同规则，具体掩码、步长、工作空间及配置参数请参见对应API参考页面）：

```cpp
template <
    typename T = Detail::VecDefault, typename Operand0, typename Operand1, typename Operand2,
    Detail::EnableVecSame<T, Operand0, Operand1, Operand2> = 0>
__aicore__ inline void Add(Operand0 dst, Operand1 src0, Operand2 src1, const int32_t& count)
```

调用时可省略数据类型模板参数直接写作`Add(dstPtr, src0, src1, count)`，也可显式指定元素类型`Add<float>(dstPtr, src0, src1, count)`。通用模板参数与函数参数含义见表1和表2：

**表1** 模板参数说明

| 参数名 | 描述 |
| --- | --- |
| T | 操作数元素类型。默认从目的操作数`Operand0`推导；显式指定时须与各操作数的元素类型一致。支持的数据类型请参见对应API页面（如[Add](../basic_arithmetic/Add.md)）。 |
| Operand0 | 目的操作数类型，由`dst`自动推导。可为可写的UB指针（`__ubuf__ T*`）或`LocalTensor`。 |
| Operand1、Operand2 | 源操作数类型，分别由`src0`、`src1`自动推导。可独立使用UB指针或`LocalTensor`；所有数据操作数中至少一个须为指针。<br>最后一个未命名模板参数仅用于指针与类型合法性检查，用户无需指定。 |

**表2** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| dst | 输出 | 目的操作数，存储位置为UB。支持传入可写的`__ubuf__ T*`或`LocalTensor`，须满足对应接口的对齐、容量及地址重叠约束。 |
| src0、src1 | 输入 | 源操作数，存储位置为UB。各源操作数可独立传入`__ubuf__ T*`（含`const __ubuf__ T*`）或`LocalTensor`，元素类型须与`dst`一致。 |
| count | 输入 | 参与计算的元素个数，类型为`int32_t`。取值要求请参见[连续计算](continuous_compute.md)。指针本身不携带容量信息，调用者须保证`count`个元素均在有效缓冲区内。 |

使用指针操作数调用Memory矢量计算接口时，需重点关注以下使用约束：

- **地址空间限制**：普通矢量操作数须为指向UB的`__ubuf__ T*`（不支持`__gm__`、`__cbuf__`或L0地址，切勿通过强制类型转换传入其他地址空间的指针）。指针应来自通过[TPipe](../../resource_management/TPipe/TPipe.md)初始化的UB缓冲区或UB栈数组（如`__ubuf__ float arr[32]`）。
- **目的操作数可写性**：输出目的操作数必须可写，不可传入`const __ubuf__ T*`。
- **缓冲区容量与越界责任**：原始指针不携带缓冲区分配长度信息，即使开启CPU调试也无法检测单次分配的缓冲区边界；调用者须自行保证所有读写地址、元素个数及临时工作空间均在有效UB缓冲区内。
- **地址对齐与指针偏移单位**：UB起始地址及偏移后的地址均须满足对应API的对齐（如32字节对齐）与地址重叠要求；对指针做`ptr + n`偏移时，`n`的单位为**元素个数**（而非字节数）。
- **模板类型推导**：模板参数`T`默认从目的操作数推导，显式指定时须与操作数实际元素类型一致。

部分接口在使用指针入参时应注意：

- `TransDataTo5HD`：使用`uint64_t`地址表作为操作数时，由于地址表本身不含元素类型信息，必须显式指定实际数据类型（例如`TransDataTo5HD<half>(dstAddrList, srcAddrList, params)`）。
- `MrgSort`（`MrgSortSrcList`）：`MrgSortSrcList`允许四个输入源各自独立传入`__ubuf__ T*`或`LocalTensor<T>`，C++17下可由构造实参自动推导各源类型；仅指定`MrgSortSrcList<T>`时，各源默认类型仍为`LocalTensor<T>`。

以下两个核函数示例分别演示使用指针与`LocalTensor`混合调用基础矢量计算接口和归并排序接口。完整Host侧启动、构建和结果校验请参见[可运行样例](../../../../../../../examples/01_simd_cpp_api/03_basic_api/01_memory_vector_compute/element_wise_arithmetic/README.md)。

示例一：分配三个UB缓冲区，初始化输入数据后，获取物理地址并转换为`__ubuf__ float*`，使用指针与`LocalTensor`混合调用`Add`和`Copy`。

```cpp
#include "kernel_operator.h"

extern "C" __global__ __vector__ void VectorPointerExample()
{
    AscendC::InitSocState();
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> aBuf, bBuf, outBuf;
    constexpr uint32_t count = 64;
    pipe.InitBuffer(aBuf, count * sizeof(float));
    pipe.InitBuffer(bBuf, count * sizeof(float));
    pipe.InitBuffer(outBuf, count * sizeof(float));
    auto a = aBuf.Get<float>();
    auto b = bBuf.Get<float>();
    auto out = outBuf.Get<float>();
    __ubuf__ float* aPtr = (__ubuf__ float*)a.GetPhyAddr();
    __ubuf__ float* outPtr = (__ubuf__ float*)out.GetPhyAddr();
    AscendC::Duplicate(a, 1.0f, count);
    AscendC::Duplicate(b, 2.0f, count);
    AscendC::PipeBarrier<PIPE_V>();
    AscendC::Add(outPtr, aPtr, b, count);
    AscendC::PipeBarrier<PIPE_V>();
    AscendC::Copy(a, outPtr, count);
    AscendC::PipeBarrier<PIPE_V>();
}
```

示例二：为四路待归并的有序队列及输出队列分配UB缓冲区，将目的操作数与第1路源队列转换为`__ubuf__ float*`，与其余三路`LocalTensor<float>`共同构造`MrgSortSrcList`混合源列表，并调用`MrgSort`完成四路归并排序（元素类型由源列表自动推导）。

```cpp
#include "kernel_operator.h"

extern "C" __global__ __vector__ void VectorPointerMrgSortExample()
{
    AscendC::InitSocState();
    AscendC::TPipe pipe;
    AscendC::TBuf<AscendC::TPosition::VECCALC> src0Buf, src1Buf, src2Buf, src3Buf, dstBuf;
    constexpr uint16_t proposalCount = 32;
    constexpr uint32_t srcElemCount = proposalCount * 2; // 每个float排序元素包含分值与索引，占2个float
    pipe.InitBuffer(src0Buf, srcElemCount * sizeof(float));
    pipe.InitBuffer(src1Buf, srcElemCount * sizeof(float));
    pipe.InitBuffer(src2Buf, srcElemCount * sizeof(float));
    pipe.InitBuffer(src3Buf, srcElemCount * sizeof(float));
    pipe.InitBuffer(dstBuf, 4 * srcElemCount * sizeof(float));
    auto src0 = src0Buf.Get<float>();
    auto src1 = src1Buf.Get<float>();
    auto src2 = src2Buf.Get<float>();
    auto src3 = src3Buf.Get<float>();
    auto dst = dstBuf.Get<float>();
    // 此处省略向src0~src3搬入已按Sort32/Sort排好序的proposal数据的步骤
    __ubuf__ float* src0Ptr = (__ubuf__ float*)src0.GetPhyAddr();
    __ubuf__ float* dstPtr = (__ubuf__ float*)dst.GetPhyAddr();
    uint16_t elementLengths[4] = {proposalCount, proposalCount, proposalCount, proposalCount};
    AscendC::MrgSort4Info params(elementLengths, false, 15, 1);
    AscendC::MrgSortSrcList sources(src0Ptr, src1, src2, src3);
    AscendC::MrgSort(dstPtr, sources, params);
    AscendC::PipeBarrier<PIPE_V>();
}
```
<!-- end id1 -->
