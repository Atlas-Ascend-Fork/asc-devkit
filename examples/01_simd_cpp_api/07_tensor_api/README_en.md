# Tensor API Sample Introduction

## Overview

This directory contains samples that directly include `tensor_api/tensor.h` and use the Tensor API programming model. The samples are organized by capability: data movement, matrix computation, register vector computation, and performance best practices.

## Directory Structure

| Directory | Description |
| --- | --- |
| [00_introduction](./00_introduction) | Introduction samples: HelloWorld, vector add, matrix multiplication, CV fusion, and register vector computation. |
| [01_utilities](./01_utilities) | Kernel-side utilities: printf, assert, dump, and clock. |
| [02_features](./02_features) | Feature samples: ACLGraph framework integration. |
| [03_data_move](./03_data_move) | Data movement among GM/UB/L1/L0C via `copy`, plus custom Copy Operation samples. |
| [04_matrix_compute](./04_matrix_compute) | Matrix multiplication via `mmad`, including matmul, batch matmul, quantization, split-k, convolution, and the MxFP4 high-performance tutorial. |
| [05_reg_vector_compute](./05_reg_vector_compute) | Register vector computation based on `reg_tensor`. |
| [06_best_practices](./06_best_practices) | Performance best practices for matrix computation, fusion, and memory access. |

## Introduction

| Sample | Description |
| --- | --- |
| [00_quickstart](./00_introduction/00_quickstart/hello_world) | HelloWorld kernel demonstrating Tensor API initialization and kernel launch. |
| [01_add](./00_introduction/01_add) | Element-wise add via GM→UB→GM copies and register computation using the Tensor API. |
| [02_matrix](./00_introduction/02_matrix/matmul) | Introductory matrix multiplication using the Tensor API. |
| [03_fusion_operation](./00_introduction/03_fusion_operation/matmul_leakyrelu) | Matmul and LeakyRelu CV fusion using the Tensor API. |
| [04_reg_compute](./00_introduction/04_reg_compute/gelu) | GELU using the Tensor API register vector interfaces. |

## Utilities

| Sample | Description |
| --- | --- |
| [00_printf](./01_utilities/00_printf) | Demonstrates the Tensor API `print` in a Tensor API matmul sample. |
| [01_assert](./01_utilities/01_assert) | Demonstrates `ascendc_assert` in a Tensor API matmul sample. |
| [02_dump](./01_utilities/02_dump) | Uses the Tensor API `print_tensor` to print GM, L1, and L0C data. |
| [03_clock](./01_utilities/03_clock) | Uses the Tensor API `get_system_cycle` to measure execution cycles. |

## Features

| Sample | Description |
| --- | --- |
| [00_framework_integration](./02_features/00_framework_integration) | Implements an Add kernel with the Tensor API and captures/replays runtime tasks via ACLGraph (single/double stream). |

## Data Movement

| Sample | Description |
| --- | --- |
| [00_copy_in](./03_data_move/00_copy_in) | Implements copy-in interfaces and dynamic-shape matrix multiplication with Bias using the Tensor API, demonstrating GM-to-L1 and L1-to-L0 data movement and mmad computation. |
| [01_copy_out](./03_data_move/01_copy_out) | Implements copy-out interfaces and dynamic-shape matrix multiplication with Bias using the Tensor API, demonstrating L0C-to-GM and L0C-to-UB data movement and mmad computation. |
| [02_custom_copy_op](./03_data_move/02_custom_copy_op) | Implements batched-input flattening and shared-weight QKV projection with a custom Tensor API Copy Operation. |

## Matrix Computation

| Sample | Description |
| --- | --- |
| [00_mmad](./04_matrix_compute/00_mmad) | Implements dynamic-shape matrix multiplication and in-path quantization using the Tensor API. |
| [01_matmul](./04_matrix_compute/01_matmul) | Implements matrix multiplication using the Tensor API static programming model. |
| [02_batch_matmul](./04_matrix_compute/02_batch_matmul) | Implements Batch Matmul with Bias using the Tensor API programming model. |
| [03_quant_matmul](./04_matrix_compute/03_quant_matmul) | Implements a 1:2 AIC:AIV QuantMatmul sample using the Tensor API. |
| [04_matmul_split_k](./04_matrix_compute/04_matmul_split_k) | Implements multi-core matrix multiplication with K-axis splitting using the Tensor API. |
| [05_conv2d_forward](./04_matrix_compute/05_conv2d_forward) | Implements Conv2D Forward using the Tensor API and supports NC1HWC0, NCHW, and NHWC GM input/output formats. |

## Register Vector Computation

| Sample | Description |
| --- | --- |
| [abs_diff](./05_reg_vector_compute/abs_diff) | Computes the element-wise absolute difference of two float Tensors. |
| [add](./05_reg_vector_compute/add) | Implements element-wise addition of two float Tensors. |
| [cast](./05_reg_vector_compute/cast) | Implements element-wise data type conversion in multiple scenarios. |
| [compare](./05_reg_vector_compute/compare) | Implements multi-scenario data comparison using `operator>`. |
| [copy_vector](./05_reg_vector_compute/copy_vector) | Implements GM-to-UB, UB-to-GM, and UB-to-UB data movement in multiple layout scenarios on the AIV. |
| [data_reorder](./05_reg_vector_compute/data_reorder) | Implements data reordering using `deinterleave`. |
| [fill](./05_reg_vector_compute/fill) | Implements the fill operation in scalar-filling mode. |
| [fma](./05_reg_vector_compute/fma) | Implements element-wise fused multiply-add on three float Tensors. |
| [gather](./05_reg_vector_compute/gather) | Gathers half elements from a source register according to an index Tensor. |
| [histograms](./05_reg_vector_compute/histograms) | Implements cumulative histogram statistics over the upper half region. |
| [mull](./05_reg_vector_compute/mull) | Implements element-wise multiplication that outputs the high and low 32 bits of each product. |
| [reduction_compute](./05_reg_vector_compute/reduction_compute) | Implements reduce_sum/reduce_max/reduce_min reduction computations. |
| [reg_load_store](./05_reg_vector_compute/reg_load_store) | Demonstrates unaligned copying, block-wise maximum reduction, and aligned mask register transfers. |
| [rms_norm_tensor_high_performance](./05_reg_vector_compute/rms_norm_tensor_high_performance) | Optimizes RMSNorm in seven stages using multiple cores, double buffering, and pairwise accumulation. |
| [shift_left](./05_reg_vector_compute/shift_left) | Implements element-wise left shift with a Tensor of shift amounts. |
| [softmax_tensor_performance_story](./05_reg_vector_compute/softmax_tensor_performance_story) | Compare seven row-wise Softmax scenarios covering reductions, data transfers, and vector function fusion. |
| [trunc](./05_reg_vector_compute/trunc) | Implements element-wise truncation toward zero on floating-point inputs. |

## Performance Best Practices

| Sample | Description |
| --- | --- |
| [00_matmul_mxfp4_high_performance](./06_best_practices/01_matrix_compute/00_matmul_mxfp4_high_performance) | High-performance MxFP4 Matmul Tensor API sample based on the static Tensor programming model. |
| [01_matmul_mxfp4_high_performance_tutorial](./06_best_practices/01_matrix_compute/01_matmul_mxfp4_high_performance_tutorial) | Step-by-step MxFP4 Matmul Tensor API tutorial that selects one of eight optimization scenarios (Scenario 0-7) through SCENARIO_NUM. |
| [00_matmul_bias_fusion](./06_best_practices/03_fusion_compute/00_matmul_bias_fusion) | Implements Cube-Vector (CV) fusion computation with Bias using the Tensor API. |
| [01_flash_attention](./06_best_practices/03_fusion_compute/01_flash_attention) | Implements the complete FlashAttention forward pass, demonstrating Cube matmul and Vector online-softmax CV cooperation. |
| [00_bank_conflict](./06_best_practices/04_memory_access/00_bank_conflict) | Introduces bank conflicts and mitigation methods based on the Tensor API. |

## Old Path → New Path

| Old Path | New Path |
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

## Products and Architecture

The samples in this directory target the Ascend 950PR&950DT series and are compiled with `dav-3510`. Refer to each sample README for its CANN version and run mode.
