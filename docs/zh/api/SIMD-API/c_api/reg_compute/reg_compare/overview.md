---
okftype: reference.concept
description: "汇总基于矢量数据寄存器的比较计算接口，列出各接口的计算公式和公共头文件。"
---
# 概述

比较计算接口提供寄存器级的逐元素比较运算。下表中，$i$表示元素索引，`value`表示标量，`dst`表示目的掩码寄存器或函数返回的掩码结果；比较结果为真时对应比特位为1，否则为0。掩码及边界值行为请参见各接口说明。

## API列表

**表1** 比较计算接口

| 接口名称 | 接口描述 | 最细粒度公共头文件 |
| --- | --- | --- |
| [asc_eq](asc_eq.md) | $dst_i = \begin{cases} 1, & src0_i = src1_i \\ 0, & src0_i \neq src1_i \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_eq_scalar](asc_eq_scalar.md) | $dst_i = \begin{cases} 1, & src_i = value \\ 0, & src_i \neq value \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_ge](asc_ge.md) | $dst_i = (src0_i \geq src1_i)$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_ge_scalar](asc_ge_scalar.md) | $dst_i = \begin{cases} 1, & src_i \geq value \\ 0, & src_i < value \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_gt](asc_gt.md) | $dst_i = (src0_i > src1_i)$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_gt_scalar](asc_gt_scalar.md) | $dst_i = \begin{cases} 1, & src_i > value \\ 0, & src_i \leq value \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_le](asc_le.md) | $dst_i = (src0_i \leq src1_i)$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_le_scalar](asc_le_scalar.md) | $dst_i = \begin{cases} 1, & src_i \leq value \\ 0, & src_i > value \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_lt](asc_lt.md) | $dst_i = (src0_i < src1_i)$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_lt_scalar](asc_lt_scalar.md) | $dst_i = \begin{cases} 1, & src_i < value \\ 0, & src_i \geq value \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_ne](asc_ne.md) | $dst_i = (src0_i \neq src1_i)$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_ne_scalar](asc_ne_scalar.md) | $dst_i = \begin{cases} 1, & src_i \neq value \\ 0, & src_i = value \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
