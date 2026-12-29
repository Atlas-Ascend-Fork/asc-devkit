# GroupSync简介

GroupSync提供多核之间的分组同步能力。在多核并行计算中，不同核之间可能存在阶段性的数据依赖：部分核完成前序计算后，需要等待同一协作组内的其他核到达，再共同进入下一阶段。开发者可以按照业务依赖将参与核划分为多个同步组，每个同步组由组编号`groupID`标识，并通过成员数量`memNum`指定本轮需要到达的核数。组内各参与核调用[GroupSync构造函数](GroupSync_conductor.md)完成组配置后，在同步点调用[Sync](Sync.md)。只有同组的`memNum`个成员全部到达后，本组成员才会继续执行；不同组之间不互相等待。

与面向全核同步的[SyncAll](../inter_core_sync/SyncAll.md)相比，GroupSync只等待本组成员到达，避免将与当前阶段无关的核纳入等待，适合多个核组处理相互独立的数据分片、各组独立推进的场景。
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/sync_control/group_sync/GroupSync_intro_res.md#id1 -->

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

## 需要包含的头文件

```cpp
#include "basic_api/kernel_operator_group_sync_intf.h"
```

## 主要接口

GroupSync提供以下接口完成同步组配置与组同步：

- [GroupSync构造函数](GroupSync_conductor.md)：创建GroupSync对象，配置同步组编号`groupID`、组内成员数量`memNum`和当前核用于等待同步结果的IPC短寄存器`scb_id`，并将该寄存器初始化为0。同一同步组的各参与核必须使用相同的`groupID`和`memNum`；`scb_id`是每个参与核的本地资源，可以分别规划。
- [Init](Init.md)：用于初始化同步组的硬件资源，每组由一个核调用一次。
- [Sync](Sync.md)：对同步组执行一次组同步。记录当前核已到达同步点并等待组内其他成员，等待期间阻塞`pipe`指定流水上的后续指令；当到达数量达到`memNum`时，清除本轮同步状态并解除阻塞。是分组同步的常用入口接口。
- [Arrive](Arrive.md)：仅向同步组提交当前核已到达同步点的登记，不等待同步结果，也不清除IPC短寄存器。
- [Wait](Wait.md)：仅向同步组提交等待请求，并指定接收同步结果的IPC短寄存器，不清除同步组状态。
- [WaitAndClear](WaitAndClear.md)：向同步组提交等待及清除本轮同步状态的请求，并指定接收同步结果的IPC短寄存器。

需要分别控制到达登记和等待时，可组合使用[Arrive](Arrive.md)与[Wait](Wait.md)或[WaitAndClear](WaitAndClear.md)，并结合[WaitSpr](../../special_register_access/WaitSpr.md)与[SetIpcShortReg](../../special_register_access/SetIpcShortReg.md)完成等待和寄存器清零，具体使用约束请参见对应接口说明。

## 工作机制

GroupSync使用硬件同步资源完成组内成员的到达登记和等待，不需要开发者额外申请Global Memory同步工作区。一次[Sync](Sync.md)调用包含以下过程：

1. 在模板参数`pipe`指定的流水上建立同步屏障。
2. 为当前核登记本轮等待，并记录当前核已经到达同步点。
3. 等待同步结果，等待期间阻塞`pipe`指定流水上的后续指令。
4. 当同一同步组的到达数量达到`memNum`时，完成本轮同步并清除本轮组同步状态。
5. 组内各成员解除等待，清除本核使用的IPC短寄存器状态，被阻塞流水上的后续指令可以继续执行。

同一个GroupSync对象可以用于连续多轮同步。采用Sync方式时，每一轮中，组内每个成员都必须调用一次[Sync](Sync.md)。

GroupSync只负责建立执行时序，不负责在核之间传输业务数据。组内核通过Global Memory等共享存储交换数据时，还需要根据数据所在的存储位置和访问方式满足[内存一致性](../../../../../guide/programming_guide/advanced_programming/memory_model/memory_consistency.md)要求。

## 分组与资源规划

### 同步组规划

同步组成员不是由GroupSync自动选择的。开发者需要根据逻辑核索引、Tiling参数或业务角色控制各核的调用路径，使属于同一组的核使用相同的`groupID`和`memNum`。

以8个核每4个核组成一组为例，可以按照下表规划：

| 逻辑核索引 | `groupID` | `memNum` |
| --- | --- | --- |
| 0～3 | 0 | 4 |
| 4～7 | 1 | 4 |

`groupID`用于区分同一任务中的同步组，取值范围为[0, 31]，不同同步组应使用不同的`groupID`；`memNum`必须大于0，并与实际进入该同步点的成员数量一致。

### IPC短寄存器规划

[GroupSync构造函数](GroupSync_conductor.md)的模板参数`scb_id`用于指定当前核等待同步结果时占用的IPC短寄存器，取值范围为[0, 15]，默认值为13。规划该资源时应遵循以下原则：

- 在一次组同步完成前，不要将同一个IPC短寄存器用于其他功能。
- 同一核需要同时维护多个尚未完成的同步时，为不同同步对象分配不同的`scb_id`。
- 前一轮同步完成后，[Sync](Sync.md)会清除对应寄存器状态，可以在后续轮次继续使用同一个GroupSync对象。
- Sync的`short_reg_id`默认使用`scb_id`；如果显式指定其他寄存器，调用前需要将该寄存器初始化为0，并在同步完成前避免复用。

## 编程流程

使用分组同步时，按照以下步骤进行设计和实现：

1. 根据核间依赖关系确定每个同步组的成员，并为各组规划唯一的`groupID`。
2. 确定每组实际参与同步的核数`memNum`，同时规划各核使用的`scb_id`。
3. 各参与核使用对应的`groupID`和`memNum`创建GroupSync对象。
4. 每组指定一个核调用[Init](Init.md)，所有参与核调用[SyncAll](../inter_core_sync/SyncAll.md)，等待各组初始化完成。
5. 采用Sync方式时，在需要会合的位置调用`Sync<pipe>()`。`pipe`指定同步等待期间需要阻塞后续指令的流水，默认为`PIPE_S`；也可根据依赖关系指定其他流水，例如`PIPE_MTE2`。
6. 若存在多轮同步，确保组内成员按相同的顺序执行相同次数的同步。

以下代码展示8个核按照逻辑核索引划分为两个4核同步组。示例假设启动核数固定为8，不存在成员数不足4的尾组。

```cpp
constexpr uint32_t GROUP_SIZE = 4;

int64_t blockIdx = AscendC::GetBlockIdx();
int32_t groupId = static_cast<int32_t>(blockIdx / GROUP_SIZE);

// 每4个核使用相同的groupId和成员数量创建一个同步组。
AscendC::GroupSync<> groupSync(groupId, GROUP_SIZE);

// 每个同步组的第一个核，进行硬件资源的初始化。
if(blockIdx % GROUP_SIZE == 0) {
    groupSync.Init();
}
AscendC::SyncAll();

// Vector Core计算逻辑
// VectorComputeBeforeSync();
// 同步
// AscendC::SetFlag<AscendC::HardEvent::V_MTE3>(EVENT_ID0);
// AscendC::WaitFlag<AscendC::HardEvent::V_MTE3>(EVENT_ID0);
// 搬运计算结果到GM
// CopyVectorResultToGm();

// 使MTE2等待MTE3搬出完成。
AscendC::SetFlag<AscendC::HardEvent::MTE3_MTE2>(EVENT_ID0);
AscendC::WaitFlag<AscendC::HardEvent::MTE3_MTE2>(EVENT_ID0);

// 组同步期间阻塞后续MTE2流水。
groupSync.Sync<PIPE_MTE2>();

// 搬运GM数据
// CopyGroupDataFromGm();
AscendC::SetFlag<AscendC::HardEvent::MTE2_S>(EVENT_ID0);
AscendC::WaitFlag<AscendC::HardEvent::MTE2_S>(EVENT_ID0);
// 搬运后Scalar计算
// ScalarComputeAfterSync();
```

## 约束说明

- 同一同步组的参与核必须使用相同的`groupID`和`memNum`，且`memNum`必须等于实际到达本轮同步点的核数。
- 每一个同步组里必须有一个核调用[Init](Init.md)接口进行硬件资源的初始化。
- 采用Sync方式时，每一轮同步中，组内每个成员必须恰好调用一次[Sync](Sync.md)。
- 同一任务中的不同同步组应使用不同的`groupID`。同一组连续执行多轮同步时，可以复用原有`groupID`和GroupSync对象，但是需要保证所有核之间的多轮同步间顺序一致。
- 在规划IPC短寄存器使用时，应该避免使用框架预留寄存器，防止出现寄存器冲突导致未定义问题：14为AICPU预留占用、15为CCU预留。
- GroupSync对象不支持拷贝构造和拷贝赋值。
- 当使用[Arrive](Arrive.md)与[Wait](Wait.md)或[WaitAndClear](WaitAndClear.md)等组合实现同步功能时，需要保证先调用Wait/WaitAndClear后调用Arrive，且WaitSpr接口调用前最多下发四个Wait/WaitAndClear请求。
