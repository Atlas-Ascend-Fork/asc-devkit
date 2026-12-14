# Mmad UnitFlag Feature Example

## Overview

This example shows how to use the unitFlag feature in matrix computations.

## Supported Products and CANN Versions

| Product | CANN Version |
|---------|-------------|
| Ascend 950PR&950DT products | > CANN 9.3.0 |

## Directory Structure

```
├── mmad_unitflag
│   ├── scripts
│   │   ├── gen_data.py             // Script for generating input data and ground truth data
│   │   └── verify_result.py        // Script for verifying whether output data matches ground truth data
│   ├── CMakeLists.txt              // Build project file
│   ├── data_utils.h                // Data read/write functions
│   ├── mmad_unitflag.asc           // C API operator implementation and launch code
│   ├── README_en.md                // English example documentation
│   └── README.md                   // Chinese example documentation
```

## Example Description

The unitFlag feature coordinates writes and reads of individual fractals in L0C by the matrix compute and copy-out instructions. During accumulation along K, the early iterations preserve each fractal's flag. In the final iteration, the compute instruction marks each fractal as readable once it finishes writing it. The copy-out instruction uses these flags to read the final result one fractal at a time.

A and B are FP16 matrices of shape `[128, 512]` and `[512, 256]`. The kernel processes K in eight iterations of 64 elements each. The input file `x1_gm.bin` stores A as eight contiguous `[128, 64]` tiles, while `x2_gm.bin` stores B in row-major `[512, 256]` order. The kernel reads the corresponding K tile from each file's layout in every iteration.

Each iteration uses `asc_copy_gm2l1_nd2nz` to load both tiles from GM into L1 in Nz format. It uses `asc_copy_l12l0a` to load A into L0A in Nz format and `asc_copy_l12l0b_transpose` to load B into L0B in Zn format. The first `asc_mmad` initializes C to zero. The remaining iterations accumulate into the same L0C buffer.

With unitFlag enabled, `asc_set_mmad_direction_n` makes Mmad produce result fractals row by row to match the Nz-to-ND copy-out order. The first seven `asc_mmad` calls use `ENABLE_KEEP`. The final `asc_mmad` and `asc_copy_l0c2gm` use `ENABLE_UPDATE`. With unitFlag disabled, both instructions use `DISABLE`, and explicit synchronization from `PIPE_M` to `PIPE_FIX` makes copy-out wait for the final accumulation. Both modes write a row-major FP32 matrix of shape `[128, 256]`. After copy-out, the enabled branch demonstrates how `asc_set_l0c_copy_config(0, 0, true)` clears all unit flags in L0C.

**Table 1. unitFlag modes**

| `asc_unit_flag_mode` | Instruction behavior | Example usage |
|----------------------|----------------------|---------------|
| `DISABLE` | Disable unitFlag | - |
| `ENABLE_KEEP` | Preserve the flag after execution | The first seven `asc_mmad` calls leave each fractal writable |
| `ENABLE_UPDATE` | Update the flag after execution | The final `asc_mmad` marks each fractal as readable, and `asc_copy_l0c2gm` clears the flag after reading it |

## Build and Run

Run these steps from the example root directory to build and run the operator.

- Configure environment variables

  Set up the environment variables for your CANN toolkit installation. See [Environment Preparation](../../../../../docs/en/quick_start.md#prepare&install).

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > `${install_path}` is the CANN package installation directory. If no installation directory is specified, the packages are installed under `/usr/local/Ascend` by default.

- Run the example

  ```bash
  mkdir -p build && cd build  # Create and enter the build directory
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DENABLE_UNITFLAG=1 ..;make -j;  # Build for NPU execution by default
  python3 ../scripts/gen_data.py  # Generate test input data
  ./demo  # Run the example
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin  # Compare the output with the reference data
  ```

  Change `-DENABLE_UNITFLAG=1` to `-DENABLE_UNITFLAG=0` to run with unitFlag disabled.

  To use NPU simulation, set `-DCMAKE_ASC_RUN_MODE=sim` when configuring from the build directory.

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DENABLE_UNITFLAG=1 ..;make -j;
  ```

- Build option description

  | Option | Values | Description |
  |--------|--------|-------------|
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Run on an NPU or in the NPU simulator |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default) | Corresponds to Ascend 950PR&950DT products |
  | `ENABLE_UNITFLAG` | `0`, `1` (default) | Whether to enable unitFlag |

- Execution result

  The verification script prints the following when the accuracy check passes.

  ```bash
  test pass!
  ```
