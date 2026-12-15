# C API样例介绍

## 概述

本目录介绍Ascend C SIMD C API的使用方法，涵盖数据搬运、矢量计算、矩阵计算、同步控制和原子操作。

## 样例列表

| 目录名称  | 功能描述 |
| --------- | --------- |
| [00_data_movement](./00_data_movement) | 本样例路径包含了与数据搬运相关的多个C API的样例，展示了数据搬运接口的使用。|
| [01_memory_vector_compute](./01_memory_vector_compute) | 本路径下包含Memory矢量计算样例。|
| [02_reg_vector_compute](./02_reg_vector_compute) | 本路径下包含了与矢量数据计算相关的多个API的样例，基于Reg编程接口实现。|
| [03_matrix_compute](./03_matrix_compute) | 本样例路径以Mmad等算子为示例，展示了矩阵计算接口的使用。|
| [04_sync_control](./04_sync_control) | 本目录包含核间同步、流水同步和互斥锁样例。|
| [05_atomic](./05_atomic) | 本目录包含标量原子操作和数据搬运原子操作样例。|
