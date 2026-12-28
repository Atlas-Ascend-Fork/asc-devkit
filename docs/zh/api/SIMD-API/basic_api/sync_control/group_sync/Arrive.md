# Arrive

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/sync_control/group_sync/Arrive_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/kernel_operator_group_sync_intf.h"`。

向构造函数配置的同步组提交当前核已到达同步点的登记。此接口本身不等待组同步结果；需要等待同步完成时，可使用[Sync](Sync.md)，或结合[Wait](Wait.md)或[WaitAndClear](WaitAndClear.md)及[WaitSpr](../../special_register_access/WaitSpr.md)完成等待。

## 函数原型

```cpp
template <pipe_t pipe = PIPE_S>
__aicore__ inline void Arrive()
```

## 参数说明

**表1** 模板参数说明

| 参数名 | 描述 |
| --- | --- |
| pipe | 提交到达登记所使用的流水，默认值为`PIPE_S`。 |

## 返回值说明

无。

## 约束说明

- 调用本接口前，须通过[GroupSync构造函数](GroupSync_conductor.md)完成同步组配置。
- 调用本接口前，每个同步组必须由一个核先通过[Init](Init.md)完成硬件资源的初始化。
- 同一任务中的不同同步组应使用不同的`groupID`。同一组连续执行多轮同步时，可以复用原有`groupID`和GroupSync对象，但是需要保证所有核之间的多轮同步间顺序一致。
- 本接口不等待同步完成，也不清除IPC短寄存器；依赖组同步结果的操作须另行等待。

## 调用示例

以下示例使用默认寄存器13，提交等待和到达登记，并等待同步完成。

```cpp
constexpr uint32_t groupID = 0;
constexpr uint32_t memberNum = 4;
AscendC::GroupSync<> groupSync(groupID, memberNum);
if (AscendC::GetBlockIdx() == 0) {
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
