---
okftype: reference.concept
description: "汇总基于矢量数据寄存器的基础算术接口，按单目、双目和标量双目运算列出计算公式和公共头文件。"
---
# 概述

基础算术接口提供寄存器级的逐元素算术运算。下表公式描述`mask`选中的有效元素，$i$表示元素索引，`value`表示标量；`dst`表示目的操作数或函数返回的计算结果。掩码未选中元素的处理及边界值行为请参见各接口说明。

## API列表

**表1** 单目运算

| 接口名称 | 接口描述 | 最细粒度公共头文件 |
| --- | --- | --- |
| [asc_abs](asc_abs.md) | $dst_i = \lvert src_i \rvert$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_exp](asc_exp.md) | $dst_i = e^{src_i}$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_ln](asc_ln.md) | $dst_i = \ln(src_i)$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_log](asc_log.md) | $dst_i = \ln(src_i)$，与`asc_ln`同为自然对数运算。 | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_neg](asc_neg.md) | $dst_i = -src_i$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_sqrt](asc_sqrt.md) | $dst_i = \sqrt{src_i}$ | `c_api/reg_compute/compute/reg_arith.h` |

**表2** 双目运算

| 接口名称 | 接口描述 | 最细粒度公共头文件 |
| --- | --- | --- |
| [asc_add](asc_add.md) | 无进位输出：$dst_i = src0_i + src1_i$<br>带进位输出：$\{carry_i, dst_i\} = \{1'b0, src0_i\} + \{1'b0, src1_i\}$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_addc](asc_addc.md) | $\{carry_i, dst_i\} = \{1'b0, src0_i\} + \{1'b0, src1_i\} + \{32'b0, carry\_src_i\}$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_div](asc_div.md) | $dst_i = src0_i / src1_i$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_max](asc_max.md) | $dst_i = \max(src0_i, src1_i)$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_min](asc_min.md) | $dst_i = \min(src0_i, src1_i)$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_mul](asc_mul.md) | $dst_i = src0_i \times src1_i$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_mull](asc_mull.md) | $dst0_i = (src0_i \times src1_i) \bmod 2^{bit}$<br>$dst1_i = (src0_i \times src1_i) \gg bit$<br>其中，$bit = 32$，`dst0`、`dst1`分别保存64位乘积的低32位和高32位。 | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_sub](asc_sub.md) | 无借位输出：$dst_i = src0_i - src1_i$<br>带借位输出：$\{carry_i, dst_i\} = \{1'b0, src0_i\} + \{1'b0, \sim src1_i\} + 33'b1$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_subc](asc_subc.md) | $\{carry_i, dst_i\} = \{1'b0, src0_i\} + \{1'b0, \sim src1_i\} + \{32'b0, carry\_src_i\}$ | `c_api/reg_compute/compute/reg_arith.h` |

带进位或借位的公式中，花括号表示位拼接，`1'b0`、`32'b0`、`33'b1`分别表示1位的0、32位的0、33位的1；源操作数按32位无符号数处理，`dst`保存结果的低32位，`carry`保存最高位进位。减法通过补码加法实现，`carry`为1表示无借位，为0表示有借位；`carry_src`表示输入进位。

**表3** 标量双目运算

| 接口名称 | 接口描述 | 最细粒度公共头文件 |
| --- | --- | --- |
| [asc_add_scalar](asc_add_scalar.md) | $dst_i = src_i + value$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_max_scalar](asc_max_scalar.md) | $dst_i = \max(src_i, value)$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_min_scalar](asc_min_scalar.md) | $dst_i = \min(src_i, value)$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_mul_scalar](asc_mul_scalar.md) | $dst_i = src_i \times value$ | `c_api/reg_compute/compute/reg_arith.h` |
