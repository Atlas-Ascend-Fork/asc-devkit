# Alloc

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

## 功能说明

头文件路径为：`"basic_api/kernel_operator_mem_intf.h"`。

从MemPool内存池中分配指定字节长度的物理内存，并返回或填充对应的LocalTensor对象。

- 原型1（non-inplace）：分配内存并构造新的LocalTensor返回。
- 原型2（inplace）：分配内存并将地址写入用户传入的LocalTensor中，可以减少Tensor反复创建的开销。

原型1返回的LocalTensor的逻辑位置（TPosition）由MemPool的hardType与分配时使用的pipe共同决定。

## 函数原型

```cpp
// 原型1：non-inplace接口，构造新的Tensor作为内存管理的对象
template <class T, pipe_t pipe = srcPipe>
__aicore__ inline LocalTensor<T> Alloc(int32_t bufLen)

// 原型2：inplace接口，将分配地址写入用户传入的Tensor
template <class T, pipe_t pipe = srcPipe>
__aicore__ inline void Alloc(LocalTensor<T>& tensor, int32_t bufLen)
```

## 参数说明

**表1**  模板参数说明

| 参数名 | 描述 |
| --- | --- |
| T | LocalTensor的数据类型，支持的类型请见[LocalTensor](../../data_structures/LocalTensor/LocalTensor.md)相关描述。 |
| pipe | 分配内存时使用的流水线，默认值为MemPool模板参数中的srcPipe。调用时必须显式指定流水类型。|

**表2**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| tensor | 输出 | 原型2（inplace）接口的参数，需要传入[LocalTensor](../../data_structures/LocalTensor/LocalTensor.md)作为内存管理的对象，接口会将分配到的内存地址写入该Tensor。 |
| bufLen | 输入 | 需要分配的内存长度，单位为字节。实际分配时会按[BMU段粒度](AllocBulk.md#section_bmu_segment)向下对齐。申请的字节数不应超过当前内存池剩余的内存空间。 |

## 返回值说明

- 原型1：返回分配到的LocalTensor对象。
- 原型2：无返回值。

## 约束说明

- 建议将`bufLen`设为对应物理位置BMU段大小的正整数倍。例如，UB的单段大小为8KB，申请12KB时实际只分配8KB，访问范围不得超过实际分配的大小。
- 分配的内存总长度不应超过MemPool初始化时划分的内存池大小。
- Alloc与[Free](Free.md)需要成对使用，释放的Tensor必须是由同一MemPool的Alloc接口分配的。
- Alloc的物理内存和流水类型有效组合如下：

  | 流水类型 | UB | L1 | L0A | L0B | L0C | FIXBUF | BIAS |
  |---|---|---|---|---|---|---|---|
  | PIPE_S | 支持 | 支持 | 支持 | 支持 | 支持 | 支持 | 支持 |
  | PIPE_V | 支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 |
  | PIPE_M | 不支持 | 不支持 | 不支持 | 不支持 | 支持 | 不支持 | 不支持 |
  | PIPE_MTE1 | 不支持 | 不支持 | 支持 | 支持 | 不支持 | 不支持 | 支持 |
  | PIPE_MTE2 | 支持 | 支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 |
  | PIPE_MTE3 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 |
  | PIPE_FIX | 不支持 | 支持 | 不支持 | 不支持 | 不支持 | 支持 | 不支持 |
  | PIPE_ALL | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 |

## 调用示例

```cpp
// 在UB上初始化两个内存池段，分别为16KB和8KB
auto pools = AscendC::LocalMemPool::Init<AscendC::Hardware::UB>(2 * 8192, 1 * 8192);
auto pool1 = AscendC::Std::get<0>(pools);

// 原型1（non-inplace）：分配8192字节的uint8_t类型Tensor
AscendC::LocalTensor<uint8_t> tensor1 = pool1.Alloc<uint8_t, PIPE_S>(8192);

// 原型2（inplace）：将分配的地址写入已有的Tensor
AscendC::LocalTensor<int> tensor2;
pool1.Alloc<int,PIPE_S>(tensor2, 8192);

// ... 参与计算 ...

// 释放Tensor
pool1.Free<PIPE_S>(tensor1);
pool1.Free<PIPE_S>(tensor2);
```
