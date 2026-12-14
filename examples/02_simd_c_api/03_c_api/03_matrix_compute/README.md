# Matrix Compute API样例介绍

## 概述

本样例集介绍了矩阵计算 API 不同特性的典型用法，包括 L1 到 L0 的数据搬运、矩阵乘法和 L0C 结果搬出。

## 样例列表

| 目录名称 | 功能描述 | 支持的产品 |
|--------------------------------------------------------------------------------------------| ---------------------------------------------------- | --- |
| [load_data_l12l0_950](./load_data_l12l0_950) |  本样例展示如何调用`asc_copy_l12l0a`/`asc_copy_l12l0b`及其`_transpose`接口，将A/B矩阵从L1搬运到L0A/L0B Buffer。 | Ascend 950PR&950DT系列产品 |
| [asc_copy_l12l0_3d](./asc_copy_l12l0_3d) | 使用3D搬运接口将矩阵从L1搬入L0A/L0B，涵盖FP16、FP32和 INT8。 | Ascend 950PR&950DT系列产品 |
| [asc_copy_l12l0_mx](./asc_copy_l12l0_mx) | 使用MX搬运接口将FP4/FP8矩阵及其缩放系数从L1搬入L0，涵盖不转置、单次转置和循环转置。 | Ascend 950PR&950DT系列产品 |
| [asc_copy_l0c2gm](./asc_copy_l0c2gm) | 使用`asc_copy_l0c2gm`演示NZ/ND/DN输出、量化、ReLU和Channel Split。 | Ascend 950PR&950DT系列产品 |
| [asc_copy_l0c2l1](./asc_copy_l0c2l1) | 使用`asc_copy_l0c2l1`演示L0C到L1的NZ搬运及量化、ReLU。 | Ascend 950PR&950DT系列产品 |
| [asc_copy_l0c2ub](./asc_copy_l0c2ub) | 使用`asc_copy_l0c2ub`演示单目标和按M/N维双目标搬运。 | Ascend 950PR&950DT系列产品 |
| [mmad](./mmad) |  本样例以int8_t、bfloat16和float三种输入数据类型为例，演示如何通过C API实现矩阵乘法（C = A × B + Bias） | Ascend 950PR&950DT系列产品 |
| [mmad_mx](./mmad_mx) | 本样例演示如何通过C API实现带量化功能的MX矩阵乘法。A、B矩阵使用FP4或FP8数据类型，ScaleA、ScaleB使用fp8_e8m0_t数据类型；包含C矩阵初始化为0、从BiasTable Buffer初始化以及从L0C累加三种场景，并介绍K轴对齐和FP8尾部清零 | Ascend 950PR&950DT系列产品 |
| [mmad_gemv](./mmad_gemv) | 演示M=1时启用和禁用GEMV模式的矩阵乘法。 | Ascend 950PR&950DT系列产品 |
| [mmad_unitflag](./mmad_unitflag) | 演示沿K轴分块累加时，启用和禁用UnitFlag的计算与结果搬出。 | Ascend 950PR&950DT系列产品 |
| [matmul](./matmul) | 本样例以 float 输入数据类型为例，演示如何通过C API实现矩阵乘法（C = A × B + Bias），A、B矩阵均不转置 | Ascend 950PR&950DT系列产品 |
