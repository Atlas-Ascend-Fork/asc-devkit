---
okftype: reference.concept
description: "汇总基于矢量数据寄存器的复合计算接口，列出各接口的计算公式和公共头文件。"
---
# 概述

复合计算接口提供寄存器级的逐元素复合运算。下表公式描述`mask`选中的有效元素，$i$表示元素索引，`value`表示标量，$\alpha$表示标量斜率，$\alpha_i$表示矢量斜率的第$i$个元素；`dst`表示目的操作数或函数返回的计算结果，`result`表示函数返回的计算结果。掩码未选中元素的处理及边界值行为请参见各接口说明。

## API列表

**表1** 复合计算接口

| 接口名称 | 接口描述 | 最细粒度公共头文件 |
| --- | --- | --- |
| [asc_abs_sub](asc_abs_sub.md) | $dst_i = \lvert src0_i - src1_i \rvert$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_axpy](asc_axpy.md) | $dst_i = src_i \times value + dst_i$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_fma](asc_fma.md) | $result_i = src0_i \times src1_i + src2_i$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_leakyrelu](asc_leakyrelu.md) | $dst_i = \begin{cases} src_i & src_i > 0 \\ src_i \times \alpha & src_i \leq 0 \end{cases}$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_madd](asc_madd.md) | $dst_i = dst_i \times src0_i + src1_i$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_mul_scalar_float2half_rna](asc_mul_scalar_float2half_rna.md) | $dst_i = round\_to\_half(src_i \times value)$<br>其中，`round_to_half`表示将`float`类型的乘积按ROUND模式舍入为最近可表示的`half`值，中间值向远离0的方向舍入。<br>结果写入位置由`dst_pos`指定：`ASC_POSITION_EVEN`写入偶数索引位置，`ASC_POSITION_ODD`写入奇数索引位置，另一组位置置0。 | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_mula](asc_mula.md) | $dst_i = src0_i \times src1_i + dst_i$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_prelu](asc_prelu.md) | $dst_i = \begin{cases} src0_i & src0_i \geq 0 \\ src0_i \times \alpha_i & src0_i < 0 \end{cases}$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_relu](asc_relu.md) | $dst_i = \max(0, src_i)$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_exp_sub](asc_exp_sub.md) | $result_i = e^{src0_i - src1_i}$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_exp_sub_half2float](asc_exp_sub.md) | $\begin{cases} result_i = e^{float(src0_{2i}) - float(src1_{2i})} & \text{提取偶数索引元素} \\ result_i = e^{float(src0_{2i+1}) - float(src1_{2i+1})} & \text{提取奇数索引元素} \end{cases}$ | `c_api/reg_compute/compute/reg_fused.h` |

`asc_axpy`、`asc_madd`和`asc_mula`的公式中，等号右侧的`dst`表示计算前的目的操作数，等号左侧的`dst`表示写回后的结果。

<!-- npu="960" id1 -->
针对Ascend 960DT系列产品，额外支持以下接口：

| 接口名称 | 接口描述 | 最细粒度公共头文件 |
| --- | --- | --- |
| [asc_fms](asc_fms.md) | $result_i = src0_i \times src1_i - src2_i$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_fnma](asc_fnma.md) | $result_i = -(src0_i \times src1_i) + src2_i$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_fnms](asc_fnms.md) | $result_i = -(src0_i \times src1_i) - src2_i$ | `c_api/reg_compute/compute/reg_fused.h` |
<!-- end id1 -->
