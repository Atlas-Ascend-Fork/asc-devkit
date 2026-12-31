# L0C Buffer Memory Structure

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T07:28:04.060Z pushedAt=2026-12-28T11:33:30.579Z nl=2 -->

To improve data access efficiency and throughput, the L0C Buffer adopts a structure design of equal-capacity memory modules (Banks). The memory space is divided into multiple Banks, which are further grouped by Bank into multiple Bank Groups (BGs). Each Bank Group contains several Banks, and each Bank is an independently operable storage submodule.

<!-- npu="A3,910b" id1 -->
The following product models are used as examples:
<!-- npu="A3" id2 -->
Atlas A3 products
<!-- end id2 -->
<!-- npu="910b" id3 -->
Atlas A2 products
<!-- end id3 -->
The total capacity of the L0C Buffer is 128K bytes, consisting of 16 Banks. Each Bank has a capacity of 8K bytes and consists of 128 rows, with each row being 64 bytes wide. These 16 Banks are further organized into 16 Bank Groups. Each Bank Group contains 1 Bank.

The memory structure of the L0C Buffer is shown in Figure 1 below. The address encoding format of the L0C Buffer and the meanings of its bits are described as follows:

```text
L0C_ADDR[16:0] = { BANK_DEPTH[6:0], BANK[3:0], BANK_WIDTH[5:0] }    // The bit order is from the most significant bit to the least significant bit, with a total of 17 bits.
// BANK_DEPTH indicates the number of rows of the address in the Bank, occupying 7 bits and ranging from [0, 127].
// BANK indicates the number of the Bank where the address is located, occupying 4 bits and ranging from [0, 15].
// BANK_WIDTH indicates the offset of the address within a row of the Bank, occupying 6 bits and ranging from [0, 63].
```

**Figure 1** L0C Buffer memory structure diagram ([NPU architecture version 2201](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

![](../../../../figures/L0C_Memory_Structure.png)
<!-- end id1 -->

<!-- npu="950" id4 -->
Taking the Ascend 950PR&950DT products as an example, the total capacity of the L0C Buffer is 256K bytes, consisting of 8 Banks. Each Bank has a capacity of 32K bytes and consists of 256 rows, with each row being 128 bytes wide. These 8 Banks are further organized into 8 Bank Groups. Each Bank Group contains 1 Bank.

The memory structure of the L0C Buffer is shown in Figure 2 below. The address encoding format of the L0C Buffer and the meanings of its bits are described as follows:

```text
L0C_ADDR[17:0] = { BANK_DEPTH[7:0], BANK[2:0], BANK_WIDTH[6:0] }    // The bit order is from the most significant bit to the least significant bit, with a total of 18 bits.
// BANK_DEPTH indicates the number of rows of the address in the Bank, occupying 8 bits and ranging from [0, 255].
// BANK indicates the number of the Bank where the address is located, occupying 3 bits and ranging from [0, 7].
// BANK_WIDTH indicates the offset of the address within a row of the Bank, occupying 7 bits and ranging from [0, 127].
```

**Figure 2** L0C Buffer memory structure diagram ([NPU architecture version 3510](../../../../../guide/programming_guide/language_extension/simd_builtin_keywords.md))

![](../../../../figures/svg/l0c_memory_structure_950_normalized.svg)
<!-- end id4 -->

## C API Addressing and Synchronization

The L0C Buffer uses `__cc__ float*` or `__cc__ int32_t*` to store accumulation results. A 16×16 result fractal occupies 1024B, and the address must satisfy the alignment requirements of both the compute and move-out interfaces. The move-out start address is aligned to 64B, and `src_stride` is counted in units of 64B. The 512B input fractal unit of the L0A Buffer/L0B Buffer cannot be used as the stride unit.

[UnitFlag](../../cube_compute/mmad_compute_key_features/UnitFlag.md) manages read/write states in 512B blocks, and a complete 1024B result fractal involves two flag blocks. The Bank structure, result fractal, and UnitFlag block are different concepts.
