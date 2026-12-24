---
okftype: reference.concept
description: "汇总基于矢量数据寄存器的归约计算接口，列出各接口的计算公式和公共头文件。"
---
# 概述

归约计算接口提供寄存器级的归约运算。下表中，$i$表示从0开始的元素索引，$src_i$、$dst_i$分别表示源、目的矢量数据寄存器的第$i$个元素，$mask_i = 1$表示源操作数的第$i$个元素参与计算。掩码及边界值行为请参见各接口说明。

## API列表

**表1** 归约计算接口

| 接口名称 | 接口描述 | 最细粒度公共头文件 |
| --- | --- | --- |
| [asc_pair_reduce_sum](asc_pair_reduce_sum.md) | $dst_i = src_{2i} + src_{2i+1} \quad (0 \leq i < \frac{N}{2})$<br>其中，$N$表示源矢量数据寄存器的元素总数。 | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_max](asc_reduce_max.md) | $\begin{aligned} dst_0 &= \max\{src_i \mid mask_i = 1\} \\ dst_1 &= \operatorname{argmax}\{src_i \mid mask_i = 1\} \end{aligned}$ | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_max_datablock](asc_reduce_max_datablock.md) | $dst_k = \max\{src_i \mid kB \leq i < (k + 1)B,\ mask_i = 1\}$ | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_min](asc_reduce_min.md) | $\begin{aligned} dst_0 &= \min\{src_i \mid mask_i = 1\} \\ dst_1 &= \operatorname{argmin}\{src_i \mid mask_i = 1\} \end{aligned}$ | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_min_datablock](asc_reduce_min_datablock.md) | $dst_k = \min\{src_i \mid kB \leq i < (k + 1)B,\ mask_i = 1\}$ | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_sum](asc_reduce_sum.md) | $dst_0 = \sum_{\{i \mid mask_i = 1\}} src_i$ | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_sum_datablock](asc_reduce_sum_datablock.md) | $dst_k = \sum_{\{i \mid kB \leq i < (k + 1)B,\ mask_i = 1\}} src_i$ | `c_api/reg_compute/compute/reg_reduce.h` |

DataBlock归约公式中，$k$表示从0开始的DataBlock索引，$B$表示一个DataBlock（32B）内的元素个数；$kB$至$(k+1)B-1$为第$k$个DataBlock的元素索引范围。

`argmax`、`argmin`表示极值对应的索引，存在多个极值时保留最小索引，索引的原始位模式保存在`dst`的第1个元素。

<!-- npu="960" id1 -->
针对Ascend 960DT系列产品，额外支持以下接口：

| 接口名称 | 接口描述 | 最细粒度公共头文件 |
| --- | --- | --- |
| [asc_datablock_reduce_max_stride](asc_datablock_reduce_max_stride.md) | 按掩码对每个DataBlock求最大值，在对应块中存放最大值、块内索引和`isNaN`标志。 | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_datablock_reduce_min_stride](asc_datablock_reduce_min_stride.md) | 按掩码对每个DataBlock求最小值，在对应块中存放最小值、块内索引和`isNaN`标志。 | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_datablock_reduce_sum_stride](asc_datablock_reduce_sum_stride.md) | 按掩码对每个DataBlock求和，将和值写入对应块的第0个元素。 | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_pair_reduce_sum_stride](asc_pair_reduce_sum_stride.md) | 按掩码对相邻元素两两求和；`half`的和值存放在每4个元素的前两个位置，`float`的和值存放在偶数下标位置。 | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_max_last_elem](asc_reduce_max_last_elem.md) | 合并各DataBlock的块内归约结果，输出最大值及其全局索引。 | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_min_last_elem](asc_reduce_min_last_elem.md) | 合并各DataBlock的块内归约结果，输出最小值及其全局索引。 | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_sum_last_elem](asc_reduce_sum_last_elem.md) | 对各DataBlock的第0个元素求和，将结果写入目的寄存器的第0个元素。 | `c_api/reg_compute/compute/reg_reduce.h` |
<!-- end id1 -->
