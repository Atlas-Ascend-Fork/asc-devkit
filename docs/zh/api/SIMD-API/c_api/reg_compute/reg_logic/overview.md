---
okftype: reference.concept
description: "汇总基于矢量数据寄存器的逻辑计算接口，列出各接口的计算公式和公共头文件。"
---
# 概述

逻辑计算接口提供寄存器级的按位逻辑和移位运算。下表公式描述`mask`选中的有效元素，$i$表示元素索引，`shift`表示移位位数，`dst`表示目的操作数或函数返回的计算结果。掩码未选中元素的处理及移位约束请参见各接口说明。

## API列表

**表1** 逻辑计算接口

| 接口名称 | 接口描述 | 最细粒度公共头文件 |
| --- | --- | --- |
| [asc_and](asc_and.md) | $dst_i = src0_i \& src1_i$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_not](asc_not.md) | $dst_i = \sim src_i$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_or](asc_or.md) | $dst_i = src0_i \,\vert \, src1_i$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_shiftleft](asc_shiftleft.md) | $dst_i = src_i \ll shift_i$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_shiftleft_scalar](asc_shiftleft_scalar.md) | $dst_i = src_i \ll shift$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_shiftright](asc_shiftright.md) | $dst_i = src_i \gg shift_i$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_shiftright_scalar](asc_shiftright_scalar.md) | $dst_i = src_i \gg shift$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_xor](asc_xor.md) | $dst_i = src0_i \oplus src1_i$ | `c_api/reg_compute/compute/reg_logic.h` |
