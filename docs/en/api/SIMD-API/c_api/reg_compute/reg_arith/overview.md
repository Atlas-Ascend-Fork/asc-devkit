# Overview

<!-- md-trans-meta sourceCommit=e79f946e30562d3a46782cb98af6948dd05a76d2 translatedAt=2026-12-28T15:18:08.561Z pushedAt=2026-12-29T08:12:46.157Z nl=2 -->

The basic arithmetic APIs provide register-level element-wise arithmetic operations. In the formulas in the following tables, `mask` selects the valid elements, $i$ denotes the element index, `value` denotes a scalar, and `dst` denotes the destination operand or the computation result returned by the function. For the handling of elements not selected by the mask and the boundary value behavior, see the description of each API.

## API List

**Table 1** Unary operations

| API Name | API Description | Finest-Grained Common Header File |
| --- | --- | --- |
| [asc_abs](asc_abs.md) | $dst_i = \lvert src_i \rvert$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_exp](asc_exp.md) | $dst_i = e^{src_i}$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_ln](asc_ln.md) | $dst_i = \ln(src_i)$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_log](asc_log.md) | $dst_i = \ln(src_i)$, same as `asc_ln`, a natural logarithm operation. | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_neg](asc_neg.md) | $dst_i = -src_i$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_sqrt](asc_sqrt.md) | $dst_i = \sqrt{src_i}$ | `c_api/reg_compute/compute/reg_arith.h` |

**Table 2** Binary operations

| API Name | API Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_add](asc_add.md) | Output without carry: $dst_i = src0_i + src1_i$<br>Output with carry: $\{carry_i, dst_i\} = \{1'b0, src0_i\} + \{1'b0, src1_i\}$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_addc](asc_addc.md) | $\{carry_i, dst_i\} = \{1'b0, src0_i\} + \{1'b0, src1_i\} + \{32'b0, carry\_src_i\}$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_div](asc_div.md) | $dst_i = src0_i / src1_i$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_max](asc_max.md) | $dst_i = \max(src0_i, src1_i)$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_min](asc_min.md) | $dst_i = \min(src0_i, src1_i)$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_mul](asc_mul.md) | $dst_i = src0_i \times src1_i$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_mull](asc_mull.md) | $dst0_i = (src0_i \times src1_i) \bmod 2^{bit}$<br>$dst1_i = (src0_i \times src1_i) \gg bit$<br>where $bit = 32$, and `dst0` and `dst1` save the lower 32 bits and upper 32 bits of the 64-bit product, respectively. | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_sub](asc_sub.md) | Output without borrow: $dst_i = src0_i - src1_i$<br>Output with borrow: $\{carry_i, dst_i\} = \{1'b0, src0_i\} + \{1'b0, \sim src1_i\} + 33'b1$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_subc](asc_subc.md) | $\{carry_i, dst_i\} = \{1'b0, src0_i\} + \{1'b0, \sim src1_i\} + \{32'b0, carry\_src_i\}$ | `c_api/reg_compute/compute/reg_arith.h` |

In the formulas with carry or borrow, the braces denote bit concatenation, and `1'b0`, `32'b0`, and `33'b1` denote a 1-bit 0, a 32-bit 0, and a 33-bit 1, respectively. The source operands are handled as 32-bit unsigned numbers, `dst` saves the lower 32 bits of the result, and `carry` saves the carry of the most significant bit. Subtraction is implemented by two's complement addition, where `carry` being 1 indicates no borrow and 0 indicates a borrow. `carry_src` denotes the input carry.

**Table 3** Scalar binary operations

| API Name | API Description | Finest-grained Common Header File |
| --- | --- | --- |
| [asc_add_scalar](asc_add_scalar.md) | $dst_i = src_i + value$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_max_scalar](asc_max_scalar.md) | $dst_i = \max(src_i, value)$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_min_scalar](asc_min_scalar.md) | $dst_i = \min(src_i, value)$ | `c_api/reg_compute/compute/reg_arith.h` |
| [asc_mul_scalar](asc_mul_scalar.md) | $dst_i = src_i \times value$ | `c_api/reg_compute/compute/reg_arith.h` |
