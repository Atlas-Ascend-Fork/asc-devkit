# Matmul and LeakyRelu Fusion Based on Tensor API

## Overview

This sample implements Matmul and LeakyRelu fusion using the Tensor API, demonstrating Cube-Vector (CV) cooperation. The matrix shape is M=512, K=128, N=128. With `singleCoreM=256` and `singleCoreN=128`, 2 Cube cores compute the matrix multiplication and 4 Vector cores apply LeakyRelu (Cube:Vector=1:2).

- Cube side: `make_tensor`/`slice` + `copy` + `mmad` compute the matmul and move the L0C result to GM.
- Vector side: wait for the Cube result via cross-core synchronization, use `copy_gm_to_ub` to load UB, apply `experimental::leaky_relu`, and write back with `copy_ub_to_gm`.

## Products and CANN Version

| Product | CANN Version |
|------|-------------|
| Ascend 950PR&950DT products | >= CANN 9.3.0 |

## Directory Structure

```text
├── matmul_leakyrelu
│   ├── CMakeLists.txt              // Build project
│   ├── matmul_leakyrelu.asc        // Tensor API implementation and invocation
│   ├── data_utils.h                // Data read/write helpers
│   ├── scripts                     // Data generation and verification scripts
│   │   ├── gen_data.py
│   │   └── verify_result.py
│   └── README.md                   // Sample documentation
```

## Implementation

| Step | Unit | Tensor API / Sync | Description |
| :--- | :--- | :--- | :--- |
| 1 | Cube | `copy_gm_to_l1`, `copy_l1_to_l0a/l0b`, `mmad`, `copy_l0c_to_gm` | Compute one 256x128 output tile and write it back to GM |
| 2 | Cube→Vector | `sync_block_arrive/sync_block_wait` | Notify the corresponding Vector core after the Cube result is written |
| 3 | Vector | `copy_gm_to_ub` | Load the half tile handled by this Vector core into UB |
| 4 | Vector | `experimental::load` + `experimental::leaky_relu` + `experimental::store` | Apply LeakyRelu in registers |
| 5 | Vector | `copy_ub_to_gm` | Write the activated result back to GM |

## Build and Run

Run the following steps in the sample root directory.

- Configure environment variables

  Configure environment variables according to the CANN [installation method](../../../../../../docs/en/quick_start.md#prepare&install).

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

- Run the sample

  ```bash
  mkdir -p build && cd build;
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..;make -j;
  python3 ../scripts/gen_data.py
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

  For NPU simulation mode, add `-DCMAKE_ASC_RUN_MODE=sim`.

- Build options

  | Option | Values | Description |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Run mode: NPU or NPU simulation |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default) | NPU architecture: dav-3510 for Ascend 950PR&950DT products |

- Result

  On success, `output/output.bin` is produced and can be checked with the sample's verification flow.
