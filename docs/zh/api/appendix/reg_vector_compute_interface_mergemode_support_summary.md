# Reg矢量计算接口MergeMode支持情况汇总
本节内容仅针对如下型号生效：
<!-- npu="960" id1 -->
Ascend 960DT系列产品
<!-- end id1 -->
<!-- npu="950" id2 -->
Ascend 950PR&950DT系列产品
<!-- end id2 -->
不支持MergeMode模板参数的接口，下文不罗列。

**表**  数据搬入接口MergeMode支持情况

| 接口 | 硬件支持的模板参数枚举值 | 软件支持的模板参数枚举值 |
| :--- | :----------------------- | :----------------------- |
| Move | MaskMergeMode::MERGING   | 无                       |

<!-- npu="950" id3 -->
**表**  基础算术接口MergeMode支持情况（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口      | 硬件支持的模板参数枚举值 | 软件支持的模板参数枚举值 |
| :-------- | :----------------------- | :----------------------- |
| Add       | MaskMergeMode::ZEROING   | MaskMergeMode::MERGING   |
| Sub       | MaskMergeMode::ZEROING   | 无                       |
| Exp       | MaskMergeMode::ZEROING   | 无                       |
| Sqrt      | MaskMergeMode::ZEROING   | 无                       |
| Max       | MaskMergeMode::ZEROING   | MaskMergeMode::MERGING   |
| Min       | MaskMergeMode::ZEROING   | MaskMergeMode::MERGING   |
| Mul       | MaskMergeMode::ZEROING   | 无                       |
| Div       | MaskMergeMode::ZEROING   | 无                       |
| Adds      | MaskMergeMode::ZEROING   | 无                       |
| Maxs      | MaskMergeMode::ZEROING   | 无                       |
| Mins      | MaskMergeMode::ZEROING   | 无                       |
| Muls      | MaskMergeMode::ZEROING   | 无                       |
| Abs       | MaskMergeMode::ZEROING   | 无                       |
| Ln        | MaskMergeMode::ZEROING   | 无                       |
| Log       | MaskMergeMode::ZEROING   | 无                       |
| Log2      | 无                       | MaskMergeMode::ZEROING   |
| Log10     | 无                       | MaskMergeMode::ZEROING   |
| Neg       | MaskMergeMode::ZEROING   | 无                       |
| Relu      | MaskMergeMode::ZEROING   | 无                       |
| Prelu     | MaskMergeMode::ZEROING   | 无                       |
| LeakyRelu | MaskMergeMode::ZEROING   | 无                       |

<!-- end id3 -->

<!-- npu="960" id4 -->
**表**  基础算术接口MergeMode支持情况（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口      | 硬件支持的模板参数枚举值 | 软件支持的模板参数枚举值 |
| :-------- | :----------------------- | :----------------------- |
| Add | MaskMergeMode::ZEROING、MaskMergeMode::MERGING | 无 |
| Sub | MaskMergeMode::ZEROING | 无 |
| Exp | MaskMergeMode::ZEROING | 无 |
| Sqrt | MaskMergeMode::ZEROING | 无 |
| Max | MaskMergeMode::ZEROING、MaskMergeMode::MERGING | 无 |
| Min | MaskMergeMode::ZEROING、MaskMergeMode::MERGING | 无 |
| Mul | MaskMergeMode::ZEROING | 无 |
| Div | MaskMergeMode::ZEROING | 无 |
| Adds | MaskMergeMode::ZEROING | 无 |
| Maxs | MaskMergeMode::ZEROING | 无 |
| Mins | MaskMergeMode::ZEROING | 无 |
| Muls | MaskMergeMode::ZEROING | 无 |
| Abs | MaskMergeMode::ZEROING | 无 |
| Ln | MaskMergeMode::ZEROING | 无 |
| Log | MaskMergeMode::ZEROING | 无 |
| Log2 | 无 | MaskMergeMode::ZEROING |
| Log10 | 无 | MaskMergeMode::ZEROING |
| Neg | MaskMergeMode::ZEROING | 无 |
| Relu | MaskMergeMode::ZEROING | 无 |
| Prelu | MaskMergeMode::ZEROING | 无 |
| LeakyRelu | MaskMergeMode::ZEROING | 无 |

<!-- end id4 -->

**表**  逻辑计算接口MergeMode支持情况

| 接口                   | 硬件支持的模板参数枚举值 | 软件支持的模板参数枚举值 |
| :--------------------- | :----------------------- | :----------------------- |
| Not（对RegTensor操作） | MaskMergeMode::ZEROING   | 无                       |
| And（对RegTensor操作） | MaskMergeMode::ZEROING   | 无                       |
| Or（对RegTensor操作）  | MaskMergeMode::ZEROING   | 无                       |
| Xor（对RegTensor操作） | MaskMergeMode::ZEROING   | 无                       |
| ShiftRight             | MaskMergeMode::ZEROING   | 无                       |
| ShiftLefts             | MaskMergeMode::ZEROING   | 无                       |
| ShiftLeft              | MaskMergeMode::ZEROING   | 无                       |
| ShiftRights            | MaskMergeMode::ZEROING   | 无                       |

<!-- npu="950" id5 -->
**表**  复合计算接口MergeMode支持情况（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口      | 硬件支持的模板参数枚举值 | 软件支持的模板参数枚举值 |
| :-------- | :----------------------- | :----------------------- |
| AbsSub    | MaskMergeMode::ZEROING   | 无                       |
| ExpSub    | MaskMergeMode::ZEROING   | 无                       |
| Axpy      | MaskMergeMode::ZEROING   | 无                       |
| MulDstAdd | MaskMergeMode::ZEROING   | 无                       |
| MulAddDst | MaskMergeMode::ZEROING   | 无                       |
<!-- end id5 -->

<!-- npu="960" id6 -->
**表**  复合计算接口MergeMode支持情况（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口      | 硬件支持的模板参数枚举值 | 软件支持的模板参数枚举值 |
| :-------- | :----------------------- | :----------------------- |
| AbsSub    | MaskMergeMode::ZEROING   | 无                       |
| ExpSub    | MaskMergeMode::ZEROING   | 无                       |
| Axpy      | MaskMergeMode::ZEROING   | 无                       |
| MulDstAdd | MaskMergeMode::ZEROING   | 无                       |
| MulDstSub | MaskMergeMode::ZEROING   | 无                       |
| MulAddDst | MaskMergeMode::ZEROING   | 无                       |
| FusedNegMulAddDst | MaskMergeMode::ZEROING   | 无               |
| FusedNegMulSubDst | MaskMergeMode::ZEROING   | 无               |
| FusedMulSubDst | MaskMergeMode::ZEROING   | 无                  |
| NegMulDstAdd | MaskMergeMode::ZEROING   | 无                    |
| NegMulDstSub | MaskMergeMode::ZEROING   | 无                    |
| ReciprocalCast | MaskMergeMode::ZEROING | 无 |
<!-- end id6 -->

<!-- npu="950" id7 -->
**表**  类型转换接口MergeMode支持情况（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口     | 硬件支持的模板参数枚举值 | 软件支持的模板参数枚举值 |
| :------- | :----------------------- | :----------------------- |
| Cast     | MaskMergeMode::ZEROING   | MaskMergeMode::MERGING   |
| Truncate | MaskMergeMode::ZEROING | 无 |
<!-- end id7 -->

<!-- npu="960" id8 -->
**表**  类型转换接口MergeMode支持情况（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

| 接口     | 硬件支持的模板参数枚举值 | 软件支持的模板参数枚举值 |
| :------- | :----------------------- | :----------------------- |
| Cast | MaskMergeMode::ZEROING：所有数据类型<br>MaskMergeMode::MERGING：仅适用于f162s8、f162s4、f322f16、f322bf16、f322HiF8、f322e4m3、f322e5m2、f162e4m3、f162e5m2、bf162e4m3、bf162e5m2、bf162e2m1、bf162e1m2、s162s4数据类型 | 无 |
| Truncate | MaskMergeMode::ZEROING | 无 |
<!-- end id8 -->

**表**  归约计算接口MergeMode支持情况

| 接口            | 硬件支持的模板参数枚举值 | 软件支持的模板参数枚举值 |
| :-------------- | :----------------------- | :----------------------- |
| Reduce          | MaskMergeMode::ZEROING   | 无                       |
| ReduceDataBlock | MaskMergeMode::ZEROING   | 无                       |
| PairReduceElem  | MaskMergeMode::ZEROING   | 无                       |

**表**  数据填充接口MergeMode支持情况

| 接口      | 硬件支持的模板参数枚举值                       | 软件支持的模板参数枚举值 |
| :-------- | :--------------------------------------------- | :----------------------- |
| Duplicate | MaskMergeMode::ZEROING、MaskMergeMode::MERGING | 无                       |
