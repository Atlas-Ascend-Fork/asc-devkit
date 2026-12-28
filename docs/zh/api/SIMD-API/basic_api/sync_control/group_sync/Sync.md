# Sync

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/sync_control/group_sync/Sync_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/kernel_operator_group_sync_intf.h"`。

对GroupSync构造函数配置的同步组执行一次组同步。接口记录当前核已到达同步点，并等待组内其他成员；等待期间，模板参数`pipe`指定流水上的后续指令被阻塞。当到达同步点的成员数量达到构造函数配置的`memNum`时，清除本轮同步状态并解除该流水的阻塞。

## 函数原型

```cpp
template <pipe_t pipe = PIPE_S, uint8_t short_reg_id = scb_id>
__aicore__ inline void Sync()
```

## 参数说明

**表1** 模板参数说明

| 参数名 | 描述 |
| --- | --- |
| pipe | 等待组同步结果期间需要阻塞的流水，默认值为`PIPE_S`。 |
| short_reg_id | 等待同步结果使用的IPC短寄存器编号，取值范围为[0, 15]，默认值为构造对象时指定的`scb_id`。 |

## 返回值说明

无。

## 约束说明

- 调用本接口前，必须先通过[GroupSync构造函数](GroupSync_conductor.md)完成同步组配置。
- 调用本接口前，每个同步组必须由一个核先通过[Init](Init.md)完成硬件资源的初始化。
- 同一轮同步中，组内各参与核必须调用本接口，且实际参与同步的核数必须与`memNum`一致，否则已到达同步点的核将持续等待。
- 同一任务中的不同同步组应使用不同的`groupID`。同一组连续执行多轮同步时，可以复用原有`groupID`和GroupSync对象，但是需要保证所有核之间的多轮同步间顺序一致。
- 构造函数只将`scb_id`指定的IPC短寄存器初始化为0。如果`short_reg_id`与`scb_id`不同，调用本接口前必须将`short_reg_id`指定的寄存器初始化为0。
- 在规划IPC短寄存器使用时，应该避免使用框架预留寄存器，防止出现寄存器冲突导致未定义问题：14为AICPU预留占用、15为CCU预留。
- 同步完成前，不能将`short_reg_id`指定的IPC短寄存器用于其他功能。

## 调用示例

以下示例由4个参与核分别执行。每个核调用接口后，在所有成员均到达同步点前，PIPE_MTE2流水上的后续指令被阻塞；所有成员均到达后解除阻塞。

```cpp
constexpr uint32_t groupID = 0;
constexpr uint32_t memberNum = 4;
AscendC::GroupSync<> groupSync(groupID, memberNum);
if (AscendC::GetBlockIdx() == 0) {
    groupSync.Init();
}
AscendC::SyncAll();
groupSync.Sync<PIPE_MTE2>();
```

多组同步的示例请参见[GroupSync简介](GroupSync_intro.md)。
