# Matrix Compute API Sample Introduction

## Overview

These examples demonstrate matrix computation APIs for L1-to-L0 data transfers, matrix multiplication, and copying results from L0C.

## Sample List

| Directory Name | Function Description | Supported Products |
|--------------------------------------------------------------------------------------------| ---------------------------------------------------- | --- |
| [load_data_l12l0_950](./load_data_l12l0_950) |  This example demonstrates how to call `asc_copy_l12l0a` / `asc_copy_l12l0b` and their `_transpose` variants to transfer A / B matrices from L1 to L0A / L0B Buffer | Ascend 950PR&950DT products |
| [asc_copy_l12l0_3d](./asc_copy_l12l0_3d) | Demonstrates 3D transfers from L1 to L0A/L0B for FP16, FP32, and INT8 matrices. | Ascend 950PR&950DT products |
| [asc_copy_l12l0_mx](./asc_copy_l12l0_mx) | Demonstrates L1-to-L0 transfers of FP4/FP8 matrices and their MX scales, with no transpose, a single transpose call, or a loop of transpose calls. | Ascend 950PR&950DT products |
| [asc_copy_l0c2gm](./asc_copy_l0c2gm) | Demonstrates NZ/ND/DN output, quantization, ReLU, and channel split with `asc_copy_l0c2gm`. | Ascend 950PR&950DT products |
| [asc_copy_l0c2l1](./asc_copy_l0c2l1) | Demonstrates L0C-to-L1 NZ movement, quantization, and ReLU with `asc_copy_l0c2l1`. | Ascend 950PR&950DT products |
| [asc_copy_l0c2ub](./asc_copy_l0c2ub) | Demonstrates single- and dual-destination M/N-split movement with `asc_copy_l0c2ub`. | Ascend 950PR&950DT products |
| [mmad](./mmad) |  This example uses int8_t, bfloat16 and float as three input data types to demonstrate how to implement matrix multiplication (C = A x B + Bias) through the C_API | Ascend 950PR&950DT products |
| [mmad_mx](./mmad_mx) | This example demonstrates MX matrix multiplication with quantization through the C API. Matrices A and B use FP4 or FP8 data types, while ScaleA and ScaleB use fp8_e8m0_t. It covers three scenarios: initializing C to zero, initializing C from the BiasTable Buffer, and accumulating from L0C. It also describes K-axis alignment and FP8 tail clearing | Ascend 950PR&950DT products |
| [mmad_gemv](./mmad_gemv) | Demonstrates matrix multiplication with M=1 in both GEMV and standard modes. | Ascend 950PR&950DT products |
| [mmad_unitflag](./mmad_unitflag) | Demonstrates K-tiled accumulation and result transfers with UnitFlag enabled or disabled. | Ascend 950PR&950DT products |
| [matmul](./matmul) | This example takes the float data type as an example to demonstrate how to implement matrix multiplication (C = A x B + Bias) with the C API, where neither A nor B is transposed | Ascend 950PR&950DT products |
