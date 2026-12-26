# ReciprocalCast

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

## 功能说明

头文件路径为：`"basic_api/kernel_operator_vec_vconv_intf.h"`。

将src中的U数据类型元素取倒数，然后转换成T数据类型写入dst中。

## 函数原型

```cpp
template <typename T, typename U>
__aicore__ inline void ReciprocalCast(const LocalTensor<T>& dst, const LocalTensor<U>& src,
                                      const uint32_t count)
```

## 参数说明

**表1**  模板参数说明

| 参数名 | 描述 |
| --- | --- |
| T | 目的操作数数据类型。|
| U | 源操作数数据类型。|

**表2**  参数说明

| 参数名 | 输入/输出 | 描述 |
| --- | --- | --- |
| dst | 输出 | 目的操作数。<br>类型为[LocalTensor](../../data_structures/LocalTensor/LocalTensor.md)。 |
| src | 输入 | 源操作数。<br>类型为[LocalTensor](../../data_structures/LocalTensor/LocalTensor.md)。 |
| count | 输入 | 参与计算的元素个数。 |

## 数据类型

<!-- npu="960" id9 -->
**表**  Ascend 960DT系列产品数据类型组合情况

| dst数据类型 | src数据类型 |
| :---------- | :---------- |
| bfloat16_t  | fp8_e6m2_t  |
<!-- end id9 -->

## 返回值说明

无返回值。

## 约束说明

- 操作数地址对齐要求参考[通用地址对齐约束](../../../general_description_and_constraints.md)。
- 操作数地址重叠约束请参考[通用地址重叠约束](../../../general_description_and_constraints.md)。

## 调用示例

```cpp
AscendC::ReciprocalCast(dstLocal, srcLocal, 512);
```
