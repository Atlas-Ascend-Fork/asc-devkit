# Init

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

将一块物理内存按BMU段划分为多个内存池（MemPool），配置硬件段寄存器，并返回对应的MemPool对象元组。

Init接口是LocalMemPool的入口接口，必须在[Alloc](Alloc.md)/[AllocBulk](AllocBulk.md)/[Free](Free.md)之前调用。每个入参对应一个内存池，调用时按传入顺序为各段分配编号（offset默认从0开始递增），并配置对应硬件的BMU段寄存器。返回的MemPool对象可通过`AscendC::Std::get<N>(pools)`按索引访问。

## 函数原型

```cpp
template <MemoryType hardType, class Arg0, class... Args>
__aicore__ inline static auto Init(Arg0 memPool0, Args... memPools)
```

## 参数说明

**表1**  模板参数说明

| 参数名 | 描述 |
| --- | --- |
| hardType | 数据的物理位置，类型为`MemoryType`。`MemoryType`是`Hardware`的别名。本接口支持UB、L1、L0A、L0B、L0C、BIAS、FIXBUF。 |

**表2**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| memPool0 | 输入 | 第一个内存池的大小，单位是字节。支持的参数形式见[表3](#table_pool_config)。 |
| memPools... | 输入 | 其余内存池的大小，单位为字节。可传入0至3个参数，支持的参数形式见[表3](#table_pool_config)。每次调用最多配置4个内存池（含`memPool0`），超过4个会触发编译期静态断言。 |

**表3**  内存池配置支持的参数形式<a name="table_pool_config"></a>

| 参数形式 | 含义 | 说明 |
| --- | --- | --- |
| `int32_t` | 内存池的字节大小（运行时） | 使用默认流水线（PIPE_ALL），运行时传入字节数。 |
| `Int<v>` | 内存池的字节大小（编译时常量） | 即`Std::integral_constant<size_t, v>`，使用默认流水线（PIPE_ALL），字节大小在编译期确定。 |
| `Std::tuple<S, D, U>` | 自定义流水线 + 字节大小（运行时） | 第三个元素的类型为`U`，其值为运行时传入的字节数。 |
| `Std::tuple<S, D, Int<v>>` | 自定义流水线 + 字节大小（编译时常量） | 第三个元素的类型为`Int<v>`，`v`为编译期确定的字节数。 |

自定义流水线时，`S`和`D`均为提供静态常量`value`的类型。接口将`S::value`和`D::value`转换为`pipe_t`，分别作为源流水线`srcPipe`和目的流水线`dstPipe`。

## 返回值说明

返回`Std::tuple`，元素个数为传入参数（memPool0 + memPools...）的个数，每个元素为对应段的MemPool对象。通过`AscendC::Std::get<N>(pools)`按索引访问，N从0开始，对应入参的传入顺序。

## 约束说明

- 必须在使用[Alloc](Alloc.md)/[AllocBulk](AllocBulk.md)/[Free](Free.md)接口之前调用。
- 各段大小以字节为单位，会按BMU段粒度向下对齐，单个BMU段大小与物理位置相关，具体见[BMU段粒度说明](AllocBulk.md#section_bmu_segment)。

## 调用示例

```cpp
// 在UB上初始化两个内存池，分别为16KB和8KB
auto pools = AscendC::LocalMemPool::Init<AscendC::MemoryType::UB>(2 * 8192, 1 * 8192);
auto pool1 = AscendC::Std::get<0>(pools);
auto pool2 = AscendC::Std::get<1>(pools);

// 从pool1分配Tensor
AscendC::LocalTensor<uint8_t> tensor1 = pool1.Alloc<uint8_t, PIPE_S>(8192);
AscendC::LocalTensor<int> tensor2;
pool1.Alloc<int,PIPE_S>(tensor2, 8192);

// ... 参与计算 ...

// 释放pool1分配的Tensor
pool1.Free<PIPE_S>(tensor1);
pool1.Free<PIPE_S>(tensor2);

// 从pool2分配Tensor
AscendC::LocalTensor<int> tensor3;
pool2.Alloc<int,PIPE_S>(tensor3, 8192);
// ... 参与计算 ...
pool2.Free<PIPE_S>(tensor3);
```
