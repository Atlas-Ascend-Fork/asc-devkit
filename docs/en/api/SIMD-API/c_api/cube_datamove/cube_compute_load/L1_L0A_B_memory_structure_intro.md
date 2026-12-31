# L1 Buffer, L0A Buffer/L0B Buffer Memory Structure Introduction

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:22:04.491Z pushedAt=2026-12-28T11:33:30.571Z nl=2 -->

To improve data access efficiency and throughput, the Buffer adopts a memory structure design with equal-capacity memory modules (Banks). The memory space is divided into multiple Banks, which are further grouped by Bank into multiple Bank Groups (BGs). Each Bank Group contains several Banks, and each Bank is an independently operable storage unit submodule.

The following describes the detailed structure of the Cube-side memory (L1 Buffer, L0A Buffer, and L0B Buffer).

## L1 Buffer Memory Structure

The total capacity of the L1 Buffer is 512K bytes, consisting of 16 Banks. Each Bank has a capacity of 32K bytes and consists of 1024 rows, and the width of each row is 32 bytes. **The same Bank allows at most one read or one write simultaneously.**

These 16 Banks are further organized into 8 Bank Groups. Each Bank Group contains 2 Banks (Bank0 and Bank1). **Two Banks belonging to the same Bank Group support one read and the other write, but do not support simultaneous read or simultaneous write.**

The memory structure of the L1 Buffer is shown in Figure 1, and the address encoding format is as follows:

```cpp
L1_ADDR[18:0] = {BANK[0:0], BANK_DEPTH[9:0], BG[2:0], BANK_WIDTH[4:0]}    // The bit order is from most significant bit to least significant bit, 19 bits in total.
// BANK indicates the numbering of the Bank where the address is located, occupies 1 bit, and the value range is [0, 1].
// BANK_DEPTH indicates the number of rows in the Bank where the address is located, occupies 10 bits, and the value range is [0, 1023].
// BG indicates the numbering of the Bank Group where the address is located, occupies 3 bits, and the value range is [0, 7].
// BANK_WIDTH indicates the offset on a row of the Bank where the address is located, occupies 5 bits, and the value range is [0, 31].
```

**Figure 1** L1 Buffer memory structure diagram  
![](../../../../figures/l1_memory_bank.png "L1 Buffer memory structure diagram")

## L0A Buffer/L0B Buffer Memory Structure

The capacity of the L0A Buffer and the L0B Buffer is 64K bytes each, containing only 1 Bank, with 128 rows, and the width of each row is 512 bytes. **Simultaneous read and write to the same address is not allowed. Cube loading is allowed to write and asc_mmad is allowed to read different addresses of the same Bank simultaneously.**

The memory structure of the L0A Buffer/L0B Buffer is shown in Figure 2. The L0A Buffer and the L0B Buffer adopt the same address encoding format:

```cpp
L0A_ADDR[15:0] = { BANK_DEPTH[6:0], BANK_WIDTH[8:0] }    // The bit order is from most significant bit to least significant bit, 16 bits in total.
L0B_ADDR[15:0] = { BANK_DEPTH[6:0], BANK_WIDTH[8:0] }
// BANK_DEPTH indicates the number of rows in the Bank where the address is located, occupies 7 bits, and the value range is [0, 127].
// BANK_WIDTH indicates the offset on a row of the Bank where the address is located, occupies 9 bits, and the value range is [0, 511].
```

**Figure 2** L0A Buffer/L0B Buffer memory structure diagram  
![](../../../../figures/l0al0b_memory_bank.png "L0A Buffer/L0B Buffer memory structure diagram")

For layout constraints and cube loading API selection, see [Matrix Compute Input Move Constraints](cube_compute_input_move_constraint.md) and [Cube Loading Overall Description](cube_compute_load_overall_description.md). For the fractal layout of matrix data, see [Key Fractal Format Details](../../cube_compute/cube_compute_fractal_intro/key_fractal_format_details.md).
