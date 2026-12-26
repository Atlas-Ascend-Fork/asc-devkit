# SIMT UB Bank Conflict Sample

## Overview

This sample describes the bank conflict phenomenon that occurs when multiple threads in the same warp access the UB in Ascend C SIMT programming mode. The sample constructs different UB read address patterns through five cases, showing typical scenarios such as same-address merging, dispersed access across banks/subbanks, merging within the same 16B subbank range during consecutive float access, conflicts on different rows of the same subbank, and conflicts on subbanks with the same number in the same bank group.

## Products and CANN Software Versions Supported by This Sample

| Product | CANN Software Version |
|---|---|
| Ascend 960DT products | \>= CANN 9.3.0 |

## Directory Structure

```text
├── bank_conflict_9201
│   ├── figures              // Image resources in the README
│   ├── bank_conflict.asc    // SIMT UB bank conflict sample implementation
│   ├── CMakeLists.txt       // CMake build file
│   ├── README.md            // Sample description document
│   └── README_en.md         // English sample description document
```

## Sample Description

### Sample Function

This sample verifies the bank conflict phenomenon that occurs when multiple threads in the same warp access the UB in Ascend C SIMT programming mode. The sample selects different cases through the compile-time parameter `SCENARIO_NUM` to construct typical access patterns such as same-address merging, dispersed access across subbanks, merging within the same 16B subbank range during consecutive float access, conflicts on different rows of the same subbank, and conflicts on subbanks with the same number in the same bank group.

The host side constructs the input array and copies it to the GM. The kernel first moves the input data from the GM to the UB, then repeatedly reads the data according to the UB address pattern of the current case, and uses [`clock()`](../../../../../../docs/zh/api/Utils-API/tuning_interface/clock.md) to count the cycles spent reading UB data.

### Sample Specifications

<table>
<tr><td rowspan="1" align="center">Sample type (OpType)</td><td colspan="4" align="center">BankConflict</td></tr>
<tr><td rowspan="2" align="center">Sample input</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td><td align="center">format</td></tr>
<tr><td align="center">input</td><td align="center">[8192]</td><td align="center">float</td><td align="center">ND</td></tr>
<tr><td rowspan="2" align="center">Sample output</td><td align="center">output</td><td align="center">[32]</td><td align="center">float</td><td align="center">ND</td></tr>
<tr><td align="center">cycle_output</td><td align="center">[32]</td><td align="center">uint64_t</td><td align="center">ND</td></tr>
<tr><td rowspan="1" align="center">Kernel name</td><td colspan="4" align="center">bank_conflict_kernel</td></tr>
</table>

## Sample Implementation

### UB Bank and Subbank Rules

In this document, UB bank conflicts in SIMT programming mode mainly refer to subbank conflicts caused by multiple threads in the same warp competing for subbank resources with the same number in the same bank group in the same UB access instruction.

The following figure shows the UB bank structure of Ascend 960DT products. The total UB size is 384KB, divided into 8 bank groups, and each bank group contains 4 banks (`bank_id` = 0, 1, 2, 3). Each bank is 12KB in size and contains 384 rows of 32B each. In SIMT programming mode, each 32B row of a bank is further divided into 2 subbanks at 16B granularity.

In SIMT scenarios, multiple threads in the same warp may access the UB at the same time in the same UB access instruction. If the accessed data belongs to subbank resources with the same number in the same bank group — for example, subbank 0 of bank 0 in bank group 0 and subbank 0 of bank 1 in bank group 0 are accessed at the same time — the hardware cannot process all requests within one cycle, so the requests must wait in a queue, forming subbank conflicts and increasing access latency. If the accessed data belongs to the same row of the same subbank (that is, the same 16B address range), the hardware merges these requests, and no subbank conflict occurs.

**Figure 1**  Bank structure

![](./figures/bank_structure.svg)

### Address Encoding Rules

The 19-bit UB address of NPU architecture version 9201 uses the **low-bit interleaving** encoding rule:

`UB_ADDR[18:0] = { DEPTH[8:0], BANK[1:0], BG[2:0], SUBBANK[0:0], SUBBANK_WIDTH[3:0] }`

| Bit field | DEPTH[8:0] | BANK[1:0] | BG[2:0] | SUBBANK[0:0] | SUBBANK_WIDTH[3:0] |
| --- | --- | --- | --- | --- | --- |
| Bits | 9 bits | 2 bits | 3 bits | 1 bit | 4 bits |
| Meaning | row_id (row number in a bank) | bank_id (bank number in a bank group) | bank_group_id | subbank_id (subbank number) | offset (offset within a subbank row) |

As shown in the following figure, consecutive addresses are mapped to 32 banks at 32B granularity: the first 32B address segment is mapped to bank 0 of bank group 0, the second to bank 0 of bank group 1, and so on; the 32nd is mapped to bank 3 of bank group 7, and the 33rd is mapped back to the next row of bank 0 in bank group 0.

**Figure 2**  Bank memory layout

![](./figures/bank_memory_layout.svg)

In SIMT programming mode, subbank conflicts are mainly classified into the following types:

- **Write-write conflict**: Multiple write operations attempt to access subbanks with the same number in the same bank group at the same time. For example, multiple threads write to subbank 0 of bank 0 in bank group 0 and subbank 0 of bank 1 in bank group 0 at the same time.
- **Read-read conflict**: Multiple read operations attempt to access subbanks with the same number in the same bank group at the same time. For example, multiple threads read subbank 0 of bank 0 in bank group 0 and subbank 0 of bank 1 in bank group 0 at the same time.

In SIMT programming mode, threads in the same warp execute the same instruction at the same time, so no read-write conflict scenario exists. This sample focuses on read-read conflicts. Multiple threads access different UB address patterns in the same UB read instruction to observe the cycle differences among mergeable access, conflict-free access, and subbank-conflict access.

### Case Implementation

This sample uses a `float` array as the UB access object. Each thread computes a UB read index based on its `thread_id`. Each case only changes how `ub_index` is computed in `get_ub_index_device()`, so that the 32 threads form different access distributions in the same UB read instruction: completely identical addresses, dispersion to different subbanks at 8B granularity, consecutive addresses, different rows of the same bank and subbank returned at a 1024B access interval, or subbank resources with the same number in the same bank group reached at a 256B access interval.

In this way, the sample compares only the differences in access merging and subbank conflicts brought by UB address pattern changes, with the data type and thread organization unchanged.

The kernel first moves the input data from the GM to the `__ubuf__` array `ub`, obtains the current thread number through `threadIdx.x`, and calls `get_ub_index_device()` to obtain the UB read index of the current case. `ub_ptr` points to the same UB array. The `volatile` qualifier ensures that each read in the loop is retained as an actual UB read access, preventing the compiler from optimizing repeated reads into one read.

```cpp
for (uint32_t i = tid; i < UB_ELEMENT_COUNT; i += blockDim.x) {
    ub[i] = input[i];
}

uint32_t ub_index = get_ub_index_device(tid);
__ubuf__ volatile float* ub_ptr;
ub_ptr = ub;

#pragma unroll
for (uint32_t i = 0; i < REPEAT_TIMES; ++i) {
    acc += ub_ptr[ub_index];
}
```

**Table 1**  Case implementation description

| Case   | Scenario                            | Expected Access Characteristics                                                       |
| ------ | ----------------------------------- | ------------------------------------------------------------------ |
| Case 0 | Threads in the same warp read the same address          | Same-address requests are merged.                                                     |
| Case 1 | Access across subbanks                       | The 32 threads access different subbanks of the 8 bank groups, serving as the conflict-free baseline.             |
| Case 2 | Threads in the same warp consecutively access adjacent float elements | Every 4 adjacent threads access the same 16B range, and the hardware can merge the accesses.                         |
| Case 3 | Access to different rows of the same subbank in the same bank       | The 32 threads access different rows of the same bank and subbank, forming subbank conflicts.         |
| Case 4 | Access to subbanks with the same number in the same bank group     | The 32 threads access subbanks with the same number of the 4 banks in the same bank group, forming subbank conflicts. |

### Data Splitting and Thread Block Layout

The kernel entry of this sample is modified by `__global__` and specifies the maximum number of threads through `__launch_bounds__`. The sample always starts 1 thread block, and each thread block contains 32 threads, corresponding to the same warp. The sample does not split data across blocks. Instead, the 32 threads in the same warp construct different UB access patterns to observe access merging and subbank conflicts in the same UB access instruction.

- `gridDim`: `(1, 1, 1)`.
- `blockDim`: `(32, 1, 1)`.
- The value of `threadIdx.x` ranges from 0 to 31, corresponding to the 32 threads in the same warp.
- Each thread first participates in the GM-to-UB data move in the index pattern of `threadIdx.x + n * blockDim.x`, where `n` indicates the number of data move loop rounds, so that `input[8192]` is fully moved into the UB array.
- The current sample starts only 32 threads, and these 32 threads are in the same warp. After the GM-to-UB data move is complete, the threads directly compute the UB read index based on their `thread_id` and the current case, and repeatedly read the data `REPEAT_TIMES` times.
- The host side verifies that the accumulated output of the 32 threads is consistent with the CPU computation result. The cycles of different cases can be used to compare the overhead differences caused by UB access patterns.

### Access Timing

Because subbank conflicts are lower-level storage conflicts and are not captured by the operator tuning tool msOpProf, this sample uses `clock()` to time the code that accesses the UB. The cycles consumed by the current thread reading UB data are obtained by subtracting the loop start time from the end time and are written to `cycle_output` to return to the host side. The timing code is as follows:

```cpp
uint64_t start = clock();
// Repeat the UB read loop.
uint64_t end = clock();
cycle_output[threadIdx.x] = end - start;
```

### Performance Metrics

The kernel writes the cycles collected by each of the 32 threads to `cycle_output[32]`. The host side prints the cycles of the 32 threads in thread order to compare the access overhead between different cases.

The output format is as follows:

```text
Cycles per thread: <thread0> <thread1> ... <thread31>
```

### Case 0: Threads in the Same Warp Read the Same Address

**Sample objective**: Show that the hardware can merge same-address requests when multiple threads in the same warp read the exact same UB address.

**Core implementation**:

```cpp
__aicore__ inline uint32_t get_ub_index_device(uint32_t thread_id)
{
...
#if SCENARIO_NUM == 0
    // All threads read the exact same UB address.
    return 0;
...
}
```

The 32 threads all read `ub[0]`. The start addresses of these accesses are the same, which is a same-address read scenario. The hardware can merge these accesses, and no subbank conflict occurs. The access diagram is as follows:

![](./figures/case0.svg)

**Performance data**:

```text
Cycles per thread: 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066 1066
```

**Analysis**:

In Case 0, the read requests of the 32 threads point to the same UB address. The hardware can merge these requests, so no subbank resource contention occurs.

### Case 1: Dispersed Access Across Bank Groups/Subbanks

**Sample objective**: Construct a UB access baseline without subbank conflicts.

**Core implementation**:

```cpp
__aicore__ inline uint32_t get_ub_index_device(uint32_t thread_id)
{
...
#elif SCENARIO_NUM == 1
    // The 8B access interval merges two adjacent threads into the same 16B subbank row, covering 16 subbank resources of the 8 bank groups.
    return thread_id * 2;
...
}
```

The accesses of the 32 threads cover a consecutive 256B space and are dispersed to the 8 bank groups at 8B granularity. Under the same UB access instruction, the accesses of two adjacent threads fall into the same 16B subbank row and are merged into one access by the hardware. Each of the 16 subbank resources is accessed only once, so this case can be used as the conflict-free access baseline. The access diagram is as follows:

![](./figures/case1.svg)

**Performance data**:

```text
Cycles per thread: 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090 1090
```

**Analysis**:

In Case 1, the 32 threads access the 8 bank groups in a dispersed manner at 8B granularity. Two adjacent threads fall into the same 16B subbank row and are merged into one access. Each subbank resource is accessed only once, and no subbank resource contention occurs. This case serves as the conflict-free baseline for comparison with Case 2, Case 3, and Case 4.

### Case 2: Merged Read Within the Same 16B Subbank Range During Consecutive float Access

**Sample objective**: The 32 threads access 32 different addresses. In Case 2, the threads consecutively access adjacent float elements, and every 4 adjacent threads access the same 16B subbank range, which the hardware can merge.

**Core implementation**:

```cpp
__aicore__ inline uint32_t get_ub_index_device(uint32_t thread_id)
{
...
#elif SCENARIO_NUM == 2
    // Consecutive float access causes every 4 adjacent threads to fall within the same 16B subbank range.
    return thread_id;
...
}
```

In this case, the 32 threads read `ub[0]` to `ub[31]` respectively. For the float type, `ub[0]` to `ub[3]` are within the same 16B row of the same subbank, `ub[4]` to `ub[7]` are within another subbank of the same bank row, and so on. The accesses of every 4 adjacent threads can be merged within the same 16B subbank range. The access diagram is as follows:

![](./figures/case2.svg)

**Performance data**:

```text
Cycles per thread: 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064 1064
```

**Analysis**:

In Case 2, the 32 threads access consecutive `float` elements, and every 4 adjacent threads access the same 16B subbank range, which can be merged into one access. Compared with Case 1, both cases access 32 different addresses without subbank conflicts, but Case 2 occupies only 8 subbank resources and achieves a higher merge degree, so its cycles are slightly lower than those of Case 1.

### Case 3: Conflict on Different Rows of the Same Subbank in the Same Bank

**Sample objective**: Construct a scenario where the 32 threads access different addresses, but all accesses concentrate on different rows of the same subbank.

**Core implementation**:

```cpp
__aicore__ inline uint32_t get_ub_index_device(uint32_t thread_id)
{
...
#elif SCENARIO_NUM == 3
    // The 1024B access interval makes the addresses return to different rows of the same bank and subbank.
    return thread_id * SAME_BANK_SUBBANK_STRIDE;
...
}
```

Due to the UB low-bit interleaving rule, a 1024B access interval (256 float elements) makes the addresses return to the same bank group, bank, and subbank, but with an incremented depth row number. Therefore, the 32 threads in the same warp access different rows of the subbank with the same number in the same bank at the same time, forming subbank conflicts. The access diagram is as follows:

![](./figures/case3.svg)

**Performance data**:

```text
Cycles per thread: 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775
```

**Analysis**:

In Case 3, the 32 threads access different rows of the same bank and subbank, competing for the same subbank resource. Compared with the conflict-free baseline of Case 1, the cycles increase significantly, indicating that this access pattern forms subbank conflicts.

### Case 4: Conflict on Subbanks with the Same Number in the Same Bank Group

**Sample objective**: Construct a scenario where the 32 threads access different addresses, but all accesses concentrate on subbank resources with the same number in the same bank group.

**Core implementation**:

```cpp
__aicore__ inline uint32_t get_ub_index_device(uint32_t thread_id)
{
...
#elif SCENARIO_NUM == 4
    // The 256B access interval switches the bank number within the bank group but keeps the subbank number unchanged.
    return thread_id * 64;
...
}
```

`thread_id * 64` indicates that adjacent threads are spaced 64 `float` elements apart, that is, 256B. A 256B access interval switches the bank number within the bank group but keeps the bank group number and subbank number unchanged. Therefore, the 32 threads in the same warp concentrate on subbank resources with the same number in the same bank group, forming subbank conflicts. The access diagram is as follows:

![](./figures/case4.svg)

**Performance data**:

```text
Cycles per thread: 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775 3775
```

**Analysis**:

In Case 4, the 32 threads concentrate on subbank resources with the same number in the same bank group. Compared with Case 1, the cycles increase significantly, indicating that accessing subbanks with the same number in the same bank group also causes subbank resource contention.

### Tuning Recommendations

Case 0 and Case 2 show that mergeable access does not form subbank conflicts, and Case 1 serves as the conflict-free baseline. The cycles of Case 3 and Case 4 increase significantly, indicating that concentrated access by multiple threads in the same warp to subbanks with the same number in the same bank group in the same UB access instruction causes subbank resource contention.

When writing SIMT code, avoid concentrated access by multiple threads in the same warp to subbanks with the same number in the same bank group in the same UB access instruction. If the access pattern is unavoidable, disperse subbank access by adjusting the data layout or access stride, or by adding padding in the UB. For a sample that avoids access conflicts, refer to the [matrix transpose sample](../../../../03_best_practices/00_memory_optimizations/matrix_transpose_practice).

## Build and Run

Perform the following steps in the root directory of this sample to build and run the sample.

- Configure environment variables

  Configure environment variables based on the [installation method](../../../../../../docs/zh/quick_start.md#prepare&install) of the CANN development kit package in the current environment.

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **Note:** `${install_path}` indicates the installation directory of the CANN package. If no installation directory is specified, the package is installed in `/usr/local/Ascend` by default.
  >
- Run the sample

  Run the following commands in the sample directory.

  ```bash
  SCENARIO_NUM=0                       # Select the execution scenario. The value ranges from 0 to 4.
  mkdir -p build && cd build;          # Create and enter the build directory.
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-9201 -DSCENARIO_NUM=$SCENARIO_NUM ..; make -j;  # Build the project.
  ./demo                               # Run the sample.
  ```

  To use the NPU simulation mode, add the `-DCMAKE_ASC_RUN_MODE=sim` parameter.

  Example:

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-9201 -DSCENARIO_NUM=$SCENARIO_NUM ..; make -j;   # NPU simulation mode
  ```

  > **Caution:** Before switching the build mode, clear the CMake cache. You can run `rm CMakeCache.txt` in the build directory and run cmake again.

- Build options

  | Option                        | Value       | Description                                                       |
  | --------------------------- | ------------ | ---------------------------------------------------------- |
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Run mode: on-NPU running or NPU simulation. |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-9201` | NPU architecture: This sample supports only dav-9201 (Ascend 960DT products). |
  | `SCENARIO_NUM`            | `0`-`4`  | Sample type. The default value is 0.                                          |

  If the following execution result is displayed, the accuracy comparison is successful.

  ```text
  [Success] Case accuracy verification passed.
  ```
