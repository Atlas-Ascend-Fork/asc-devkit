# 3D Data Transfer Example in Matrix Multiplication

## Overview

This example shows how to use the 3D C API overloads of `asc_copy_l12l0a` and `asc_copy_l12l0b` to move 2D matrices from the L1 Buffer to the L0A and L0B buffers for `C = A × B`. A and B are the left and right input matrices, respectively.

## Supported Products and CANN Versions

| Product | CANN Version |
|---------|-------------|
| Ascend 950PR&950DT products | > CANN 9.3.0 |

## Directory Structure

```
asc_copy_l12l0_3d
├── scripts
│   ├── gen_data.py            // Generates inputs and reference output
│   └── verify_result.py       // Compares the result with the reference output
├── CMakeLists.txt             // Build configuration
├── data_utils.h               // Binary file I/O
├── asc_copy_l12l0_3d.asc       // C API kernel and invocation example
├── README.md                  // Chinese documentation
└── README_en.md               // English documentation
```

## Example Description

Table 1. 3D transfer scenarios

| `SCENARIO_NUM` | Input Type | A Shape in GM | B Shape in GM | L1 to L0A | L1 to L0B | Output Type |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | `half` | M × K | K × N | 3D, no transpose | 3D, automatic transpose | `float` |
| 2 | `half` | K × M | K × N | 3D, transpose | 3D, automatic transpose | `float` |
| 3 | `float` | M × K | K × N | 3D, no transpose | 3D, automatic transpose | `float` |
| 4 | `float` | K × M | K × N | 3D, transpose | 3D, automatic transpose | `float` |
| 5 | `int8_t` | M × K | N × K | 3D, no transpose | 2D, no transpose | `int32_t` |

- **GM to L1.** `asc_copy_gm2l1_nd2nz` converts the row-major ND matrices in GM to Nz. The L1 row count rounds up to a multiple of 16 and the column count to a multiple of `32 / sizeof(input type)`. `asc_fill_l1` zeroes the padded rows at the end of each C0 column.
- **L1 to L0A and L0B.** The Nz matrix represents a feature map of height 1 whose width is the aligned L1 row count and whose channel count is the aligned L1 column count. The filter is 1 × 1 with stride and dilation both set to 1 and zero padding on all sides. Both 3D transfers set `f_matrix_ctrl` to `false` and configure the left register group with `asc_set_l13d_fmatrix`, `asc_set_l12l0a_3d_padding`, and `asc_set_l13d_rpt`. The kernel updates the feature map width and destination stride before copying B. The repeat count is 1, and the destination stride, in 512-byte fractals, is `ceil(M / 16)` for A and `ceil(N / 16)` for B.
- **Transfer extents.** `k_extension` is the aligned L1 column count. `m_extension` normally equals the aligned L1 row count. In scenario 4, two FP32 C0 blocks form a 16-element transpose tile along K for A, so `m_extension` rounds K from 40 up to 48. In scenario 5, B is stored as N × K, so the 2D overload of `asc_copy_l12l0b` copies one C0 column at a time.
- **Matrix multiplication and writeback.** `asc_mmad` initializes the accumulator to zero and computes with the logical M, K, and N dimensions. `asc_copy_l0c2gm` converts the Nz result in L0C to row-major ND in GM.

## Build and Run

Run the following steps from the example root.

- Configure environment variables

  Set up the environment for the installed CANN development kit. [CANN installation guide](../../../../../docs/en/quick_start.md#prepare&install)

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > `${install_path}` is the CANN installation directory and defaults to `/usr/local/Ascend`.

- Run the example

  ```bash
  SCENARIO_NUM=4
  mkdir -p build && cd build;      # Create and enter the build directory
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=$SCENARIO_NUM ..;make -j;    # Build in NPU mode by default
  python3 ../scripts/gen_data.py -scenarioNum=$SCENARIO_NUM   # Generate test inputs
  ./demo                           # Run the example
  python3 ../scripts/verify_result.py -scenarioNum=$SCENARIO_NUM output/output.bin output/golden.bin   # Compare the output with the reference
  ```

  For NPU simulation, add `-DCMAKE_ASC_RUN_MODE=sim` when configuring the build.

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=$SCENARIO_NUM ..;make -j;
  ```

  > Before switching build modes, run `rm CMakeCache.txt` in the `build` directory, then rerun CMake.

- Build options

  | Option | Values | Description |
  |--------|--------|-------------|
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | NPU execution or NPU simulation |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default) | NPU architecture for Ascend 950PR&950DT products |
  | `SCENARIO_NUM` | `1`, `2`, `3`, `4` (default), `5` | Scenario number |

- Execution result

  A successful comparison prints the following message.

  ```text
  test pass!
  ```
