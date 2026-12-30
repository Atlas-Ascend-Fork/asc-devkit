# 使用组同步缩小核间等待范围

【优先级】低

【描述】当算子的多个核组分别处理独立数据，且每个核只依赖同组核的计算结果时，可以使用组同步代替覆盖更多核的同步方式。每个组只等待本组成员到达同步点，不必等待其他组，从而为各组独立推进提供机会。实际性能收益取决于核组间工作量差异、同步开销及调度情况，应结合算子实际情况评估。

`GroupSync`当前支持Ascend 960DT系列产品，不支持CPU调试。接口及产品支持范围请参见[GroupSync](../../../../api/SIMD-API/basic_api/sync_control/group_sync/group_sync.md)。

## 适用场景

当算子的并行任务可以按照数据依赖划分为多个相互独立的核组时，每个核组只需要等待本组成员完成前一阶段，再继续处理本组的后续任务。此时可以使用组同步缩小核间等待范围，避免无关核组之间相互等待。

例如，多个核协作处理同一数据分片，而不同分片之间没有数据依赖；或者各核组分别生成和消费各自的中间结果。这些场景下，可以根据实际依赖关系划分同步组。

## 使用步骤

1. 根据数据依赖划分同步组，为每组分配不同的`groupID`，并确定实际参与的核数`memNum`。同一组中的所有核必须使用相同的组编号和成员数。
2. 确保本核的前序生产操作在登记到达同步点前完成，并根据数据的存储位置和访问方式满足内存可见性要求。组同步不代替核内跨流水同步或内存一致性操作。
3. 在每个参与核上创建`GroupSync`对象，在会合位置调用`Sync`。`Sync`的`pipe`参数指定等待期间需要阻塞的流水，默认为`PIPE_S`；也可根据依赖关系指定其他流水，例如`PIPE_MTE2`。
4. 同步完成后，各核继续处理本组的数据。

样例代码如下：

```cpp
constexpr uint32_t GROUP_SIZE = 4;
constexpr uint32_t TILE_LENGTH = 1024;
constexpr uint32_t GROUP_DATA_LENGTH = GROUP_SIZE * TILE_LENGTH;

int32_t blockIdx = static_cast<int32_t>(AscendC::GetBlockIdx());
int32_t groupId = blockIdx / static_cast<int32_t>(GROUP_SIZE);
int32_t groupStart = groupId * static_cast<int32_t>(GROUP_DATA_LENGTH);
int32_t tileOffset = blockIdx * static_cast<int32_t>(TILE_LENGTH);

// 前序操作将每个核的计算结果保存在dstLocal中。
AscendC::DataCopy(workGlobal[tileOffset], dstLocal, TILE_LENGTH);
AscendC::SetFlag<AscendC::HardEvent::MTE3_MTE2>(EVENT_ID0);
AscendC::WaitFlag<AscendC::HardEvent::MTE3_MTE2>(EVENT_ID0);

AscendC::GroupSync<> groupSync(groupId, GROUP_SIZE);

if (blockIdx % GROUP_SIZE == 0) {
    groupSync.Init();
}
AscendC::SyncAll();
groupSync.Sync<PIPE_MTE2>();
AscendC::DataCopy(groupLocal, workGlobal[groupStart], GROUP_DATA_LENGTH);
AscendC::SetFlag<AscendC::HardEvent::MTE2_S>(EVENT_ID0);
AscendC::WaitFlag<AscendC::HardEvent::MTE2_S>(EVENT_ID0);

int32_t groupSum = 0;
for (int32_t offset = 0; offset < static_cast<int32_t>(GROUP_DATA_LENGTH); ++offset) {
    groupSum += groupLocal.GetValue(offset);
}
```

其中，`workGlobal`指向样例中的GM工作区，`groupLocal`是用于接收组内数据的UB空间。该工作区用于保存业务中间结果，不是`GroupSync`要求的同步工作区。样例通过`MTE3_MTE2`事件使MTE2流水等待MTE3搬出完成，再执行组同步；同步后通过MTE2将同组数据搬入UB，并通过`MTE2_S`事件等待搬入完成后再进行Scalar归约。`PIPE_MTE2`只阻塞MTE2流水，不能替代其他流水所需的依赖控制。

## 使用约束

- 每轮同步中，同组每个成员必须恰好调用一次`Sync`；成员缺席、提前退出或同步轮次不一致可能导致等待无法结束。
- 不同组使用不同的`groupID`，其取值范围为0～31。同组成员应能够获得执行资源；如果已运行的成员等待尚未调度的成员，可能发生死锁。
- `GroupSync`默认使用本核编号为13的IPC短寄存器。同步完成前，该寄存器不能用于其他功能；显式指定其他`short_reg_id`时，须按[Sync](../../../../api/SIMD-API/basic_api/sync_control/group_sync/Sync.md)的要求初始化和管理寄存器。
- 在规划IPC短寄存器使用时，应该避免使用框架预留寄存器，防止出现寄存器冲突导致未定义问题：14为AI CPU预留占用、15为CCU预留。
- 组同步只建立指定范围内的同步关系，不能自动保证所有流水或所有存储位置的数据依赖。跨流水事件、内存屏障和缓存处理应结合实际生产者与消费者设计。

更多资源规划与多轮同步说明请参见[分组同步](../../../programming_guide/advanced_programming/advanced_kernel_programming/group_sync/group_sync.md)。
