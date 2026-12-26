---
okftype: reference.concept
description: "说明系统初始化的目的与使用时机：在算子开始执行时把可能跨任务保留的控制状态初始化为C API约定默认值。"
---
# 系统初始化

系统初始化用于在算子开始执行时，将NPU中可能跨任务保留的控制状态初始化为C API约定的默认值，避免前序任务遗留的原子操作、掩码或搬运循环配置影响当前任务。

CANN 9.3.0之前版本建议在核函数（Kernel）入口、数据搬运和计算之前调用`asc_init`完成初始化；CANN 9.3.0及以后版本由编译器在核函数入口托管初始化，用户无需手动调用`asc_init`。`asc_init`仅应在核函数入口调用，不应在核函数代码中间调用；代码中间需要恢复控制状态时，应使用对应的关闭或配置接口，例如原子操作使用[asc_disable_dma_atomic](../../atomic/datamove_atomic/asc_disable_dma_atomic.md)。

`asc_init`初始化的是硬件控制状态，不会清零GM、L1、L0、UB或Reg中的用户数据。

<!-- npu="950" id1 -->
对于Ascend 950PR&950DT系列产品，接口会初始化原子操作、矢量掩码、CTRL状态，以及GM与UB之间搬运的循环配置等状态；具体行为以接口文档为准。
<!-- end id1 -->

<!-- npu="960" id2 -->
对于Ascend 960DT系列产品，接口会初始化原子操作、矢量掩码、CTRL状态，以及GM与UB之间搬运的循环配置等状态；具体行为以接口文档为准。
<!-- end id2 -->

## 接口列表

- **[asc_init](asc_init.md)**
