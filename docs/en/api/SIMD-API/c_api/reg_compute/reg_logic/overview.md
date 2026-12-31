# Overview

<!-- md-trans-meta sourceCommit=e79f946e30562d3a46782cb98af6948dd05a76d2 translatedAt=2026-12-28T15:27:24.004Z pushedAt=2026-12-29T08:12:46.168Z nl=2 -->

The logical computation API provides register-level bitwise logical and shift operations. In the formulas in the following table, `mask` indicates the valid elements selected, $i$ indicates the element index, `shift` indicates the number of shift bits, and `dst` indicates the destination operand or the computation result returned by the function. For the handling of elements not selected by the mask and the shift constraints, see the description of each API.

## API List

**Table 1** Logical computation API

| API Name | Description | Finest-Granularity Common Header File |
| --- | --- | --- |
| [asc_and](asc_and.md) | $dst_i = src0_i \& src1_i$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_not](asc_not.md) | $dst_i = \sim src_i$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_or](asc_or.md) | $dst_i = src0_i \,\vert \, src1_i$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_shiftleft](asc_shiftleft.md) | $dst_i = src_i \ll shift_i$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_shiftleft_scalar](asc_shiftleft_scalar.md) | $dst_i = src_i \ll shift$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_shiftright](asc_shiftright.md) | $dst_i = src_i \gg shift_i$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_shiftright_scalar](asc_shiftright_scalar.md) | $dst_i = src_i \gg shift$ | `c_api/reg_compute/compute/reg_logic.h` |
| [asc_xor](asc_xor.md) | $dst_i = src0_i \oplus src1_i$ | `c_api/reg_compute/compute/reg_logic.h` |
