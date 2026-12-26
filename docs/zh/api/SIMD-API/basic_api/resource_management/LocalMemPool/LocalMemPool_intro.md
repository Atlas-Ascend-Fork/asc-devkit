# LocalMemPool简介

LocalMemPool提供基于BMU（Buffer Management Unit）段的物理内存池管理能力，支持对UB、L1、L0A、L0B、L0C、BIAS、FIXBUF等物理内存进行按段划分和动态分配/释放。用户通过相应接口将一块物理内存划分成多个内存池（MemPool），再通过MemPool的[Alloc](Alloc.md)/[AllocBulk](AllocBulk.md)接口从池中分配LocalTensor，使用完成后通过[Free](Free.md)接口释放。

与[LocalMemAllocator](../LocalMemAllocator/LocalMemAllocator_intro.md)类似，LocalMemPool适用于[静态Tensor编程](../../../../../guide/programming_guide/programming_model/ai_core_simd_programming/cpp_basic_api_programming/static_tensor_programming.md)场景，但LocalMemPool更偏底层，提供按BMU段为粒度的内存管理，适合需要对物理内存进行精细划分与复用的场景。

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR/Ascend 950DT：不支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3 训练系列产品/Atlas A3 推理系列产品：不支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2 训练系列产品/Atlas A2 推理系列产品：不支持
<!-- end id4 -->
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2 推理产品：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas 推理系列产品AI Core：不支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas 推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas 训练系列产品：不支持
<!-- end id8 -->

## 需要包含的头文件

```cpp
#include "basic_api/kernel_operator_mem_intf.h"
```

## 主要接口

LocalMemPool提供以下接口完成内存池的初始化与内存的分配/释放：

- [Init](Init.md)：将一块物理内存按BMU段划分为多个内存池（MemPool），并返回对应的MemPool对象元组。是LocalMemPool的入口接口，必须在Alloc/AllocBulk/Free之前调用。每个入参对应一个内存池，调用时按传入顺序为各段分配编号（offset默认从0开始递增），返回的MemPool对象可通过`AscendC::Std::get<N>(pools)`按索引访问。
- [Alloc](Alloc.md)：从MemPool内存池中分配指定字节长度的物理内存，并返回或填充对应的LocalTensor对象。提供non-inplace（构造新的Tensor返回）和inplace（将分配地址写入用户传入的Tensor）两种原型，分配时实际会按BMU段粒度向下对齐。
- [AllocBulk](AllocBulk.md)：从MemPool内存池中以BMU段为粒度分配物理内存，并将地址写入用户传入的LocalTensor中。与[Alloc](Alloc.md)以字节为单位分配不同，AllocBulk直接以BMU段个数为单位进行分配，实际分配到的字节长度为`bulkNumber * 单个BMU段大小`，适用于已知BMU段数量、需要按段精确分配的场景。
- [Free](Free.md)：释放由[Alloc](Alloc.md)或[AllocBulk](AllocBulk.md)接口分配的LocalTensor，将其占用的物理内存归还到MemPool内存池中。与Alloc/AllocBulk需要成对使用，释放的Tensor必须是由同一MemPool的Alloc/AllocBulk接口分配的。

## BMU独立使用

LocalMemPool（BMU）可以独立使用，由BMU单独管理一整块物理内存。该方式适用于仅需按BMU段粒度精细划分与复用物理内存、不需要上层内存管理接口的场景。

独立使用的典型流程如下：

1. 调用[Init](Init.md)接口将一块物理内存按BMU段划分为一个或多个内存池（MemPool）；
2. 通过`AscendC::Std::get<N>(pools)`获取对应段的MemPool对象；
3. 调用MemPool的[Alloc](Alloc.md)/[AllocBulk](AllocBulk.md)接口从池中分配LocalTensor；
4. 使用分配到的Tensor参与矢量计算；
5. 计算完成后调用[Free](Free.md)接口将Tensor占用的内存归还到对应的MemPool。

```cpp
__global__ __vector__ void add_custom(...)
{
    // 1. 在UB上初始化两个内存池，分别为16KB和8KB
    auto pools = AscendC::LocalMemPool::Init<AscendC::Hardware::UB>(2 * 8192, 1 * 8192);
    auto pool1 = AscendC::Std::get<0>(pools);
    auto pool2 = AscendC::Std::get<1>(pools);

    // 2. 从pool1分配Tensor（non-inplace与inplace两种方式）
    AscendC::LocalTensor<uint8_t> tensor1 = pool1.Alloc<uint8_t, PIPE_S>(8192);
    AscendC::LocalTensor<half> tensor2;
    pool1.Alloc<half,PIPE_S>(tensor2, 8192);

    // 3. ... 参与矢量计算 ...

    // 4. 释放pool1分配的Tensor，注意与Alloc成对使用
    pool1.Free<PIPE_S>(tensor1);
    pool1.Free<PIPE_S>(tensor2);

    // 5. 从pool2按BMU段个数分配并释放Tensor
    AscendC::LocalTensor<half> tensor3;
    pool2.AllocBulk<half,PIPE_S>(tensor3, 1);
    // ... 参与矢量计算 ...
    pool2.Free<PIPE_S>(tensor3);
}
```

## 与其他内存管理方式组合使用

LocalMemPool（BMU）除独立使用外，还支持与[LocalMemAllocator](../LocalMemAllocator/LocalMemAllocator_intro.md)或[TPipe](../TPipe/TPipe.md)组合使用，以兼顾精细化的BMU段内存管理与上层内存管理接口的便捷性。组合使用时，BMU必须先申请，后续由LocalMemAllocator或TPipe管理剩余空间。

### BMU与LocalMemAllocator组合使用

BMU与[LocalMemAllocator](../LocalMemAllocator/LocalMemAllocator_intro.md)组合使用时，BMU必须先申请内存，LocalMemAllocator后管理剩余空间。在地址布局上，BMU从0地址开始分配，LocalMemAllocator从BMU分配结束的地址之后继续分配，两者互不重叠，从而实现同一块物理内存的复用。

为兼容上述分配方式，编译时需要打开编译选项 `--cce-aicore-block-local-init`。

```cpp
__global__ __vector__ void add_custom(...)
{
    // 1. BMU先从0地址开始初始化内存池并分配Tensor
    auto pools = AscendC::LocalMemPool::Init<AscendC::Hardware::UB>(16 * 1024);
    auto pool = AscendC::Std::get<0>(pools);
    AscendC::LocalTensor<uint8_t> bmuTensor = pool.Alloc<uint8_t, PIPE_S>(8 * 1024);

    // 2. LocalMemAllocator从随后的地址分配剩余空间
    AscendC::LocalMemAllocator<AscendC::Hardware::UB> ubAllocator;
    AscendC::LocalTensor<half> allocTensor = ubAllocator.Alloc<half, 256>();

    // 3. ... 参与矢量计算 ...

    // 4. 释放BMU分配的Tensor
    pool.Free<PIPE_S>(bmuTensor);
}
```

### BMU与TPipe组合使用

BMU与[TPipe](../TPipe/TPipe.md)组合使用时，要求BMU必须在`TPipe::InitBuffer`之前使用。

```cpp
__global__ __vector__ void add_custom(...)
{
    // 1. 先用BMU初始化内存池空间并分配Tensor
    auto pools = AscendC::LocalMemPool::Init<AscendC::Hardware::UB>(16 * 1024);
    auto pool = AscendC::Std::get<0>(pools);
    AscendC::LocalTensor<uint8_t> bmuTensor = pool.Alloc<uint8_t, PIPE_S>(8 * 1024);

    // 2. 再用TQue进行初始化，由TPipe管理BMU之后的剩余空间
    AscendC::TPipe pipe;
    AscendC::TQue<AscendC::TPosition::VECIN, 1> inQueueX;
    pipe.InitBuffer(inQueueX, 1, 8 * 1024);

    // 3. ... 参与矢量计算 ...

    // 4. 释放BMU分配的Tensor
    pool.Free<PIPE_S>(bmuTensor);
}
```

## 约束说明

- Alloc/AllocBulk与Free需要成对使用，释放的Tensor必须是由同一MemPool的Alloc/AllocBulk接口分配的。
- Alloc/AllocBulk与Free调用时必须显式指定流水类型，物理内存和流水类型有效组合见接口约束说明。
- Alloc的`bufLen`以字节为单位，实际分配大小按BMU段粒度向下对齐。建议传入单段大小的正整数倍。AllocBulk直接以BMU段个数为单位进行分配。
- 组合使用时，BMU必须在LocalMemAllocator或TPipe::InitBuffer之前使用。
