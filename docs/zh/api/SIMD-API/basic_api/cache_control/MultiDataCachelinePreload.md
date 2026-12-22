# MultiDataCachelinePreload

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/cache_control/MultiDataCachelinePreload_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/kernel_operator_cache_intf.h"`。

从源地址所在的特定GM地址预加载数据到DCache中，每次调用可以预加载多个Cache Line大小的数据。

## 函数原型

```cpp
template <typename T>
__aicore__ inline void MultiDataCachelinePreload(const GlobalTensor<T>& src, const uint32_t cachelineNum);
```

## 参数说明

**表1**  参数说明

| 参数名 | 输入/输出 | 描述 |
|--------|-----------|------|
| src | 输入 | 源操作数，类型为GlobalTensor。支持的数据类型为：uint64_t。 |
| cachelineNum | 输入 | 需要预加载的Cache Line个数。取值范围为[1, 64]。 |

## 返回值说明

无

## 约束说明

- 频繁调用此接口可能导致保留站（Reservation Station，用于暂存待执行指令的硬件队列）发生拥塞。在此情况下，该指令将被视为NOP指令，进而阻塞Scalar流水线。因此，建议连续调用此接口的次数不要超过4次。

- 需要确保待搬运GM数据块地址在GM地址范围内，否则会出现未定义行为。

## 调用示例

```cpp
AscendC::GlobalTensor<uint64_t> srcGlobal;
uint32_t cachelineNum = 4;
AscendC::MultiDataCachelinePreload(srcGlobal, cachelineNum);
```
