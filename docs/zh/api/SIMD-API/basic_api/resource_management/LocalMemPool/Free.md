# Free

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

释放由[Alloc](Alloc.md)或[AllocBulk](AllocBulk.md)接口分配的LocalTensor，将其占用的物理内存归还到MemPool内存池中。

## 函数原型

```cpp
template <pipe_t pipe = dstPipe, class T>
__aicore__ inline void Free(LocalTensor<T>& tensor)
```

## 参数说明

**表1**  模板参数说明

| 参数名 | 描述 |
| --- | --- |
| pipe | 释放内存时使用的流水线。与Alloc/AllocBulk默认使用srcPipe相区分，以匹配搬出场景的流水线同步语义。调用时必须显式指定流水类型。 |
| T | LocalTensor的数据类型，支持的类型请见[LocalTensor](../../data_structures/LocalTensor/LocalTensor.md)相关描述。 |

**表2**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| tensor | 输入 | 待释放的[LocalTensor](../../data_structures/LocalTensor/LocalTensor.md)，必须是由同一MemPool的[Alloc](Alloc.md)或[AllocBulk](AllocBulk.md)接口分配的Tensor。 |

## 返回值说明

无返回值。

## 约束说明

- 释放的Tensor必须是由同一MemPool的[Alloc](Alloc.md)或[AllocBulk](AllocBulk.md)接口分配的，不可释放其他来源的Tensor。
- Alloc/AllocBulk与Free需要成对使用，避免重复释放或泄漏。
- 释放后不应再访问该Tensor，否则可能产生未定义行为。
- Free的物理内存和流水类型有效组合如下：

  | 流水类型 | UB | L1 | L0A | L0B | L0C | FIXBUF | BIAS |
  |---|---|---|---|---|---|---|---|
  | PIPE_S | 支持 | 支持 | 支持 | 支持 | 支持 | 支持 | 支持 |
  | PIPE_V | 支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 |
  | PIPE_M | 不支持 | 不支持 | 支持 | 支持 | 不支持 | 不支持 | 支持 |
  | PIPE_MTE1 | 不支持 | 支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 |
  | PIPE_MTE2 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 |
  | PIPE_MTE3 | 支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 |
  | PIPE_FIX | 不支持 | 不支持 | 不支持 | 不支持 | 支持 | 支持 | 不支持 |
  | PIPE_ALL | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 | 不支持 |

## 调用示例

```cpp
// 在UB上初始化两个内存池段，分别为16KB和8KB
auto pools = AscendC::LocalMemPool::Init<AscendC::Hardware::UB>(2 * 8192, 1 * 8192);
auto pool1 = AscendC::Std::get<0>(pools);
auto pool2 = AscendC::Std::get<1>(pools);

// 从pool1分配Tensor
AscendC::LocalTensor<uint8_t> tensor1 = pool1.Alloc<uint8_t, PIPE_S>(8192);
AscendC::LocalTensor<int> tensor2;
pool1.Alloc<int,PIPE_S>(tensor2, 8192);

// ... 参与计算 ...

// 释放pool1分配的Tensor，注意配对使用
pool1.Free<PIPE_S>(tensor1);
pool1.Free<PIPE_S>(tensor2);

// 从pool2分配并释放Tensor
AscendC::LocalTensor<int> tensor3;
pool2.Alloc<int,PIPE_S>(tensor3, 8192);
// ... 参与计算 ...
pool2.Free<PIPE_S>(tensor3);
```
