# DeQue

## 产品支持情况

<!-- npu="960" id1 -->
- Ascend 960DT系列产品：支持
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR/Ascend 950DT：不支持
<!-- end id2 -->
<!-- npu="A3" id3 -->
- Atlas A3 训练系列产品/Atlas A3 推理系列产品：不支持
<!-- end id3 -->
<!-- npu="910b" id4 -->
- Atlas A2 训练系列产品/Atlas A2 推理系列产品：不支持
<!-- end id4 -->
<!-- npu="310b" id5 -->
- Atlas 200I/500 A2 推理产品：不支持
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas 推理系列产品AI Core：不支持
<!-- end id6 -->
<!-- npu="310p" id7 -->
- Atlas 推理系列产品Vector Core：不支持
<!-- end id7 -->
<!-- npu="910" id8 -->
- Atlas 训练系列产品：不支持
<!-- end id8 -->

## 功能说明

头文件路径为：`"basic_api/kernel_operator_gqm_intf.h"`。

用于从GQM队列读取一条数据。

## 函数原型

```cpp
__aicore__ inline uint64_t DeQue(uint64_t& retValue)
```

## 参数说明

| 参数名 | 输入/输出 | 描述 |
| :--- | :--- | :--- |
| retValue | 输出 | 出队读取到的数据，仅在返回值为0时有效。 |

## 返回值说明

返回值为错误码，取值为0时表示出队成功。当队列为空时，返回值如下：

| 返回值 | 描述 |
| :--- | :--- |
| 6 | 队列为空。 |

## 约束说明

- 调用本接口前需先通过[Init](GqmInit.md)接口完成队列初始化。
- 同一核内连续调用GQM接口时，硬件不保证接口间的执行顺序。若依赖先后顺序，需调用[DataSyncBarrier](../../sync_control/intra_core_sync/DataSyncBarrier_ISASI.md)接口进行同步，模板参数传入`MemDsbT::DDR`。

## 调用示例

```cpp
// gqmGm为Host侧申请并传入的Global Memory地址，按4KiB对齐，大小为4KiB。
uint64_t addr = reinterpret_cast<uint64_t>(gqmGm);
AscendC::Gqm q;
if (q.Init(addr, 496) != 0) {
    return;
}
if (q.EnQue(1) != 0) {
    return;
}
uint64_t val = 0;
if (q.DeQue(val) == 0) {
    // 出队成功，使用读取到的数据val。
}
```
