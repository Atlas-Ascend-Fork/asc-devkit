# Execution Cycle Measurement Based on Tensor API

## Overview

This sample implements GM-to-UB-to-GM data movement and element-wise addition using the Tensor API, and uses the Tensor API `get_system_cycle` interface to measure the cycle count of a single core.

## Products and CANN Version

| Product | CANN Version |
|------|-------------|
| Ascend 950PR&950DT products | >= CANN 9.3.0 |

## Directory Structure

```text
├── 03_clock
│   ├── CMakeLists.txt              // Build project
│   ├── clock.asc                   // Tensor API implementation and invocation
│   └── README.md
```

## Description

- Function:

  ```text
  output[i] = input[i] + 1.0
  ```

  The sample moves input into UB with `copy_gm_to_ub`, performs element-wise addition in a `__simd_vf__` function with `experimental::load`, `operator+`, and `experimental::store`, and writes the result back to GM with `copy_ub_to_gm`.

- Specification:

  | Item | Description |
  |------|------|
  | input | `[8192]`, float, ND |
  | output | `[8192]`, float, ND |
  | Core count | 8 |
  | Per-core length | 1024 |

- Cycle measurement:

  `get_system_cycle()` is called before and after the kernel work, and block 0 prints the cycle difference. The host builds the input and golden data and verifies the result in-process.

## Build and Run

Run the following steps in the sample root directory.

- Configure environment variables

  Configure environment variables according to the CANN [installation method](../../../../../docs/en/quick_start.md#prepare&install).

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

- Run the sample

  ```bash
  mkdir -p build && cd build
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j
  ./demo
  ```

  For NPU simulation mode, add `-DCMAKE_ASC_RUN_MODE=sim`.

- Build options

  | Option | Values | Description |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Run mode: NPU or NPU simulation |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | NPU architecture: `dav-3510` for Ascend 950PR&950DT products |

- Result

  ```text
  tensor_api add execute cycle : 1063
  test pass!
  ```
