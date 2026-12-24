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
| retValue | 输出 | 出队读取到的数据，以引用方式返回。 |

## 返回值说明

返回值为错误码，取值为0时表示出队成功。当队列为空时，返回值如下：

| 返回值 | 描述 |
| :--- | :--- |
| 6 | 队列为空。 |

## 约束说明

- 调用本接口前需先通过[Init](GqmInit.md)接口完成队列初始化。

## 调用示例

```cpp
// gqmGm为Host侧申请并传入的Global Memory地址，需按4KB对齐，可用空间不少于4KB。
uint64_t addr = reinterpret_cast<uint64_t>(gqmGm);
uint64_t data = 1;
AscendC::Gqm q;
if (q.Init(addr, 496) != 0) {
    return;
}
if (q.EnQue(data) != 0) {
    return;
}
uint64_t val = 0;
uint64_t ret = q.DeQue(val);
```
