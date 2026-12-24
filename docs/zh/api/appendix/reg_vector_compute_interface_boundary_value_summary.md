# Reg矢量计算接口边界值汇总

## 概述<a name="section3674181114910"></a>

本节汇总介绍了Reg矢量计算接口在边界值输入下的两类输出结果，以下内容针对如下型号生效：

<!-- npu="960" id1 -->
- Ascend 960DT系列产品
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品
<!-- end id2 -->

Reg矢量计算接口在边界值输入下，有两类输出结果：

- INF/NAN模式（非饱和模式）

    计算结果是+inf、-inf、nan的三类场景，按原样输出；输出为整数时，有限数值超出目标类型表示范围的结果按目标类型位数截断（保留低位）。

- 饱和模式

    通过接口[SetSaturationFlag](../SIMD-API/basic_api/special_register_access/SetSaturationFlag_ISASI.md)进行设置，饱和模式下：+inf和-inf会被饱和为MAX和MIN进行输出，nan会被饱和为0进行输出；输出为整数时，有限数值超出目标类型表示范围的结果被饱和为目标数据类型的最大值或最小值。

> [!NOTE]说明
>
>- 饱和模式按数据类型分类设置，各饱和模式（`SaturationMode::FLOAT`、`SaturationMode::INT`、`SaturationMode::CAST`）影响的数据类型请参考[SetSaturationFlag](../SIMD-API/basic_api/special_register_access/SetSaturationFlag_ISASI.md#数据类型)。表中“INF/NAN模式”列为未开启相应饱和模式时的结果，“饱和模式”列为开启时的结果。
>
>- **绝大部分场景下，INF/NAN模式的输出结果与IEEE754标准结果一致。如存在不一致的情况，会在对应接口处备注说明。**

## 基础算术

注：下表中的MAX/MIN对应操作数对应数据类型下的最大值和最小值。

**表** Exp特殊值/边界值输入的计算结果说明

<a name="table1088820617487"></a>

| src/dst的数据类型 | src的元素取值 | dst的元素取值（INF/NAN模式） | dst的元素取值（饱和模式） |
| --- | --- | --- | --- |
| half | -65504.0（MIN） | 0.0 | 0.0 |
| half | 65504.0（MAX） | +inf | 65504.0 |
| half | 0.0 | 1.0 | 1.0 |
| half | -0.0 | 1.0 | 1.0 |
| half | nan | nan | 0.0 |
| half | +inf | +inf | 65504.0 |
| half | -inf | 0.0 | 0.0 |
| float | -3.4028235e+38（MIN） | 0.0 | 0.0 |
| float | 3.4028235e+38（MAX） | +inf | +inf |
| float | 0.0 | 1.0 | 1.0 |
| float | -0.0 | 1.0 | 1.0 |
| float | nan | nan | nan |
| float | +inf | +inf | +inf |
| float | -inf | 0.0 | 0.0 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Ln特殊值/边界值输入的计算结果说明

<a name="table10972164142410"></a>

| src/dst的数据类型 | src的元素取值 | dst的元素取值（INF/NAN模式） | dst的元素取值（饱和模式） |
| --- | --- | --- | --- |
| half | -65504.0（MIN） | nan | 0.0 |
| half | 65504.0（MAX） | 11.094 | 11.094 |
| half | 0.0 | -inf | -65504.0 |
| half | -0.0 | -inf | -65504.0 |
| half | nan | nan | 0.0 |
| half | +inf | +inf | 65504.0 |
| half | -inf | nan | 0.0 |
| float | -3.4028235e+38（MIN） | nan | nan |
| float | 3.4028235e+38（MAX） | 88.723 | 88.723 |
| float | 0.0 | -inf | -inf |
| float | -0.0 | -inf | -inf |
| float | nan | nan | nan |
| float | +inf | +inf | +inf |
| float | -inf | nan | nan |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Log特殊值/边界值输入的计算结果说明

<a name="table58051753113819"></a>

| src/dst的数据类型 | src的元素取值 | dst的元素取值（INF/NAN模式） | dst的元素取值（饱和模式） |
| --- | --- | --- | --- |
| half | -65504.0（MIN） | nan | 0.0 |
| half | 65504.0（MAX） | 11.094 | 11.094 |
| half | 0.0 | -inf | -65504.0 |
| half | -0.0 | -inf | -65504.0 |
| half | nan | nan | 0.0 |
| half | +inf | +inf | 65504.0 |
| half | -inf | nan | 0.0 |
| float | -3.4028235e+38（MIN） | nan | nan |
| float | 3.4028235e+38（MAX） | 88.723 | 88.723 |
| float | 0.0 | -inf | -inf |
| float | -0.0 | -inf | -inf |
| float | nan | nan | nan |
| float | +inf | +inf | +inf |
| float | -inf | nan | nan |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Log2特殊值/边界值输入的计算结果说明

<a name="table1234181619537"></a>

| src/dst的数据类型 | src的元素取值 | dst的元素取值（INF/NAN模式） | dst的元素取值（饱和模式） |
| --- | --- | --- | --- |
| half | -65504.0（MIN） | nan | 0.0 |
| half | 65504.0（MAX） | 16 | 16 |
| half | 0.0 | -inf | -65504.0 |
| half | -0.0 | -inf | -65504.0 |
| half | nan | nan | 0.0 |
| half | +inf | +inf | 65504.0 |
| half | -inf | nan | 0.0 |
| float | -3.4028235e+38（MIN） | nan | nan |
| float | 3.4028235e+38（MAX） | 128 | 128 |
| float | 0.0 | -inf | -inf |
| float | -0.0 | -inf | -inf |
| float | nan | nan | nan |
| float | +inf | +inf | +inf |
| float | -inf | nan | nan |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Log10特殊值/边界值输入的计算结果说明

<a name="table546135512543"></a>

| src/dst的数据类型 | src的元素取值 | dst的元素取值（INF/NAN模式） | dst的元素取值（饱和模式） |
| --- | --- | --- | --- |
| half | -65504.0（MIN） | nan | 0.0 |
| half | 65504.0（MAX） | 4.8164 | 4.8164 |
| half | 0.0 | -inf | -65504.0 |
| half | -0.0 | -inf | -65504.0 |
| half | nan | nan | 0.0 |
| half | +inf | +inf | 65504.0 |
| half | -inf | nan | 0.0 |
| float | -3.4028235e+38（MIN） | nan | nan |
| float | 3.4028235e+38（MAX） | 38.5318 | 38.53 |
| float | 0.0 | -inf | -inf |
| float | -0.0 | -inf | -inf |
| float | nan | nan | nan |
| float | +inf | +inf | +inf |
| float | -inf | nan | nan |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Neg特殊值/边界值输入的计算结果说明

<a name="table81271921555"></a>

| src/dst的数据类型 | src的元素取值 | dst的元素取值（INF/NAN模式） | dst的元素取值（饱和模式） |
| --- | --- | --- | --- |
| half | -65504.0（MIN） | 65504.0（MAX） | 65504.0（MAX） |
| half | 65504.0（MAX） | -65504.0（MIN） | -65504.0（MIN） |
| half | 0.0 | -0.0 | -0.0 |
| half | -0.0 | 0.0 | 0.0 |
| half | nan | nan | 0.0 |
| half | +inf | -inf | -65504.0（MIN） |
| half | -inf | +inf | 65504.0（MAX） |
| float | -3.4028235e+38（MIN） | 3.4028235e+38（MAX） | 3.4028235e+38（MAX） |
| float | 3.4028235e+38（MAX） | -3.4028235e+38（MIN） | -3.4028235e+38（MIN） |
| float | 0.0 | -0.0 | -0.0 |
| float | -0.0 | 0.0 | 0.0 |
| float | nan | nan | nan |
| float | +inf | -inf | -inf |
| float | -inf | +inf | +inf |
| int8_t | -128（MIN） | -128（MIN） | 127（MAX） |
| int16_t | -32768（MIN） | -32768（MIN） | 32767（MAX） |
| int32_t | -2147483648（MIN） | -2147483648（MIN） | 2147483647（MAX） |

注：整数行适用于C API `asc_neg`，两种模式分别对应关闭和开启INT饱和。浮点数在INF/NAN模式下的结果与IEEE754理论结果一致。

**表** Abs特殊值/边界值输入的计算结果说明

<a name="table1975185932512"></a>

| src/dst的数据类型 | src的元素取值 | dst的元素取值（INF/NAN模式） | dst的元素取值（饱和模式） |
| --- | --- | --- | --- |
| half | -65504.0（MIN） | 65504.0 | 65504.0 |
| half | 65504.0（MAX） | 65504.0 | 65504.0 |
| half | 0.0 | 0.0 | 0.0 |
| half | -0.0 | 0.0 | 0.0 |
| half | nan | nan | 0.0 |
| half | +inf | +inf | 65504.0 |
| half | -inf | +inf | 65504.0 |
| float | -3.4028235e+38（MIN） | 3.40282E+38 | 3.40282E+38 |
| float | 3.4028235e+38（MAX） | 3.40282E+38 | 3.40282E+38 |
| float | 0.0 | 0.0 | 0.0 |
| float | -0.0 | 0.0 | 0.0 |
| float | nan | nan | nan |
| float | +inf | +inf | +inf |
| float | -inf | +inf | +inf |
| int8_t | -128（MIN） | -128（MIN） | 127（MAX） |
| int16_t | -32768（MIN） | -32768（MIN） | 32767（MAX） |
| int32_t | -2147483648（MIN） | -2147483648（MIN） | 2147483647（MAX） |

注：整数行适用于C API `asc_abs`，两种模式分别对应关闭和开启INT饱和。浮点数在INF/NAN模式下的结果与IEEE754理论结果一致。

**表** Sqrt特殊值/边界值输入的计算结果说明

<a name="table1648943062718"></a>

| src/dst的数据类型 | src的元素取值 | dst的元素取值（INF/NAN模式） | dst的元素取值（饱和模式） |
| --- | --- | --- | --- |
| half | -65504.0（MIN） | nan | 0.0 |
| half | 65504.0（MAX） | 256.0 | 256.0 |
| half | 0.0 | 0.0 | 0.0 |
| half | -0.0 | -0.0 | -0.0 |
| half | nan | nan | 0.0 |
| half | +inf | +inf | 65504.0 |
| half | -inf | nan | 0.0 |
| float | -3.4028235e+38（MIN） | nan | nan |
| float | 3.4028235e+38（MAX） | 1.84467E+19 | 1.84467E+19 |
| float | 0.0 | 0.0 | 0.0 |
| float | -0.0 | -0.0 | -0.0 |
| float | nan | nan | nan |
| float | +inf | +inf | +inf |
| float | -inf | nan | nan |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Relu特殊值/边界值输入的计算结果说明

<a name="table135522523284"></a>

| src/dst的数据类型 | src的元素取值 | dst的元素取值（INF/NAN模式） | dst的元素取值（饱和模式） |
| --- | --- | --- | --- |
| half | -65504.0（MIN） | 0.0 | 0.0 |
| half | 65504.0（MAX） | 65504.0 | 65504.0 |
| half | 0.0 | 0.0 | 0.0 |
| half | -0.0 | 0.0 | 0.0 |
| half | nan | nan | 0.0 |
| half | +inf | +inf | 65504.0 |
| half | -inf | 0.0 | 0.0 |
| float | -3.4028235e+38（MIN） | 0.0 | 0.0 |
| float | 3.4028235e+38（MAX） | 3.40282E+38 | 3.40282E+38 |
| float | 0.0 | 0.0 | 0.0 |
| float | -0.0 | 0.0 | 0.0 |
| float | nan | nan | nan |
| float | +inf | +inf | +inf |
| float | -inf | 0.0 | 0.0 |
| int32_t | -2147483648（MIN） | 0 | 0 |
| int32_t | 2147483647（MAX） | 2147483647 | 2147483647 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Prelu特殊值/边界值输入的计算结果说明

<a name="table16370150182115"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | 65504.0（MAX） | MAX/MIN/+inf/-inf/0.0/-0.0/nan | 65504.0 | 65504.0 |
| half | -65504.0（MIN） | MAX/+inf | -inf | -65504.0 |
| half | -65504.0（MIN） | MIN/-inf | +inf | 65504.0 |
| half | -65504.0（MIN） | 0.0 | -0.0 | -0.0 |
| half | -65504.0（MIN） | -0.0 | 0.0 | 0.0 |
| half | -65504.0（MIN） | nan | nan | 0.0 |
| half | 0.0 | MAX/MIN/+inf/-inf/0.0/-0.0/nan | 0.0 | 0.0 |
| half | -0.0 | MAX/0.0 | -0.0 | -0.0 |
| half | -0.0 | MIN/-0.0 | 0.0 | 0.0 |
| half | -0.0 | +inf/-inf/nan | nan | 0.0 |
| half | nan | MAX/MIN/+inf/-inf/0.0/-0.0/nan | nan | 0.0 |
| half | +inf | MAX/MIN/+inf/-inf/0.0/-0.0/nan | +inf | 65504.0 |
| half | -inf | MAX/+inf | -inf | -65504.0 |
| half | -inf | MIN/-inf | +inf | 65504.0 |
| half | -inf | 0.0/-0.0/nan | nan | 0.0 |
| float | -3.4028235e+38 (MIN) | MAX/+inf | -inf | -inf |
| float | -3.4028235e+38 (MIN) | MIN/-inf | +inf | +inf |
| float | -3.4028235e+38 (MIN) | 0.0 | -0.0 | -0.0 |
| float | -3.4028235e+38 (MIN) | -0.0 | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | 3.4028235e+38 (MAX) | MAX/MIN/+inf/-inf/0.0/-0.0/nan | 3.40282E+38 | 3.40282E+38 |
| float | 0.0 | MAX/MIN/+inf/-inf/0.0/-0.0/nan | 0.0 | 0.0 |
| float | -0.0 | MAX/0.0 | -0.0 | -0.0 |
| float | -0.0 | MIN/-0.0 | 0.0 | 0.0 |
| float | -0.0 | +inf/-inf/nan | nan | 0.0 |
| float | nan | MAX/MIN/+inf/-inf/0.0/-0.0/nan | nan | nan |
| float | +inf | MAX/MIN/+inf/-inf/0.0/-0.0/nan | +inf | +inf |
| float | -inf | MAX/+inf | -inf | -inf |
| float | -inf | MIN/-inf | +inf | +inf |
| float | -inf | 0.0/-0.0/nan | nan | nan |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Add特殊值/边界值输入的计算结果说明

<a name="table071981613"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | -65504.0（MIN） | -65504.0（MIN）/-inf | -inf | -65504.0 |
| half | -65504.0（MIN） | 65504.0（MAX） | 0.0 | 0.0 |
| half | -65504.0（MIN） | 0.0/-0.0 | -65504.0 | -65504.0 |
| half | -65504.0（MIN） | nan | nan | 0.0 |
| half | -65504.0（MIN） | +inf | +inf | 65504.0 |
| half | 65504.0（MAX） | 65504.0（MAX）/+inf | +inf | 65504.0 |
| half | 65504.0（MAX） | 0.0/-0.0 | 65504.0 | 65504.0 |
| half | 65504.0（MAX） | nan | nan | 0.0 |
| half | 65504.0（MAX） | -inf | -inf | -65504.0 |
| half | 0.0 | 0.0/-0.0 | 0.0 | 0.0 |
| half | 0.0 | nan | nan | 0.0 |
| half | 0.0 | +inf | +inf | 65504.0 |
| half | 0.0 | -inf | -inf | -65504.0 |
| half | -0.0 | -0.0 | -0.0 | -0.0 |
| half | -0.0 | nan | nan | 0.0 |
| half | -0.0 | +inf | +inf | 65504.0 |
| half | -0.0 | -inf | -inf | -65504.0 |
| half | nan | nan/+inf/-inf | nan | 0.0 |
| half | +inf | +inf | +inf | 65504.0 |
| half | +inf | -inf | nan | 0.0 |
| half | -inf | -inf | -inf | -65504.0 |
| float | -3.4028235e+38 (MIN) | -3.4028235e+38 (MIN)/-inf | -inf | -inf |
| float | -3.4028235e+38 (MIN) | 3.4028235e+38 (MAX) | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | 0.0/-0.0 | -3.40282E+38 | -3.40282E+38 |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | -3.4028235e+38 (MIN) | +inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 3.4028235e+38 (MAX)/+inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 0.0/-0.0 | 3.40282E+38 | 3.40282E+38 |
| float | 3.4028235e+38 (MAX) | nan | nan | nan |
| float | 3.4028235e+38 (MAX) | -inf | -inf | -inf |
| float | 0.0 | 0.0/-0.0 | 0.0 | 0.0 |
| float | 0.0 | nan | nan | nan |
| float | 0.0 | +inf | +inf | +inf |
| float | 0.0 | -inf | -inf | -inf |
| float | -0.0 | -0.0 | -0.0 | -0.0 |
| float | -0.0 | nan | nan | nan |
| float | -0.0 | +inf | +inf | +inf |
| float | -0.0 | -inf | -inf | -inf |
| float | nan | nan/+inf/-inf | nan | nan |
| float | +inf | +inf | +inf | +inf |
| float | +inf | -inf | nan | nan |
| float | -inf | -inf | -inf | -inf |
| int16_t | -32768（MIN） | -32768（MIN） | 0 | -32768 |
| int16_t | -32768（MIN） | 32767（MAX） | -1 | -1 |
| int16_t | 32767（MAX） | 32767（MAX） | -2 | 32767 |
| int32_t | -2147483648（MIN） | -2147483648（MIN） | 0 | -2147483648 |
| int32_t | -2147483648（MIN） | 2147483647（MAX） | -1 | -1 |
| int32_t | 2147483647（MAX） | 2147483647（MAX） | -2 | 2147483647 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Adds特殊值/边界值输入的计算结果说明

<a name="table1415167829"></a>

| src/dst的数据类型 | src0的元素取值 | scalar的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | -65504.0（MIN） | -65504.0（MIN）/-inf | -inf | -65504.0 |
| half | -65504.0（MIN） | 65504.0（MAX） | 0.0 | 0.0 |
| half | -65504.0（MIN） | 0.0/-0.0 | -65504.0 | -65504.0 |
| half | -65504.0（MIN） | nan | nan | 0.0 |
| half | -65504.0（MIN） | +inf | +inf | 65504.0 |
| half | 65504.0（MAX） | 65504.0（MAX）/+inf | +inf | 65504.0 |
| half | 65504.0（MAX） | 0.0/-0.0 | 65504.0 | 65504.0 |
| half | 65504.0（MAX） | nan | nan | 0.0 |
| half | 65504.0（MAX） | -inf | -inf | -65504.0 |
| half | 0.0 | 0.0/-0.0 | 0.0 | 0.0 |
| half | 0.0 | nan | nan | 0.0 |
| half | 0.0 | +inf | +inf | 65504.0 |
| half | 0.0 | -inf | -inf | -65504.0 |
| half | -0.0 | -0.0 | -0.0 | -0.0 |
| half | -0.0 | nan | nan | 0.0 |
| half | -0.0 | +inf | +inf | 65504.0 |
| half | -0.0 | -inf | -inf | -65504.0 |
| half | nan | nan/+inf/-inf | nan | 0.0 |
| half | +inf | +inf | +inf | 65504.0 |
| half | +inf | -inf | nan | 0.0 |
| half | -inf | -inf | -inf | -65504.0 |
| float | -3.4028235e+38 (MIN) | -3.4028235e+38 (MIN)/-inf | -inf | -inf |
| float | -3.4028235e+38 (MIN) | 3.4028235e+38 (MAX) | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | 0.0/-0.0 | -3.40282E+38 | -3.40282E+38 |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | -3.4028235e+38 (MIN) | +inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 3.4028235e+38 (MAX)/+inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 0.0/-0.0 | 3.40282E+38 | 3.40282E+38 |
| float | 3.4028235e+38 (MAX) | nan | nan | nan |
| float | 3.4028235e+38 (MAX) | -inf | -inf | -inf |
| float | 0.0 | 0.0/-0.0 | 0.0 | 0.0 |
| float | 0.0 | nan | nan | nan |
| float | 0.0 | +inf | +inf | +inf |
| float | 0.0 | -inf | -inf | -inf |
| float | -0.0 | -0.0 | -0.0 | -0.0 |
| float | -0.0 | nan | nan | nan |
| float | -0.0 | +inf | +inf | +inf |
| float | -0.0 | -inf | -inf | -inf |
| float | nan | nan/+inf/-inf | nan | nan |
| float | +inf | +inf | +inf | +inf |
| float | +inf | -inf | nan | nan |
| float | -inf | -inf | -inf | -inf |
| int16_t | -32768（MIN） | -32768（MIN） | 0 | -32768 |
| int16_t | -32768（MIN） | 32767（MAX） | -1 | -1 |
| int16_t | 32767（MAX） | 32767（MAX） | -2 | 32767 |
| int32_t | -2147483648（MIN） | -2147483648（MIN） | 0 | -2147483648 |
| int32_t | -2147483648（MIN） | 2147483647（MAX） | -1 | -1 |
| int32_t | 2147483647（MAX） | 2147483647（MAX） | -2 | 2147483647 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** AddC特殊值/边界值输入的计算结果说明

<a name="table145171041144910"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| uint32_t | 4294967295（MAX） | 4294967295（MAX） | 4294967295（MAX） | 4294967295（MAX） |
| int32_t | -2147483648（MIN） | -2147483648（MIN） | 0 | 0 |
| int32_t | -2147483648（MIN） | 2147483647（MAX） | -1 | -1 |
| int32_t | 2147483647（MAX） | 2147483647（MAX） | -2 | -2 |

**表** Sub特殊值/边界值输入的计算结果说明

<a name="table163421214360"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | -65504.0（MIN） | -65504.0（MIN） | 0.0 | 0.0 |
| half | -65504.0（MIN） | 65504.0（MAX） | -inf | -65504.0 |
| half | -65504.0（MIN） | 0.0/-0.0 | -65504.0 | -65504.0 |
| half | -65504.0（MIN） | nan | nan | 0.0 |
| half | -65504.0（MIN） | +inf | -inf | -65504.0 |
| half | -65504.0（MIN） | -inf | +inf | 65504.0 |
| half | 65504.0（MAX） | -65504.0（MIN） | +inf | 65504.0 |
| half | 65504.0（MAX） | 65504.0（MAX） | 0.0 | 0.0 |
| half | 65504.0（MAX） | 0.0/-0.0 | 65504.0 | 65504.0 |
| half | 65504.0（MAX） | nan | nan | 0.0 |
| half | 65504.0（MAX） | +inf | -inf | -65504.0 |
| half | 65504.0（MAX） | -inf | +inf | 65504.0 |
| half | 0.0/-0.0 | -65504.0（MIN） | 65504.0 | 65504.0 |
| half | 0.0/-0.0 | 65504.0（MAX） | -65504.0 | -65504.0 |
| half | 0.0/-0.0 | nan | nan | 0.0 |
| half | 0.0/-0.0 | +inf | -inf | -65504.0 |
| half | 0.0/-0.0 | -inf | +inf | 65504.0 |
| half | 0.0 | -0.0/0.0 | 0.0 | 0.0 |
| half | -0.0 | -0.0/0.0 | -0.0 | -0.0 |
| half | nan | -65504.0（MIN）/65504.0（MAX）/0.0/-0.0/nan/+inf/-inf | nan | 0.0 |
| half | +inf | -65504.0（MIN）/65504.0（MAX）/0.0/-0.0/-inf | +inf | 65504.0 |
| half | +inf | nan/+inf | nan | 0.0 |
| half | -inf | -65504.0（MIN）/65504.0（MAX）/0.0/-0.0/+inf | -inf | -65504.0 |
| half | -inf | nan/-inf | nan | 0.0 |
| float | -3.4028235e+38 (MIN) | -3.4028235e+38（MIN） | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | 3.4028235e+38（MAX） | -inf | -inf |
| float | -3.4028235e+38 (MIN) | 0.0/-0.0 | -3.40282E+38 | -3.40282E+38 |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | -3.4028235e+38 (MIN) | +inf | -inf | -inf |
| float | -3.4028235e+38 (MIN) | -inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | -3.4028235e+38（MIN） | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 3.4028235e+38（MAX） | 0.0 | 0.0 |
| float | 3.4028235e+38 (MAX) | 0.0/-0.0 | 3.40282E+38 | 3.40282E+38 |
| float | 3.4028235e+38 (MAX) | nan | nan | nan |
| float | 3.4028235e+38 (MAX) | +inf | -inf | -inf |
| float | 3.4028235e+38 (MAX) | -inf | +inf | +inf |
| float | 0.0/-0.0 | -3.4028235e+38（MIN） | 3.40282E+38 | 3.40282E+38 |
| float | 0.0/-0.0 | 3.4028235e+38（MAX） | -3.40282E+38 | -3.40282E+38 |
| float | 0.0/-0.0 | nan | nan | nan |
| float | 0.0/-0.0 | +inf | -inf | -inf |
| float | 0.0/-0.0 | -inf | +inf | +inf |
| float | 0.0 | 0.0/-0.0 | 0.0 | 0.0 |
| float | -0.0 | 0.0/-0.0 | -0.0 | -0.0 |
| float | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/0.0/-0.0/nan/+inf/-inf | nan | nan |
| float | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/0.0/-0.0/-inf | +inf | +inf |
| float | +inf | nan/+inf | nan | nan |
| float | -inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/0.0/-0.0/+inf | -inf | -inf |
| float | -inf | nan/-inf | nan | nan |
| int16_t | -32768（MIN） | -32768（MIN） | 0 | 0 |
| int16_t | -32768（MIN） | 32767（MAX） | 1 | -32768 |
| int16_t | 32767（MAX） | -32768（MIN） | -1 | 32767 |
| int16_t | 32767（MAX） | 32767（MAX） | 0 | 0 |
| int32_t | -2147483648（MIN） | -2147483648（MIN） | 0 | 0 |
| int32_t | -2147483648（MIN） | 2147483647（MAX） | 1 | -2147483648 |
| int32_t | 2147483647（MAX） | -2147483648（MIN） | -1 | 2147483647 |
| int32_t | 2147483647（MAX） | 2147483647（MAX） | 0 | 0 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** SubC特殊值/边界值输入的计算结果说明

<a name="table425565151818"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| uint32_t | 4294967295（MAX） | 4294967295（MAX） | 0 | 0 |
| int32_t | -2147483648（MIN） | -2147483648（MIN） | 0 | 0 |
| int32_t | -2147483648（MIN） | 2147483647（MAX） | 1 | 1 |
| int32_t | 2147483647（MAX） | 2147483647（MAX） | 0 | 0 |
| int32_t | 2147483647（MAX） | -2147483648（MIN） | -1 | -1 |

**表** Mul特殊值/边界值输入的计算结果说明

<a name="table168220376319"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | -65504.0（MIN） | -65504.0（MIN） | +inf | 65504.0 |
| half | -65504.0（MIN） | 65504.0（MAX） | -inf | -65504.0 |
| half | -65504.0（MIN） | 0.0 | -0.0 | -0.0 |
| half | -65504.0（MIN） | -0.0 | 0.0 | 0.0 |
| half | -65504.0（MIN） | nan | nan | 0.0 |
| half | -65504.0（MIN） | +inf | -inf | -65504.0 |
| half | -65504.0（MIN） | -inf | +inf | 65504.0 |
| half | 65504.0（MAX） | 65504.0（MAX） | +inf | 65504.0 |
| half | 65504.0（MAX） | 0.0 | 0.0 | 0.0 |
| half | 65504.0（MAX） | -0.0 | -0.0 | -0.0 |
| half | 65504.0（MAX） | nan | nan | 0.0 |
| half | 65504.0（MAX） | +inf | +inf | 65504.0 |
| half | 65504.0（MAX） | -inf | -inf | -65504.0 |
| half | 0.0 | 0.0 | 0.0 | 0.0 |
| half | 0.0 | -0.0 | -0.0 | -0.0 |
| half | 0.0 | nan/+inf/-inf | nan | 0.0 |
| half | -0.0 | -0.0 | 0.0 | 0.0 |
| half | -0.0 | nan/+inf/-inf | nan | 0.0 |
| half | nan | nan/+inf/-inf | nan | 0.0 |
| half | +inf | +inf | +inf | 65504.0 |
| half | +inf | -inf | -inf | -65504.0 |
| half | -inf | -inf | +inf | 65504.0 |
| float | -3.4028235e+38 (MIN) | -3.4028235e+38（MIN） | +inf | +inf |
| float | -3.4028235e+38 (MIN) | 3.4028235e+38（MAX） | -inf | -inf |
| float | -3.4028235e+38 (MIN) | 0.0 | -0.0 | -0.0 |
| float | -3.4028235e+38 (MIN) | 0.0 | -0.0 | -0.0 |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | -3.4028235e+38 (MIN) | +inf | -inf | -inf |
| float | -3.4028235e+38 (MIN) | -inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 3.4028235e+38（MAX） | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 0.0 | 0.0 | 0.0 |
| float | 3.4028235e+38 (MAX) | 0.0 | 0.0 | 0.0 |
| float | 3.4028235e+38 (MAX) | nan | nan | nan |
| float | 3.4028235e+38 (MAX) | +inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | -inf | -inf | -inf |
| float | 0.0 | 0.0 | 0.0 | 0.0 |
| float | 0.0 | -0.0 | -0.0 | -0.0 |
| float | 0.0 | nan/+inf/-inf | nan | nan |
| float | -0.0 | -0.0 | 0.0 | 0.0 |
| float | -0.0 | nan/+inf/-inf | nan | nan |
| float | nan | nan/+inf/-inf | nan | nan |
| float | +inf | +inf | +inf | +inf |
| float | +inf | -inf | -inf | -inf |
| float | -inf | -inf | +inf | +inf |
| int16_t | -32768（MIN） | -32768（MIN） | 0 | 32767 |
| int16_t | -32768（MIN） | 32767（MAX） | -32768 | -32768 |
| int16_t | 32767（MAX） | 32767（MAX） | 1 | 32767 |
| int32_t | -2147483648（MIN） | -2147483648（MIN） | 0 | 2147483647 |
| int32_t | -2147483648（MIN） | 2147483647（MAX） | -2147483648 | -2147483648 |
| int32_t | 2147483647（MAX） | 2147483647（MAX） | 1 | 2147483647 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Mull特殊值/边界值输入的计算结果说明

<a name="table889992553813"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst0的元素取值 | dst1的元素取值 |
| --- | --- | --- | --- | --- |
| uint32_t | 4294967295（MAX） | 4294967295（MAX） | 1 | 4294967294 |
| int32_t | -2147483648（MIN） | -2147483648（MIN） | 0 | 1073741824 |
| int32_t | -2147483648（MIN） | 2147483647（MAX） | -2147483648（MIN） | -1073741824 |
| int32_t | 2147483647（MAX） | 2147483647（MAX） | 1 | 1073741823 |

**表** Div特殊值/边界值输入的计算结果说明

<a name="table1325925915217"></a>

下表仅列出浮点类型的计算结果。使用[`asc_div`](../SIMD-API/c_api/reg_compute/reg_arith/asc_div.md#约束说明)计算`int16_t`或`int32_t`除法时，请关闭整数饱和模式。开启整数饱和模式时，计算过程中可能发生数据截断，即使预期的整数商在对应类型的表示范围内，结果也可能出现偏差。

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | -65504.0（MIN） | -65504.0（MIN） | 1 | 1 |
| half | -65504.0（MIN） | 65504.0（MAX） | -1 | -1 |
| half | -65504.0（MIN） | 0.0 | -inf | -65504.0 |
| half | -65504.0（MIN） | 0.0 | +inf | 65504.0 |
| half | -65504.0（MIN） | nan | nan | 0.0 |
| half | -65504.0（MIN） | +inf | 0.0 | 0.0 |
| half | -65504.0（MIN） | -inf | 0.0 | 0.0 |
| half | 65504.0（MAX） | -65504.0（MIN） | -1 | -1 |
| half | 65504.0（MAX） | 65504.0（MAX） | 1 | 1 |
| half | 65504.0（MAX） | 0.0 | +inf | 65504.0 |
| half | 65504.0（MAX） | 0.0 | -inf | -65504.0 |
| half | 65504.0（MAX） | nan | nan | 0.0 |
| half | 65504.0（MAX） | +inf | 0.0 | 0.0 |
| half | 65504.0（MAX） | -inf | 0.0 | 0.0 |
| half | 0.0 | -65504.0（MIN）/-inf | 0.0 | 0.0 |
| half | 0.0 | 65504.0（MAX）/+inf | 0.0 | 0.0 |
| half | 0.0 | 0.0/-0.0/nan | nan | 0.0 |
| half | -0.0 | -65504.0（MIN）/-inf | 0.0 | 0.0 |
| half | -0.0 | 65504.0（MAX）/+inf | 0.0 | 0.0 |
| half | -0.0 | 0.0/-0.0/nan | nan | 0.0 |
| half | nan | -65504.0（MIN）/65504.0（MAX）/0.0/-0.0/nan/+inf/-inf | nan | 0.0 |
| half | +inf | -65504.0（MIN）/-0.0 | -inf | -65504.0 |
| half | +inf | 65504.0（MAX）/0.0 | +inf | 65504.0 |
| half | +inf | nan/+inf/-inf | nan | 0.0 |
| half | -inf | -65504.0（MIN）/-0.0 | +inf | 65504.0 |
| half | -inf | 65504.0（MAX）/0.0 | -inf | -65504.0 |
| half | -inf | nan/+inf/-inf | nan | 0.0 |
| float | -3.4028235e+38 (MIN) | -3.4028235e+38（MIN） | 1 | 1 |
| float | -3.4028235e+38 (MIN) | 3.4028235e+38（MAX） | -1 | -1 |
| float | -3.4028235e+38 (MIN) | 0.0 | -inf | -inf |
| float | -3.4028235e+38 (MIN) | 0.0 | +inf | +inf |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | -3.4028235e+38 (MIN) | +inf | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | -inf | 0.0 | 0.0 |
| float | 3.4028235e+38 (MAX) | -3.4028235e+38（MIN） | -1 | -1 |
| float | 3.4028235e+38 (MAX) | 3.4028235e+38（MAX） | 1 | 1 |
| float | 3.4028235e+38 (MAX) | 0.0 | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 0.0 | -inf | -inf |
| float | 3.4028235e+38 (MAX) | nan | nan | nan |
| float | 3.4028235e+38 (MAX) | +inf | 0.0 | 0.0 |
| float | 3.4028235e+38 (MAX) | -inf | 0.0 | 0.0 |
| float | 0.0 | -3.4028235e+38（MIN）/-inf | 0.0 | 0.0 |
| float | 0.0 | 3.4028235e+38（MAX）/+inf | 0.0 | 0.0 |
| float | 0.0 | 0.0/-0.0/nan | nan | nan |
| float | -0.0 | -3.4028235e+38（MIN）/-inf | 0.0 | 0.0 |
| float | -0.0 | 3.4028235e+38（MAX）/+inf | 0.0 | 0.0 |
| float | -0.0 | 0.0/-0.0/nan | nan | nan |
| float | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/0.0/-0.0/nan/+inf/-inf | nan | nan |
| float | +inf | -3.4028235e+38（MIN）/-0.0 | -inf | -inf |
| float | +inf | 3.4028235e+38（MAX）/0.0 | +inf | +inf |
| float | +inf | nan/+inf/-inf | nan | nan |
| float | -inf | -3.4028235e+38（MIN）/-0.0 | +inf | +inf |
| float | -inf | 3.4028235e+38（MAX）/0.0 | -inf | -inf |
| float | -inf | nan/+inf/-inf | nan | nan |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Max特殊值/边界值输入的计算结果说明

<a name="table7822641411"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | -65504.0（MIN） | -65504.0（MIN）/-inf | -65504.0 | -65504.0 |
| half | -65504.0（MIN） | 65504.0（MAX） | 65504.0 | 65504.0 |
| half | -65504.0（MIN） | 0.0 | 0.0 | 0.0 |
| half | -65504.0（MIN） | 0.0 | 0.0 | 0.0 |
| half | -65504.0（MIN） | nan | nan | 0.0 |
| half | -65504.0（MIN） | +inf | +inf | 65504.0 |
| half | 65504.0（MAX） | 65504.0（MAX）/0.0/-0.0/-inf | 65504.0 | 65504.0 |
| half | 65504.0（MAX） | nan | nan | 0.0 |
| half | 65504.0（MAX） | +inf | +inf | 65504.0 |
| half | 0.0 | 0.0/-0.0/-inf | 0.0 | 0.0 |
| half | 0.0 | nan | nan | 0.0 |
| half | 0.0 | +inf | +inf | 65504.0 |
| half | -0.0 | -0.0/-inf | -0.0 | -0.0 |
| half | -0.0 | nan | nan | 0.0 |
| half | -0.0 | +inf | +inf | 65504.0 |
| half | nan | nan/+inf/-inf | nan | 0.0 |
| half | +inf | +inf/-inf | +inf | 65504.0 |
| half | -inf | -inf | -inf | -65504.0 |
| float | -3.4028235e+38 (MIN) | -3.4028235e+38（MIN）/-inf | -3.40282E+38 | -3.40282E+38 |
| float | -3.4028235e+38 (MIN) | 3.4028235e+38（MAX） | 3.40282E+38 | 3.40282E+38 |
| float | -3.4028235e+38 (MIN) | 0.0 | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | 0.0 | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | -3.4028235e+38 (MIN) | +inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 3.4028235e+38（MAX）/0.0/-0.0/-inf | 3.40282E+38 | 3.40282E+38 |
| float | 3.4028235e+38 (MAX) | nan | nan | nan |
| float | 3.4028235e+38 (MAX) | +inf | +inf | +inf |
| float | 0.0 | 0.0/-0.0/-inf | 0.0 | 0.0 |
| float | 0.0 | nan | nan | nan |
| float | 0.0 | +inf | +inf | +inf |
| float | -0.0 | -0.0/-inf | -0.0 | -0.0 |
| float | -0.0 | nan | nan | nan |
| float | -0.0 | +inf | +inf | +inf |
| float | nan | nan/+inf/-inf | nan | nan |
| float | +inf | +inf/-inf | +inf | +inf |
| float | -inf | -inf | -inf | -inf |
| int16_t | -32768（MIN） | -32768（MIN） | -32768 | -32768 |
| int16_t | -32768（MIN） | 32767（MAX） | 32767 | 32767 |
| int16_t | 32767（MAX） | 32767（MAX） | 32767 | 32767 |
| int32_t | -2147483648（MIN） | -2147483648（MIN） | -2147483648 | -2147483648 |
| int32_t | -2147483648（MIN） | 2147483647（MAX） | 2147483647 | 2147483647 |
| int32_t | 2147483647（MAX） | 2147483647（MAX） | 2147483647 | 2147483647 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Min特殊值/边界值输入的计算结果说明

<a name="table242810341242"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/0.0/-0.0/+inf | -65504.0 | -65504.0 |
| half | -65504.0（MIN） | nan | nan | 0.0 |
| half | -65504.0（MIN） | -inf | -inf | -65504.0 |
| half | 65504.0（MAX） | 65504.0（MAX）/+inf | 65504.0 | 65504.0 |
| half | 65504.0（MAX） | 0.0 | 0.0 | 0.0 |
| half | 65504.0（MAX） | 0.0 | 0.0 | 0.0 |
| half | 65504.0（MAX） | nan | nan | 0.0 |
| half | 65504.0（MAX） | -inf | -inf | -65504.0 |
| half | 0.0 | 0.0/+inf | 0.0 | 0.0 |
| half | 0.0 | 0.0 | 0.0 | 0.0 |
| half | 0.0 | nan | nan | 0.0 |
| half | 0.0 | -inf | -inf | -65504.0 |
| half | -0.0 | -0.0/+inf | -0.0 | -0.0 |
| half | -0.0 | nan | nan | 0.0 |
| half | -0.0 | -inf | -inf | -65504.0 |
| half | nan | nan/+inf/-inf | nan | 0.0 |
| half | +inf | +inf | +inf | 65504.0 |
| half | +inf | -inf | -inf | -65504.0 |
| half | -inf | -inf | -inf | -65504.0 |
| float | -3.4028235e+38 (MIN) | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/0.0/-0.0/+inf | -3.40282E+38 | -3.40282E+38 |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | -3.4028235e+38 (MIN) | -inf | -inf | -inf |
| float | 3.4028235e+38 (MAX) | 3.4028235e+38（MAX）/+inf | 3.40282E+38 | 3.40282E+38 |
| float | 3.4028235e+38 (MAX) | 0.0 | 0.0 | 0.0 |
| float | 3.4028235e+38 (MAX) | 0.0 | 0.0 | 0.0 |
| float | 3.4028235e+38 (MAX) | nan | nan | nan |
| float | 3.4028235e+38 (MAX) | -inf | -inf | -inf |
| float | 0.0 | 0.0/+inf | 0.0 | 0.0 |
| float | 0.0 | 0.0 | 0.0 | 0.0 |
| float | 0.0 | nan | nan | nan |
| float | 0.0 | -inf | -inf | -inf |
| float | -0.0 | -0.0/+inf | -0.0 | -0.0 |
| float | -0.0 | nan | nan | nan |
| float | -0.0 | -inf | -inf | -inf |
| float | nan | nan/+inf/-inf | nan | nan |
| float | +inf | +inf | +inf | +inf |
| float | +inf | -inf | -inf | -inf |
| float | -inf | -inf | -inf | -inf |
| int16_t | -32768（MIN） | -32768（MIN）/32767（MAX） | -32768 | -32768 |
| int16_t | 32767（MAX） | 32767（MAX） | 32767 | 32767 |
| int32_t | -2147483648（MIN） | -2147483648（MIN）/2147483647（MAX） | -2147483648 | -2147483648 |
| int32_t | 2147483647（MAX） | 2147483647（MAX） | 2147483647 | 2147483647 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Muls特殊值/边界值输入的计算结果说明

<a name="table8397142191119"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | -65504.0（MIN） | -65504.0（MIN） | +inf | 65504.0 |
| half | -65504.0（MIN） | 65504.0（MAX） | -inf | -65504.0 |
| half | -65504.0（MIN） | 0.0 | -0.0 | -0.0 |
| half | -65504.0（MIN） | -0.0 | 0.0 | 0.0 |
| half | -65504.0（MIN） | nan | nan | 0.0 |
| half | -65504.0（MIN） | +inf | -inf | -65504.0 |
| half | -65504.0（MIN） | -inf | +inf | 65504.0 |
| half | 65504.0（MAX） | 65504.0（MAX） | +inf | 65504.0 |
| half | 65504.0（MAX） | 0.0 | 0.0 | 0.0 |
| half | 65504.0（MAX） | -0.0 | -0.0 | -0.0 |
| half | 65504.0（MAX） | nan | nan | 0.0 |
| half | 65504.0（MAX） | +inf | +inf | 65504.0 |
| half | 65504.0（MAX） | -inf | -inf | -65504.0 |
| half | 0.0 | 0.0 | 0.0 | 0.0 |
| half | 0.0 | -0.0 | -0.0 | -0.0 |
| half | 0.0 | nan/+inf/-inf | nan | 0.0 |
| half | -0.0 | -0.0 | 0.0 | 0.0 |
| half | -0.0 | nan/+inf/-inf | nan | 0.0 |
| half | nan | nan/+inf/-inf | nan | 0.0 |
| half | +inf | +inf | +inf | 65504.0 |
| half | +inf | -inf | -inf | -65504.0 |
| half | -inf | -inf | +inf | 65504.0 |
| float | -3.4028235e+38 (MIN) | -3.4028235e+38（MIN） | +inf | +inf |
| float | -3.4028235e+38 (MIN) | 3.4028235e+38（MAX） | -inf | -inf |
| float | -3.4028235e+38 (MIN) | 0.0 | -0.0 | -0.0 |
| float | -3.4028235e+38 (MIN) | -0.0 | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | -3.4028235e+38 (MIN) | +inf | -inf | -inf |
| float | -3.4028235e+38 (MIN) | -inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 3.4028235e+38（MAX） | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 0.0 | 0.0 | 0.0 |
| float | 3.4028235e+38 (MAX) | -0.0 | -0.0 | -0.0 |
| float | 3.4028235e+38 (MAX) | nan | nan | nan |
| float | 3.4028235e+38 (MAX) | +inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | -inf | -inf | -inf |
| float | 0.0 | 0.0 | 0.0 | 0.0 |
| float | 0.0 | -0.0 | -0.0 | -0.0 |
| float | 0.0 | nan/+inf/-inf | nan | nan |
| float | -0.0 | 0.0 | -0.0 | -0.0 |
| float | -0.0 | nan/+inf/-inf | nan | nan |
| float | nan | nan/+inf/-inf | nan | nan |
| float | +inf | +inf | +inf | +inf |
| float | +inf | -inf | -inf | -inf |
| float | -inf | -inf | +inf | +inf |
| int16_t | -32768（MIN） | -32768（MIN） | 0 | 32767 |
| int16_t | -32768（MIN） | 32767（MAX） | -32768 | -32768 |
| int16_t | 32767（MAX） | 32767（MAX） | 1 | 32767 |
| int32_t | -2147483648（MIN） | -2147483648（MIN） | 0 | 2147483647 |
| int32_t | -2147483648（MIN） | 2147483647（MAX） | -2147483648 | -2147483648 |
| int32_t | 2147483647（MAX） | 2147483647（MAX） | 1 | 2147483647 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Maxs特殊值/边界值输入的计算结果说明

<a name="table149066456147"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | -65504.0（MIN） | -65504.0（MIN）/-inf | -65504.0 | -65504.0 |
| half | -65504.0（MIN） | 65504.0（MAX） | 65504.0 | 65504.0 |
| half | -65504.0（MIN） | 0.0 | 0.0 | 0.0 |
| half | -65504.0（MIN） | 0.0 | 0.0 | 0.0 |
| half | -65504.0（MIN） | nan | nan | 0.0 |
| half | -65504.0（MIN） | +inf | +inf | 65504.0 |
| half | 65504.0（MAX） | 65504.0（MAX）/0.0/-0.0/-inf | 65504.0 | 65504.0 |
| half | 65504.0（MAX） | nan | nan | 0.0 |
| half | 65504.0（MAX） | +inf | +inf | 65504.0 |
| half | 0.0 | 0.0/-0.0/-inf | 0.0 | 0.0 |
| half | 0.0 | nan | nan | 0.0 |
| half | 0.0 | +inf | +inf | 65504.0 |
| half | -0.0 | -0.0/-inf | -0.0 | -0.0 |
| half | -0.0 | nan | nan | 0.0 |
| half | -0.0 | +inf | +inf | 65504.0 |
| half | nan | nan/+inf/-inf | nan | 0.0 |
| half | +inf | +inf/-inf | +inf | 65504.0 |
| half | -inf | -inf | -inf | -65504.0 |
| float | -3.4028235e+38 (MIN) | -3.4028235e+38（MIN）/-inf | -3.40282E+38 | -3.40282E+38 |
| float | -3.4028235e+38 (MIN) | 3.4028235e+38（MAX） | 3.40282E+38 | 3.40282E+38 |
| float | -3.4028235e+38 (MIN) | 0.0 | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | 0.0 | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | -3.4028235e+38 (MIN) | +inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 3.4028235e+38（MAX）/0.0/-0.0/-inf | 3.40282E+38 | 3.40282E+38 |
| float | 3.4028235e+38 (MAX) | nan | nan | nan |
| float | 3.4028235e+38 (MAX) | +inf | +inf | +inf |
| float | 0.0 | 0.0/-0.0/-inf | 0.0 | 0.0 |
| float | 0.0 | nan | nan | nan |
| float | 0.0 | +inf | +inf | +inf |
| float | -0.0 | -0.0/-inf | -0.0 | -0.0 |
| float | -0.0 | nan | nan | nan |
| float | -0.0 | +inf | +inf | +inf |
| float | nan | nan/+inf/-inf | nan | nan |
| float | +inf | +inf/-inf | +inf | +inf |
| float | -inf | -inf | -inf | -inf |
| int16_t | -32768（MIN） | -32768（MIN） | -32768 | -32768 |
| int16_t | -32768（MIN） | 32767（MAX） | 32767 | 32767 |
| int16_t | 32767（MAX） | 32767（MAX） | 32767 | 32767 |
| int32_t | -2147483648（MIN） | -2147483648（MIN） | -2147483648 | -2147483648 |
| int32_t | -2147483648（MIN） | 2147483647（MAX） | 2147483647 | 2147483647 |
| int32_t | 2147483647（MAX） | 2147483647（MAX） | 2147483647 | 2147483647 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Mins特殊值/边界值输入的计算结果说明

<a name="table195381845171710"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/0.0/-0.0/+inf | -65504.0 | -65504.0 |
| half | -65504.0（MIN） | nan | nan | 0.0 |
| half | -65504.0（MIN） | -inf | -inf | -65504.0 |
| half | 65504.0（MAX） | 65504.0（MAX）/+inf | 65504.0 | 65504.0 |
| half | 65504.0（MAX） | 0.0 | 0.0 | 0.0 |
| half | 65504.0（MAX） | 0.0 | 0.0 | 0.0 |
| half | 65504.0（MAX） | nan | nan | 0.0 |
| half | 65504.0（MAX） | -inf | -inf | -65504.0 |
| half | 0.0 | 0.0/+inf | 0.0 | 0.0 |
| half | 0.0 | 0.0 | 0.0 | 0.0 |
| half | 0.0 | nan | nan | 0.0 |
| half | 0.0 | -inf | -inf | -65504.0 |
| half | -0.0 | -0.0/+inf | -0.0 | -0.0 |
| half | -0.0 | nan | nan | 0.0 |
| half | -0.0 | -inf | -inf | -65504.0 |
| half | nan | nan/+inf/-inf | nan | 0.0 |
| half | +inf | +inf | +inf | 65504.0 |
| half | +inf | -inf | -inf | -65504.0 |
| half | -inf | -inf | -inf | -65504.0 |
| float | -3.4028235e+38 (MIN) | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/0.0/-0.0/+inf | -3.40282E+38 | -3.40282E+38 |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | -3.4028235e+38 (MIN) | -inf | -inf | -inf |
| float | 3.4028235e+38 (MAX) | 3.4028235e+38（MAX）/+inf | 3.4e+38 | 3.4e+38 |
| float | 3.4028235e+38 (MAX) | 0.0 | 0.0 | 0.0 |
| float | 3.4028235e+38 (MAX) | 0.0 | 0.0 | 0.0 |
| float | 3.4028235e+38 (MAX) | nan | nan | nan |
| float | 3.4028235e+38 (MAX) | -inf | -inf | -inf |
| float | 0.0 | 0.0/+inf | 0.0 | 0.0 |
| float | 0.0 | 0.0 | 0.0 | 0.0 |
| float | 0.0 | nan | nan | nan |
| float | 0.0 | -inf | -inf | -inf |
| float | -0.0 | -0.0/+inf | -0.0 | -0.0 |
| float | -0.0 | nan | nan | nan |
| float | -0.0 | -inf | -inf | -inf |
| float | nan | nan/+inf/-inf | nan | nan |
| float | +inf | +inf | +inf | +inf |
| float | +inf | -inf | -inf | -inf |
| float | -inf | -inf | -inf | -inf |
| int16_t | -32768（MIN） | -32768（MIN）/32767（MAX） | -32768 | -32768 |
| int16_t | 32767（MAX） | 32767（MAX） | 32767 | 32767 |
| int32_t | -2147483648（MIN） | -2147483648（MIN）/2147483647（MAX） | -2147483648 | -2147483648 |
| int32_t | 2147483647（MAX） | 2147483647（MAX） | 2147483647 | 2147483647 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** LeakyRelu特殊值/边界值输入的计算结果说明

<a name="table163011385209"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | -65504.0（MIN） | -65504.0（MIN） | +inf | 65504.0 |
| half | -65504.0（MIN） | 65504.0（MAX） | -inf | -65504.0 |
| half | -65504.0（MIN） | 0.0 | 0.0 | 0.0 |
| half | -65504.0（MIN） | 0.0 | 0.0 | 0.0 |
| half | -65504.0（MIN） | nan | nan | 0.0 |
| half | -65504.0（MIN） | +inf | -inf | -65504.0 |
| half | -65504.0（MIN） | -inf | +inf | 65504.0 |
| half | 65504.0（MAX） | -65504.0（MIN）/65504.0（MAX）/0.0/-0.0/nan/+inf/-inf | 65504.0 | 65504.0 |
| half | 0.0 | -65504.0（MIN）/65504.0（MAX）/0.0/-0.0/nan/+inf/-inf | 0.0 | 0.0 |
| half | -0.0 | -65504.0（MIN）/-0.0 | 0.0 | 0.0 |
| half | -0.0 | 65504.0（MAX）/0.0 | 0.0 | 0.0 |
| half | -0.0 | nan/+inf/-inf | nan | 0.0 |
| half | nan | -65504.0（MIN）/65504.0（MAX）/0.0/-0.0/nan/+inf/-inf | nan | 0.0 |
| half | +inf | -65504.0（MIN）/65504.0（MAX）/0.0/-0.0/nan/+inf/-inf | +inf | 65504.0 |
| half | -inf | -65504.0（MIN）/-inf | +inf | 65504.0 |
| half | -inf | 65504.0（MAX）/+inf | -inf | -65504.0 |
| half | -inf | 0.0/-0.0/nan | nan | 0.0 |
| float | -3.4028235e+38 (MIN) | -3.4028235e+38（MIN） | +inf | +inf |
| float | -3.4028235e+38 (MIN) | 3.4028235e+38（MAX） | -inf | -inf |
| float | -3.4028235e+38 (MIN) | 0.0 | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | 0.0 | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | -3.4028235e+38 (MIN) | +inf | -inf | -inf |
| float | -3.4028235e+38 (MIN) | -inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/0.0/-0.0/nan/+inf/-inf | 3.4e+38 | 3.4e+38 |
| float | 0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/0.0/-0.0/nan/+inf/-inf | 0.0 | 0.0 |
| float | -0.0 | -3.4028235e+38（MIN）/-0.0 | 0.0 | 0.0 |
| float | -0.0 | 3.4028235e+38（MAX）/0.0 | 0.0 | 0.0 |
| float | -0.0 | nan/+inf/-inf | nan | nan |
| float | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/0.0/-0.0/nan/+inf/-inf | nan | nan |
| float | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/0.0/-0.0/nan/+inf/-inf | +inf | +inf |
| float | -inf | -3.4028235e+38（MIN）/-inf | +inf | +inf |
| float | -inf | 3.4028235e+38（MAX）/+inf | -inf | -inf |
| float | -inf | 0.0/-0.0/nan | nan | nan |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

## 复合计算

注：下表中的MAX/MIN对应操作数对应数据类型下的最大值和最小值。

**表** Axpy特殊值/边界值输入的计算结果说明

<a name="table1819218568247"></a>

注：下表中的MAX/MIN对应操作数对应数据类型下的最大值和最小值。

| src/dst的数据类型 | src取值/scalarValue取值 | dst取值 | dst取值<br>（INF/NAN模式） | dst取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | +0/+0<br>-0/-0<br>+0/MAX<br>-0/MIN | +0.0 | +0 | +0.0 |
| half | +0/+0<br>-0/-0<br>+0/MAX<br>-0/MIN | -0.0 | +0.0 | +0 |
| half | +0/+0<br>-0/-0<br>+0/MAX<br>-0/MIN | +inf | +inf | MAX |
| half | +0/+0<br>-0/-0<br>+0/MAX<br>-0/MIN | -inf | -inf | MIN |
| half | +0/+0<br>-0/-0<br>+0/MAX<br>-0/MIN | MAX | MAX | MAX |
| half | +0/+0<br>-0/-0<br>+0/MAX<br>-0/MIN | MIN | MIN | MIN |
| half | +0/+0<br>-0/-0<br>+0/MAX<br>-0/MIN | nan | nan | +0.0 |
| half | +0/MIN<br>-0/MAX<br>+0/-0<br>-0/+0 | +0.0 | +0 | +0.0 |
| half | +0/MIN<br>-0/MAX<br>+0/-0<br>-0/+0 | -0.0 | -0.0 | -0.0 |
| half | +0/MIN<br>-0/MAX<br>+0/-0<br>-0/+0 | +inf | +inf | MAX |
| half | +0/MIN<br>-0/MAX<br>+0/-0<br>-0/+0 | -inf | -inf | MIN |
| half | +0/MIN<br>-0/MAX<br>+0/-0<br>-0/+0 | MAX | MAX | MAX |
| half | +0/MIN<br>-0/MAX<br>+0/-0<br>-0/+0 | MIN | MIN | MIN |
| half | +0/MIN<br>-0/MAX<br>+0/-0<br>-0/+0 | nan | nan | +0.0 |
| half | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | +0.0 | +inf | MAX |
| half | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | -0.0 | +inf | MAX |
| half | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | +inf | +inf | MAX |
| half | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | -inf | nan | +0.0 |
| half | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | MAX | +inf | MAX |
| half | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | MIN | +inf | MAX |
| half | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | nan | nan | +0.0 |
| half | MAX/MAX<br>MIN/MIN | +0.0 | +inf | MAX |
| half | MAX/MAX<br>MIN/MIN | -0.0 | +inf | MAX |
| half | MAX/MAX<br>MIN/MIN | +inf | +inf | MAX |
| half | MAX/MAX<br>MIN/MIN | -inf | -inf | MIN |
| half | MAX/MAX<br>MIN/MIN | MAX | +inf | MAX |
| half | MAX/MAX<br>MIN/MIN | MIN | +inf | MAX |
| half | MAX/MAX<br>MIN/MIN | nan | nan | +0.0 |
| half | MAX/MIN<br>MIN/MAX | +0.0 | -inf | MIN |
| half | MAX/MIN<br>MIN/MAX | -0.0 | -inf | MIN |
| half | MAX/MIN<br>MIN/MAX | +inf | +inf | MAX |
| half | MAX/MIN<br>MIN/MAX | -inf | -inf | MIN |
| half | MAX/MIN<br>MIN/MAX | MAX | -inf | MIN |
| half | MAX/MIN<br>MIN/MAX | MIN | -inf | MIN |
| half | MAX/MIN<br>MIN/MAX | nan | nan | +0.0 |
| half | MAX/-inf<br>MIN/+inf<br>+inf/-inf | +0.0 | -inf | MIN |
| half | MAX/-inf<br>MIN/+inf<br>+inf/-inf | -0.0 | -inf | MIN |
| half | MAX/-inf<br>MIN/+inf<br>+inf/-inf | +inf | nan | +0.0 |
| half | MAX/-inf<br>MIN/+inf<br>+inf/-inf | -inf | -inf | MIN |
| half | MAX/-inf<br>MIN/+inf<br>+inf/-inf | MAX | -inf | MIN |
| half | MAX/-inf<br>MIN/+inf<br>+inf/-inf | MIN | -inf | MIN |
| half | MAX/-inf<br>MIN/+inf<br>+inf/-inf | nan | nan | +0.0 |
| half | nan/任意值<br>+0/+inf<br>+0/-inf<br>+0/nan<br>-0/+inf<br>-0/-inf<br>-0/nan | +0.0 | nan | +0.0 |
| half | nan/任意值<br>+0/+inf<br>+0/-inf<br>+0/nan<br>-0/+inf<br>-0/-inf<br>-0/nan | -0.0 | nan | +0.0 |
| half | nan/任意值<br>+0/+inf<br>+0/-inf<br>+0/nan<br>-0/+inf<br>-0/-inf<br>-0/nan | +inf | nan | +0.0 |
| half | nan/任意值<br>+0/+inf<br>+0/-inf<br>+0/nan<br>-0/+inf<br>-0/-inf<br>-0/nan | -inf | nan | +0.0 |
| half | nan/任意值<br>+0/+inf<br>+0/-inf<br>+0/nan<br>-0/+inf<br>-0/-inf<br>-0/nan | MAX | nan | +0.0 |
| half | nan/任意值<br>+0/+inf<br>+0/-inf<br>+0/nan<br>-0/+inf<br>-0/-inf<br>-0/nan | MIN | nan | +0.0 |
| half | nan/任意值<br>+0/+inf<br>+0/-inf<br>+0/nan<br>-0/+inf<br>-0/-inf<br>-0/nan | nan | nan | +0.0 |
| float | -0/MIN<br>+0/+0<br>+0/MAX<br>-0/-0 | +0.0 | +0 | +0.0 |
| float | -0/MIN<br>+0/+0<br>+0/MAX<br>-0/-0 | -0.0 | +0.0 | +0 |
| float | -0/MIN<br>+0/+0<br>+0/MAX<br>-0/-0 | +inf | +inf | +inf |
| float | -0/MIN<br>+0/+0<br>+0/MAX<br>-0/-0 | -inf | -inf | -inf |
| float | -0/MIN<br>+0/+0<br>+0/MAX<br>-0/-0 | MAX | MAX | MAX |
| float | -0/MIN<br>+0/+0<br>+0/MAX<br>-0/-0 | MIN | MIN | MIN |
| float | -0/MIN<br>+0/+0<br>+0/MAX<br>-0/-0 | nan | nan | nan |
| float | -0/MAX<br>+0/-0<br>+0/MIN | +0.0 | +0 | +0.0 |
| float | -0/MAX<br>+0/-0<br>+0/MIN | -0.0 | -0.0 | -0.0 |
| float | -0/MAX<br>+0/-0<br>+0/MIN | +inf | +inf | +inf |
| float | -0/MAX<br>+0/-0<br>+0/MIN | -inf | -inf | -inf |
| float | -0/MAX<br>+0/-0<br>+0/MIN | MAX | MAX | MAX |
| float | -0/MAX<br>+0/-0<br>+0/MIN | MIN | MIN | MIN |
| float | -0/MAX<br>+0/-0<br>+0/MIN | nan | nan | nan |
| float | +inf/+inf<br>+inf/MAX<br>-inf/MIN<br>-inf/-inf | +0.0 | +inf | +inf |
| float | +inf/+inf<br>+inf/MAX<br>-inf/MIN<br>-inf/-inf | -0.0 | +inf | +inf |
| float | +inf/+inf<br>+inf/MAX<br>-inf/MIN<br>-inf/-inf | +inf | +inf | +inf |
| float | +inf/+inf<br>+inf/MAX<br>-inf/MIN<br>-inf/-inf | -inf | nan | nan |
| float | +inf/+inf<br>+inf/MAX<br>-inf/MIN<br>-inf/-inf | MAX | +inf | +inf |
| float | +inf/+inf<br>+inf/MAX<br>-inf/MIN<br>-inf/-inf | MIN | +inf | +inf |
| float | +inf/+inf<br>+inf/MAX<br>-inf/MIN<br>-inf/-inf | nan | nan | nan |
| float | +inf/-inf<br>+inf/MIN<br>-inf/MAX | +0.0 | -inf | -inf |
| float | +inf/-inf<br>+inf/MIN<br>-inf/MAX | -0.0 | -inf | -inf |
| float | +inf/-inf<br>+inf/MIN<br>-inf/MAX | +inf | nan | nan |
| float | +inf/-inf<br>+inf/MIN<br>-inf/MAX | -inf | -inf | -inf |
| float | +inf/-inf<br>+inf/MIN<br>-inf/MAX | MAX | -inf | -inf |
| float | +inf/-inf<br>+inf/MIN<br>-inf/MAX | MIN | -inf | -inf |
| float | +inf/-inf<br>+inf/MIN<br>-inf/MAX | nan | nan | nan |
| float | MAX/MAX<br>MIN/MIN | +0.0 | +inf | +inf |
| float | MAX/MAX<br>MIN/MIN | -0.0 | +inf | +inf |
| float | MAX/MAX<br>MIN/MIN | +inf | +inf | +inf |
| float | MAX/MAX<br>MIN/MIN | -inf | -inf | -inf |
| float | MAX/MAX<br>MIN/MIN | MAX | +inf | +inf |
| float | MAX/MAX<br>MIN/MIN | MIN | +inf | +inf |
| float | MAX/MAX<br>MIN/MIN | nan | nan | nan |
| float | MAX/MIN | +0.0 | -inf | -inf |
| float | MAX/MIN | -0.0 | -inf | -inf |
| float | MAX/MIN | +inf | +inf | +inf |
| float | MAX/MIN | -inf | -inf | -inf |
| float | MAX/MIN | MAX | -inf | -inf |
| float | MAX/MIN | MIN | -inf | -inf |
| float | MAX/MIN | nan | nan | nan |
| float | nan/任意值<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | +0.0 | nan | nan |
| float | nan/任意值<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | -0.0 | nan | nan |
| float | nan/任意值<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | +inf | nan | nan |
| float | nan/任意值<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | -inf | nan | nan |
| float | nan/任意值<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | MAX | nan | nan |
| float | nan/任意值<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | MIN | nan | nan |
| float | nan/任意值<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | nan | nan | nan |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** AbsSub特殊值/边界值输入的计算结果说明

<a name="table13182948124817"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | -65504.0（MIN） | -65504.0（MIN） | 0.0 | 0.0 |
| half | -65504.0（MIN） | 65504.0（MAX） | +inf | 65504.0 |
| half | -65504.0（MIN） | 0.0/-0.0 | 65504.0 | 65504.0 |
| half | -65504.0（MIN） | nan | nan | 0.0 |
| half | -65504.0（MIN） | +inf/-inf | +inf | 65504.0 |
| half | 65504.0（MAX） | 65504.0（MAX） | 0.0 | 0.0 |
| half | 65504.0（MAX） | 0.0/-0.0 | 65504.0 | 65504.0 |
| half | 65504.0（MAX） | nan | nan | 0.0 |
| half | 65504.0（MAX） | -inf/+inf | +inf | 65504.0 |
| half | 0.0 | 0.0/-0.0 | 0.0 | 0.0 |
| half | 0.0 | nan | nan | 0.0 |
| half | 0.0 | +inf/-inf | +inf | 65504.0 |
| half | -0.0 | 0.0/-0.0 | 0.0 | 0.0 |
| half | -0.0 | nan | nan | 0.0 |
| half | -0.0 | +inf/-inf | +inf | 65504.0 |
| half | nan | nan/+inf/-inf | nan | 0.0 |
| half | +inf | +inf | nan | 0.0 |
| half | +inf | -inf | +inf | 65504.0 |
| half | -inf | -inf | nan | 0.0 |
| float | -3.4028235e+38 (MIN) | -3.4028235e+38（MIN） | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | 3.4028235e+38（MAX） | +inf | +inf |
| float | -3.4028235e+38 (MIN) | 0.0/-0.0 | MAX | MAX |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | -3.4028235e+38 (MIN) | +inf/-inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 3.4028235e+38（MAX） | 0.0 | 0.0 |
| float | 3.4028235e+38 (MAX) | 0.0/-0.0 | 3.40282E+38 | 3.40282E+38 |
| float | 3.4028235e+38 (MAX) | nan | nan | nan |
| float | 3.4028235e+38 (MAX) | -inf/+inf | +inf | +inf |
| float | 0.0 | 0.0/-0.0 | 0.0 | 0.0 |
| float | 0.0 | nan | nan | nan |
| float | 0.0 | +inf/-inf | +inf | +inf |
| float | -0.0 | 0.0/-0.0 | 0.0 | 0.0 |
| float | -0.0 | nan | nan | nan |
| float | -0.0 | +inf | +inf | +inf |
| float | -0.0 | -inf | -inf | -inf |
| float | nan | nan/+inf/-inf | nan | nan |
| float | +inf | +inf | nan | nan |
| float | +inf | -inf | +inf | +inf |
| float | -inf | -inf | nan | nan |
| int64_t | -9223372036854775808（MIN） | -9223372036854775808（MIN） | 0 | 0 |
| int64_t | -9223372036854775808（MIN） | 9223372036854775808（MAX） | 1 | 1 |
| int64_t | 9223372036854775808（MAX） | 9223372036854775808（MAX） | 0 | 0 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。
<!-- npu="950" id3 -->
**表** ExpSub特殊值/边界值输入的计算结果说明（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

<a name="table9246161118410"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half/float | -65504.0（MIN） | -65504.0（MIN） | 1 | 1 |
| half/float | -65504.0（MIN） | 65504.0（MAX）/0.0/-0.0/+inf | 0.0 | 0.0 |
| half/float | -65504.0（MIN） | nan | nan | nan |
| half/float | -65504.0（MIN） | -inf | -inf | -inf |
| half/float | 65504.0（MAX） | 65504.0（MAX） | 1 | 1 |
| half/float | 65504.0（MAX） | 0.0/-0.0/-3.4028235e+38（MIN）/-inf | +inf | +inf |
| half/float | 65504.0（MAX） | nan | nan | nan |
| half/float | 65504.0（MAX） | +inf | 0.0 | 0.0 |
| half/float | 0.0/-0.0 | 3.4028235e+38（MAX）/+inf | 0.0 | 0.0 |
| half/float | 0.0/-0.0 | 0.0/-0.0 | 1 | 1 |
| half/float | 0.0/-0.0 | nan | nan | nan |
| half/float | 0.0/-0.0 | -3.4028235e+38（MIN）/-inf | +inf | +inf |
| half/float | nan | nan/+inf/-inf/0/-0/max/min | nan | nan |
| half/float | +inf | -inf/0/-0/max/min | +inf | +inf |
| half/float | +inf | nan/+inf | nan | nan |
| half/float | -inf | +inf/-inf/0/-0/max/min | 0.0 | 0.0 |
| half/float | -inf | nan | nan | nan |
<!-- end id3 -->

<!-- npu="960" id4 -->
**表** ExpSub特殊值/边界值输入的计算结果说明（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

<a name="table9246161118411"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half/float | -65504.0（MIN） | -65504.0（MIN） | 1 | 1 |
| half/float | -65504.0（MIN） | 65504.0（MAX）/0.0/-0.0/+inf | 0.0 | 0.0 |
| half/float | -65504.0（MIN） | nan | nan | nan |
| half/float | -65504.0（MIN） | -inf | -inf | -inf |
| half/float | 65504.0（MAX） | 65504.0（MAX） | 1 | 1 |
| half/float | 65504.0（MAX） | 0.0/-0.0/-3.4028235e+38（MIN）/-inf | +inf | +inf |
| half/float | 65504.0（MAX） | nan | nan | nan |
| half/float | 65504.0（MAX） | +inf | 0.0 | 0.0 |
| half/float | 0.0/-0.0 | 3.4028235e+38（MAX）/+inf | 0.0 | 0.0 |
| half/float | 0.0/-0.0 | 0.0/-0.0 | 1 | 1 |
| half/float | 0.0/-0.0 | nan | nan | nan |
| half/float | 0.0/-0.0 | -3.4028235e+38（MIN）/-inf | +inf | +inf |
| half/float | nan | nan/+inf/-inf/0/-0/max/min | nan | nan |
| half/float | +inf | -inf/0/-0/max/min | +inf | +inf |
| half/float | +inf | nan/+inf | nan | nan |
| half/float | -inf | +inf/-inf/0/-0/max/min | 0.0 | 0.0 |
| half/float | -inf | nan | nan | nan |
| half | -65504.0（MIN） | -65504.0（MIN） | 1 | 1 |
| half | -65504.0（MIN） | 65504.0（MAX）/0.0/-0.0/+inf | 0.0 | 0.0 |
| half | -65504.0（MIN） | nan | nan | 1 |
| half | -65504.0（MIN） | -inf | +inf | 65504.0 |
| half | 65504.0（MAX） | 65504.0（MAX） | 1 | 1 |
| half | 65504.0（MAX） | 0.0/-0.0/-65504.0（MIN）/-inf | +inf | 65504.0 |
| half | 65504.0（MAX） | nan | nan | 1 |
| half | 65504.0（MAX） | +inf | 0.0 | 0.0 |
| half | 0.0/-0.0 | 65504.0（MAX）/+inf | 0.0 | 0.0 |
| half | 0.0/-0.0 | 0.0/-0.0 | 1 | 1 |
| half | 0.0/-0.0 | nan | nan | 1 |
| half | 0.0/-0.0 | -65504.0（MIN）/-inf | +inf | 65504.0 |
| half | nan | nan/+inf/-inf/0/-0/max/min | nan | 1 |
| half | +inf | -inf/0/-0/max/min | +inf | 65504.0 |
| half | +inf | nan/+inf | nan | 1 |
| half | -inf | +inf/0/-0/max/min | 0.0 | 0.0 |
| half | -inf | -inf | nan | 1 |
| half | -inf | nan | nan | 1 |
| float | -3.4028235e+38 (MIN) | -3.4028235e+38（MIN） | 1 | 1 |
| float | -3.4028235e+38 (MIN) | 3.4028235e+38（MAX）/0.0/-0.0/+inf | 0.0 | 0.0 |
| float | -3.4028235e+38 (MIN) | nan | nan | nan |
| float | -3.4028235e+38 (MIN) | -inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | 3.4028235e+38（MAX） | 1 | 1 |
| float | 3.4028235e+38 (MAX) | 0.0/-0.0/-3.4028235e+38（MIN）/-inf | +inf | +inf |
| float | 3.4028235e+38 (MAX) | nan | nan | nan |
| float | 3.4028235e+38 (MAX) | +inf | 0.0 | 0.0 |
| float | 0.0/-0.0 | 3.4028235e+38（MAX）/+inf | 0.0 | 0.0 |
| float | 0.0/-0.0 | 0.0/-0.0 | 1 | 1 |
| float | 0.0/-0.0 | nan | nan | nan |
| float | 0.0/-0.0 | -3.4028235e+38（MIN）/-inf | +inf | +inf |
| float | nan | nan/+inf/-inf/0/-0/max/min | nan | nan |
| float | +inf | +inf/nan | nan | nan |
| float | +inf | -inf/0/-0/max/min | 0.0 | 0.0 |
| float | -inf | +inf/-inf/0/-0/max/min | 0.0 | 0.0 |
| float | -inf | nan | nan | nan |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。
<!-- end id4 -->
**表** MulDstAdd特殊值/边界值输入的计算结果说明

<a name="table0741155811341"></a>

注：下表中的MAX/MIN对应操作数对应数据类型下的最大值和最小值。

| src/dst的数据类型 | src0取值/src1取值 | dst取值 | dst取值<br>（INF/NAN模式） | dst取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| float | +0/+0<br>-0/+0 | +0/-0/MAX/MIN | +0.0 | +0 |
| float | +0/+0<br>-0/+0 | nan/+inf/-inf | nan | nan |
| float | +0/-0 | +0/MAX | +0.0 | +0 |
| float | +0/-0 | -0/MIN | -0.0 | -0.0 |
| float | +0/-0 | nan/+inf/-inf | nan | nan |
| float | -0/-0 | +0/MAX | -0.0 | -0.0 |
| float | -0/-0 | -0/MIN | +0.0 | +0 |
| float | -0/-0 | nan/+inf/-inf | nan | nan |
| float | -0/MAX<br>+0/MAX | +0/-0/MAX/MIN | MAX | MAX |
| float | -0/MAX<br>+0/MAX | nan/+inf/-inf | nan | nan |
| float | -0/MIN<br>+0/MIN | +0/-0/MAX/MIN | MIN | MIN |
| float | -0/MIN<br>+0/MIN | nan/+inf/-inf | nan | nan |
| float | +0/+inf<br>-0/+inf | +0/-0/MAX/MIN | +inf | +inf |
| float | +0/+inf<br>-0/+inf | nan/+inf/-inf | nan | nan |
| float | +0/-inf<br>-0/-inf | +0/-0/MAX/MIN | -inf | -inf |
| float | +0/-inf<br>-0/-inf | nan/+inf/-inf | nan | nan |
| float | MAX/+inf | +0/-0/MAX/MIN/+inf | +inf | +inf |
| float | MAX/+inf | -inf/nan | nan | nan |
| float | MIN/+inf | +0/-0/MAX/MIN/-inf | +inf | +inf |
| float | MIN/+inf | +inf/nan | nan | nan |
| float | MAX/-inf | +0/-0/MAX/MIN/-inf | -inf | -inf |
| float | MAX/-inf | +inf/nan | nan | nan |
| float | MIN/-inf | +0/-0/MAX/MIN/+inf | -inf | -inf |
| float | MIN/-inf | -inf/nan | nan | nan |
| float | MAX/+0 | MAX/+inf | +inf | +inf |
| float | MAX/+0 | +0/-0 | +0.0 | +0 |
| float | MAX/+0 | MIN/-inf | -inf | -inf |
| float | MAX/+0 | nan | nan | nan |
| float | MIN/+0 | MAX/+inf | -inf | -inf |
| float | MIN/+0 | +0/-0 | +0.0 | +0 |
| float | MIN/+0 | MIN/-inf | +inf | +inf |
| float | MIN/+0 | nan | nan | nan |
| float | MAX/-0 | MAX/+inf | +inf | +inf |
| float | MAX/-0 | MIN/-inf | -inf | -inf |
| float | MAX/-0 | +0.0 | +0 | +0.0 |
| float | MAX/-0 | -0.0 | -0.0 | -0.0 |
| float | MAX/-0 | nan | nan | nan |
| float | MIN/-0 | MAX/+inf | +inf | +inf |
| float | MIN/-0 | MIN/-inf | -inf | -inf |
| float | MIN/-0 | +0.0 | -0.0 | -0.0 |
| float | MIN/-0 | -0.0 | +0.0 | +0 |
| float | MIN/-0 | nan | nan | nan |
| float | MAX/MAX | MAX/+inf | +inf | +inf |
| float | MAX/MAX | MIN/-inf | -inf | -inf |
| float | MAX/MAX | +0/-0 | MAX | MAX |
| float | MAX/MAX | nan | nan | nan |
| float | MIN/MIN | MAX/+inf | -inf | -inf |
| float | MIN/MIN | MIN/-inf | +inf | +inf |
| float | MIN/MIN | +0/-0 | MAX | MAX |
| float | MIN/MIN | nan | nan | nan |
| float | MAX/MIN | MAX/+inf | +inf | +inf |
| float | MAX/MIN | MIN/-inf | -inf | -inf |
| float | MAX/MIN | +0/-0 | MIN | MIN |
| float | MAX/MIN | nan | nan | nan |
| float | MIN/MAX | MAX/+inf | -inf | -inf |
| float | MIN/MAX | MIN/-inf | +inf | +inf |
| float | MIN/MAX | +0/-0 | MAX | MAX |
| float | MIN/MAX | nan | nan | nan |
| float | +inf/+inf | MAX/+inf | +inf | +inf |
| float | +inf/+inf | MIN/-inf/0/-0/-inf/nan | nan | nan |
| float | -inf/+inf | MIN/-inf | +inf | +inf |
| float | -inf/+inf | MAX/+inf/0/-0/-inf/nan | nan | nan |
| float | +inf/-inf | MIN/-inf | -inf | -inf |
| float | +inf/-inf | MAX/+inf/0/-0/-inf/nan | nan | nan |
| float | -inf/-inf | MAX/+inf | -inf | -inf |
| float | -inf/-inf | MIN/-inf/0/-0/-inf/nan | nan | nan |
| float | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN | MAX/+inf | +inf | +inf |
| float | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN | MIN/-inf | -inf | -inf |
| float | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN | nan/+0/-0 | nan | nan |
| float | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN | MAX/+inf | -inf | -inf |
| float | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN | MIN/-inf | +inf | +inf |
| float | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN | nan/+0/-0 | nan | nan |
| float | nan/任意值 | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| half | +0/+0<br>-0/+0 | +0/-0/MAX/MIN | +0.0 | +0 |
| half | +0/+0<br>-0/+0 | nan/+inf/-inf | nan | +0.0 |
| half | +0/-0 | +0/MAX | +0.0 | +0 |
| half | +0/-0 | -0/MIN | -0.0 | -0.0 |
| half | +0/-0 | nan/+inf/-inf | nan | +0.0 |
| half | -0/-0 | +0/MAX | -0.0 | -0.0 |
| half | -0/-0 | -0/MIN | +0.0 | +0 |
| half | -0/-0 | nan/+inf/-inf | nan | +0.0 |
| half | -0/MAX<br>+0/MAX | +0/-0/MAX/MIN | MAX | MAX |
| half | -0/MAX<br>+0/MAX | nan/+inf/-inf | nan | +0.0 |
| half | -0/MIN<br>+0/MIN | +0/-0/MAX/MIN | MIN | MIN |
| half | -0/MIN<br>+0/MIN | nan/+inf/-inf | nan | +0.0 |
| half | +0/+inf<br>-0/+inf | +0/-0/MAX/MIN | +inf | MAX |
| half | +0/+inf<br>-0/+inf | nan/+inf/-inf | nan | +0.0 |
| half | +0/-inf<br>-0/-inf | +0/-0/MAX/MIN | -inf | MIN |
| half | +0/-inf<br>-0/-inf | nan/+inf/-inf | nan | +0.0 |
| half | MAX/+inf | +0/-0/MAX/MIN/+inf | +inf | MAX |
| half | MAX/+inf | -inf/nan | nan | +0.0 |
| half | MIN/+inf | +0/-0/MAX/MIN/-inf | +inf | MAX |
| half | MIN/+inf | +inf/nan | nan | +0.0 |
| half | MAX/-inf | +0/-0/MAX/MIN/-inf | -inf | MIN |
| half | MAX/-inf | +inf/nan | nan | +0.0 |
| half | MIN/-inf | +0/-0/MAX/MIN/+inf | -inf | MIN |
| half | MIN/-inf | -inf/nan | nan | +0.0 |
| half | MAX/+0 | MAX/+inf | +inf | MAX |
| half | MAX/+0 | +0/-0 | +0.0 | +0 |
| half | MAX/+0 | MIN/-inf | -inf | MIN |
| half | MAX/+0 | nan | nan | +0.0 |
| half | MIN/+0 | MAX/+inf | -inf | MIN |
| half | MIN/+0 | +0/-0 | +0.0 | +0 |
| half | MIN/+0 | MIN/-inf | +inf | MAX |
| half | MIN/+0 | nan | nan | +0.0 |
| half | MAX/-0 | MAX/+inf | +inf | MAX |
| half | MAX/-0 | MIN/-inf | -inf | MIN |
| half | MAX/-0 | +0.0 | +0 | +0.0 |
| half | MAX/-0 | -0.0 | -0.0 | -0.0 |
| half | MAX/-0 | nan | nan | +0.0 |
| half | MIN/-0 | MAX/+inf | +inf | MAX |
| half | MIN/-0 | MIN/-inf | -inf | MIN |
| half | MIN/-0 | +0.0 | -0.0 | -0.0 |
| half | MIN/-0 | -0.0 | +0.0 | +0 |
| half | MIN/-0 | nan | nan | +0.0 |
| half | MAX/MAX | MAX/+inf | +inf | MAX |
| half | MAX/MAX | MIN/-inf | -inf | MIN |
| half | MAX/MAX | +0/-0 | MAX | MAX |
| half | MAX/MAX | nan | nan | +0.0 |
| half | MIN/MIN | MAX/+inf | -inf | MIN |
| half | MIN/MIN | MIN/-inf | +inf | MAX |
| half | MIN/MIN | +0/-0 | MAX | MAX |
| half | MIN/MIN | nan | nan | +0.0 |
| half | MAX/MIN | MAX/+inf | +inf | MAX |
| half | MAX/MIN | MIN/-inf | -inf | MIN |
| half | MAX/MIN | +0/-0 | MIN | MIN |
| half | MAX/MIN | nan | nan | +0.0 |
| half | MIN/MAX | MAX/+inf | -inf | MIN |
| half | MIN/MAX | MIN/-inf | +inf | MAX |
| half | MIN/MAX | +0/-0 | MAX | MAX |
| half | MIN/MAX | nan | nan | +0.0 |
| half | +inf/+inf | MAX/+inf | +inf | MAX |
| half | +inf/+inf | MIN/-inf/0/-0/-inf/nan | nan | +0.0 |
| half | -inf/+inf | MIN/-inf | +inf | MAX |
| half | -inf/+inf | MAX/+inf/0/-0/-inf/nan | nan | +0.0 |
| half | +inf/-inf | MIN/-inf | -inf | MIN |
| half | +inf/-inf | MAX/+inf/0/-0/-inf/nan | nan | +0.0 |
| half | -inf/-inf | MAX/+inf | -inf | MIN |
| half | -inf/-inf | MIN/-inf/0/-0/-inf/nan | nan | +0.0 |
| half | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN | MAX/+inf | +inf | MAX |
| half | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN | MIN/-inf | -inf | MIN |
| half | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN | nan/+0/-0 | nan | +0.0 |
| half | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN | MAX/+inf | -inf | MIN |
| half | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN | MIN/-inf | +inf | MAX |
| half | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN | nan/+0/-0 | nan | +0.0 |
| half | nan/任意值 | +0/-0/MAX/MIN/nan/+inf/-inf | nan | +0.0 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** MulAddDst特殊值/边界值输入的计算结果说明

<a name="table31201353184118"></a>

注：下表中的MAX/MIN对应操作数对应数据类型下的最大值和最小值。

| src/dst的数据类型 | src0取值/src1取值 | dst取值 | dst取值<br>（INF/NAN模式） | dst取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/MAX<br>-0/MIN | MAX | MAX | MAX |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/MAX<br>-0/MIN | MIN | MIN | MIN |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/MAX<br>-0/MIN | nan | nan | nan |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/MAX<br>-0/MIN | -0/+0 | 0.0 | 0.0 |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/MAX<br>-0/MIN | +inf | +inf | +inf |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/MAX<br>-0/MIN | -inf | -inf | -inf |
| float | +0/+inf    -0/-inf<br>+0/-inf   -0/+inf<br>+0/nan   -0/nan | +0/MAX/-0/MIN/nan/+inf/-inf | nan | nan |
| float | MAX/MAX<br>MIN/MIN | +0/MAX/-0/MIN/+inf | +inf | +inf |
| float | MAX/MAX<br>MIN/MIN | -inf | -inf | -inf |
| float | MAX/MAX<br>MIN/MIN | nan | nan | nan |
| float | MAX/MIN | +0/MAX/-0/MIN/-inf | -inf | -inf |
| float | MAX/MIN | +inf | +inf | +inf |
| float | MAX/MIN | nan | nan | nan |
| float | MAX/+inf<br>MIN/-inf | +0/-0/MAX/MIN/+inf | +inf | +inf |
| float | MAX/+inf<br>MIN/-inf | -inf/nan | nan | nan |
| float | MAX/-inf<br>MIN/+inf | +0/-0/MAX/MIN/-inf | -inf | -inf |
| float | MAX/-inf<br>MIN/+inf | +inf/nan | nan | nan |
| float | +inf/+inf | +0/-0/MAX/MIN/+inf | +inf | +inf |
| float | +inf/+inf | nan/-inf | nan | nan |
| float | +inf/-inf | +0/-0/MAX/MIN/-inf | -inf | -inf |
| float | +inf/-inf | nan/+inf | nan | nan |
| float | -inf/-inf | +0/-0/MAX/MIN/+inf | -inf | -inf |
| float | -inf/-inf | nan/-inf | nan | nan |
| float | nan/任意值 | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/MAX<br>-0/MIN | MAX | MAX | MAX |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/MAX<br>-0/MIN | MIN | MIN | MIN |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/MAX<br>-0/MIN | nan | nan | 0.0 |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/MAX<br>-0/MIN | -0/+0 | 0.0 | 0.0 |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/MAX<br>-0/MIN | +inf | +inf | MAX |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/MAX<br>-0/MIN | -inf | -inf | MIN |
| half | +0/+inf    -0/-inf<br>+0/-inf   -0/+inf<br>+0/nan   -0/nan | +0/MAX/-0/MIN/nan/+inf/-inf | nan | 0.0 |
| half | MAX/MAX<br>MIN/MIN | +0/MAX/-0/MIN/+inf | +inf | MAX |
| half | MAX/MAX<br>MIN/MIN | -inf | -inf | MIN |
| half | MAX/MAX<br>MIN/MIN | nan | nan | 0.0 |
| half | MAX/MIN | +0/MAX/-0/MIN/-inf | -inf | MIN |
| half | MAX/MIN | +inf | +inf | MAX |
| half | MAX/MIN | nan | nan | 0.0 |
| half | MAX/+inf<br>MIN/-inf | +0/-0/MAX/MIN/+inf | +inf | MAX |
| half | MAX/+inf<br>MIN/-inf | -inf/nan | nan | 0.0 |
| half | MAX/-inf<br>MIN/+inf | +0/-0/MAX/MIN/-inf | -inf | MIN |
| half | MAX/-inf<br>MIN/+inf | +inf/nan | nan | 0.0 |
| half | +inf/+inf | +0/-0/MAX/MIN/+inf | +inf | MAX |
| half | +inf/+inf | nan/-inf | nan | 0.0 |
| half | +inf/-inf | +0/-0/MAX/MIN/-inf | -inf | MIN |
| half | +inf/-inf | nan/+inf | nan | 0.0 |
| half | -inf/-inf | +0/-0/MAX/MIN/+inf | -inf | MIN |
| half | -inf/-inf | nan/-inf | nan | 0.0 |
| half | nan/任意值 | +0/-0/MAX/MIN/nan/+inf/-inf | nan | 0.0 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** MulsCast特殊值/边界值输入的计算结果说明

<a name="table122760369423"></a>

| src/dst的数据类型 | src0的元素取值 | src1的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| float/half | MIN | nan | nan | 0.0 |
| float/half | MIN | -0.0 | 0.0 | 0.0 |
| float/half | MIN | 0.0 | -0.0 | -0.0 |
| float/half | MIN | -inf/MIN | +inf | MAX |
| float/half | MIN | +inf/MAX | -inf | MIN |
| float/half | MAX | nan | nan | 0.0 |
| float/half | MAX | -0.0 | -0.0 | -0.0 |
| float/half | MAX | 0.0 | 0.0 | 0.0 |
| float/half | MAX | -inf/MIN | -inf | MIN |
| float/half | MAX | +inf/MAX | +inf | MAX |
| float/half | 0.0 | 0.0 | 0.0 | 0.0 |
| float/half | 0.0 | +inf/-inf/nan | nan | 0.0 |
| float/half | 0.0 | -0.0 | -0.0 | -0.0 |
| float/half | -0.0 | 0.0 | -0.0 | -0.0 |
| float/half | -0.0 | +inf/-inf/nan | nan | 0.0 |
| float/half | -0.0 | -0.0 | 0.0 | 0.0 |
| float/half | nan | nan/+inf/-inf/0/-0/max/min | nan | 0.0 |
| float/half | +inf | -inf/0/-0/max/min | +inf | MAX |
| float/half | +inf | nan/+inf | nan | 0.0 |
| float/half | -inf | -inf/MIN | +inf | MAX |
| float/half | -inf | +inf/MAX | -inf | MIN |
| float/half | -inf | 0/-0/nan | nan | 0.0 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。
<!-- npu="960" id5 -->
**表** FusedMulSubDst特殊值/边界值输入的计算结果说明（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

<a name="table-fusedmulsubdst-bv"></a>

注：下表中的MAX/MIN对应操作数对应数据类型下的最大值和最小值。

| src/dst的数据类型 | src0取值/src1取值 | dst取值 | dst取值<br>（INF/NAN模式） | dst取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MAX | MAX | MAX |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MIN | MIN | MIN |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +0/-0 | 0.0 | 0.0 |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +inf | +inf | MAX |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | -inf | -inf | MIN |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | nan | nan | 0.0 |
| half | +inf/+0<br>+inf/-0<br>-inf/+0<br>-inf/-0<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | +0/-0/MAX/MIN/nan/+inf/-inf | nan | 0.0 |
| half | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | -inf/+0/-0/MAX/MIN | -inf | MIN |
| half | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | +inf/nan | nan | 0.0 |
| half | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | +inf/+0/-0/MAX/MIN | +inf | MAX |
| half | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | -inf/nan | nan | 0.0 |
| half | MAX/MAX<br>MIN/MIN | -inf/+0/-0/MAX/MIN | -inf | MIN |
| half | MAX/MAX<br>MIN/MIN | +inf | +inf | MAX |
| half | MAX/MAX<br>MIN/MIN | nan | nan | 0.0 |
| half | MAX/MIN<br>MIN/MAX | +inf/+0/-0/MAX/MIN | +inf | MAX |
| half | MAX/MIN<br>MIN/MAX | -inf | -inf | MIN |
| half | MAX/MIN<br>MIN/MAX | nan | nan | 0.0 |
| half | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | 0.0 |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MAX | MAX | MAX |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MIN | MIN | MIN |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +0/-0 | 0.0 | 0.0 |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +inf | +inf | +inf |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | -inf | -inf | -inf |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | nan | nan | nan |
| float | +inf/+0<br>+inf/-0<br>-inf/+0<br>-inf/-0<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| float | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | -inf/+0/-0/MAX/MIN | -inf | -inf |
| float | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | +inf/nan | nan | nan |
| float | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | +inf/+0/-0/MAX/MIN | +inf | +inf |
| float | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | -inf/nan | nan | nan |
| float | MAX/MAX<br>MIN/MIN | -inf/+0/-0/MAX/MIN | -inf | -inf |
| float | MAX/MAX<br>MIN/MIN | +inf | +inf | +inf |
| float | MAX/MAX<br>MIN/MIN | nan | nan | nan |
| float | MAX/MIN<br>MIN/MAX | +inf/+0/-0/MAX/MIN | +inf | +inf |
| float | MAX/MIN<br>MIN/MAX | -inf | -inf | -inf |
| float | MAX/MIN<br>MIN/MAX | nan | nan | nan |
| float | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MAX | MAX | MAX |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MIN | MIN | MIN |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +0/-0 | 0.0 | 0.0 |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +inf | +inf | +inf |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | -inf | -inf | -inf |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | nan | nan | nan |
| bfloat16_t | +inf/+0<br>+inf/-0<br>-inf/+0<br>-inf/-0<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| bfloat16_t | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | -inf/+0/-0/MAX/MIN | -inf | -inf |
| bfloat16_t | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | +inf/nan | nan | nan |
| bfloat16_t | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | +inf/+0/-0/MAX/MIN | +inf | +inf |
| bfloat16_t | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | -inf/nan | nan | nan |
| bfloat16_t | MAX/MAX<br>MIN/MIN | -inf/+0/-0/MAX/MIN | -inf | -inf |
| bfloat16_t | MAX/MAX<br>MIN/MIN | +inf | +inf | +inf |
| bfloat16_t | MAX/MAX<br>MIN/MIN | nan | nan | nan |
| bfloat16_t | MAX/MIN<br>MIN/MAX | +inf/+0/-0/MAX/MIN | +inf | +inf |
| bfloat16_t | MAX/MIN<br>MIN/MAX | -inf | -inf | -inf |
| bfloat16_t | MAX/MIN<br>MIN/MAX | nan | nan | nan |
| bfloat16_t | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** FusedNegMulAddDst特殊值/边界值输入的计算结果说明（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

<a name="table-fusednegmuladddst-bv"></a>

注：下表中的MAX/MIN对应操作数对应数据类型下的最大值和最小值。

| src/dst的数据类型 | src0取值/src1取值 | dst取值 | dst取值<br>（INF/NAN模式） | dst取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MAX | MIN | MIN |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MIN | MAX | MAX |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +0/-0 | 0.0 | 0.0 |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +inf | -inf | MIN |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | -inf | +inf | MAX |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | nan | nan | 0.0 |
| half | +inf/+0<br>+inf/-0<br>-inf/+0<br>-inf/-0<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | +0/-0/MAX/MIN/nan/+inf/-inf | nan | 0.0 |
| half | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | +inf/+0/-0/MAX/MIN | -inf | MIN |
| half | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | -inf/nan | nan | 0.0 |
| half | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | -inf/+0/-0/MAX/MIN | +inf | MAX |
| half | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | +inf/nan | nan | 0.0 |
| half | MAX/MAX<br>MIN/MIN | +inf/+0/-0/MAX/MIN | -inf | MIN |
| half | MAX/MAX<br>MIN/MIN | -inf | +inf | MAX |
| half | MAX/MAX<br>MIN/MIN | nan | nan | 0.0 |
| half | MAX/MIN<br>MIN/MAX | -inf/+0/-0/MAX/MIN | +inf | MAX |
| half | MAX/MIN<br>MIN/MAX | +inf | -inf | MIN |
| half | MAX/MIN<br>MIN/MAX | nan | nan | 0.0 |
| half | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | 0.0 |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MAX | MIN | MIN |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MIN | MAX | MAX |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +0/-0 | 0.0 | 0.0 |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +inf | -inf | -inf |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | -inf | +inf | +inf |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | nan | nan | nan |
| float | +inf/+0<br>+inf/-0<br>-inf/+0<br>-inf/-0<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| float | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | +inf/+0/-0/MAX/MIN | -inf | -inf |
| float | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | -inf/nan | nan | nan |
| float | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | -inf/+0/-0/MAX/MIN | +inf | +inf |
| float | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | +inf/nan | nan | nan |
| float | MAX/MAX<br>MIN/MIN | +inf/+0/-0/MAX/MIN | -inf | -inf |
| float | MAX/MAX<br>MIN/MIN | -inf | +inf | +inf |
| float | MAX/MAX<br>MIN/MIN | nan | nan | nan |
| float | MAX/MIN<br>MIN/MAX | -inf/+0/-0/MAX/MIN | +inf | +inf |
| float | MAX/MIN<br>MIN/MAX | +inf | -inf | -inf |
| float | MAX/MIN<br>MIN/MAX | nan | nan | nan |
| float | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MAX | MIN | MIN |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MIN | MAX | MAX |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +0/-0 | 0.0 | 0.0 |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +inf | -inf | -inf |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | -inf | +inf | +inf |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | nan | nan | nan |
| bfloat16_t | +inf/+0<br>+inf/-0<br>-inf/+0<br>-inf/-0<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| bfloat16_t | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | +inf/+0/-0/MAX/MIN | -inf | -inf |
| bfloat16_t | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | -inf/nan | nan | nan |
| bfloat16_t | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | -inf/+0/-0/MAX/MIN | +inf | +inf |
| bfloat16_t | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | +inf/nan | nan | nan |
| bfloat16_t | MAX/MAX<br>MIN/MIN | +inf/+0/-0/MAX/MIN | -inf | -inf |
| bfloat16_t | MAX/MAX<br>MIN/MIN | -inf | +inf | +inf |
| bfloat16_t | MAX/MAX<br>MIN/MIN | nan | nan | nan |
| bfloat16_t | MAX/MIN<br>MIN/MAX | -inf/+0/-0/MAX/MIN | +inf | +inf |
| bfloat16_t | MAX/MIN<br>MIN/MAX | +inf | -inf | -inf |
| bfloat16_t | MAX/MIN<br>MIN/MAX | nan | nan | nan |
| bfloat16_t | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** FusedNegMulSubDst特殊值/边界值输入的计算结果说明（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

<a name="table-fusednegmulsubdst-bv"></a>

注：下表中的MAX/MIN对应操作数对应数据类型下的最大值和最小值。

| src/dst的数据类型 | src0取值/src1取值 | dst取值 | dst取值<br>（INF/NAN模式） | dst取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MAX | MIN | MIN |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MIN | MAX | MAX |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +0/-0 | 0.0 | 0.0 |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +inf | -inf | MIN |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | -inf | +inf | MAX |
| half | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | nan | nan | 0.0 |
| half | +inf/+0<br>+inf/-0<br>-inf/+0<br>-inf/-0<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | +0/-0/MAX/MIN/nan/+inf/-inf | nan | 0.0 |
| half | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | -inf/+0/-0/MAX/MIN | +inf | MAX |
| half | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | +inf/nan | nan | 0.0 |
| half | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | +inf/+0/-0/MAX/MIN | -inf | MIN |
| half | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | -inf/nan | nan | 0.0 |
| half | MAX/MAX<br>MIN/MIN | -inf/+0/-0/MAX/MIN | +inf | MAX |
| half | MAX/MAX<br>MIN/MIN | +inf | -inf | MIN |
| half | MAX/MAX<br>MIN/MIN | nan | nan | 0.0 |
| half | MAX/MIN<br>MIN/MAX | +inf/+0/-0/MAX/MIN | -inf | MIN |
| half | MAX/MIN<br>MIN/MAX | -inf | +inf | MAX |
| half | MAX/MIN<br>MIN/MAX | nan | nan | 0.0 |
| half | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | 0.0 |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MAX | MIN | MIN |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MIN | MAX | MAX |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +0/-0 | 0.0 | 0.0 |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +inf | -inf | -inf |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | -inf | +inf | +inf |
| float | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | nan | nan | nan |
| float | +inf/+0<br>+inf/-0<br>-inf/+0<br>-inf/-0<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| float | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | -inf/+0/-0/MAX/MIN | +inf | +inf |
| float | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | +inf/nan | nan | nan |
| float | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | +inf/+0/-0/MAX/MIN | -inf | -inf |
| float | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | -inf/nan | nan | nan |
| float | MAX/MAX<br>MIN/MIN | -inf/+0/-0/MAX/MIN | +inf | +inf |
| float | MAX/MAX<br>MIN/MIN | +inf | -inf | -inf |
| float | MAX/MAX<br>MIN/MIN | nan | nan | nan |
| float | MAX/MIN<br>MIN/MAX | +inf/+0/-0/MAX/MIN | -inf | -inf |
| float | MAX/MIN<br>MIN/MAX | -inf | +inf | +inf |
| float | MAX/MIN<br>MIN/MAX | nan | nan | nan |
| float | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MAX | MIN | MIN |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | MIN | MAX | MAX |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +0/-0 | 0.0 | 0.0 |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | +inf | -inf | -inf |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | -inf | +inf | +inf |
| bfloat16_t | +0/+0<br>+0/-0<br>+0/MAX<br>+0/MIN<br>-0/-0<br>-0/+0<br>-0/MAX<br>-0/MIN | nan | nan | nan |
| bfloat16_t | +inf/+0<br>+inf/-0<br>-inf/+0<br>-inf/-0<br>+0/+inf<br>+0/-inf<br>-0/+inf<br>-0/-inf | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| bfloat16_t | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | -inf/+0/-0/MAX/MIN | +inf | +inf |
| bfloat16_t | MAX/+inf<br>MIN/-inf<br>+inf/+inf<br>-inf/-inf | +inf/nan | nan | nan |
| bfloat16_t | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | +inf/+0/-0/MAX/MIN | -inf | -inf |
| bfloat16_t | MAX/-inf<br>MIN/+inf<br>+inf/-inf<br>-inf/+inf | -inf/nan | nan | nan |
| bfloat16_t | MAX/MAX<br>MIN/MIN | -inf/+0/-0/MAX/MIN | +inf | +inf |
| bfloat16_t | MAX/MAX<br>MIN/MIN | +inf | -inf | -inf |
| bfloat16_t | MAX/MAX<br>MIN/MIN | nan | nan | nan |
| bfloat16_t | MAX/MIN<br>MIN/MAX | +inf/+0/-0/MAX/MIN | -inf | -inf |
| bfloat16_t | MAX/MIN<br>MIN/MAX | -inf | +inf | +inf |
| bfloat16_t | MAX/MIN<br>MIN/MAX | nan | nan | nan |
| bfloat16_t | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** MulDstSub特殊值/边界值输入的计算结果说明（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

<a name="table-muldstsub-bv"></a>

注：下表中的MAX/MIN对应操作数对应数据类型下的最大值和最小值。

| src/dst的数据类型 | src0取值/src1取值 | dst取值 | dst取值<br>（INF/NAN模式） | dst取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | +inf/任意值<br>-inf/任意值 | +0/-0 | nan | 0.0 |
| half | +0/任意值<br>-0/任意值 | +inf/-inf | nan | 0.0 |
| half | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | 0.0 |
| half | 任意值/任意值 | nan | nan | 0.0 |
| half | +0/+0<br>-0/+0<br>+0/-0<br>-0/-0 | +0/-0/MAX/MIN | 0.0 | 0.0 |
| half | +0/MAX<br>-0/MAX | +0/-0/MAX/MIN | MAX | MAX |
| half | +0/MIN<br>-0/MIN | +0/-0/MAX/MIN | MIN | MIN |
| half | +0/+inf<br>-0/+inf | +0/-0/MAX/MIN | +inf | MAX |
| half | +0/-inf<br>-0/-inf | +0/-0/MAX/MIN | -inf | MIN |
| half | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/-inf | MAX/+inf | -inf | MIN |
| half | +inf/+inf | MAX/+inf | nan | 0.0 |
| half | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/+inf | MIN/-inf | +inf | MAX |
| half | +inf/-inf | MIN/-inf | nan | 0.0 |
| half | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/-inf | MIN/-inf | -inf | MIN |
| half | -inf/+inf | MIN/-inf | nan | 0.0 |
| half | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/+inf | MAX/+inf | +inf | MAX |
| half | -inf/-inf | MAX/+inf | nan | 0.0 |
| half | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | +inf | -inf | MIN |
| half | MAX/+inf | +inf | nan | 0.0 |
| half | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | -inf | +inf | MAX |
| half | MAX/-inf | -inf | nan | 0.0 |
| half | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | +inf | +inf | MAX |
| half | MIN/-inf | +inf | nan | 0.0 |
| half | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | -inf | -inf | MIN |
| half | MIN/+inf | -inf | nan | 0.0 |
| half | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | MAX | -inf | MIN |
| half | MAX/+inf | MAX | +inf | MAX |
| half | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | MIN | -inf | MIN |
| half | MIN/+inf | MIN | +inf | MAX |
| half | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | MIN | +inf | MAX |
| half | MAX/-inf | MIN | -inf | MIN |
| half | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | MAX | +inf | MAX |
| half | MIN/-inf | MAX | -inf | MIN |
| float | +inf/任意值<br>-inf/任意值 | +0/-0 | nan | nan |
| float | +0/任意值<br>-0/任意值 | +inf/-inf | nan | nan |
| float | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| float | 任意值/任意值 | nan | nan | nan |
| float | +0/+0<br>-0/+0<br>+0/-0<br>-0/-0 | +0/-0/MAX/MIN | 0.0 | 0.0 |
| float | +0/MAX<br>-0/MAX | +0/-0/MAX/MIN | MAX | MAX |
| float | +0/MIN<br>-0/MIN | +0/-0/MAX/MIN | MIN | MIN |
| float | +0/+inf<br>-0/+inf | +0/-0/MAX/MIN | +inf | +inf |
| float | +0/-inf<br>-0/-inf | +0/-0/MAX/MIN | -inf | -inf |
| float | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/-inf | MAX/+inf | -inf | -inf |
| float | +inf/+inf | MAX/+inf | nan | nan |
| float | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/+inf | MIN/-inf | +inf | +inf |
| float | +inf/-inf | MIN/-inf | nan | nan |
| float | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/-inf | MIN/-inf | -inf | -inf |
| float | -inf/+inf | MIN/-inf | nan | nan |
| float | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/+inf | MAX/+inf | +inf | +inf |
| float | -inf/-inf | MAX/+inf | nan | nan |
| float | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | +inf | -inf | -inf |
| float | MAX/+inf | +inf | nan | nan |
| float | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | -inf | +inf | +inf |
| float | MAX/-inf | -inf | nan | nan |
| float | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | +inf | +inf | +inf |
| float | MIN/-inf | +inf | nan | nan |
| float | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | -inf | -inf | -inf |
| float | MIN/+inf | -inf | nan | nan |
| float | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | MAX | -inf | -inf |
| float | MAX/+inf | MAX | +inf | +inf |
| float | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | MIN | -inf | -inf |
| float | MIN/+inf | MIN | +inf | +inf |
| float | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | MIN | +inf | +inf |
| float | MAX/-inf | MIN | -inf | -inf |
| float | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | MAX | +inf | +inf |
| float | MIN/-inf | MAX | -inf | -inf |
| bfloat16_t | +inf/任意值<br>-inf/任意值 | +0/-0 | nan | nan |
| bfloat16_t | +0/任意值<br>-0/任意值 | +inf/-inf | nan | nan |
| bfloat16_t | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| bfloat16_t | 任意值/任意值 | nan | nan | nan |
| bfloat16_t | +0/+0<br>-0/+0<br>+0/-0<br>-0/-0 | +0/-0/MAX/MIN | 0.0 | 0.0 |
| bfloat16_t | +0/MAX<br>-0/MAX | +0/-0/MAX/MIN | MAX | MAX |
| bfloat16_t | +0/MIN<br>-0/MIN | +0/-0/MAX/MIN | MIN | MIN |
| bfloat16_t | +0/+inf<br>-0/+inf | +0/-0/MAX/MIN | +inf | +inf |
| bfloat16_t | +0/-inf<br>-0/-inf | +0/-0/MAX/MIN | -inf | -inf |
| bfloat16_t | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/-inf | MAX/+inf | -inf | -inf |
| bfloat16_t | +inf/+inf | MAX/+inf | nan | nan |
| bfloat16_t | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/+inf | MIN/-inf | +inf | +inf |
| bfloat16_t | +inf/-inf | MIN/-inf | nan | nan |
| bfloat16_t | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/-inf | MIN/-inf | -inf | -inf |
| bfloat16_t | -inf/+inf | MIN/-inf | nan | nan |
| bfloat16_t | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/+inf | MAX/+inf | +inf | +inf |
| bfloat16_t | -inf/-inf | MAX/+inf | nan | nan |
| bfloat16_t | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | +inf | -inf | -inf |
| bfloat16_t | MAX/+inf | +inf | nan | nan |
| bfloat16_t | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | -inf | +inf | +inf |
| bfloat16_t | MAX/-inf | -inf | nan | nan |
| bfloat16_t | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | +inf | +inf | +inf |
| bfloat16_t | MIN/-inf | +inf | nan | nan |
| bfloat16_t | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | -inf | -inf | -inf |
| bfloat16_t | MIN/+inf | -inf | nan | nan |
| bfloat16_t | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | MAX | -inf | -inf |
| bfloat16_t | MAX/+inf | MAX | +inf | +inf |
| bfloat16_t | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | MIN | -inf | -inf |
| bfloat16_t | MIN/+inf | MIN | +inf | +inf |
| bfloat16_t | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | MIN | +inf | +inf |
| bfloat16_t | MAX/-inf | MIN | -inf | -inf |
| bfloat16_t | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | MAX | +inf | +inf |
| bfloat16_t | MIN/-inf | MAX | -inf | -inf |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** NegMulDstAdd特殊值/边界值输入的计算结果说明（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

<a name="table-negmuldstadd-bv"></a>

注：下表中的MAX/MIN对应操作数对应数据类型下的最大值和最小值。

| src/dst的数据类型 | src0取值/src1取值 | dst取值 | dst取值<br>（INF/NAN模式） | dst取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | +inf/任意值<br>-inf/任意值 | +0/-0 | nan | 0.0 |
| half | +0/任意值<br>-0/任意值 | +inf/-inf | nan | 0.0 |
| half | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | 0.0 |
| half | 任意值/任意值 | nan | nan | 0.0 |
| half | +0/+0<br>-0/+0<br>+0/-0<br>-0/-0 | +0/-0/MAX/MIN | 0.0 | 0.0 |
| half | +0/MAX<br>-0/MAX | +0/-0/MAX/MIN | MIN | MIN |
| half | +0/MIN<br>-0/MIN | +0/-0/MAX/MIN | MAX | MAX |
| half | +0/+inf<br>-0/+inf | +0/-0/MAX/MIN | -inf | MIN |
| half | +0/-inf<br>-0/-inf | +0/-0/MAX/MIN | +inf | MAX |
| half | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/+inf | MAX/+inf | -inf | MIN |
| half | +inf/-inf | MAX/+inf | nan | 0.0 |
| half | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/-inf | MIN/-inf | +inf | MAX |
| half | +inf/+inf | MIN/-inf | nan | 0.0 |
| half | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/+inf | MIN/-inf | -inf | MIN |
| half | -inf/-inf | MIN/-inf | nan | 0.0 |
| half | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/-inf | MAX/+inf | +inf | MAX |
| half | -inf/+inf | MAX/+inf | nan | 0.0 |
| half | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | +inf | -inf | MIN |
| half | MAX/-inf | +inf | nan | 0.0 |
| half | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | -inf | +inf | MAX |
| half | MAX/+inf | -inf | nan | 0.0 |
| half | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | +inf | +inf | MAX |
| half | MIN/+inf | +inf | nan | 0.0 |
| half | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | -inf | -inf | MIN |
| half | MIN/-inf | -inf | nan | 0.0 |
| half | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | MAX | -inf | MIN |
| half | MAX/-inf | MAX | +inf | MAX |
| half | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | MIN | -inf | MIN |
| half | MIN/-inf | MIN | +inf | MAX |
| half | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | MIN | +inf | MAX |
| half | MAX/+inf | MIN | -inf | MIN |
| half | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | MAX | +inf | MAX |
| half | MIN/+inf | MAX | -inf | MIN |
| float | +inf/任意值<br>-inf/任意值 | +0/-0 | nan | nan |
| float | +0/任意值<br>-0/任意值 | +inf/-inf | nan | nan |
| float | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| float | 任意值/任意值 | nan | nan | nan |
| float | +0/+0<br>-0/+0<br>+0/-0<br>-0/-0 | +0/-0/MAX/MIN | 0.0 | 0.0 |
| float | +0/MAX<br>-0/MAX | +0/-0/MAX/MIN | MIN | MIN |
| float | +0/MIN<br>-0/MIN | +0/-0/MAX/MIN | MAX | MAX |
| float | +0/+inf<br>-0/+inf | +0/-0/MAX/MIN | -inf | -inf |
| float | +0/-inf<br>-0/-inf | +0/-0/MAX/MIN | +inf | +inf |
| float | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/+inf | MAX/+inf | -inf | -inf |
| float | +inf/-inf | MAX/+inf | nan | nan |
| float | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/-inf | MIN/-inf | +inf | +inf |
| float | +inf/+inf | MIN/-inf | nan | nan |
| float | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/+inf | MIN/-inf | -inf | -inf |
| float | -inf/-inf | MIN/-inf | nan | nan |
| float | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/-inf | MAX/+inf | +inf | +inf |
| float | -inf/+inf | MAX/+inf | nan | nan |
| float | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | +inf | -inf | -inf |
| float | MAX/-inf | +inf | nan | nan |
| float | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | -inf | +inf | +inf |
| float | MAX/+inf | -inf | nan | nan |
| float | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | +inf | +inf | +inf |
| float | MIN/+inf | +inf | nan | nan |
| float | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | -inf | -inf | -inf |
| float | MIN/-inf | -inf | nan | nan |
| float | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | MAX | -inf | -inf |
| float | MAX/-inf | MAX | +inf | +inf |
| float | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | MIN | -inf | -inf |
| float | MIN/-inf | MIN | +inf | +inf |
| float | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | MIN | +inf | +inf |
| float | MAX/+inf | MIN | -inf | -inf |
| float | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | MAX | +inf | +inf |
| float | MIN/+inf | MAX | -inf | -inf |
| bfloat16_t | +inf/任意值<br>-inf/任意值 | +0/-0 | nan | nan |
| bfloat16_t | +0/任意值<br>-0/任意值 | +inf/-inf | nan | nan |
| bfloat16_t | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| bfloat16_t | 任意值/任意值 | nan | nan | nan |
| bfloat16_t | +0/+0<br>-0/+0<br>+0/-0<br>-0/-0 | +0/-0/MAX/MIN | 0.0 | 0.0 |
| bfloat16_t | +0/MAX<br>-0/MAX | +0/-0/MAX/MIN | MIN | MIN |
| bfloat16_t | +0/MIN<br>-0/MIN | +0/-0/MAX/MIN | MAX | MAX |
| bfloat16_t | +0/+inf<br>-0/+inf | +0/-0/MAX/MIN | -inf | -inf |
| bfloat16_t | +0/-inf<br>-0/-inf | +0/-0/MAX/MIN | +inf | +inf |
| bfloat16_t | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/+inf | MAX/+inf | -inf | -inf |
| bfloat16_t | +inf/-inf | MAX/+inf | nan | nan |
| bfloat16_t | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/-inf | MIN/-inf | +inf | +inf |
| bfloat16_t | +inf/+inf | MIN/-inf | nan | nan |
| bfloat16_t | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/+inf | MIN/-inf | -inf | -inf |
| bfloat16_t | -inf/-inf | MIN/-inf | nan | nan |
| bfloat16_t | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/-inf | MAX/+inf | +inf | +inf |
| bfloat16_t | -inf/+inf | MAX/+inf | nan | nan |
| bfloat16_t | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | +inf | -inf | -inf |
| bfloat16_t | MAX/-inf | +inf | nan | nan |
| bfloat16_t | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | -inf | +inf | +inf |
| bfloat16_t | MAX/+inf | -inf | nan | nan |
| bfloat16_t | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | +inf | +inf | +inf |
| bfloat16_t | MIN/+inf | +inf | nan | nan |
| bfloat16_t | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | -inf | -inf | -inf |
| bfloat16_t | MIN/-inf | -inf | nan | nan |
| bfloat16_t | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | MAX | -inf | -inf |
| bfloat16_t | MAX/-inf | MAX | +inf | +inf |
| bfloat16_t | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | MIN | -inf | -inf |
| bfloat16_t | MIN/-inf | MIN | +inf | +inf |
| bfloat16_t | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | MIN | +inf | +inf |
| bfloat16_t | MAX/+inf | MIN | -inf | -inf |
| bfloat16_t | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | MAX | +inf | +inf |
| bfloat16_t | MIN/+inf | MAX | -inf | -inf |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** NegMulDstSub特殊值/边界值输入的计算结果说明（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

<a name="table-negmuldstsub-bv"></a>

注：下表中的MAX/MIN对应操作数对应数据类型下的最大值和最小值。

| src/dst的数据类型 | src0取值/src1取值 | dst取值 | dst取值<br>（INF/NAN模式） | dst取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| half | +inf/任意值<br>-inf/任意值 | +0/-0 | nan | 0.0 |
| half | +0/任意值<br>-0/任意值 | +inf/-inf | nan | 0.0 |
| half | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | 0.0 |
| half | 任意值/任意值 | nan | nan | 0.0 |
| half | +0/+0<br>-0/+0<br>+0/-0<br>-0/-0 | +0/-0/MAX/MIN | 0.0 | 0.0 |
| half | +0/MAX<br>-0/MAX | +0/-0/MAX/MIN | MIN | MIN |
| half | +0/MIN<br>-0/MIN | +0/-0/MAX/MIN | MAX | MAX |
| half | +0/+inf<br>-0/+inf | +0/-0/MAX/MIN | -inf | MIN |
| half | +0/-inf<br>-0/-inf | +0/-0/MAX/MIN | +inf | MAX |
| half | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/-inf | MAX/+inf | +inf | MAX |
| half | +inf/+inf | MAX/+inf | nan | 0.0 |
| half | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/+inf | MIN/-inf | -inf | MIN |
| half | +inf/-inf | MIN/-inf | nan | 0.0 |
| half | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/-inf | MIN/-inf | +inf | MAX |
| half | -inf/+inf | MIN/-inf | nan | 0.0 |
| half | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/+inf | MAX/+inf | -inf | MIN |
| half | -inf/-inf | MAX/+inf | nan | 0.0 |
| half | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | +inf | +inf | MAX |
| half | MAX/+inf | +inf | nan | 0.0 |
| half | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | -inf | -inf | MIN |
| half | MAX/-inf | -inf | nan | 0.0 |
| half | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | +inf | -inf | MIN |
| half | MIN/-inf | +inf | nan | 0.0 |
| half | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | -inf | +inf | MAX |
| half | MIN/+inf | -inf | nan | 0.0 |
| half | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | MAX | +inf | MAX |
| half | MAX/+inf | MAX | -inf | MIN |
| half | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | MIN | +inf | MAX |
| half | MIN/+inf | MIN | -inf | MIN |
| half | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | MIN | -inf | MIN |
| half | MAX/-inf | MIN | +inf | MAX |
| half | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | MAX | -inf | MIN |
| half | MIN/-inf | MAX | +inf | MAX |
| float | +inf/任意值<br>-inf/任意值 | +0/-0 | nan | nan |
| float | +0/任意值<br>-0/任意值 | +inf/-inf | nan | nan |
| float | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| float | 任意值/任意值 | nan | nan | nan |
| float | +0/+0<br>-0/+0<br>+0/-0<br>-0/-0 | +0/-0/MAX/MIN | 0.0 | 0.0 |
| float | +0/MAX<br>-0/MAX | +0/-0/MAX/MIN | MIN | MIN |
| float | +0/MIN<br>-0/MIN | +0/-0/MAX/MIN | MAX | MAX |
| float | +0/+inf<br>-0/+inf | +0/-0/MAX/MIN | -inf | -inf |
| float | +0/-inf<br>-0/-inf | +0/-0/MAX/MIN | +inf | +inf |
| float | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/-inf | MAX/+inf | +inf | +inf |
| float | +inf/+inf | MAX/+inf | nan | nan |
| float | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/+inf | MIN/-inf | -inf | -inf |
| float | +inf/-inf | MIN/-inf | nan | nan |
| float | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/-inf | MIN/-inf | +inf | +inf |
| float | -inf/+inf | MIN/-inf | nan | nan |
| float | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/+inf | MAX/+inf | -inf | -inf |
| float | -inf/-inf | MAX/+inf | nan | nan |
| float | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | +inf | +inf | +inf |
| float | MAX/+inf | +inf | nan | nan |
| float | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | -inf | -inf | -inf |
| float | MAX/-inf | -inf | nan | nan |
| float | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | +inf | -inf | -inf |
| float | MIN/-inf | +inf | nan | nan |
| float | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | -inf | +inf | +inf |
| float | MIN/+inf | -inf | nan | nan |
| float | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | MAX | +inf | +inf |
| float | MAX/+inf | MAX | -inf | -inf |
| float | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | MIN | +inf | +inf |
| float | MIN/+inf | MIN | -inf | -inf |
| float | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | MIN | -inf | -inf |
| float | MAX/-inf | MIN | +inf | +inf |
| float | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | MAX | -inf | -inf |
| float | MIN/-inf | MAX | +inf | +inf |
| bfloat16_t | +inf/任意值<br>-inf/任意值 | +0/-0 | nan | nan |
| bfloat16_t | +0/任意值<br>-0/任意值 | +inf/-inf | nan | nan |
| bfloat16_t | nan/任意值<br>任意值/nan | +0/-0/MAX/MIN/nan/+inf/-inf | nan | nan |
| bfloat16_t | 任意值/任意值 | nan | nan | nan |
| bfloat16_t | +0/+0<br>-0/+0<br>+0/-0<br>-0/-0 | +0/-0/MAX/MIN | 0.0 | 0.0 |
| bfloat16_t | +0/MAX<br>-0/MAX | +0/-0/MAX/MIN | MIN | MIN |
| bfloat16_t | +0/MIN<br>-0/MIN | +0/-0/MAX/MIN | MAX | MAX |
| bfloat16_t | +0/+inf<br>-0/+inf | +0/-0/MAX/MIN | -inf | -inf |
| bfloat16_t | +0/-inf<br>-0/-inf | +0/-0/MAX/MIN | +inf | +inf |
| bfloat16_t | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/-inf | MAX/+inf | +inf | +inf |
| bfloat16_t | +inf/+inf | MAX/+inf | nan | nan |
| bfloat16_t | +inf/+0<br>+inf/-0<br>+inf/MAX<br>+inf/MIN<br>+inf/+inf | MIN/-inf | -inf | -inf |
| bfloat16_t | +inf/-inf | MIN/-inf | nan | nan |
| bfloat16_t | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/-inf | MIN/-inf | +inf | +inf |
| bfloat16_t | -inf/+inf | MIN/-inf | nan | nan |
| bfloat16_t | -inf/+0<br>-inf/-0<br>-inf/MAX<br>-inf/MIN<br>-inf/+inf | MAX/+inf | -inf | -inf |
| bfloat16_t | -inf/-inf | MAX/+inf | nan | nan |
| bfloat16_t | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | +inf | +inf | +inf |
| bfloat16_t | MAX/+inf | +inf | nan | nan |
| bfloat16_t | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | -inf | -inf | -inf |
| bfloat16_t | MAX/-inf | -inf | nan | nan |
| bfloat16_t | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | +inf | -inf | -inf |
| bfloat16_t | MIN/-inf | +inf | nan | nan |
| bfloat16_t | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | -inf | +inf | +inf |
| bfloat16_t | MIN/+inf | -inf | nan | nan |
| bfloat16_t | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/-inf | MAX | +inf | +inf |
| bfloat16_t | MAX/+inf | MAX | -inf | -inf |
| bfloat16_t | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/-inf | MIN | +inf | +inf |
| bfloat16_t | MIN/+inf | MIN | -inf | -inf |
| bfloat16_t | MAX/+0<br>MAX/-0<br>MAX/MAX<br>MAX/MIN<br>MAX/+inf | MIN | -inf | -inf |
| bfloat16_t | MAX/-inf | MIN | +inf | +inf |
| bfloat16_t | MIN/+0<br>MIN/-0<br>MIN/MAX<br>MIN/MIN<br>MIN/+inf | MAX | -inf | -inf |
| bfloat16_t | MIN/-inf | MAX | +inf | +inf |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** ReciprocalCast特殊值/边界值输入的计算结果说明（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

<a name="table-reciprocalcast-bv"></a>

注：下表中的MAX/MIN对应操作数对应数据类型下的最大值和最小值。

| src数据类型/dst数据类型 | src输入数据 | dst输出数据（INF/NAN模式） | dst输出数据（饱和模式） |
| --- | --- | --- | --- |
| fp8_e6m2_t/bfloat16_t | MIN | 2.81474977e+14 | 2.81474977e+14 |
| fp8_e6m2_t/bfloat16_t | MAX | 2.038479e-5 | 2.038479e-5 |
| fp8_e6m2_t/bfloat16_t | nan | nan | 0.0 |

<!-- end id5 -->
## 比较与选择

**表** Compare特殊值/边界值输入的计算结果

<a name="table1961220798"></a>

| src数据类型/src1数据类型 | cmpMode比较模式 | src0数据类型 | src1数据类型 | dst输出数据（INF/NAN模式） | dst输出数据（饱和模式） |
| --- | --- | --- | --- | --- | --- |
| half/half | CMPMODE::EQ | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/0 | 1/0/0/0/0/0/0 |
| half/half | CMPMODE::EQ | 65504.0（MAX） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/0/0 | 0/1/0/0/0/0/0 |
| half/half | CMPMODE::EQ | +0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/1/1/0/0/0 | 0/0/1/1/0/0/0 |
| half/half | CMPMODE::EQ | -0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/1/1/0/0/0 | 0/0/1/1/0/0/0 |
| half/half | CMPMODE::EQ | nan | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::EQ | +inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/1/0 | 0/0/0/0/0/1/0 |
| half/half | CMPMODE::EQ | -inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/1 | 0/0/0/0/0/0/1 |
| half/half | CMPMODE::GE | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/1 | 1/0/0/0/0/0/1 |
| half/half | CMPMODE::GE | 65504.0（MAX） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/0/1 | 1/1/1/1/0/0/1 |
| half/half | CMPMODE::GE | +0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/0/0/1 | 1/0/1/1/0/0/1 |
| half/half | CMPMODE::GE | -0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/0/0/1 | 1/0/1/1/0/0/1 |
| half/half | CMPMODE::GE | nan | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::GE | +inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/1 | 1/1/1/1/0/1/1 |
| half/half | CMPMODE::GE | -inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/1 | 0/0/0/0/0/0/1 |
| half/half | CMPMODE::GT | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/1 | 0/0/0/0/0/0/1 |
| half/half | CMPMODE::GT | 65504.0（MAX） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/0/0/1 | 1/0/1/1/0/0/1 |
| half/half | CMPMODE::GT | +0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/1 | 1/0/0/0/0/0/1 |
| half/half | CMPMODE::GT | -0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/1 | 1/0/0/0/0/0/1 |
| half/half | CMPMODE::GT | nan | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::GT | +inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/0/1 | 1/1/1/1/0/0/1 |
| half/half | CMPMODE::GT | -inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::LE | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/0 | 1/1/1/1/0/1/0 |
| half/half | CMPMODE::LE | 65504.0（MAX） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/1/0 | 0/1/0/0/0/1/0 |
| half/half | CMPMODE::LE | +0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/0/1/0 | 0/1/1/1/0/1/0 |
| half/half | CMPMODE::LE | -0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/0/1/0 | 0/1/1/1/0/1/0 |
| half/half | CMPMODE::LE | nan | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::LE | +inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/1/0 | 0/0/0/0/0/1/0 |
| half/half | CMPMODE::LE | -inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/1 | 1/1/1/1/0/1/1 |
| half/half | CMPMODE::LT | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/0/1/0 | 0/1/1/1/0/1/0 |
| half/half | CMPMODE::LT | 65504.0（MAX） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/1/0 | 0/0/0/0/0/1/0 |
| half/half | CMPMODE::LT | +0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/1/0 | 0/1/0/0/0/1/0 |
| half/half | CMPMODE::LT | -0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/1/0 | 0/1/0/0/0/1/0 |
| half/half | CMPMODE::LT | nan | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::LT | +inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::LT | -inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/0 | 1/1/1/1/0/1/0 |
| half/half | CMPMODE::NE | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/1/1/1 | 0/1/1/1/1/1/1 |
| half/half | CMPMODE::NE | 65504.0（MAX） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/1/1/1 | 1/0/1/1/1/1/1 |
| half/half | CMPMODE::NE | +0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/0/0/1/1/1 | 1/1/0/0/1/1/1 |
| half/half | CMPMODE::NE | -0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/0/0/1/1/1 | 1/1/0/0/1/1/1 |
| half/half | CMPMODE::NE | nan | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/1/1/1 | 1/1/1/1/1/1/1 |
| half/half | CMPMODE::NE | +inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/1/0/1 | 1/1/1/1/1/0/1 |
| half/half | CMPMODE::NE | -inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/1/1/0 | 1/1/1/1/1/1/0 |
| float/float | CMPMODE::EQ | -3.4028235e+38（MIN） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/0 | 1/0/0/0/0/0/0 |
| float/float | CMPMODE::EQ | 3.4028235e+38（MAX） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/0/0 | 0/1/0/0/0/0/0 |
| float/float | CMPMODE::EQ | +0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/1/1/0/0/0 | 0/0/1/1/0/0/0 |
| float/float | CMPMODE::EQ | -0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/1/1/0/0/0 | 0/0/1/1/0/0/0 |
| float/float | CMPMODE::EQ | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::EQ | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/1/0 | 0/0/0/0/0/1/0 |
| float/float | CMPMODE::EQ | -inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/1 | 0/0/0/0/0/0/1 |
| float/float | CMPMODE::GE | -3.4028235e+38（MIN） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/1 | 1/0/0/0/0/0/1 |
| float/float | CMPMODE::GE | 3.4028235e+38（MAX） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/0/1 | 1/1/1/1/0/0/1 |
| float/float | CMPMODE::GE | +0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/0/0/1 | 1/0/1/1/0/0/1 |
| float/float | CMPMODE::GE | -0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/0/0/1 | 1/0/1/1/0/0/1 |
| float/float | CMPMODE::GE | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::GE | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/1 | 1/1/1/1/0/1/1 |
| float/float | CMPMODE::GE | -inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/1 | 0/0/0/0/0/0/1 |
| float/float | CMPMODE::GT | -3.4028235e+38（MIN） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/1 | 0/0/0/0/0/0/1 |
| float/float | CMPMODE::GT | 3.4028235e+38（MAX） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/0/0/1 | 1/0/1/1/0/0/1 |
| float/float | CMPMODE::GT | +0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/1 | 1/0/0/0/0/0/1 |
| float/float | CMPMODE::GT | -0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/1 | 1/0/0/0/0/0/1 |
| float/float | CMPMODE::GT | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::GT | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/0/1 | 1/1/1/1/0/0/1 |
| float/float | CMPMODE::GT | -inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::LE | -3.4028235e+38（MIN） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/0 | 1/1/1/1/0/1/0 |
| float/float | CMPMODE::LE | 3.4028235e+38（MAX） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/1/0 | 0/1/0/0/0/1/0 |
| float/float | CMPMODE::LE | +0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/0/1/0 | 0/1/1/1/0/1/0 |
| float/float | CMPMODE::LE | -0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/0/1/0 | 0/1/1/1/0/1/0 |
| float/float | CMPMODE::LE | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::LE | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/1/0 | 0/0/0/0/0/1/0 |
| float/float | CMPMODE::LE | -inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/1 | 1/1/1/1/0/1/1 |
| float/float | CMPMODE::LT | -3.4028235e+38（MIN） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/0/1/0 | 0/1/1/1/0/1/0 |
| float/float | CMPMODE::LT | 3.4028235e+38（MAX） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/1/0 | 0/0/0/0/0/1/0 |
| float/float | CMPMODE::LT | +0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/1/0 | 0/1/0/0/0/1/0 |
| float/float | CMPMODE::LT | -0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/1/0 | 0/1/0/0/0/1/0 |
| float/float | CMPMODE::LT | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::LT | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::LT | -inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/0 | 1/1/1/1/0/1/0 |
| float/float | CMPMODE::NE | -3.4028235e+38（MIN） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/1/1/1 | 0/1/1/1/1/1/1 |
| float/float | CMPMODE::NE | 3.4028235e+38（MAX） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/1/1/1 | 1/0/1/1/1/1/1 |
| float/float | CMPMODE::NE | +0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/0/0/1/1/1 | 1/1/0/0/1/1/1 |
| float/float | CMPMODE::NE | -0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/0/0/1/1/1 | 1/1/0/0/1/1/1 |
| float/float | CMPMODE::NE | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/1/1/1 | 1/1/1/1/1/1/1 |
| float/float | CMPMODE::NE | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/1/0/1 | 1/1/1/1/1/0/1 |
| float/float | CMPMODE::NE | -inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/1/1/0 | 1/1/1/1/1/1/0 |
| int32_t/int32_t | CMPMODE::EQ | -2147483648（MIN） | -2147483648（MIN）/2147483647（MAX） | 1/0 | 1/0 |
| int32_t/int32_t | CMPMODE::EQ | 2147483647（MAX） | -2147483648（MIN）/2147483647（MAX） | 0/1 | 0/1 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** Compares特殊值/边界值输入的计算结果

<a name="table43881347182311"></a>

| src数据类型/src1数据类型 | cmpMode比较模式 | src0数据类型 | src1数据类型 | dst输出数据（INF/NAN模式） | dst输出数据（饱和模式） |
| --- | --- | --- | --- | --- | --- |
| half/half | CMPMODE::EQ | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/0 | 1/0/0/0/0/0/0 |
| half/half | CMPMODE::EQ | 65504.0（MAX） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/0/0 | 0/1/0/0/0/0/0 |
| half/half | CMPMODE::EQ | +0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/1/1/0/0/0 | 0/0/1/1/0/0/0 |
| half/half | CMPMODE::EQ | -0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/1/1/0/0/0 | 0/0/1/1/0/0/0 |
| half/half | CMPMODE::EQ | nan | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::EQ | +inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/1/0 | 0/0/0/0/0/1/0 |
| half/half | CMPMODE::EQ | -inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/1 | 0/0/0/0/0/0/1 |
| half/half | CMPMODE::GE | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/1 | 1/0/0/0/0/0/1 |
| half/half | CMPMODE::GE | 65504.0（MAX） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/0/1 | 1/1/1/1/0/0/1 |
| half/half | CMPMODE::GE | +0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/0/0/1 | 1/0/1/1/0/0/1 |
| half/half | CMPMODE::GE | -0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/0/0/1 | 1/0/1/1/0/0/1 |
| half/half | CMPMODE::GE | nan | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::GE | +inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/1 | 1/1/1/1/0/1/1 |
| half/half | CMPMODE::GE | -inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/1 | 0/0/0/0/0/0/1 |
| half/half | CMPMODE::GT | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/1 | 0/0/0/0/0/0/1 |
| half/half | CMPMODE::GT | 65504.0（MAX） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/0/0/1 | 1/0/1/1/0/0/1 |
| half/half | CMPMODE::GT | +0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/1 | 1/0/0/0/0/0/1 |
| half/half | CMPMODE::GT | -0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/1 | 1/0/0/0/0/0/1 |
| half/half | CMPMODE::GT | nan | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::GT | +inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/0/1 | 1/1/1/1/0/0/1 |
| half/half | CMPMODE::GT | -inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::LE | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/0 | 1/1/1/1/0/1/0 |
| half/half | CMPMODE::LE | 65504.0（MAX） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/1/0 | 0/1/0/0/0/1/0 |
| half/half | CMPMODE::LE | +0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/0/1/0 | 0/1/1/1/0/1/0 |
| half/half | CMPMODE::LE | -0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/0/1/0 | 0/1/1/1/0/1/0 |
| half/half | CMPMODE::LE | nan | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::LE | +inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/1/0 | 0/0/0/0/0/1/0 |
| half/half | CMPMODE::LE | -inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/1 | 1/1/1/1/0/1/1 |
| half/half | CMPMODE::LT | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/0/1/0 | 0/1/1/1/0/1/0 |
| half/half | CMPMODE::LT | 65504.0（MAX） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/1/0 | 0/0/0/0/0/1/0 |
| half/half | CMPMODE::LT | +0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/1/0 | 0/1/0/0/0/1/0 |
| half/half | CMPMODE::LT | -0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/1/0 | 0/1/0/0/0/1/0 |
| half/half | CMPMODE::LT | nan | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::LT | +inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| half/half | CMPMODE::LT | -inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/0 | 1/1/1/1/0/1/0 |
| half/half | CMPMODE::NE | -65504.0（MIN） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/1/1/1 | 0/1/1/1/1/1/1 |
| half/half | CMPMODE::NE | 65504.0（MAX） | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/1/1/1 | 1/0/1/1/1/1/1 |
| half/half | CMPMODE::NE | +0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/0/0/1/1/1 | 1/1/0/0/1/1/1 |
| half/half | CMPMODE::NE | -0.0 | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/0/0/1/1/1 | 1/1/0/0/1/1/1 |
| half/half | CMPMODE::NE | nan | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/1/1/1 | 1/1/1/1/1/1/1 |
| half/half | CMPMODE::NE | +inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/1/0/1 | 1/1/1/1/1/0/1 |
| half/half | CMPMODE::NE | -inf | -65504.0（MIN）/65504.0（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/1/1/0 | 1/1/1/1/1/1/0 |
| float/float | CMPMODE::EQ | -3.4028235e+38（MIN） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/0 | 1/0/0/0/0/0/0 |
| float/float | CMPMODE::EQ | 3.4028235e+38（MAX） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/0/0 | 0/1/0/0/0/0/0 |
| float/float | CMPMODE::EQ | +0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/1/1/0/0/0 | 0/0/1/1/0/0/0 |
| float/float | CMPMODE::EQ | -0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/1/1/0/0/0 | 0/0/1/1/0/0/0 |
| float/float | CMPMODE::EQ | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::EQ | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/1/0 | 0/0/0/0/0/1/0 |
| float/float | CMPMODE::EQ | -inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/1 | 0/0/0/0/0/0/1 |
| float/float | CMPMODE::GE | -3.4028235e+38（MIN） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/1 | 1/0/0/0/0/0/1 |
| float/float | CMPMODE::GE | 3.4028235e+38（MAX） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/0/1 | 1/1/1/1/0/0/1 |
| float/float | CMPMODE::GE | +0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/0/0/1 | 1/0/1/1/0/0/1 |
| float/float | CMPMODE::GE | -0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/0/0/1 | 1/0/1/1/0/0/1 |
| float/float | CMPMODE::GE | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::GE | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/1 | 1/1/1/1/0/1/1 |
| float/float | CMPMODE::GE | -inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/1 | 0/0/0/0/0/0/1 |
| float/float | CMPMODE::GT | -3.4028235e+38（MIN） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/1 | 0/0/0/0/0/0/1 |
| float/float | CMPMODE::GT | 3.4028235e+38（MAX） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/0/0/1 | 1/0/1/1/0/0/1 |
| float/float | CMPMODE::GT | +0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/1 | 1/0/0/0/0/0/1 |
| float/float | CMPMODE::GT | -0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/0/0/0/0/1 | 1/0/0/0/0/0/1 |
| float/float | CMPMODE::GT | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::GT | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/0/1 | 1/1/1/1/0/0/1 |
| float/float | CMPMODE::GT | -inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::LE | -3.4028235e+38（MIN） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/0 | 1/1/1/1/0/1/0 |
| float/float | CMPMODE::LE | 3.4028235e+38（MAX） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/1/0 | 0/1/0/0/0/1/0 |
| float/float | CMPMODE::LE | +0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/0/1/0 | 0/1/1/1/0/1/0 |
| float/float | CMPMODE::LE | -0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/0/1/0 | 0/1/1/1/0/1/0 |
| float/float | CMPMODE::LE | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::LE | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/1/0 | 0/0/0/0/0/1/0 |
| float/float | CMPMODE::LE | -inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/1 | 1/1/1/1/0/1/1 |
| float/float | CMPMODE::LT | -3.4028235e+38（MIN） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/0/1/0 | 0/1/1/1/0/1/0 |
| float/float | CMPMODE::LT | 3.4028235e+38（MAX） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/1/0 | 0/0/0/0/0/1/0 |
| float/float | CMPMODE::LT | +0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/1/0 | 0/1/0/0/0/1/0 |
| float/float | CMPMODE::LT | -0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/0/0/0/1/0 | 0/1/0/0/0/1/0 |
| float/float | CMPMODE::LT | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::LT | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/0/0/0/0/0/0 | 0/0/0/0/0/0/0 |
| float/float | CMPMODE::LT | -inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/0/1/0 | 1/1/1/1/0/1/0 |
| float/float | CMPMODE::NE | -3.4028235e+38（MIN） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 0/1/1/1/1/1/1 | 0/1/1/1/1/1/1 |
| float/float | CMPMODE::NE | 3.4028235e+38（MAX） | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/0/1/1/1/1/1 | 1/0/1/1/1/1/1 |
| float/float | CMPMODE::NE | +0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/0/0/1/1/1 | 1/1/0/0/1/1/1 |
| float/float | CMPMODE::NE | -0.0 | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/0/0/1/1/1 | 1/1/0/0/1/1/1 |
| float/float | CMPMODE::NE | nan | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/1/1/1 | 1/1/1/1/1/1/1 |
| float/float | CMPMODE::NE | +inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/1/0/1 | 1/1/1/1/1/0/1 |
| float/float | CMPMODE::NE | -inf | -3.4028235e+38（MIN）/3.4028235e+38（MAX）/+0/-0/nan/+inf/-inf | 1/1/1/1/1/1/0 | 1/1/1/1/1/1/0 |
| int32_t/int32_t | CMPMODE::EQ | -2147483648（MIN） | -2147483648（MIN）/2147483647（MAX） | 1/0 | 1/0 |
| int32_t/int32_t | CMPMODE::EQ | 2147483647（MAX） | -2147483648（MIN）/2147483647（MAX） | 0/1 | 0/1 |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

## 类型转换

**表** Truncate特殊值/边界值输入的计算结果说明

<a name="table1730814818583"></a>

| src/dst的数据类型 | scalar的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- |
| half | +inf | +inf | +inf |
| half | -inf | -inf | -inf |
| half | 0/-0 | 0.0 | 0.0 |
| half | nan | nan | nan |
| half | MAX | MAX | MAX |
| half | MIN | MIN | MIN |
| float | +inf | +inf | +inf |
| float | -inf | -inf | -inf |
| float | 0/-0 | 0.0 | 0.0 |
| float | nan | nan | nan |
| float | MAX | MAX | MAX |
| float | MIN | MIN | MIN |
| bfloat16 | +inf | +inf | +inf |
| bfloat16 | -inf | -inf | -inf |
| bfloat16 | 0/-0 | 0.0 | 0.0 |
| bfloat16 | nan | nan | nan |
| bfloat16 | MAX | MAX | MAX |
| bfloat16 | MIN | MIN | MIN |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。
<!-- npu="950" id6 -->
**表** Cast特殊值/边界值输入的计算结果（[NPU架构版本3510](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

<a name="table1225292414418"></a>

| src数据类型/dst数据类型 | src输入数据 | dst输出数据（INF/NAN模式） | dst输出数据（饱和模式） |
| --- | --- | --- | --- |
| int4b_t/half，int4b_t/int16_t，int4b_t/bfloat16_t | MIN | -8 | -8 |
| int4b_t/half，int4b_t/int16_t，int4b_t/bfloat16_t | MAX | 7 | 7 |
| int8_t/int16_t，int8_t/half，<br>int8_t/int32_t | MIN | -128 | -128 |
| int8_t/int16_t，int8_t/half，<br>int8_t/int32_t | MAX | 127 | 127 |
| uint8_t/uint16_t，uint8_t/half，uint8_t/uint32_t，int16_t/uint8_t，int32_t/uint8_t，uint16_t/uint8_t，<br>uint32_t/uint8_t | 0.0 | 0.0 | 0.0 |
| uint8_t/uint16_t，uint8_t/half，uint8_t/uint32_t，int16_t/uint8_t，int32_t/uint8_t，uint16_t/uint8_t，<br>uint32_t/uint8_t | MAX | 255 | 255 |
| int16_t/uint32_t | MIN | 0.0 | 0.0 |
| int16_t/uint32_t | MAX | 32767 | 32767 |
| int16_t/int4b_t | MIN | 0.0 | -8 |
| int16_t/int4b_t | MAX | -1 | 7 |
| int16_t/int32_t，int16_t/float | MIN | -32768 | -32768 |
| int16_t/int32_t，int16_t/float | MAX | 32767 | 32767 |
| int16_t/half | MIN | -32768 | -32768 |
| int16_t/half | MAX | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出32768.00；CAST_FLOOR/CAST_TRUNC模式下，输出32752.00 | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出32768.00；CAST_FLOOR/CAST_TRUNC模式下，输出32752.00 |
| uint16_t/uint32_t，uint32_t/uint16_t | 0.0 | 0.0 | 0.0 |
| uint16_t/uint32_t，uint32_t/uint16_t | MAX | 65535 | 65535 |
| int32_t/int16_t | MIN | 0.0 | -32768 |
| int32_t/int16_t | MAX | -1 | 32767 |
| int32_t/float | MIN | -2147483648 | -2147483648 |
| int32_t/float | MAX | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出2147483648.00；CAST_FLOOR/CAST_TRUNC模式下，输出2147483520.00 | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出2147483648.00；CAST_FLOOR/CAST_TRUNC模式下，输出2147483520.00 |
| int32_t/int64_t | MIN | -2147483648 | -2147483648 |
| int32_t/int64_t | MAX | 2147483647 | 2147483647 |
| uint32_t/int16_t | 0.0 | 0.0 | 0.0 |
| uint32_t/int16_t | MAX | -1 | 32767 |
| int64_t/int32_t | MIN | 0.0 | -2147483648 |
| int64_t/int32_t | MAX | -1 | 2147483647 |
| int64_t/float | MIN | -9223372036854775808.00 | -9223372036854775808.00 |
| int64_t/float | MAX | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出9223372036854775808.00；CAST_FLOOR/CAST_TRUNC模式下，输出9223371487098961920.00 | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出9223372036854775808.00；CAST_FLOOR/CAST_TRUNC模式下，输出9223371487098961920.00 |
| float/int16_t | 0.0 | 0.0 | 0.0 |
| float/int16_t | MIN | 0.0 | -32768 |
| float/int16_t | MAX | 0.0 | 32767 |
| float/int16_t | +inf | 32767 | 32767 |
| float/int16_t | -inf | -32768 | -32768 |
| float/int16_t | nan | 0.0 | 0.0 |
| float/int32_t | 0.0 | 0.0 | 0.0 |
| float/int32_t | MIN | 0.0 | -2147483648 |
| float/int32_t | MAX | 0.0 | 2147483647 |
| float/int32_t | +inf | 2147483647 | 2147483647 |
| float/int32_t | -inf | -2147483648 | -2147483648 |
| float/int32_t | nan | 0.0 | 0.0 |
| float/bfloat16_t | 0.0 | 0.0 | 0.0 |
| float/bfloat16_t | MIN | 不同舍入模式下输出不同，CAST_RINT/CAST_FLOOR/CAST_ROUND模式下，输出-inf；CAST_CEIL/CAST_TRUNC模式下，输出-3.3895314e+38 | -3.3895314e+38 |
| float/bfloat16_t | MAX | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出+inf；CAST_FLOOR/CAST_TRUNC模式下，输出3.3895314e+38 | 3.3895314e+38 |
| float/bfloat16_t | +inf | +inf | 3.3895314e+38 |
| float/bfloat16_t | -inf | -inf | -3.3895314e+38 |
| float/bfloat16_t | nan | nan | 0.0 |
| float/hifloat8_t | 0.0 | 0.0 | 0.0 |
| float/hifloat8_t | MIN | -inf | -32768 |
| float/hifloat8_t | MAX | +inf | 32768 |
| float/hifloat8_t | +inf | +inf | 32768 |
| float/hifloat8_t | -inf | -inf | -32768 |
| float/hifloat8_t | nan | nan | 0.0 |
| float/half | 0.0 | 0.0 | 0.0 |
| float/half | MIN | -inf | -65504.0 |
| float/half | MAX | +inf | 65504.0 |
| float/half | +inf | +inf | 65504.0 |
| float/half | -inf | -inf | -65504.0 |
| float/half | nan | nan | 0.0 |
| float/fp8_e4m3fn_t | 0.0 | 0.0 | 0.0 |
| float/fp8_e4m3fn_t | MIN | nan | -448 |
| float/fp8_e4m3fn_t | MAX | nan | 448 |
| float/fp8_e4m3fn_t | +inf | nan | 448 |
| float/fp8_e4m3fn_t | -inf | nan | -448 |
| float/fp8_e4m3fn_t | nan | nan | 0.0 |
| float/fp8_e5m2_t | 0.0 | 0.0 | 0.0 |
| float/fp8_e5m2_t | MIN | -inf | -57344 |
| float/fp8_e5m2_t | MAX | +inf | 57344 |
| float/fp8_e5m2_t | +inf | +inf | 57344 |
| float/fp8_e5m2_t | -inf | -inf | -57344 |
| float/fp8_e5m2_t | nan | nan | 0.0 |
| fp8_e5m2_t/float | 0.0 | 0.0 | 0.0 |
| fp8_e5m2_t/float | MIN | -57344 | -57344 |
| fp8_e5m2_t/float | MAX | 57344 | 57344 |
| fp8_e5m2_t/float | +inf | +inf | +inf |
| fp8_e5m2_t/float | -inf | -inf | -inf |
| fp8_e5m2_t/float | nan | nan | nan |
| fp8_e4m3fn_t/float | 0.0 | 0.0 | 0.0 |
| fp8_e4m3fn_t/float | MIN | -448 | -448 |
| fp8_e4m3fn_t/float | MAX | 448 | 448 |
| fp8_e4m3fn_t/float | nan | nan | nan |
| hifloat8_t/float | 0.0 | 0.0 | 0.0 |
| hifloat8_t/float | MIN | -32768 | -32768 |
| hifloat8_t/float | MAX | 32768 | 32768 |
| hifloat8_t/float | +inf | +inf | +inf |
| hifloat8_t/float | -inf | -inf | -inf |
| hifloat8_t/float | nan | nan | nan |
| hifloat8_t/half | 0.0 | 0.0 | 0.0 |
| hifloat8_t/half | MIN | -32768 | -32768 |
| hifloat8_t/half | MAX | 32768 | 32768 |
| hifloat8_t/half | +inf | +inf | +inf |
| hifloat8_t/half | -inf | -inf | -inf |
| hifloat8_t/half | nan | nan | nan |
| half/hifloat8_t | 0.0 | 0.0 | 0.0 |
| half/hifloat8_t | MIN | -inf | -32768 |
| half/hifloat8_t | MAX | +inf | 32768 |
| half/hifloat8_t | +inf | +inf | 32768 |
| half/hifloat8_t | -inf | -inf | -32768 |
| half/hifloat8_t | nan | nan | 0.0 |
| half/int32_t | 0.0 | 0.0 | 0.0 |
| half/int32_t | MIN | -65504.0 | -65504 |
| half/int32_t | MAX | 65504.0 | 65504 |
| half/int32_t | +inf | 2147483647 | 2147483647 |
| half/int32_t | -inf | -2147483648 | -2147483648 |
| half/int32_t | nan | 0.0 | 0.0 |
| half/int16_t | 0.0 | 0.0 | 0.0 |
| half/int16_t | MIN | 32 | -32768 |
| half/int16_t | MAX | -32 | 32767 |
| half/int16_t | +inf | 32767 | 32767 |
| half/int16_t | -inf | -32768 | -32768 |
| half/int16_t | nan | 0.0 | 0.0 |
| half/bfloat16_t | 0.0 | 0.0 | 0.0 |
| half/bfloat16_t | MIN | -65504.0 | -65504.0 |
| half/bfloat16_t | MAX | 65504.0 | 65504.0 |
| half/bfloat16_t | +inf | +inf | +inf |
| half/bfloat16_t | -inf | -inf | -inf |
| half/bfloat16_t | nan | nan | nan |
| half/int8_t | 0.0 | 0.0 | 0.0 |
| half/int8_t | MIN | 32 | -128 |
| half/int8_t | MAX | -32 | 127 |
| half/int8_t | +inf | 127 | 127 |
| half/int8_t | -inf | -128 | -128 |
| half/int8_t | nan | 0.0 | 0.0 |
| half/uint8_t | 0.0 | 0.0 | 0.0 |
| half/uint8_t | MIN | 32 | 0.0 |
| half/uint8_t | MAX | 224 | 255 |
| half/uint8_t | +inf | 255 | 255 |
| half/uint8_t | -inf | 0.0 | 0.0 |
| half/uint8_t | nan | 0.0 | 0.0 |
| half/float | 0.0 | 0.0 | 0.0 |
| half/float | MIN | -65504.0 | -65504.0 |
| half/float | MAX | 65504.0 | 65504.0 |
| half/float | +inf | +inf | +inf |
| half/float | -inf | -inf | -inf |
| half/float | nan | nan | nan |
| bfloat16_t/int32_t | 0.0 | 0.0 | 0.0 |
| bfloat16_t/int32_t | MIN | 0.0 | -2147483648 |
| bfloat16_t/int32_t | MAX | 0.0 | 2147483647 |
| bfloat16_t/int32_t | +inf | 2147483647 | 2147483647 |
| bfloat16_t/int32_t | -inf | -2147483648 | -2147483648 |
| bfloat16_t/int32_t | nan | 0.0 | 0.0 |
| bfloat16_t/half | 0.0 | 0.0 | 0.0 |
| bfloat16_t/half | MIN | -inf | -65504.0 |
| bfloat16_t/half | MAX | +inf | 65504.0 |
| bfloat16_t/half | +inf | +inf | 65504.0 |
| bfloat16_t/half | -inf | -inf | -65504.0 |
| bfloat16_t/half | nan | nan | 0.0 |
| bfloat16_t/float | 0.0 | 0.0 | 0.0 |
| bfloat16_t/float | MIN | -3.3895314e+38 | -3.3895314e+38 |
| bfloat16_t/float | MAX | 3.3895314e+38 | 3.3895314e+38 |
| bfloat16_t/float | +inf | +inf | +inf |
| bfloat16_t/float | -inf | -inf | -inf |
| bfloat16_t/float | nan | nan | nan |
| bfloat16_t/fp4x2_e2m1_t | 0.0 | 0.0 | 0.0 |
| bfloat16_t/fp4x2_e2m1_t | MIN | -6 | -6 |
| bfloat16_t/fp4x2_e2m1_t | MAX | 6 | 6 |
| bfloat16_t/fp4x2_e2m1_t | +inf | 6 | 6 |
| bfloat16_t/fp4x2_e2m1_t | -inf | -6 | -6 |
| bfloat16_t/fp4x2_e2m1_t | nan | 0.0 | 0.0 |
| bfloat16_t/fp4x2_e1m2_t | 0.0 | 0.0 | 0.0 |
| bfloat16_t/fp4x2_e1m2_t | MIN | -1.75 | -1.75 |
| bfloat16_t/fp4x2_e1m2_t | MAX | 1.75 | 1.75 |
| bfloat16_t/fp4x2_e1m2_t | +inf | 1.75 | 1.75 |
| bfloat16_t/fp4x2_e1m2_t | -inf | -1.75 | -1.75 |
| bfloat16_t/fp4x2_e1m2_t | nan | 0.0 | 0.0 |
| bfloat16_t/fp8_e8m0_t | 0.0 | 0.0 | 0.0 |
| bfloat16_t/fp8_e8m0_t | MIN | 1.70141e+38 | 1.70141e+38 |
| bfloat16_t/fp8_e8m0_t | MAX | 1.70141e+38 | 1.70141e+38 |
| bfloat16_t/fp8_e8m0_t | +inf | nan | nan |
| bfloat16_t/fp8_e8m0_t | -inf | nan | nan |
| bfloat16_t/fp8_e8m0_t | nan | nan | nan |
| fp4x2_e2m1_t/bfloat16_t | MIN | -6 | -6 |
| fp4x2_e2m1_t/bfloat16_t | MAX | 6 | 6 |
| fp4x2_e1m2_t/bfloat16_t | MIN | -1.75 | -1.75 |
| fp4x2_e1m2_t/bfloat16_t | MAX | 1.75 | 1.75 |
| fp8_e8m0_t/bfloat16_t | MIN | 0 | 0 |
| fp8_e8m0_t/bfloat16_t | MAX | 1.70141e+38 | 1.70141e+38 |
| fp8_e8m0_t/bfloat16_t | nan | nan | nan |

注：dst的元素取值（INF/NAN模式）列中涉及到浮点类型转换的结果，与IEEE754理论结果一致。
<!-- end id6 -->

<!-- npu="960" id7 -->
**表** Cast特殊值/边界值输入的计算结果（[NPU架构版本9201](../../guide/programming_guide/language_extension/simd_builtin_keywords.md)）

<a name="table1225292414419"></a>

| src数据类型/dst数据类型 | src输入数据 | dst输出数据（INF/NAN模式） | dst输出数据（饱和模式） |
| --- | --- | --- | --- |
| int4b_t/half，int4b_t/int16_t，int4b_t/bfloat16_t | MIN | -8 | -8 |
| int4b_t/half，int4b_t/int16_t，int4b_t/bfloat16_t | MAX | 7 | 7 |
| int8_t/int16_t，int8_t/half，<br>int8_t/int32_t | MIN | -128 | -128 |
| int8_t/int16_t，int8_t/half，<br>int8_t/int32_t | MAX | 127 | 127 |
| uint8_t/uint16_t，uint8_t/half，uint8_t/uint32_t，int16_t/uint8_t，int32_t/uint8_t，uint16_t/uint8_t，<br>uint32_t/uint8_t | 0.0 | 0.0 | 0.0 |
| uint8_t/uint16_t，uint8_t/half，uint8_t/uint32_t，int16_t/uint8_t，int32_t/uint8_t，uint16_t/uint8_t，<br>uint32_t/uint8_t | MAX | 255 | 255 |
| int16_t/uint32_t | MIN | 0.0 | 0.0 |
| int16_t/uint32_t | MAX | 32767 | 32767 |
| int16_t/int4b_t | MIN | 0.0 | -8 |
| int16_t/int4b_t | MAX | -1 | 7 |
| int16_t/int32_t，int16_t/float | MIN | -32768 | -32768 |
| int16_t/int32_t，int16_t/float | MAX | 32767 | 32767 |
| int16_t/half | MIN | -32768 | -32768 |
| int16_t/half | MAX | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出32768.00；CAST_FLOOR/CAST_TRUNC模式下，输出32752.00 | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出32768.00；CAST_FLOOR/CAST_TRUNC模式下，输出32752.00 |
| uint16_t/uint32_t，uint32_t/uint16_t | 0.0 | 0.0 | 0.0 |
| uint16_t/uint32_t，uint32_t/uint16_t | MAX | 65535 | 65535 |
| int32_t/int16_t | MIN | 0.0 | -32768 |
| int32_t/int16_t | MAX | -1 | 32767 |
| int32_t/float | MIN | -2147483648 | -2147483648 |
| int32_t/float | MAX | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出2147483648.00；CAST_FLOOR/CAST_TRUNC模式下，输出2147483520.00 | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出2147483648.00；CAST_FLOOR/CAST_TRUNC模式下，输出2147483520.00 |
| int32_t/int64_t | MIN | -2147483648 | -2147483648 |
| int32_t/int64_t | MAX | 2147483647 | 2147483647 |
| uint32_t/int16_t | 0.0 | 0.0 | 0.0 |
| uint32_t/int16_t | MAX | -1 | 32767 |
| int64_t/int32_t | MIN | 0.0 | -2147483648 |
| int64_t/int32_t | MAX | -1 | 2147483647 |
| int64_t/float | MIN | -9223372036854775808.00 | -9223372036854775808.00 |
| int64_t/float | MAX | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出9223372036854775808.00；CAST_FLOOR/CAST_TRUNC模式下，输出9223371487098961920.00 | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出9223372036854775808.00；CAST_FLOOR/CAST_TRUNC模式下，输出9223371487098961920.00 |
| float/int16_t | 0.0 | 0.0 | 0.0 |
| float/int16_t | MIN | 0.0 | -32768 |
| float/int16_t | MAX | 0.0 | 32767 |
| float/int16_t | +inf | 32767 | 32767 |
| float/int16_t | -inf | -32768 | -32768 |
| float/int16_t | nan | 0.0 | 0.0 |
| float/int32_t | 0.0 | 0.0 | 0.0 |
| float/int32_t | MIN | 0.0 | -2147483648 |
| float/int32_t | MAX | 0.0 | 2147483647 |
| float/int32_t | +inf | 2147483647 | 2147483647 |
| float/int32_t | -inf | -2147483648 | -2147483648 |
| float/int32_t | nan | 0.0 | 0.0 |
| float/bfloat16_t | 0.0 | 0.0 | 0.0 |
| float/bfloat16_t | MIN | 不同舍入模式下输出不同，CAST_RINT/CAST_FLOOR/CAST_ROUND模式下，输出-inf；CAST_CEIL/CAST_TRUNC模式下，输出-3.3895314e+38 | -3.3895314e+38 |
| float/bfloat16_t | MAX | 不同舍入模式下输出不同，CAST_RINT/CAST_CEIL/CAST_ROUND模式下，输出+inf；CAST_FLOOR/CAST_TRUNC模式下，输出3.3895314e+38 | 3.3895314e+38 |
| float/bfloat16_t | +inf | +inf | 3.3895314e+38 |
| float/bfloat16_t | -inf | -inf | -3.3895314e+38 |
| float/bfloat16_t | nan | nan | 0.0 |
| float/hifloat8_t | 0.0 | 0.0 | 0.0 |
| float/hifloat8_t | MIN | -inf | -32768 |
| float/hifloat8_t | MAX | +inf | 32768 |
| float/hifloat8_t | +inf | +inf | 32768 |
| float/hifloat8_t | -inf | -inf | -32768 |
| float/hifloat8_t | nan | nan | 0.0 |
| float/half | 0.0 | 0.0 | 0.0 |
| float/half | MIN | -inf | -65504.0 |
| float/half | MAX | +inf | 65504.0 |
| float/half | +inf | +inf | 65504.0 |
| float/half | -inf | -inf | -65504.0 |
| float/half | nan | nan | 0.0 |
| float/fp8_e4m3fn_t | 0.0 | 0.0 | 0.0 |
| float/fp8_e4m3fn_t | MIN | nan | -448 |
| float/fp8_e4m3fn_t | MAX | nan | 448 |
| float/fp8_e4m3fn_t | +inf | nan | 448 |
| float/fp8_e4m3fn_t | -inf | nan | -448 |
| float/fp8_e4m3fn_t | nan | nan | 0.0 |
| float/fp8_e5m2_t | 0.0 | 0.0 | 0.0 |
| float/fp8_e5m2_t | MIN | -inf | -57344 |
| float/fp8_e5m2_t | MAX | +inf | 57344 |
| float/fp8_e5m2_t | +inf | +inf | 57344 |
| float/fp8_e5m2_t | -inf | -inf | -57344 |
| float/fp8_e5m2_t | nan | nan | 0.0 |
| fp8_e5m2_t/float | 0.0 | 0.0 | 0.0 |
| fp8_e5m2_t/float | MIN | -57344 | -57344 |
| fp8_e5m2_t/float | MAX | 57344 | 57344 |
| fp8_e5m2_t/float | +inf | +inf | +inf |
| fp8_e5m2_t/float | -inf | -inf | -inf |
| fp8_e5m2_t/float | nan | nan | nan |
| fp8_e4m3fn_t/float | 0.0 | 0.0 | 0.0 |
| fp8_e4m3fn_t/float | MIN | -448 | -448 |
| fp8_e4m3fn_t/float | MAX | 448 | 448 |
| fp8_e4m3fn_t/float | nan | nan | nan |
| hifloat8_t/float | 0.0 | 0.0 | 0.0 |
| hifloat8_t/float | MIN | -32768 | -32768 |
| hifloat8_t/float | MAX | 32768 | 32768 |
| hifloat8_t/float | +inf | +inf | +inf |
| hifloat8_t/float | -inf | -inf | -inf |
| hifloat8_t/float | nan | nan | nan |
| hifloat8_t/half | 0.0 | 0.0 | 0.0 |
| hifloat8_t/half | MIN | -32768 | -32768 |
| hifloat8_t/half | MAX | 32768 | 32768 |
| hifloat8_t/half | +inf | +inf | +inf |
| hifloat8_t/half | -inf | -inf | -inf |
| hifloat8_t/half | nan | nan | nan |
| half/hifloat8_t | 0.0 | 0.0 | 0.0 |
| half/hifloat8_t | MIN | -inf | -32768 |
| half/hifloat8_t | MAX | +inf | 32768 |
| half/hifloat8_t | +inf | +inf | 32768 |
| half/hifloat8_t | -inf | -inf | -32768 |
| half/hifloat8_t | nan | nan | 0.0 |
| half/int32_t | 0.0 | 0.0 | 0.0 |
| half/int32_t | MIN | -65504.0 | -65504 |
| half/int32_t | MAX | 65504.0 | 65504 |
| half/int32_t | +inf | 2147483647 | 2147483647 |
| half/int32_t | -inf | -2147483648 | -2147483648 |
| half/int32_t | nan | 0.0 | 0.0 |
| half/int16_t | 0.0 | 0.0 | 0.0 |
| half/int16_t | MIN | 32 | -32768 |
| half/int16_t | MAX | -32 | 32767 |
| half/int16_t | +inf | 32767 | 32767 |
| half/int16_t | -inf | -32768 | -32768 |
| half/int16_t | nan | 0.0 | 0.0 |
| half/bfloat16_t | 0.0 | 0.0 | 0.0 |
| half/bfloat16_t | MIN | -65504.0 | -65504.0 |
| half/bfloat16_t | MAX | 65504.0 | 65504.0 |
| half/bfloat16_t | +inf | +inf | +inf |
| half/bfloat16_t | -inf | -inf | -inf |
| half/bfloat16_t | nan | nan | nan |
| half/int8_t | 0.0 | 0.0 | 0.0 |
| half/int8_t | MIN | 32 | -128 |
| half/int8_t | MAX | -32 | 127 |
| half/int8_t | +inf | 127 | 127 |
| half/int8_t | -inf | -128 | -128 |
| half/int8_t | nan | 0.0 | 0.0 |
| half/uint8_t | 0.0 | 0.0 | 0.0 |
| half/uint8_t | MIN | 32 | 0.0 |
| half/uint8_t | MAX | 224 | 255 |
| half/uint8_t | +inf | 255 | 255 |
| half/uint8_t | -inf | 0.0 | 0.0 |
| half/uint8_t | nan | 0.0 | 0.0 |
| half/float | 0.0 | 0.0 | 0.0 |
| half/float | MIN | -65504.0 | -65504.0 |
| half/float | MAX | 65504.0 | 65504.0 |
| half/float | +inf | +inf | +inf |
| half/float | -inf | -inf | -inf |
| half/float | nan | nan | nan |
| bfloat16_t/int32_t | 0.0 | 0.0 | 0.0 |
| bfloat16_t/int32_t | MIN | 0.0 | -2147483648 |
| bfloat16_t/int32_t | MAX | 0.0 | 2147483647 |
| bfloat16_t/int32_t | +inf | 2147483647 | 2147483647 |
| bfloat16_t/int32_t | -inf | -2147483648 | -2147483648 |
| bfloat16_t/int32_t | nan | 0.0 | 0.0 |
| bfloat16_t/half | 0.0 | 0.0 | 0.0 |
| bfloat16_t/half | MIN | -inf | -65504.0 |
| bfloat16_t/half | MAX | +inf | 65504.0 |
| bfloat16_t/half | +inf | +inf | 65504.0 |
| bfloat16_t/half | -inf | -inf | -65504.0 |
| bfloat16_t/half | nan | nan | 0.0 |
| bfloat16_t/float | 0.0 | 0.0 | 0.0 |
| bfloat16_t/float | MIN | -3.3895314e+38 | -3.3895314e+38 |
| bfloat16_t/float | MAX | 3.3895314e+38 | 3.3895314e+38 |
| bfloat16_t/float | +inf | +inf | +inf |
| bfloat16_t/float | -inf | -inf | -inf |
| bfloat16_t/float | nan | nan | nan |
| bfloat16_t/fp4x2_e2m1_t | 0.0 | 0.0 | 0.0 |
| bfloat16_t/fp4x2_e2m1_t | MIN | -6 | -6 |
| bfloat16_t/fp4x2_e2m1_t | MAX | 6 | 6 |
| bfloat16_t/fp4x2_e2m1_t | +inf | 6 | 6 |
| bfloat16_t/fp4x2_e2m1_t | -inf | -6 | -6 |
| bfloat16_t/fp4x2_e2m1_t | nan | 0.0 | 0.0 |
| bfloat16_t/fp4x2_e1m2_t | 0.0 | 0.0 | 0.0 |
| bfloat16_t/fp4x2_e1m2_t | MIN | -1.75 | -1.75 |
| bfloat16_t/fp4x2_e1m2_t | MAX | 1.75 | 1.75 |
| bfloat16_t/fp4x2_e1m2_t | +inf | 1.75 | 1.75 |
| bfloat16_t/fp4x2_e1m2_t | -inf | -1.75 | -1.75 |
| bfloat16_t/fp4x2_e1m2_t | nan | 0.0 | 0.0 |
| bfloat16_t/fp8_e8m0_t | 0.0 | 0.0 | 0.0 |
| bfloat16_t/fp8_e8m0_t | MIN | 1.70141e+38 | 1.70141e+38 |
| bfloat16_t/fp8_e8m0_t | MAX | 1.70141e+38 | 1.70141e+38 |
| bfloat16_t/fp8_e8m0_t | +inf | nan | nan |
| bfloat16_t/fp8_e8m0_t | -inf | nan | nan |
| bfloat16_t/fp8_e8m0_t | nan | nan | nan |
| bfloat16_t/fp8_e6m2_t | 0.0 | 3.55271e-15 | 3.55271e-15 |
| bfloat16_t/fp8_e6m2_t | MIN | nan | 0.0 |
| bfloat16_t/fp8_e6m2_t | MAX | nan | 0.0 |
| bfloat16_t/fp8_e6m2_t | +inf | nan | 0.0 |
| bfloat16_t/fp8_e6m2_t | -inf | nan | 0.0 |
| bfloat16_t/fp8_e6m2_t | nan | nan | 0.0 |
| fp8_e6m2_t/bfloat16_t | MIN | 3.55271e-15 | 3.55271e-15 |
| fp8_e6m2_t/bfloat16_t | MAX | 49152 | 49152 |
| fp8_e6m2_t/bfloat16_t | nan | nan | 0.0 |
| fp4x2_e2m1_t/bfloat16_t | MIN | -6 | -6 |
| fp4x2_e2m1_t/bfloat16_t | MAX | 6 | 6 |
| fp4x2_e1m2_t/bfloat16_t | MIN | -1.75 | -1.75 |
| fp4x2_e1m2_t/bfloat16_t | MAX | 1.75 | 1.75 |
| fp8_e8m0_t/bfloat16_t | MIN | 0 | 0 |
| fp8_e8m0_t/bfloat16_t | MAX | 1.70141e+38 | 1.70141e+38 |
| fp8_e8m0_t/bfloat16_t | nan | nan | nan |

注：dst的元素取值（INF/NAN模式）列中涉及到浮点类型转换的结果，与IEEE754理论结果一致。
<!-- end id7 -->
## 归约计算

**表** Reduce特殊值/边界值输入的计算结果

<a name="table491948105210"></a>

| ReduceType类型 | src/dst的数据类型 | src的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| max | half | -65504.0（MIN） | -65504.0 | -65504.0 |
| max | half | 65504.0（MAX） | 65504.0 | 65504.0 |
| max | half | 0.0 | 0.0 | 0.0 |
| max | half | -0.0 | -0.0 | -0.0 |
| max | half | nan | nan | 0.0 |
| max | half | +inf | +inf | 65504.0 |
| max | half | -inf | -inf | -65504.0 |
| max | float | -3.4028235e+38（MIN） | -3.4028235e+38 | -3.4028235e+38 |
| max | float | 3.4028235e+38（MAX） | 3.4028235e+38 | 3.4028235e+38 |
| max | float | 0.0 | 0.0 | 0.0 |
| max | float | -0.0 | -0.0 | -0.0 |
| max | float | nan | nan | nan |
| max | float | +inf | +inf | +inf |
| max | float | -inf | -inf | -inf |
| min | half | -65504.0（MIN） | -65504.0 | -65504.0 |
| min | half | 65504.0（MAX） | 65504.0 | 65504.0 |
| min | half | 0.0 | 0.0 | 0.0 |
| min | half | -0.0 | -0.0 | -0.0 |
| min | half | nan | nan | 0.0 |
| min | half | +inf | +inf | 65504.0 |
| min | half | -inf | -inf | -65504.0 |
| min | float | -3.4028235e+38（MIN） | -3.4028235e+38 | -3.4028235e+38 |
| min | float | 3.4028235e+38（MAX） | 3.4028235e+38 | 3.4028235e+38 |
| min | float | 0.0 | 0.0 | 0.0 |
| min | float | -0.0 | -0.0 | -0.0 |
| min | float | nan | nan | nan |
| min | float | +inf | +inf | +inf |
| min | float | -inf | -inf | -inf |
| sum | half | -65504.0（MIN） | -inf | -65504.0 |
| sum | half | 65504.0（MAX） | +inf | 65504.0 |
| sum | half | 0.0 | 0.0 | 0.0 |
| sum | half | -0.0 | -0.0 | -0.0 |
| sum | half | nan | nan | 0.0 |
| sum | half | +inf | +inf | 65504.0 |
| sum | half | -inf | -inf | -65504.0 |
| sum | float | -3.4028235e+38（MIN） | -inf | -inf |
| sum | float | 3.4028235e+38（MAX） | +inf | +inf |
| sum | float | 0.0 | 0.0 | 0.0 |
| sum | float | -0.0 | -0.0 | -0.0 |
| sum | float | nan | nan | nan |
| sum | float | +inf | +inf | +inf |
| sum | float | -inf | -inf | -inf |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** ReduceDataBlock特殊值/边界值输入的计算结果

<a name="table1532212314305"></a>

| ReduceType类型 | src/dst的数据类型 | src的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| max | half | -65504.0（MIN） | -65504.0 | -65504.0 |
| max | half | 65504.0（MAX） | 65504.0 | 65504.0 |
| max | half | 0.0 | 0.0 | 0.0 |
| max | half | -0.0 | -0.0 | -0.0 |
| max | half | nan | nan | 0.0 |
| max | half | +inf | +inf | 65504.0 |
| max | half | -inf | -inf | -65504.0 |
| max | float | -3.4028235e+38（MIN） | -3.4028235e+38 | -3.4028235e+38 |
| max | float | 3.4028235e+38（MAX） | 3.4028235e+38 | 3.4028235e+38 |
| max | float | 0.0 | 0.0 | 0.0 |
| max | float | -0.0 | -0.0 | -0.0 |
| max | float | nan | nan | nan |
| max | float | +inf | +inf | +inf |
| max | float | -inf | -inf | -inf |
| min | half | -65504.0（MIN） | -65504.0 | -65504.0 |
| min | half | 65504.0（MAX） | 65504.0 | 65504.0 |
| min | half | 0.0 | 0.0 | 0.0 |
| min | half | -0.0 | -0.0 | -0.0 |
| min | half | nan | nan | 0.0 |
| min | half | +inf | +inf | 65504.0 |
| min | half | -inf | -inf | -65504.0 |
| min | float | -3.4028235e+38（MIN） | -3.4028235e+38 | -3.4028235e+38 |
| min | float | 3.4028235e+38（MAX） | 3.4028235e+38 | 3.4028235e+38 |
| min | float | 0.0 | 0.0 | 0.0 |
| min | float | -0.0 | -0.0 | -0.0 |
| min | float | nan | nan | nan |
| min | float | +inf | +inf | +inf |
| min | float | -inf | -inf | -inf |
| sum | half | -65504.0（MIN） | -inf | -65504.0 |
| sum | half | 65504.0（MAX） | +inf | 65504.0 |
| sum | half | 0.0 | 0.0 | 0.0 |
| sum | half | -0.0 | -0.0 | -0.0 |
| sum | half | nan | nan | 0.0 |
| sum | half | +inf | +inf | 65504.0 |
| sum | half | -inf | -inf | -65504.0 |
| sum | float | -3.4028235e+38（MIN） | -inf | -inf |
| sum | float | 3.4028235e+38（MAX） | +inf | +inf |
| sum | float | 0.0 | 0.0 | 0.0 |
| sum | float | -0.0 | -0.0 | -0.0 |
| sum | float | nan | nan | nan |
| sum | float | +inf | +inf | +inf |
| sum | float | -inf | -inf | -inf |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

**表** PairReduceElem特殊值/边界值输入的计算结果

<a name="table1866163012710"></a>

| ReduceType类型 | src/dst的数据类型 | src的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- | --- |
| Sum | half | -65504.0（MIN） | -inf | -65504.0 |
| Sum | half | 65504.0（MAX） | +inf | 65504.0 |
| Sum | half | 0.0 | 0.0 | 0.0 |
| Sum | half | -0.0 | -0.0 | -0.0 |
| Sum | half | nan | nan | 0.0 |
| Sum | half | +inf | +inf | 65504.0 |
| Sum | half | -inf | -inf | -65504.0 |
| Sum | float | -3.4028235e+38（MIN） | -inf | -inf |
| Sum | float | 3.4028235e+38（MAX） | +inf | +inf |
| Sum | float | 0.0 | 0.0 | 0.0 |
| Sum | float | -0.0 | -0.0 | -0.0 |
| Sum | float | nan | nan | nan |
| Sum | float | +inf | +inf | +inf |
| Sum | float | -inf | -inf | -inf |

注：dst的元素取值（INF/NAN模式）列结果，与IEEE754理论结果一致。

## 索引操作

**表** Arange特殊值/边界值输入的计算结果说明

<a name="table10167938144218"></a>

| src/dst的数据类型 | scalar的元素取值 | dst的元素取值<br>（INF/NAN模式） | dst的元素取值<br>（饱和模式） |
| --- | --- | --- | --- |
| half | +inf | +inf | 65504.0 |
| half | -inf | -inf | -65504.0 |
| half | 0/-0 | 0~127 | 0~127 |
| half | nan | nan | 0.0 |
| half | MAX | 16个65504，其余为+inf | 65504.0 |
| half | MIN | 16个-65504，32个-65472，32个-65440，32个-65408，16个-65376 | 16个-65504，32个-65472，32个-65440，32个-65408，16个-65376 |
| float | +inf | +inf | +inf |
| float | -inf | -inf | -inf |
| float | 0/-0 | 0~63 | 0~63 |
| float | nan | nan | nan |
| float | MAX | MAX | MAX |
| float | MIN | MIN | MIN |
| int8_t | 127（MAX） | 127（MAX），-128~126 | 127（MAX），-128~126 |
| int8_t | -128（MIN） | -128（MIN）~127 | -128（MIN）~127 |
| int16_t | 32767（MAX） | 32767（MAX），-32768（MIN）~-32642 | 32767（MAX），-32768（MIN）~-32642 |
| int16_t | -32768（MIN） | -32768（MIN）~-32641 | -32768（MIN）~-32641 |
| int32_t | -2147483648（MIN） | -2147483648（MIN）~-2147483585 | -2147483648（MIN）~-2147483585 |
| int32_t | 2147483647（MAX） | 2147483647（MAX）,-2147483648（MIN）~-2147483586 | 2147483647（MAX）,-2147483648（MIN）~-2147483586 |
