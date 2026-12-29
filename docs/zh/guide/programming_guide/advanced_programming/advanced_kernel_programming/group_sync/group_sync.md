# 分组同步

## 特性概述

在多核并行计算中，不同核之间可能存在阶段性的数据依赖。例如，部分核完成前序计算后，需要等待同一协作组内的其他核到达，再共同进入下一阶段。若每次都进行全核同步，与当前阶段无关的核也会被纳入等待，既扩大了同步范围，也限制了不同核组独立推进。

分组同步允许开发者按照业务依赖将参与核划分为多个同步组。每个同步组由组编号`groupID`标识，并通过成员数量`memNum`指定本轮需要到达的核数。调用[GroupSync构造函数](../../../../../api/SIMD-API/basic_api/sync_control/group_sync/GroupSync_conductor.md)完成组配置后，组内各参与核在同步点调用[Sync](../../../../../api/SIMD-API/basic_api/sync_control/group_sync/Sync.md)。只有同组的`memNum`个成员全部到达后，本组成员才会继续执行；不同组之间不互相等待。

## 工作机制

`GroupSync`使用硬件同步资源完成组内成员的到达登记和等待，不需要开发者额外申请Global Memory同步工作区。一次`Sync`调用包含以下过程：

1. 在模板参数`pipe`指定的流水上建立同步屏障。
2. 为当前核登记本轮等待，并记录当前核已经到达同步点。
3. 等待同步结果，等待期间阻塞`pipe`指定流水上的后续指令。
4. 当同一同步组的到达数量达到`memNum`时，完成本轮同步并清除本轮组同步状态。
5. 组内各成员解除等待，清除本核使用的IPC短寄存器状态，被阻塞流水上的后续指令可以继续执行。

同一个`GroupSync`对象可以用于连续多轮同步。每一轮中，组内每个成员都必须调用一次`Sync`。

需要分别控制到达登记和等待时，可使用[Arrive](../../../../../api/SIMD-API/basic_api/sync_control/group_sync/Arrive.md)与[Wait](../../../../../api/SIMD-API/basic_api/sync_control/group_sync/Wait.md)或[WaitAndClear](../../../../../api/SIMD-API/basic_api/sync_control/group_sync/WaitAndClear.md)。`Wait`不清除同步组状态，`WaitAndClear`提交等待和清除请求；两者都不直接等待或清零IPC短寄存器，具体使用约束请参见对应接口说明。

`GroupSync`只负责建立执行时序，不负责在核之间传输业务数据。组内核通过Global Memory等共享存储交换数据时，还需要根据数据所在的存储位置和访问方式满足[内存一致性](../../memory_model/memory_consistency.md)要求。

## 分组与资源规划

### 同步组规划

同步组成员不是由`GroupSync`自动选择的。开发者需要根据逻辑核索引、Tiling参数或业务角色控制各核的调用路径，使属于同一组的核使用相同的`groupID`和`memNum`。

以8个核每4个核组成一组为例，可以按照下表规划：

| 逻辑核索引 | `groupID` | `memNum` |
| --- | --- | --- |
| 0～3 | 0 | 4 |
| 4～7 | 1 | 4 |

`groupID`用于区分同一任务中的同步组，取值范围为0～31。不同组应使用不同的`groupID`。`memNum`必须与实际进入该同步点的成员数量一致。

### IPC短寄存器规划

`GroupSync`的模板参数`scb_id`用于指定当前核等待同步结果时占用的IPC短寄存器，取值范围为0～15，默认值为13。规划该资源时应遵循以下原则：

- 在一次组同步完成前，不要将同一个IPC短寄存器用于其他功能。
- 同一核需要同时维护多个尚未完成的同步时，为不同同步对象分配不同的`scb_id`。
- 前一轮同步完成后，`Sync`会清除对应寄存器状态，可以在后续轮次继续使用同一个`GroupSync`对象。
- `Sync`的`short_reg_id`默认使用`scb_id`；如果显式指定其他寄存器，调用前需要将该寄存器初始化为0，并在同步完成前避免复用。

## 编程流程

使用分组同步时，按照以下步骤进行设计和实现：

1. 根据核间依赖关系确定每个同步组的成员，并为各组规划唯一的`groupID`。
2. 确定每组实际参与同步的核数`memNum`，同时规划各核使用的`scb_id`。
3. 各参与核使用对应的`groupID`和`memNum`创建`GroupSync`对象。
4. 每个同步组内由一个核完成硬件资源的初始化。
5. 在需要会合的位置调用`Sync<pipe>()`。`pipe`指定同步等待期间需要阻塞后续指令的流水，默认为`PIPE_S`；也可根据依赖关系指定其他流水，例如`PIPE_MTE2`。

以下代码展示8个核按照逻辑核索引划分为两个4核同步组。示例假设启动核数固定为8，不存在成员数不足4的尾组。

```cpp
constexpr uint32_t GROUP_SIZE = 4;

int64_t blockIdx = AscendC::GetBlockIdx();
int32_t groupId = static_cast<int32_t>(blockIdx / GROUP_SIZE);

// 每4个核使用相同的groupId和成员数量创建一个同步组。
AscendC::GroupSync<> groupSync(groupId, GROUP_SIZE);

// 每个同步组第一个核完成硬件资源的初始化。
if (blockIdx % GROUP_SIZE == 0) {
    groupSync.Init();
}
AscendC::SyncAll();

VectorComputeBeforeSync();
CopyVectorResultToGm();

// 使MTE2等待MTE3搬出完成。
AscendC::SetFlag<AscendC::HardEvent::MTE3_MTE2>(EVENT_ID0);
AscendC::WaitFlag<AscendC::HardEvent::MTE3_MTE2>(EVENT_ID0);

// 组同步期间阻塞后续MTE2流水。
groupSync.Sync<PIPE_MTE2>();

CopyGroupDataFromGm();
AscendC::SetFlag<AscendC::HardEvent::MTE2_S>(EVENT_ID0);
AscendC::WaitFlag<AscendC::HardEvent::MTE2_S>(EVENT_ID0);
ScalarComputeAfterSync();
```

## 与全核同步的选择

分组同步和[SyncAll](../../../../../api/SIMD-API/basic_api/sync_control/inter_core_sync/SyncAll.md)都可以建立多核之间的执行时序，但两者面向的同步范围不同。

| 对比项 | 分组同步 | `SyncAll` |
| --- | --- | --- |
| 同步范围 | 由`groupID`和实际调用路径确定组成员，同一任务中可以存在多个互相独立的同步组。 | 面向全核同步；软件同步原型可以通过`usedCores`指定参与核数。 |
| 典型场景 | 多个核组处理相互独立的数据分片，各组只需等待本组成员。 | 所有参与核完成一个全局阶段后，再共同进入下一阶段。 |
| 用户工作区 | 不需要额外申请同步工作区。 | 硬同步原型不需要工作区；软件同步原型需要GM和UB工作区。 |
| 主要资源 | 每个参与核占用一个IPC短寄存器。 | 硬同步占用核间同步标记资源；软件同步占用GM和UB空间。 |

## 使用约束

- 同一同步组的参与核必须使用相同的`groupID`和`memNum`，且`memNum`必须等于实际到达本轮同步点的核数。
- 每一轮同步中，组内每个成员必须恰好调用一次`Sync`。任何成员未调用、提前退出或调用次数不同，都会导致其他成员持续等待。
- 同一任务中的不同同步组应使用不同的`groupID`。同一组连续执行多轮同步时，可以复用原有`groupID`和`GroupSync`对象。
- 在规划IPC短寄存器使用时，应该避免使用框架预留寄存器，防止出现寄存器冲突导致未定义问题：14为AI CPU预留、15为CCU预留。
- `pipe`应指定同步等待期间需要阻塞后续指令的流水。组同步完成前，该流水上的后续指令不能继续执行。
- `GroupSync`对象不支持拷贝构造和拷贝赋值。
- 当使用Arrive与Wait或WaitAndClear等组合实现同步功能时，需要保证先调用Wait/WaitAndClear后调用Arrive，且WaitSpr接口调用前最多下发四个Wait/WaitAndClear请求。
