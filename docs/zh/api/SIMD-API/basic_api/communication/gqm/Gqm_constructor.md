# Gqm构造函数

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

构造一个GQM队列对象。

## 函数原型

```cpp
__aicore__ inline Gqm()
```

## 参数说明

无。

## 返回值说明

无。

## 约束说明

- 对象构造后，需先调用[Init](GqmInit.md)接口完成队列初始化，才可进行后续入队、出队操作。
- `Gqm`对象不支持拷贝构造和拷贝赋值。

## 调用示例

```cpp
AscendC::Gqm q;   // 构造GQM队列对象
```
