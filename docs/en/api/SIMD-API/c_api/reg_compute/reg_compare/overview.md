# Overview

<!-- md-trans-meta sourceCommit=e79f946e30562d3a46782cb98af6948dd05a76d2 translatedAt=2026-12-28T15:20:41.664Z pushedAt=2026-12-29T08:12:46.158Z nl=2 -->

The comparison computation API provides register-level element-wise comparison operations. In the following table, $i$ denotes the element index, `value` denotes a scalar, and `dst` denotes the destination mask register or the mask result returned by the function. When the comparison result is true, the corresponding bit is 1; otherwise, it is 0. For the behavior of masks and boundary values, see the description of each API.

## API List

**Table 1** Comparison computation API

| API Name | Description | Finest-Granularity Common Header File |
| --- | --- | --- |
| [asc_eq](asc_eq.md) | $dst_i = \begin{cases} 1, & src0_i = src1_i \\ 0, & src0_i \neq src1_i \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_eq_scalar](asc_eq_scalar.md) | $dst_i = \begin{cases} 1, & src_i = value \\ 0, & src_i \neq value \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_ge](asc_ge.md) | $dst_i = (src0_i \geq src1_i)$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_ge_scalar](asc_ge_scalar.md) | $dst_i = \begin{cases} 1, & src_i \geq value \\ 0, & src_i < value \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_gt](asc_gt.md) | $dst_i = (src0_i > src1_i)$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_gt_scalar](asc_gt_scalar.md) | $dst_i = \begin{cases} 1, & src_i > value \\ 0, & src_i \leq value \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_le](asc_le.md) | $dst_i = (src0_i \leq src1_i)$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_le_scalar](asc_le_scalar.md) | $dst_i = \begin{cases} 1, & src_i \leq value \\ 0, & src_i > value \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_lt](asc_lt.md) | $dst_i = (src0_i < src1_i)$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_lt_scalar](asc_lt_scalar.md) | $dst_i = \begin{cases} 1, & src_i < value \\ 0, & src_i \geq value \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_ne](asc_ne.md) | $dst_i = (src0_i \neq src1_i)$ | `c_api/reg_compute/compute/reg_compare.h` |
| [asc_ne_scalar](asc_ne_scalar.md) | $dst_i = \begin{cases} 1, & src_i \neq value \\ 0, & src_i = value \\ \end{cases}$ | `c_api/reg_compute/compute/reg_compare.h` |
