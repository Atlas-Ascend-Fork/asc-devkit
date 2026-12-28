# GroupSync构造函数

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
<!-- @ref: asc-devkit/res/docs/zh/api/SIMD-API/basic_api/sync_control/group_sync/GroupSync_conductor_res.md#id1 -->

## 功能说明

头文件路径为：`"basic_api/kernel_operator_group_sync_intf.h"`。

创建GroupSync对象，配置同步组编号、组内成员数量和当前核用于等待同步结果的IPC短寄存器，并将该寄存器初始化为0。组内各参与核需要使用相同的`groupID`和`memNum`创建GroupSync对象，再调用[Sync](Sync.md)完成组同步。`scb_id`是每个参与核的本地资源，可以分别规划。

构造时会预先计算并缓存同步请求所需的载荷。同一同步组的配置不变时，可以复用对象进行后续同步。

## 函数原型

```cpp
template <uint8_t scb_id = 13>
class GroupSync {
public:
    __aicore__ inline GroupSync(uint32_t groupID, uint32_t memNum);
};
```

## 参数说明

**表1** 模板参数说明

| 参数名 | 描述 |
| --- | --- |
| scb_id | 组同步使用的IPC短寄存器编号，取值范围为[0, 15]，默认值为13。 |

**表2** 参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| groupID | 输入 | 同步组编号，取值范围为[0, 31]。同一同步组内的各参与核必须配置相同的值。 |
| memNum | 输入 | 同步组包含的成员数量，必须大于0，并与实际参与本轮同步的核数一致。 |

## 返回值说明

无。

## 约束说明

- 同一同步组内，各参与核创建GroupSync对象时必须使用相同的`groupID`和`memNum`。
- 各参与核的`scb_id`可以不同；`scb_id`指定的IPC短寄存器在当前核的GroupSync对象使用期间不能被其他功能复用。
- 在规划IPC短寄存器使用时，应该避免使用框架预留寄存器，防止出现寄存器冲突导致未定义问题：14为AICPU预留占用、15为CCU预留。
- GroupSync对象不支持拷贝构造和拷贝赋值。

## 调用示例

以下示例创建一个包含4个成员的0号同步组，使用默认的13号IPC短寄存器。

```cpp
constexpr uint32_t groupID = 0;
constexpr uint32_t memberNum = 4;
AscendC::GroupSync<> groupSync(groupID, memberNum);
```
