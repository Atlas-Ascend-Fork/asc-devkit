# WaitAndClear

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/sync_control/group_sync/WaitAndClear_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/kernel_operator_group_sync_intf.h"`。

向构造函数配置的同步组提交等待及清除本轮同步状态的请求，并指定接收同步结果的IPC短寄存器。此接口本身不调用[WaitSpr](../../special_register_access/WaitSpr.md)等待寄存器，也不清零寄存器。需要等待结果时，可使用[Sync](Sync.md)，或结合[Arrive](Arrive.md)、[WaitSpr](../../special_register_access/WaitSpr.md)和[SetIpcShortReg](../../special_register_access/SetIpcShortReg.md)完成同步流程。

如果只需提交等待请求而不清除同步组状态，可使用[Wait](Wait.md)。清除同步组状态与清零本核IPC短寄存器是不同操作。

## 函数原型

```cpp
template <pipe_t pipe = PIPE_S, uint8_t short_reg_id = scb_id>
__aicore__ inline void WaitAndClear()
```

## 参数说明

**表1** 模板参数说明

| 参数名 | 描述 |
| --- | --- |
| pipe | 提交等待请求所使用的流水，默认值为`PIPE_S`。 |
| short_reg_id | 接收同步结果的IPC短寄存器编号，取值范围为[0, 15]，默认值为构造对象时指定的`scb_id`。 |

## 返回值说明

无。

## 约束说明

- 调用本接口前，必须先通过[GroupSync构造函数](GroupSync_conductor.md)完成同步组配置。
- 调用本接口前，每个同步组必须由一个核先通过[Init](Init.md)完成硬件资源的初始化。
- 同一轮同步中，组内各参与核必须调用本接口，且实际参与同步的核数必须与`memNum`一致，否则已到达同步点的核将持续等待。
- 同一任务中的不同同步组应使用不同的`groupID`。同一组连续执行多轮同步时，可以复用原有`groupID`和GroupSync对象，但是需要保证所有核之间的多轮同步间顺序一致。
- 构造函数只将`scb_id`指定的IPC短寄存器初始化为0。如果`short_reg_id`与`scb_id`不同，调用本接口前必须将`short_reg_id`指定的寄存器初始化为0。
- 在规划IPC短寄存器使用时，应该避免使用框架预留寄存器，防止出现寄存器冲突导致未定义问题：14为AICPU预留占用、15为CCU预留。
- 等待完成前，不能将`short_reg_id`指定的IPC短寄存器用于其他功能。等待完成后，须在复用前将寄存器清零。

## 调用示例

以下示例使用默认寄存器13进行分组同步。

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
