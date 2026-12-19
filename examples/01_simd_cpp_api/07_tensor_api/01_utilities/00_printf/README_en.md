# Tensor API print Sample

## Overview

This sample calls `asc::te::print` in a Tensor API matrix multiplication kernel to print pointers, integers, floats, and formatted strings, demonstrating the Tensor API debug print interface.

## Products and CANN Version

| Product | CANN Version |
|------|-------------|
| Ascend 950PR&950DT products | >= CANN 9.3.0 |

## Directory Structure

```text
├── 00_printf
│   ├── CMakeLists.txt      // Build project
│   ├── printf.asc          // Tensor API implementation and invocation
│   ├── data_utils.h        // Data read/write helpers
│   ├── scripts             // Data generation and verification scripts
│   └── README.md
```

## Description

The sample performs a matrix multiplication with the Tensor API and inserts `asc::te::print` calls:

```cpp
print((__gm__ const char*)"print pointer %p\n", a);
print((__gm__ const char*)"print mIterIdx is %u, block_idx is %u.\n", m_iter_idx, block_idx);
print((__gm__ const char*)"print half %f.\n", static_cast<float>(reinterpret_cast<__gm__ half*>(a)[0]));
```

Supported format specifiers include `%d`, `%lld`, `%f`, `%u`, `%s`, and `%p`. Include:

```cpp
#include "tensor_api/tensor.h"
#include "tensor_api/utils/print.h"
```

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
  python3 ../scripts/gen_data.py
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

  For NPU simulation mode, add `-DCMAKE_ASC_RUN_MODE=sim`.

- Build options

  | Option | Values | Description |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Run mode: NPU or NPU simulation |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default) | NPU architecture: `dav-3510` for Ascend 950PR&950DT products |

- Result

  ```text
  print pointer 0x120000017000
  print mIterIdx is 0, block_idx is 0.
  print half 2.000000.
  test pass!
  ```
