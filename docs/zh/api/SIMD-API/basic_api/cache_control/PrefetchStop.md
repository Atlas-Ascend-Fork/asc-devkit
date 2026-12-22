# PrefetchStop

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/cache_control/PrefetchStop_res.md#id1 -->

## 功能说明

头文件路径为：`#include "basic_api/kernel_operator_cache_intf.h"`。

停止未完成的L2 Cache预取操作，用于在不需要[Prefetch](Prefetch.md)预取数据时主动取消尚未生效的预取操作。该接口对已完成预取并驻留在L2 Cache Line的数据无影响。

## 函数原型

```cpp
__aicore__ inline void PrefetchStop()
```

## 参数说明

无参数。

## 返回值说明

无

## 数据类型

无

## 约束说明

- PrefetchStop为PIPE_MTE2流水，频繁调用会影响数据搬运性能。

## 调用示例

```cpp
AscendC::PrefetchStop();
```
