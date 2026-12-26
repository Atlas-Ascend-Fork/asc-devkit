# MTE2支持Pre-Allocation

## 概述

Double Buffer场景下，当访存请求发送量不足时，流水会出现请求间隙，最终导致算子无法打满带宽。为解决该问题，Ascend 960DT系列产品支持MTE2指令在与前序指令存在数据依赖的情况下仍可提前发出，并由硬件保证数据返回时依然维持原有的依赖关系。该功能可通过为MTE2指令启用Pre-Allocation来实现。

## 原理分析

Double Buffer场景下，受总线乱序返回等因素影响，系统会引入一定的访问延迟（Latency），并最终表现为流水中的Bubble（间隙）。[图1](#fig_pre_allocation_1)演示了矩阵运算中的部分搬运流水：A矩阵与B矩阵分别占用一块L1 Buffer，分别进行搬入。由于A0与A1复用同一块L1 Buffer，A1的搬入需以A0的搬出为前提。受上述延迟影响，B0与A1的MTE2流水之间产生Bubble，进而导致带宽未能被充分打满。

**图1**  Double Buffer场景出现Bubble<a id="fig_pre_allocation_1"></a>  
![](../../figures/svg/pre_allocation_1.drawio.svg)

启用Pre-Allocation：为解决上述场景问题，可提前发出MTE2指令，从GM读取数据到ROB（Reorder Buffer，重排序缓冲区），等到同步关系解除时再将数据返回到UB，从而减少Bubble，如[图2](#fig_pre_allocation_2)所示。

**图2**  Pre-Allocation消除Bubble<a id="fig_pre_allocation_2"></a>  
![](../../figures/svg/pre_allocation_2.drawio.svg)

### 注意事项

- 该特性仅适用于Ascend 960DT系列产品，且仅对MTE2搬运生效。
- 若该搬运指令所读取的数据为前一条指令的输出，则应设置同步依赖关系，并禁用Pre-Allocation功能。
- 该特性适用于存在MTE2前置同步关系的场景（如MTE3→MTE2、V→MTE2等）；若MTE2不存在前置同步约束，则启用该特性不会带来额外收益。
