# Init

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
<!-- npu="x90" id9 -->
- KirinX90处理器系列产品：不支持
<!-- end id9 -->
<!-- npu="9030" id10 -->
- Kirin9030处理器系列产品：不支持
<!-- end id10 -->
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/sync_control/group_sync/Init_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/kernel_operator_group_sync_intf.h"`。

初始化组同步功能依赖的硬件资源。

## 函数原型

```cpp
template <pipe_t pipe = PIPE_S>
__aicore__ inline void Init()
```

## 参数说明

**表1** 模板参数说明

| 参数名 | 描述 |
| --- | --- |
| pipe | 发送初始化请求使用的流水，默认值为`PIPE_S`。 |

## 返回值说明

无。

## 约束说明

- 调用本接口前，必须先通过[GroupSync构造函数](GroupSync_conductor.md)完成同步组配置。

## 调用示例

以下示例使用默认寄存器13进行分组同步，由第一个核进行硬件资源初始化。

```cpp
constexpr uint32_t groupID = 0;
constexpr uint32_t memberNum = 4;
AscendC::GroupSync<> groupSync(groupID, memberNum);
const auto blockId = AscendC::GetBlockIdx();
if (blockId == 0) {
    groupSync.Init();
}
AscendC::SyncAll();
groupSync.WaitAndClear<PIPE_MTE2>();
groupSync.Arrive<PIPE_MTE2>();
AscendC::WaitSpr<PIPE_MTE2>(13, 1);
AscendC::SetFlag<AscendC::HardEvent::MTE2_S>(EVENT_ID0);
AscendC::WaitFlag<AscendC::HardEvent::MTE2_S>(EVENT_ID0);
AscendC::SetIpcShortReg<13>(0);
```
