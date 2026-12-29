# Tensor API样例介绍

## 概述

本目录收录直接包含`tensor_api/tensor.h`并使用Tensor API编程方式实现的样例，按能力分层组织，涵盖数据搬运、矩阵计算、寄存器矢量计算和性能最佳实践。

## 目录结构

| 目录 | 说明 |
| --- | --- |
| [00_introduction](./00_introduction) | 入门样例：HelloWorld、向量加法、矩阵乘、CV融合和寄存器矢量计算。 |
| [01_utilities](./01_utilities) | 内核侧调测：printf、assert、dump 和 clock。 |
| [02_features](./02_features) | 特性样例：ACLGraph 框架接入。 |
| [03_data_move](./03_data_move) | 使用`copy`完成GM/UB/L1/L0C之间的数据搬运，以及自定义Copy Operation。 |
| [04_matrix_compute](./04_matrix_compute) | 使用`mmad`完成矩阵乘加，覆盖matmul、batch matmul、量化、split-k、卷积和MxFP4高性能教程。 |
| [05_reg_vector_compute](./05_reg_vector_compute) | 基于`reg_tensor`的寄存器矢量计算。 |
| [06_best_practices](./06_best_practices) | 矩阵、融合与访存方向的性能最佳实践。 |

## 入门

| 样例 | 功能描述 |
| --- | --- |
| [00_quickstart](./00_introduction/00_quickstart/hello_world) | HelloWorld核函数，展示Tensor API初始化与内核启动流程。 |
| [01_add](./00_introduction/01_add) | 使用Tensor API完成GM→UB→GM搬运与寄存器逐元素加法。 |
| [02_matrix](./00_introduction/02_matrix/matmul) | 使用Tensor API完成矩阵乘入门计算。 |
| [03_fusion_operation](./00_introduction/03_fusion_operation/matmul_leakyrelu) | 使用Tensor API实现Matmul与LeakyRelu的CV融合计算。 |
| [04_reg_compute](./00_introduction/04_reg_compute/gelu) | 使用Tensor API寄存器矢量接口实现GELU。 |

## 工具

| 样例 | 功能描述 |
| --- | --- |
| [00_printf](./01_utilities/00_printf) | 在Tensor API矩阵乘样例中演示Tensor API `print`打印。 |
| [01_assert](./01_utilities/01_assert) | 在Tensor API矩阵乘样例中演示`ascendc_assert`断言。 |
| [02_dump](./01_utilities/02_dump) | 使用Tensor API `print_tensor`打印GM、L1、L0C数据。 |
| [03_clock](./01_utilities/03_clock) | 使用Tensor API `get_system_cycle`统计执行周期。 |

## 特性

| 样例 | 功能描述 |
| --- | --- |
| [00_framework_integration](./02_features/00_framework_integration) | 使用Tensor API实现Add核函数，并通过ACLGraph捕获与重放运行时任务（单流/双流）。 |

## 数据搬运

| 样例 | 功能描述 |
| --- | --- |
| [00_copy_in](./03_data_move/00_copy_in) | 基于Tensor API实现copy搬入接口与带Bias的动态Shape矩阵乘法，展示GM到L1、L1到L0的数据搬运以及mmad矩阵乘加计算。 |
| [01_copy_out](./03_data_move/01_copy_out) | 基于Tensor API实现copy搬出接口与带Bias的动态Shape矩阵乘法，展示L0C到GM、L0C到UB的数据搬运以及mmad矩阵乘加计算。 |
| [02_custom_copy_op](./03_data_move/02_custom_copy_op) | 基于自定义Tensor API Copy Operation实现batch输入展平和共享权重QKV投影。 |

## 矩阵计算

| 样例 | 功能描述 |
| --- | --- |
| [00_mmad](./04_matrix_compute/00_mmad) | 基于Tensor API实现动态Shape矩阵乘法和随路量化计算。 |
| [01_matmul](./04_matrix_compute/01_matmul) | 基于Tensor API静态编程范式实现矩阵乘计算。 |
| [02_batch_matmul](./04_matrix_compute/02_batch_matmul) | 基于Tensor API编程方式实现带Bias的Batch Matmul计算。 |
| [03_quant_matmul](./04_matrix_compute/03_quant_matmul) | 基于Tensor API实现AIC:AIV为1:2的QuantMatmul样例。 |
| [04_matmul_split_k](./04_matrix_compute/04_matmul_split_k) | 基于Tensor API实现多核K轴切分矩阵乘计算。 |
| [05_conv2d_forward](./04_matrix_compute/05_conv2d_forward) | 基于Tensor API实现Conv2D Forward计算，支持NC1HWC0、NCHW和NHWC三种GM输入/输出格式。 |

## 寄存器矢量计算

| 样例 | 功能描述 |
| --- | --- |
| [abs_diff](./05_reg_vector_compute/abs_diff) | 对两组float Tensor逐元素计算差的绝对值。 |
| [add](./05_reg_vector_compute/add) | 对两组float Tensor执行逐元素加法。 |
| [cast](./05_reg_vector_compute/cast) | 多场景逐元素数据类型转换。 |
| [compare](./05_reg_vector_compute/compare) | 基于`operator>`实现多场景数据比较。 |
| [copy_vector](./05_reg_vector_compute/copy_vector) | AIV侧GM->UB、UB->GM和UB->UB搬运及多种分形场景。 |
| [data_reorder](./05_reg_vector_compute/data_reorder) | 基于`deinterleave`实现数据重排。 |
| [fill](./05_reg_vector_compute/fill) | `fill`标量填充运算。 |
| [fma](./05_reg_vector_compute/fma) | 对三组float Tensor执行逐元素融合乘加计算。 |
| [gather](./05_reg_vector_compute/gather) | 按照索引Tensor收集源寄存器中的half元素。 |
| [histograms](./05_reg_vector_compute/histograms) | 高半区累计直方图统计。 |
| [mull](./05_reg_vector_compute/mull) | 逐元素乘法并输出乘积的高32位和低32位。 |
| [reduction_compute](./05_reg_vector_compute/reduction_compute) | reduce_sum/reduce_max/reduce_min归约计算。 |
| [reg_load_store](./05_reg_vector_compute/reg_load_store) | 非对齐复制、分块最大值归约和对齐的掩码寄存器搬运。 |
| [rms_norm_tensor_high_performance](./05_reg_vector_compute/rms_norm_tensor_high_performance) | 基于 Tensor API 展示 RMSNorm 从单核逐行计算到多核、双缓冲和二分累加的七个优化阶段。 |
| [shift_left](./05_reg_vector_compute/shift_left) | 按照Tensor移位量执行逐元素左移。 |
| [softmax_tensor_performance_story](./05_reg_vector_compute/softmax_tensor_performance_story) | 通过7个逐行Softmax场景，对比归约、数据搬运和向量函数合并对性能的影响。 |
| [trunc](./05_reg_vector_compute/trunc) | 对浮点输入执行逐元素向零取整。 |

## 性能最佳实践

| 样例 | 功能描述 |
| --- | --- |
| [00_matmul_mxfp4_high_performance](./06_best_practices/01_matrix_compute/00_matmul_mxfp4_high_performance) | MxFP4 Matmul Tensor API高性能样例，展示基于静态Tensor编程的高性能实现路径。 |
| [01_matmul_mxfp4_high_performance_tutorial](./06_best_practices/01_matrix_compute/01_matmul_mxfp4_high_performance_tutorial) | 基于Tensor API实现MxFP4 Matmul分步高性能教程，通过`SCENARIO_NUM`选择场景0–场景7共八档路径。 |
| [00_matmul_bias_fusion](./06_best_practices/03_fusion_compute/00_matmul_bias_fusion) | 基于Tensor API实现Cube和Vector的CV融合计算。 |
| [01_flash_attention](./06_best_practices/03_fusion_compute/01_flash_attention) | 基于Tensor API实现FlashAttention前向算子的完整计算流程，展示Cube矩阵乘与Vector online softmax的CV协作。 |
| [00_bank_conflict](./06_best_practices/04_memory_access/00_bank_conflict) | 基于Tensor API介绍bank冲突及规避方式。 |

## 旧路径 → 新路径

| 旧路径 | 新路径 |
| --- | --- |
| `copy_in_tensor_api` | `03_data_move/00_copy_in` |
| `copy_out_tensor_api` | `03_data_move/01_copy_out` |
| `custom_op_tensor_api` | `03_data_move/02_custom_copy_op` |
| `mmad_tensor_api` | `04_matrix_compute/00_mmad` |
| `matmul_tensor_api` | `04_matrix_compute/01_matmul` |
| `batch_matmul_tensor_api` | `04_matrix_compute/02_batch_matmul` |
| `quant_matmul` | `04_matrix_compute/03_quant_matmul` |
| `matmul_split_k` | `04_matrix_compute/04_matmul_split_k` |
| `conv2d_forward_tensor_api` | `04_matrix_compute/05_conv2d_forward` |
| `experimental/reg_vector_compute/*` | `05_reg_vector_compute/*` |
| `matmul_mxfp4_tensor_api_high_performance` | `06_best_practices/01_matrix_compute/00_matmul_mxfp4_high_performance` |
| `matmul_mxfp4_tensor_api_high_performance_tutorial` | `06_best_practices/01_matrix_compute/01_matmul_mxfp4_high_performance_tutorial` |
| `matmul_bias_fusion` | `06_best_practices/03_fusion_compute/00_matmul_bias_fusion` |
| `flash_attention_tensor_api` | `06_best_practices/03_fusion_compute/01_flash_attention` |
| `bank_conflict` | `06_best_practices/04_memory_access/00_bank_conflict` |

## 产品与架构

本目录样例主要面向Ascend 950PR&950DT系列产品，编译架构为`dav-3510`。各样例的具体CANN版本与运行模式以其README为准。
