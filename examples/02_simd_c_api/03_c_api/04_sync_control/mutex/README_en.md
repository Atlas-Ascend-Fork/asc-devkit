# Mutex Intra-Core Pipeline Synchronization Example

## Overview

This example demonstrates [`asc_lock`](../../../../../docs/en/api/SIMD-API/c_api/sync/intra_core_sync/asc_lock.md) and [`asc_unlock`](../../../../../docs/en/api/SIMD-API/c_api/sync/intra_core_sync/asc_unlock.md). `asc_lock` acquires a Mutex and blocks subsequent instructions on the selected pipeline until preceding Mutex operations with the same ID have been released. `asc_unlock` releases the Mutex after preceding instructions on that pipeline complete. Two buffer sets use distinct fixed MutexIDs to preserve data dependencies between `PIPE_MTE2`, `PIPE_V`, and `PIPE_MTE3` while keeping the double-buffered pipelines independent.

## Supported Products and CANN Versions

| Product | CANN Version |
|------|-------------|
| Ascend 950PR&950DT products | > CANN 9.3.0 |

## Directory Structure

```text
├── mutex
│   ├── scripts
│   │   ├── gen_data.py              // Input and Golden data generator
│   │   └── verify_result.py         // Output and Golden data verifier
│   ├── CMakeLists.txt                        // Build configuration
│   ├── data_utils.h                          // Data read/write functions
│   ├── mutex.asc                             // Example implementation and host invocation
│   ├── README.md                             // Chinese example documentation
│   └── README_en.md                          // English example documentation
```

## Example Description

- Function:
  The example demonstrates the workflow for intra-core pipeline synchronization with `asc_lock` and `asc_unlock`:
  1. The input contains `1024 * 1024` elements and is divided into tiles because it cannot fit into UB at once.
  2. Each tile contains 256 elements, for a total of 4096 loop iterations.
  3. Two local buffer sets are alternated in a double-buffering scheme, each protected by its MutexID.
  4. The transfer-in, computation, and transfer-out tasks are locked and unlocked in order to preserve dependencies between `PIPE_MTE2`, `PIPE_V`, and `PIPE_MTE3`.

  Each local buffer set has its own fixed MutexID, keeping synchronization independent so the two buffer sets can run in parallel.

  All input elements are 1, and the output is `x + y`. The mutex synchronization ensures the three pipeline tasks execute in the correct order.

- Specifications:

  | Item | Specification |
  | --- | --- |
  | Example type (OpType) | Mutex |
  | Input x | [1024, 1024], float, ND |
  | Input y | [1024, 1024], float, ND |
  | Output z | [1024, 1024], float, ND |
  | Kernel name | mutex_custom |

## Build and Run

Run the following steps from the example root directory.

- Configure the environment

  Configure the environment variables according to the CANN toolkit [installation method](../../../../../docs/zh/quick_start.md#prepare&install).

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **Note:** `${install_path}` is the CANN package installation directory. The default is `/usr/local/Ascend` for the root user and `${HOME}/Ascend` for non-root users.

- Run the example

  ```bash
  mkdir -p build && cd build;      # Create and enter the build directory
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;
  python3 ../scripts/gen_data.py
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

  To use NPU simulation mode, add `-DCMAKE_ASC_RUN_MODE=sim`.

  Examples:

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;
  ```

  > **Note:** Before switching run modes or scenarios, remove `CMakeCache.txt` from the build directory and configure again.

- Build options

  | Option | Values | Description |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Run mode: NPU or NPU simulation. |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | NPU architecture for Ascend 950PR&950DT products. |

- Result

  On success, the verifier prints:

  ```text
  test pass!
  ```
