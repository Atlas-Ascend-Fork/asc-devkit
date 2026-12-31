# Floating-Point Operations

<!-- md-trans-meta sourceCommit=fd9411aa6a86d5c0cc5842f288d30423f6db5ffa translatedAt=2026-12-07T05:53:03.058Z pushedAt=2026-12-28T11:32:46.914Z nl=2 -->

## Overview

This chapter describes floating-point operations in Ascend C, which are divided into the following three parts by API and programming paradigm:

- **Reg operations**: Reg vector computation APIs, which perform vector computation with Reg vector computation registers as the operation objects, such as Add, Mul, Axpy, and Cast. This capability is newly added in the Ascend 950PR&950DT products and belongs to the SIMD programming paradigm.
- **SIMT operations**: Thread-granularity operations under the SIMT programming paradigm, including built-in arithmetic operators and mathematical functions. The usage is consistent with the conventional C/C++ style.
- **Cube operations**: The cube computation programming model of the Cube core, covering the complete path from data movement in, matrix multiplication and addition, to result movement out (Fixpipe real-time quantization and ReLU), and belongs to the SIMD programming paradigm.

## Reg Operations

Reg vector computation is a vector computation manner with Reg vector computation registers as the operation objects. It belongs to the SIMD programming paradigm and is used through the [Reg vector computation basic APIs](../../../api/SIMD-API/basic_api/reg_vector_compute/overview.md) and the [Reg vector computation C APIs](../../../api/SIMD-API/c_api/reg_compute/reg_compute.md). This capability is newly added in the Ascend 950PR&950DT products.

### Related APIs

The Reg operation-related APIs are linked by level as follows. For the function of each API, the supported floating-point data types, and the product support status, see the corresponding documents:

- **Basic APIs**: [Reg vector computation](../../../api/SIMD-API/basic_api/reg_vector_compute/reg_vector_compute.md), covering Reg data movement in and out, basic arithmetic (Add, Mul, Div, Exp, Ln, Log, etc.), compound computation (Axpy, MulDstAdd, Fma, etc.), precision conversion (Cast), comparison and selection, reduction, logical computation, and mask register operations.
- **C APIs**: [Reg vector computation C APIs](../../../api/SIMD-API/c_api/reg_compute/reg_compute.md), corresponding to the basic APIs in function, with the `asc_` prefix added to the same-name functions (asc_add, asc_fma, asc_float2half, etc.).
- **High-order APIs**: [Fma](../../../api/SIMD-API/adv_api/math_compute/Fma_interface/Fma.md) computes src0 × src1 + src2 element by element (single rounding), with LocalTensor as the operation object. It is implemented by calling the basic APIs and supports half and float.

For the precision standard of each API, see [Reg Vector Compute API Precision Standard Summary](../../../api/appendix/reg_vector_compute_interface_precision_standard_summary.md).

## SIMT Operations

SIMT operations refer to floating-point operations executed at thread granularity under the SIMT programming paradigm. They run on the AIV core and are used through the [SIMT APIs](../../../api/SIMT-API/overview.md). SIMT operations do not distinguish API levels, and floating-point operations are expressed in two manners:

- **C/C++ operators and implicit type conversion**: Types such as float, half, and bfloat16_t support built-in arithmetic operators such as `+`, `-`, `*`, and `/`, as well as implicit type conversion. The usage is consistent with standard C/C++.
- **Mathematical functions and type conversion functions**: The mathematical functions are aligned with the C standard mathematical library in form.

### Related APIs

The SIMT operation-related APIs are linked as follows. For the precision standard, Subnormal support status, and the impact of compilation options of each function, see the corresponding documents:

- **Mathematical functions**: [SIMT mathematical functions](../../../api/SIMT-API/math_functions/math_functions.md), organized by data type:
  - float-type mathematical library functions (`expf`, `logf`, `sinf`, `fmaf`, `floorf`, `isfinite`, etc., aligned with the C standard mathematical library);
  - half-type functions (`__hadd`, `__hfma`, and other arithmetic functions; `hexp`, `hlog`, and other mathematical library functions; `__float2half_rn` and other precision conversion functions; and the half short vector versions);
  - bfloat16-type functions (organized in the same manner as the half type, with the same-name prefix but operating on the bfloat16_t type, including the bfloat16x2 short vector versions);
  - fp8-type functions (fp8 data type introduction and data conversion functions).
- **Data type conversion**: [SIMT data type conversion](../../../api/SIMT-API/math_functions/data_type_conversion/overview.md). The explicit conversion APIs are named in the "source type2target type_rounding mode[_saturation suffix]" format (such as __float2half_rn_sat), and implicit conversion is automatically executed by the compiler.
- **Other SIMT APIs** (synchronization, atomic operations, Warp functions, memory access, etc.): [SIMT API overview](../../../api/SIMT-API/overview.md).

For the precision standard summary of each API, see [SIMT API Precision Standard Summary](../../../api/appendix/SIMT_interface_precision_standard_summary.md).

## Cube Operations

Cube operations correspond to the cube computation programming model of Ascend C, covering the complete path of the Cube core from data movement in, matrix multiplication and addition, to result movement out, and belong to the SIMD programming paradigm.

### Cube Compute Unit

There are three basic compute units in the AI Core: the Cube compute unit, the Vector compute unit, and the Scalar compute unit. The Cube compute unit is responsible for executing cube operations. Taking the half data type as an example, each Cube execution can complete the multiplication of two 16x16 matrices of the half type. The Cube compute unit can directly access only three dedicated buffers: the L0A Buffer stores the left matrix, the L0B Buffer stores the right matrix, and the L0C Buffer stores the computation result and the accumulation initial value. The input matrices are generally first moved from Global Memory to the larger L1 Buffer, and then loaded to L0A or L0B. For details about the hardware architecture, see [Cube Compute Unit](../../../api/SIMD-API/basic_api/cube_compute_ISASI/overview/cube_compute_unit.md).

### Cube Computation Path

Ascend C provides four types of APIs for the cube computation programming model, which respectively carry the movement capability and computation capability of each path in the Cube core:

1. **Data movement in (DataCopy)**: Moves the original A and B matrices, as well as data such as Bias and quantization coefficients, from Global Memory to the L1 Buffer.
2. **Data loading (LoadData)**: Loads the A and B matrices from the L1 Buffer to the L0A Buffer/L0B Buffer in preparation for computation, and completes the fractal format conversion during the loading process. Bias is moved to the BiasTable Buffer, and quantization coefficients are moved to the Fixpipe Buffer.
3. **Cube multiplication and addition (Mmad)**: Executes matrix multiplication and addition C = A × B + C on the data in the L0A Buffer, L0B Buffer, and BiasTable Buffer, and outputs the result to the L0C Buffer.
4. **Data movement out (Fixpipe)**: Moves the result in the L0C Buffer to GM, UB, or L1. During the movement process, the quantization coefficients, bias, and other data in the Fixpipe Buffer can be used to execute real-time computation such as real-time quantization, real-time ReLU, and real-time channel merging.

For the complete process of cube computation and each API, see [Cube Computation Process](../../../api/SIMD-API/basic_api/cube_compute_ISASI/overview/cube_compute_flow.md) and [Cube Computation (ISASI)](../../../api/SIMD-API/basic_api/cube_compute_ISASI/cube_compute_ISASI.md).

### Related APIs

The Cube operation-related APIs are linked by level as follows. For the function of each API and the product support status, see the corresponding documents:

- **Basic APIs**: [Cube computation (ISASI)](../../../api/SIMD-API/basic_api/cube_compute_ISASI/cube_compute_ISASI.md), covering cube computation movement in (DataCopy and LoadData), Mmad computation (Mmad, MmadMx, MmadBitMode, MmadWithSparse), cube computation movement out (Fixpipe), as well as fractal and auxiliary configuration.
- **C APIs**: [C API cube computation](../../../api/SIMD-API/c_api/cube_compute/cube_compute.md), corresponding to the basic APIs.
- **Advanced APIs**: [Matmul (cube computation advanced API)](../../../api/SIMD-API/adv_api/cube_compute/cube_compute.md), covering the Kernel-side and Tiling-side APIs of Matmul, encapsulating Tiling splitting and pipeline optimization, and supporting conventional Matmul, HF32 mode, and MxMatmul scenarios.
