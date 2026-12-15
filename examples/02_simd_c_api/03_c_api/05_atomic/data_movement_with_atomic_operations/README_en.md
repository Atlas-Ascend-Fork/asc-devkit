# Data Movement with Inline Atomic Operations Example

## Overview

This example uses [`asc_set_atomic_add`](../../../../../docs/en/api/SIMD-API/c_api/atomic/datamove_atomic/asc_set_atomic_add.md) and [`asc_set_atomic_max`](../../../../../docs/en/api/SIMD-API/c_api/atomic/datamove_atomic/asc_set_atomic_max.md) to perform atomic accumulation and maximum operations when moving UB data to GM. After the atomic transfer, [`asc_disable_dma_atomic`](../../../../../docs/en/api/SIMD-API/c_api/atomic/datamove_atomic/asc_disable_dma_atomic.md) disables atomic mode to prevent it from affecting subsequent transfers.

> **API note:** [`asc_set_atomic_min`](../../../../../docs/en/api/SIMD-API/c_api/atomic/datamove_atomic/asc_set_atomic_min.md) configures atomic minimum operations for transfers from UB to GM. It is used in the same way as `asc_set_atomic_max`; replace the function name to switch operations.

## Supported Products and CANN Versions

| Product | CANN Version |
|------|-------------|
| Ascend 950PR&950DT products | > CANN 9.3.0 |

## Directory Structure

```text
├── data_movement_with_atomic_operations
│   ├── scripts
│   │   ├── gen_data.py              // Input and Golden data generator
│   │   └── verify_result.py         // Output and Golden data verifier
│   ├── CMakeLists.txt                        // Build configuration
│   ├── data_utils.h                          // Data read/write functions
│   ├── data_movement_with_atomic_operations.asc // Example implementation and host invocation
│   ├── README.md                             // Chinese example documentation
│   └── README_en.md                          // English example documentation
```

## Detailed Scenario Description

Select a scenario with the `SCENARIO_NUM` build parameter:

| scenarioNum | Atomic API | Input shape | Output shape | Data type | Description |
| --- | --- | --- | --- | --- | --- |
| 1 | `asc_set_atomic_add_float16` | [1, 256] (same input on all cores) | [1, 256] | half | Three cores read the same input and atomically accumulate it |
| 2 | `asc_set_atomic_max_float16` | [1, 256] × 3 (different input per core) | [1, 256] | half | Three cores read different inputs and atomically update the maximum |

**Scenario 1: `asc_set_atomic_add` accumulation (same input on all three cores)**
- Input shape: `input=[1, 256]` (all cores read `input_x`); `output=[1, 256]` (`input_y` is the initial GM value).
- Output shape: `output=[1, 256]`.
- Data type: `half`.
- Description: All three cores read the same input and use `asc_set_atomic_add_float16` to accumulate their values into the shared output. The result is `input_y + input_x * 3`.

**Scenario 2: `asc_set_atomic_max` maximum operation (different input on each core)**
- Input shape: `input_x0=[1, 256]`, `input_x1=[1, 256]`, and `input_x2=[1, 256]` (the cores read `input_x0`, `input_x1`, and `input_x2`, respectively).
- Output shape: `output=[1, 256]`.
- Data type: `half`.
- Description: Each core uses [`block_idx`](../../../../../docs/zh/guide/programming_guide/language_extension/simd_builtin_keywords.md#内置变量) to select its input. `input_y` is first written as the initial GM value. With `asc_set_atomic_max_float16` enabled, each output element becomes the maximum of the three inputs and the initial value.

`asc_sync_notify` and `asc_sync_wait` ensure that GM-to-UB input transfers finish before UB-to-GM output transfers, preserving the data dependency between `PIPE_MTE2` and `PIPE_MTE3`.

Call `asc_disable_dma_atomic` to disable atomic operations and prevent them from affecting subsequent data transfers.

## Example Description

### Specifications

| Category | Name | Shape | Data type | Format |
| --- | --- | --- | --- | --- |
| Input | input_x / input_x0 | [1, 256] | half | ND |
| Input | input_x1 | [1, 256] | half | ND |
| Input | input_x2 | [1, 256] | half | ND |
| Input | input_y | [1, 256] | half | ND |
| Output | output | [1, 256] | half | ND |
| Kernel name | data_movement_with_atomic_operations_custom | - | - | - |
| Parallel blocks | 3 | - | - | - |

## Build and Run

Run the following steps from the example root directory.

- Configure the environment

  Configure the environment variables according to the CANN toolkit [installation method](../../../../../docs/zh/quick_start.md#prepare&install).

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **Note:** `${install_path}` is the CANN package installation directory. The default is `/usr/local/Ascend` for the root user and `${HOME}/Ascend` for non-root users.

- Run the example

  Set `SCENARIO_NUM` to 1 or 2:

  ```bash
  SCENARIO_NUM=1
  mkdir -p build && cd build;      # Create and enter the build directory
  cmake -DSCENARIO_NUM=${SCENARIO_NUM} -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;
  python3 ../scripts/gen_data.py -scenarioNum ${SCENARIO_NUM}
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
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
  | `SCENARIO_NUM` | `1` (default), `2` | Scenario selection: atomic accumulation or atomic maximum. |

- Result

  On success, the verifier prints `test pass!`.
