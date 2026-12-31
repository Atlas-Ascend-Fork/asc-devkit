# Overview

<!-- md-trans-meta sourceCommit=e79f946e30562d3a46782cb98af6948dd05a76d2 translatedAt=2026-12-28T15:29:28.845Z pushedAt=2026-12-29T08:12:46.175Z nl=2 -->

The reduction computation API provides register-level reduction operations. In the following table, $i$ indicates the element index starting from 0, $src_i$ and $dst_i$ indicate the $i$-th element of the source and destination vector data registers, respectively, and $mask_i = 1$ indicates that the $i$-th element of the source operand participates in the computation. For mask and boundary value behavior, see the description of each API.

## API List

**Table 1** Reduction computation APIs

| API Name | Description | Finest-Grained Common Header File |
| --- | --- | --- |
| [asc_pair_reduce_sum](asc_pair_reduce_sum.md) | $dst_i = src_{2i} + src_{2i+1} \quad (0 \leq i < \frac{N}{2})$<br> where $N$ indicates the total number of elements of the source vector data register. | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_max](asc_reduce_max.md) | $\begin{aligned} dst_0 &= \max\{src_i \mid mask_i = 1\} \\ dst_1 &= \operatorname{argmax}\{src_i \mid mask_i = 1\} \end{aligned}$ | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_max_datablock](asc_reduce_max_datablock.md) | $dst_k = \max\{src_i \mid kB \leq i < (k + 1)B,\ mask_i = 1\}$ | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_min](asc_reduce_min.md) | $\begin{aligned} dst_0 &= \min\{src_i \mid mask_i = 1\} \\ dst_1 &= \operatorname{argmin}\{src_i \mid mask_i = 1\} \end{aligned}$ | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_min_datablock](asc_reduce_min_datablock.md) | $dst_k = \min\{src_i \mid kB \leq i < (k + 1)B,\ mask_i = 1\}$ | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_sum](asc_reduce_sum.md) | $dst_0 = \sum_{\{i \mid mask_i = 1\}} src_i$ | `c_api/reg_compute/compute/reg_reduce.h` |
| [asc_reduce_sum_datablock](asc_reduce_sum_datablock.md) | $dst_k = \sum_{\{i \mid kB \leq i < (k + 1)B,\ mask_i = 1\}} src_i$ | `c_api/reg_compute/compute/reg_reduce.h` |

In the DataBlock reduction formula, $k$ indicates the DataBlock index starting from 0, and $B$ indicates the number of elements in one DataBlock (32B); $kB$ to $(k+1)B-1$ is the element index range of the $k$-th DataBlock.

`argmax` and `argmin` indicate the index corresponding to the extreme value. When multiple extreme values exist, the smallest index is retained, and the original bit pattern of the index is stored in the first element of `dst`.
