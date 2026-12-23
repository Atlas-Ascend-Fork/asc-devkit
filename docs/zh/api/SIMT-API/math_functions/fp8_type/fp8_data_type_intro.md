# fp8数据类型简介

## fp8数据类型列表

SIMT编程支持5种fp8数据类型，分别是float8\_e4m3\_t、float8\_e5m2\_t、hifloat8\_t、float8\_e8m0\_t、float8\_e6m2\_t。其数据范围如下：

| 类型 | 符号位宽 | 指数位宽 | 尾数位宽 | 取值范围 |
| --- | --- | --- | --- | --- |
| float8_e4m3_t | 1 | 4 | 3 | [$2^{6} - 2^{9}$, $2^{9} - 2^{6}$] |
| float8_e5m2_t | 1 | 5 | 2 | [$2^{13} - 2^{16}$, $2^{16} - 2^{13}$] |
| hifloat8_t | 1 | 由点域编码决定 | 由点域编码决定 | 点域编码决定数据精度与取值范围 |
| float8_e8m0_t | 0 | 8 | 0 | [$2^{-127}$, $2^{127}$] |
| float8_e6m2_t | 0 | 6 | 2 | [$2^{-48}$, $(1 + 2^{-1}) \times 2^{15}$] |

## 产品支持情况

各产品支持的fp8数据类型如下：
<!-- npu="960" id1 -->
- Ascend 960DT系列产品：float8\_e4m3\_t、float8\_e5m2\_t、hifloat8\_t、float8\_e8m0\_t、float8\_e6m2\_t。
<!-- end id1 -->
<!-- npu="950" id2 -->
- Ascend 950PR&950DT系列产品：float8\_e4m3\_t、float8\_e5m2\_t、hifloat8\_t。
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
- Atlas推理系列产品Vector Core：不支持
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas训练系列产品：不支持
<!-- end id7 -->

## fp8浮点数格式

浮点数由符号位（S）、指数（E）、尾数（M）三个部分组成，不同类型的浮点数，三个部分所占的比特数可能不同。

- float8\_e4m3\_t

    下图是一个float8\_e4m3\_t类型的示例，其符号位占用1位，指数占用4位，尾数占用3位，表示的结果为 \(-1\)^1 × 2^-3 × 2^-6。

    **图1**  float8\_e4m3\_t示例图  
    ![](../../../figures/float8_e4m3_t_example.png "float8_e4m3_t示例图")

- float8\_e5m2\_t

    下图是一个float8\_e5m2\_t类型的示例，其符号位占用1位，指数占用5位，尾数占用2位，表示的结果为 \(-1\)^0 × \(2 - 0.25\) × 2^\(30 -15\)=1.75 × 2^15。

    **图2**  float8\_e5m2\_t示例图  
    ![](../../../figures/float8_e5m2_t_example.png "float8_e5m2_t示例图")

- hifloat8\_t

    hifloat8\_t类型相对其他类型增加了指数位宽控制字段D，用于指示指数位和尾数位的编码方式。

    hifloat8\_t类型根据点域的不同，有不同的编码方式，下面一一列出。

    **图3**  S、E、M在不同点域D值下的bit位分布  
    ![](../../../figures/sem_bit_distribution.png "S-E-M在不同点域D值下的bit位分布-65")

    下图示例中，其符号位占用1位，指数占用2位，尾数占用3位，D字段为2比特b01，S<sub>v</sub>=1，E<sub>v</sub>=3，M<sub>v</sub>  = 2<sup>-1</sup>  + 2<sup>-2</sup>，表示的结果为14。下标v表示各部分的具体数值。

    ![](../../../figures/hifloat8_binary.png)

<!-- npu="960" id8 -->
- float8\_e8m0\_t

    float8\_e8m0\_t二进制由bfloat16类型舍弃符号位、尾数位得到。下图是一个float8\_e8m0\_t类型的示例，该类型没有符号位和尾数位，指数位占用8位。

    **图4**  float8\_e8m0\_t数据类型二进制示意图  
    ![](../../../figures/f8_1-1.png)

- float8\_e6m2\_t

    下图是一个float8\_e6m2\_t类型的示例，无符号位，指数占用6位，尾数占用2位，表示的结果为 \(2\)^\(1-48\) × \(1 + 2^\(-2\)\)=1.25 × 2^\(-47\)。

    **图5**  float8\_e6m2\_t数据类型二进制示意图  
    ![](../../../figures/f8_E6M2.png)
<!-- end id8 -->
