# Scalar Atomic Operations Example

## Overview

This example uses [`asc_atomic_add`](../../../../../docs/en/api/SIMD-API/c_api/atomic/scalar_atomic/asc_atomic_add.md) and [`asc_atomic_cas`](../../../../../docs/en/api/SIMD-API/c_api/atomic/scalar_atomic/asc_atomic_cas.md) to perform scalar atomic addition and compare-and-swap on Global Memory (GM) addresses. An atomic operation makes the read, computation, and writeback indivisible, preventing lost updates when multiple cores modify the same GM address.

Scalar atomic operations belong to `PIPE_S`, while GM-to-UB transfers belong to `PIPE_MTE2`. Even with compiler automatic synchronization enabled, dependencies between scalar atomic GM accesses and transfer units require manual synchronization. Scenario 3 launches one core and pairs `asc_sync_notify(PIPE_S, PIPE_MTE2, EVENT_ID0)` with `asc_sync_wait` so the atomic update finishes before the same GM region is transferred to UB.

> **API note:** Other binary [scalar atomic operations](../../../../../docs/en/api/SIMD-API/c_api/atomic/overview.md) follow the calling pattern of `asc_atomic_add`; replace the function name to switch operations. Refer to each API for parameter types and constraints.

## Supported Products and CANN Versions

| Product | CANN Version |
|------|-------------|
| Ascend 950PR&950DT products | > CANN 9.3.0 |

## Directory Structure

```text
├── scalar_atomic_operations
│   ├── scripts
│   │   ├── gen_data.py              // Input and Golden data generator
│   │   └── verify_result.py         // Output and Golden data verifier
│   ├── CMakeLists.txt                        // Build configuration
│   ├── data_utils.h                          // Data read/write functions
│   ├── scalar_atomic_operations.asc          // Example implementation and host invocation
│   ├── README.md                             // Chinese example documentation
│   └── README_en.md                          // English example documentation
```

## Detailed Scenario Description

Select the scenario with the `SCENARIO_NUM` build parameter:

**Scenario 1: `asc_atomic_add`**
Three cores run in parallel. Each core atomically adds 1 to the GM address pointed to by `output` (`output[0]`), so its final value is the initial value plus 3.

**Scenario 2: `asc_atomic_cas`**
Three cores check whether the GM address pointed to by `output` equals `CAS_EXPECTED` value 1. If equal, the value is atomically replaced by `CAS_REPLACEMENT` 2; otherwise it is unchanged.

**Scenario 3: Single-core atomic operation and transfer synchronization**
One core calls `asc_atomic_add` on the GM address pointed to by `output`. The `PIPE_S` atomic operation and subsequent `PIPE_MTE2` GM-to-UB transfer have a data dependency that compiler automatic synchronization cannot handle. Pair `asc_sync_notify(PIPE_S, PIPE_MTE2, EVENT_ID0)` with `asc_sync_wait` to complete the update before the transfer. This scenario does not introduce multi-core contention.

| scenarioNum | Atomic API | Output shape | Data type | Parallel blocks | Description |
| --- | --- | --- | --- | --- | --- |
| 1 | `asc_atomic_add` | [1, 256] | uint32_t | 3 | Three cores atomically add 1 to the GM address pointed to by `output` |
| 2 | `asc_atomic_cas` | [1, 256] | uint32_t | 3 | Three cores replace the GM address pointed to by `output` with 2 when its value is 1 |
| 3 | `asc_atomic_add`, `asc_sync_notify`, `asc_sync_wait` | [1, 256] | uint32_t | 1 | One core performs atomic addition and synchronizes it with GM-to-UB transfer |

## Example Description

### Specifications

| Category | Name | Shape | Data type | Format |
| --- | --- | --- | --- | --- |
| Input | input_y | [1, 256] | uint32_t | ND |
| Output | output | [1, 256] | uint32_t | ND |
| Kernel name | scalar_atomic_operations_custom | - | - | - |

## Build and Run

Run the following steps from the example root directory.

- Configure the environment

  Configure the environment variables according to the CANN toolkit [installation method](../../../../../docs/zh/quick_start.md#prepare&install).

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **Note:** `${install_path}` is the CANN package installation directory. The default is `/usr/local/Ascend` for the root user and `${HOME}/Ascend` for non-root users.

- Run the example

  Set `SCENARIO_NUM` to 1, 2, or 3:

  ```bash
  SCENARIO_NUM=1
  mkdir -p build && cd build;      # Create and enter the build directory
  cmake -DSCENARIO_NUM=${SCENARIO_NUM} -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;
  python3 ../scripts/gen_data.py -scenarioNum ${SCENARIO_NUM}
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin -scenarioNum ${SCENARIO_NUM}
  ```

  To use NPU simulation mode, add `-DCMAKE_ASC_RUN_MODE=sim`.

  Examples:

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DSCENARIO_NUM=${SCENARIO_NUM} ..; make -j;
  ```

  > **Note:** Before switching run modes or scenarios, remove `CMakeCache.txt` from the build directory and configure again.

- Build options

  | Option | Values | Description |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Run mode: NPU or NPU simulation. |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | NPU architecture for Ascend 950PR&950DT products. |
  | `SCENARIO_NUM` | `1` (default), `2`, `3` | Scenario selection: atomic addition, compare-and-swap, or single-core synchronization. |

- Result

  On success, the verifier prints `test pass!`.
