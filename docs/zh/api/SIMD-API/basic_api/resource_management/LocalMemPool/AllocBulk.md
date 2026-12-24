# AllocBulk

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

从MemPool内存池中以BMU段为粒度分配物理内存，并将地址写入用户传入的LocalTensor中。

与[Alloc](Alloc.md)以字节为单位分配不同，AllocBulk直接以BMU段个数为单位进行分配，分配到的实际字节长度为`bulkNumber * 单个BMU段大小`。该接口适用于已知BMU段数量、需要按段精确分配的场景。

## BMU段粒度说明<a name="section_bmu_segment"></a>

AllocBulk接口以BMU段为粒度进行分配，单个BMU段的大小与物理位置相关，具体对应关系如下：

**表1**  各物理位置BMU段大小

| 物理位置（Hardware） | 单个BMU段大小 |
| --- | --- |
| UB | 8KB |
| L1 | 8KB |
| L0A | 4KB |
| L0B | 4KB |
| L0C | 16KB |
| BIAS | 256B |
| FIXBUF | 32B |

## 函数原型

```cpp
template <class T, pipe_t pipe = srcPipe>
__aicore__ inline void AllocBulk(LocalTensor<T>& tensor, int32_t bulkNumber)
```

## 参数说明

**表2**  模板参数说明

| 参数名 | 描述 |
| --- | --- |
| T | LocalTensor的数据类型，支持的类型请见[LocalTensor](../../data_structures/LocalTensor/LocalTensor.md)相关描述。 |
| pipe | 分配内存时使用的流水线。调用时必须显式指定流水类型。 |

**表3**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| tensor | 输出 | 需要传入[LocalTensor](../../data_structures/LocalTensor/LocalTensor.md)作为内存管理的对象，接口会将分配到的内存地址写入该Tensor。 |
| bulkNumber | 输入 | 需要分配的BMU段个数，实际分配的字节长度为`bulkNumber * 单个BMU段大小`。单个BMU段大小与物理位置相关，具体见[BMU段粒度说明](#section_bmu_segment)。其对应的总字节数不应超过当前内存池剩余的内存空间。 |

## 返回值说明

无返回值。

## 约束说明

- 分配的BMU段总个数对应的字节数不应超过MemPool初始化时划分的内存池大小。
- AllocBulk与[Free](Free.md)需要成对使用，释放的Tensor必须是由同一MemPool的AllocBulk接口分配的。
- AllocBulk的物理内存和流水类型有效组合如下：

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

// 以BMU段为单位分配2个段（即2 * 8KB = 16KB）
AscendC::LocalTensor<int> tensor;
pool1.AllocBulk<int,PIPE_S>(tensor, 2);

// ... 参与计算 ...

// 释放Tensor
pool1.Free<PIPE_S>(tensor);
```
