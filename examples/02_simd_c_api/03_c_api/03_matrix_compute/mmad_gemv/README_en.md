# Mmad GEMV Example

## Overview

This example uses the Ascend C C API to compute matrix multiplication with M=1 in GEMV and non-GEMV modes.

## Supported Products and CANN Versions

| Product | CANN Version |
|---------|-------------|
| Ascend 950PR&950DT products | > CANN 9.3.0 |

## Directory Structure

```
├── mmad_gemv
│   ├── figures                     // Illustration files in this document
│   ├── scripts
│   │   ├── gen_data.py             // Script for generating input data and ground truth data
│   │   └── verify_result.py        // Script for verifying whether output data matches ground truth data
│   ├── CMakeLists.txt              // Build project file
│   ├── data_utils.h                // Data read/write functions
│   ├── mmad_gemv.asc               // C API kernel implementation and invocation
│   ├── README.md                   // Chinese documentation
│   └── README_en.md                // English documentation
```

## Example Description

GEMV mode corresponds to matrix multiplication with M=1, where the left matrix A of shape (1, K) is multiplied by the right matrix B of shape (K, N). When M=1, the `disable_gemv` argument of `asc_mmad` controls whether GEMV mode is enabled. The build option `DISABLE_GEMV=0` passes `false` to enable GEMV, and `DISABLE_GEMV=1` passes `true` to disable it.

This example uses M=1, K=256, and N=32, with half inputs A and B and a float output C. GM stores the transpose of B in row-major order with shape (N, K). Both modes transfer B to L1 with `asc_copy_gm2l1_nd2nz` and then to L0B with `asc_copy_l12l0b`. After multiplication, `asc_copy_l0c2gm` converts the valid L0C result to row-major ND and writes it to GM.

- GEMV mode

  `asc_set_gm2l1_nz_para` sets the destination C0 stride for A to one 32-byte data block, so `asc_copy_gm2l1_nd2nz` stores the 1 × 256 vector contiguously in L1. `asc_copy_l12l0a` transfers the data to L0A as one 16 × 16 fractal with `m_step` and `k_step` both set to 1. `asc_mmad` reads A as a contiguous vector in L0A, as shown in Figure 1.
  <p align="center">
  <img src="figures/开启gemv.png" width="600">
  </p>
  <p align="center">
  Figure 1. Matrix multiplication in GEMV mode
  </p>

- Non-GEMV mode

  `asc_set_gm2l1_nz_para` sets the destination C0 stride for A to 16 data blocks of 32 bytes each. `asc_copy_gm2l1_nd2nz` writes the valid row of A to the first row of each Nz fractal in L1. `asc_copy_l12l0a` transfers sixteen 16 × 16 fractals along K with `m_step` set to 1 and `k_step` set to 16. The Mmad computation and result transfer use the valid row count `M=1`, so the remaining 15 rows of each fractal serve as alignment padding. The L1-to-L0A transfer increases from 512 bytes in GEMV mode to 8192 bytes, as shown in Figure 2.
  <p align="center">
  <img src="figures/关闭gemv.png" width="600">
  </p>
  <p align="center">
  Figure 2. Matrix multiplication in non-GEMV mode
  </p>

## Constraints

- To enable GEMV, set `m` to 1 and `disable_gemv` to `false` in `asc_mmad`.
- In GEMV mode, transfer the left matrix A from L1 to L0A in its original, untransposed layout.

## Build and Run

Follow these steps from the example root directory to build and run the operator.

- Configure the environment variables for your CANN development kit installation. [CANN installation instructions](../../../../../docs/en/quick_start.md#prepare&install)

  ```bash
  source "${install_path}/cann/set_env.sh"
  ```

  > `${install_path}` is the CANN package installation directory. The default is `/usr/local/Ascend`.

- Run the example.

  ```bash
  mkdir -p build && cd build  # Create and enter the build directory
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DDISABLE_GEMV=0 ..;make -j;  # Build in the default NPU mode
  python3 ../scripts/gen_data.py  # Generate test input data
  ./demo  # Run the compiled example
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin  # Compare the output with the reference result
  ```

  To use NPU simulation, add `-DCMAKE_ASC_RUN_MODE=sim` when configuring the project in the build directory.

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DDISABLE_GEMV=0 ..;make -j;
  ```

- Build option description

  | Option | Values | Description |
  |--------|--------|-------------|
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | NPU hardware execution or simulation |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default) | NPU architecture for Ascend 950PR&950DT products |
  | `DISABLE_GEMV` | `0` (default), `1` | `0` enables GEMV and `1` disables GEMV |

- Execution result

  The verification script prints the following message when the result passes the accuracy check.

  ```bash
  test pass!
  ```
