# `asc_sync_notify` and `asc_sync_wait` Intra-Core Pipeline Synchronization Example

## Overview

This example uses [`asc_sync_notify`](../../../../../docs/en/api/SIMD-API/c_api/sync/intra_core_sync/asc_sync_notify.md) and [`asc_sync_wait`](../../../../../docs/en/api/SIMD-API/c_api/sync/intra_core_sync/asc_sync_wait.md) to synchronize different pipelines in one AI Core. `asc_sync_notify` sets an event after all preceding reads and writes on the source pipeline finish; `asc_sync_wait` makes the destination pipeline wait for that event before executing subsequent instructions. One Vector core processes eight tiles in a loop. Each tile contains 256 `float` elements and goes through input transfer, vector addition, and output transfer. Forward and reverse synchronization control when the local buffers can be reused.

## Supported Products and CANN Versions

| Product | CANN Version |
| --- | --- |
| Ascend 950PR&950DT products | > CANN 9.3.0 |

## Directory Structure

```text
├── asc_sync_notify_wait
│   ├── CMakeLists.txt                        // Build configuration
│   ├── asc_sync_notify_wait.asc              // Example implementation and host invocation
│   ├── README.md                             // Chinese example documentation
│   └── README_en.md                          // English example documentation
```

## Example Description

### Function

The inputs `input0` and `input1` each contain 2048 elements, initialized to `1.25` and `2.75`, respectively. The kernel processes 256 elements per iteration for eight iterations and computes `output = input0 + input1`, so every output element is `4.0`.

#### Forward Synchronization (Within an Iteration)

Vector computation waits for MTE2 to finish transferring both inputs; MTE3 waits for Vector addition to finish before transferring the result. Pair `asc_sync_notify` and `asc_sync_wait` from `PIPE_MTE2` to `PIPE_V` and from `PIPE_V` to `PIPE_MTE3` to preserve input, computation, and output order.

#### Reverse Synchronization (Between Iterations)

Successive iterations reuse the same UB buffers. Synchronization from `PIPE_V` to `PIPE_MTE2` prevents new input from overwriting data still being read by the previous computation. Synchronization from `PIPE_MTE3` to `PIPE_V` prevents new results from overwriting the previous output before it has been transferred. The first iteration has no preceding event to wait for, and the last iteration sends no notification for a subsequent iteration, keeping notifications and waits paired.

### Specifications

| Item | Specification |
| --- | --- |
| Input `input0` | `[2048]`, `float`, ND |
| Input `input1` | `[2048]`, `float`, ND |
| Output `output` | `[2048]`, `float`, ND |
| Elements per tile | 256 |
| Loop iterations | 8 |
| Kernel name | `asc_sync_notify_wait_custom` |
| Parallel blocks | 1 |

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
  ./demo
  ```

  To use NPU simulation mode, add `-DCMAKE_ASC_RUN_MODE=sim`.

  Examples:

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;
  ```

  > **Note:** Before switching run modes, remove `CMakeCache.txt` from the build directory and configure again.

- Build options

  | Option | Values | Description |
  | --- | --- | --- |
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | NPU execution or NPU simulation. |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | Ascend 950PR&950DT products. |

- Result

  This example initializes its inputs and expected results in host memory without generator or verification scripts. The host checks every output element and prints the following on success:

  ```text
  test pass!
  ```
