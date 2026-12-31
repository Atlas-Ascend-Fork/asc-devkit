# Overview

<!-- md-trans-meta sourceCommit=fd9411aa6a86d5c0cc5842f288d30423f6db5ffa translatedAt=2026-12-07T05:55:30.301Z pushedAt=2026-12-28T11:32:46.915Z nl=2 -->

This document describes the basic characteristics, data types, and operation behavior of floating-point computation in Ascend C, helping developers understand the precision characteristics of floating-point operations and fully leverage hardware performance while ensuring precision. Floating-point numbers can only approximate real numbers, and the same operation may produce different results under different implementations (hardware, operation order). Understanding these characteristics is the basis for writing correct and high-performance floating-point operators.

## Chapter Organization

- **[Floating-Point Computation Basics](./floating_point_basics.md)**: The IEEE-754 encoding format of floating-point numbers, normal and subnormal numbers, special values, associativity and operation order, fused multiply-add, saturation and overflow handling, and rounding modes.
- **[Ascend C Data Type Summary](./ascendc_data_type_summary.md)**: The type overview, data range, and precision attributes of each floating-point data type supported by Ascend C, as well as low-precision and high-performance floating-point characteristics such as the FP8 and FP4 floating-point number formats (including MX scaling computation), the hifloat data format, and the HF computation mode.
- **[Floating-Point Operations](./floating_point_operation.md)**: Introduces the operations involving floating-point numbers by API and programming paradigm, including the floating-point related APIs and floating-point behavior differences of Reg vector computation, SIMT operation, and Cube operation.

## Reading Recommendations

- Developers who are new to floating-point precision issues are recommended to start with [Floating-Point Computation Basics](./floating_point_basics.md), focusing on the impact of rounding modes and saturation and overflow handling on numerical results.
- Developers who care about the value range, encoding method, and conversion rules of specific data types can directly refer to the corresponding data type section in [Ascend C Data Type Summary](./ascendc_data_type_summary.md).
- Developers who need to understand the floating-point behavior and available APIs of a certain type of operation (vector computation, SIMT operation, matrix computation) can refer to the corresponding operation section in [Floating-Point Operations](./floating_point_operation.md).
