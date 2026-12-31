# Overview

<!-- md-trans-meta sourceCommit=e79f946e30562d3a46782cb98af6948dd05a76d2 translatedAt=2026-12-28T15:26:07.383Z pushedAt=2026-12-29T08:12:46.167Z nl=2 -->

The compound computation API provides register-level element-wise compound operations. The formulas in the following table describe the valid elements selected by `mask`, where $i$ represents the element index, `value` represents a scalar, $\alpha$ represents the scalar slope, and $\alpha_i$ represents the $i$-th element of the vector slope. `dst` represents the destination operand or the calculation result returned by the function, and `result` represents the calculation result returned by the function. For the handling of elements not selected by the mask and the boundary value behavior, see the description of each API.

## API List

**Table 1** Compound computation API

| API Name | API Description | Finest-Granularity Common Header File |
| --- | --- | --- |
| [asc_abs_sub](asc_abs_sub.md) | $dst_i = \lvert src0_i - src1_i \rvert$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_axpy](asc_axpy.md) | $dst_i = src_i \times value + dst_i$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_fma](asc_fma.md) | $result_i = src0_i \times src1_i + src2_i$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_leakyrelu](asc_leakyrelu.md) | $dst_i = \begin{cases} src_i & src_i > 0 \\ src_i \times \alpha & src_i \leq 0 \end{cases}$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_madd](asc_madd.md) | $dst_i = dst_i \times src0_i + src1_i$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_mul_scalar_float2half_rna](asc_mul_scalar_float2half_rna.md) | $dst_i = round\_to\_half(src_i \times value)$<br>Here, `round_to_half` represents rounding the `float`-type product to the nearest representable `half` value in ROUND mode, with intermediate values rounded away from zero.<br>The result write position is specified by `dst_pos`: `ASC_POSITION_EVEN` writes to even-index positions, `ASC_POSITION_ODD` writes to odd-index positions, and the other group of positions is set to 0. | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_mula](asc_mula.md) | $dst_i = src0_i \times src1_i + dst_i$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_prelu](asc_prelu.md) | $dst_i = \begin{cases} src0_i & src0_i \geq 0 \\ src0_i \times \alpha_i & src0_i < 0 \end{cases}$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_relu](asc_relu.md) | $dst_i = \max(0, src_i)$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_exp_sub](asc_exp_sub.md) | $result_i = e^{src0_i - src1_i}$ | `c_api/reg_compute/compute/reg_fused.h` |
| [asc_exp_sub_half2float](asc_exp_sub.md) | $\begin{cases} result_i = e^{float(src0_{2i}) - float(src1_{2i})} & \text{ Extract even-index elements} \\ result_i = e^{float(src0_{2i+1}) - float(src1_{2i+1})} & \text{ Extract odd-index elements} \end{cases}$ | `c_api/reg_compute/compute/reg_fused.h` |

In the formulas of `asc_axpy`, `asc_madd`, and `asc_mula`, `dst` on the right side of the equal sign represents the destination operand before the calculation, and `dst` on the left side of the equal sign represents the result after write-back.
