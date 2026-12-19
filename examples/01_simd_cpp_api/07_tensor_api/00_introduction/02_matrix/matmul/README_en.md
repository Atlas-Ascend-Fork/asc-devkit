# Matmul Introduction Based on Tensor API

## Overview

This sample implements matrix multiplication using the Tensor API. It uses `make_tensor`, `make_frame_layout`, and `slice` to describe data at each level, `copy` to move data from GM to L1 and then to L0A/L0B, `mmad` to perform matrix multiplication and accumulation, and `copy` to move the L0C result back to GM.

The sample shape is M=256, K=64, N=256. It splits the M axis into 2 Cube cores with `singleCoreM=128`; each core computes a 128x256 output tile.

## Products and CANN Version

| Product | CANN Version |
|------|-------------|
| Ascend 950PR&950DT products | >= CANN 9.3.0 |

## Directory Structure

```text
├── matmul
│   ├── CMakeLists.txt      // Build project
│   ├── matmul.asc          // Tensor API implementation and invocation
│   ├── data_utils.h        // Data read/write helpers
│   ├── scripts             // Data generation and verification scripts
│   │   ├── gen_data.py
│   │   └── verify_result.py
│   └── README.md           // Sample documentation
```

## Implementation

| Step | Tensor API | Description |
| :--- | :--- | :--- |
| 1 | `make_tensor` + `slice` | Create GM tensors and slice the current core's A/B/C tiles |
| 2 | `copy(copy_gm_to_l1)` | Move A/B from GM to L1 with ND to NZ conversion |
| 3 | `copy(copy_l1_to_l0a/l0b)` | Move A/B from L1 to L0A/L0B (L0A uses NZ, L0B uses ZN) |
| 4 | `mmad` | Perform matrix multiplication and accumulate into L0C |
| 5 | `copy(copy_l0c_to_gm)` | Move the L0C result back to GM with NZ to ND conversion |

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
