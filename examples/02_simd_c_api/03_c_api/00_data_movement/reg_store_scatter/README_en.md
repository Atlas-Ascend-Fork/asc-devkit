# reg_store_scatter Sample

## Overview

This sample uses `asc_scatter` to store vector register elements at indexed UB locations, then copies the result to GM. A single core reverses 128 `half` elements.

## Supported Products and CANN Versions

| Product | CANN version |
| --- | --- |
| Ascend 950PR&950DT series | > CANN 9.3.0 |

## Directory Structure

```text
reg_store_scatter/
├── scripts/
│   ├── gen_data.py                // Generate inputs and golden data
│   └── verify_result.py           // Verify output data
├── CMakeLists.txt                 // Build configuration
├── data_utils.h                   // Input/output file utilities
├── reg_store_scatter.asc          // Implementation and entry point
├── README.md                      // Chinese documentation
└── README_en.md                   // English documentation
```

## Scenario Details

The kernel is named `reg_store_scatter` and launches one core.

| Item | Name | Shape | Data type |
| --- | --- | --- | --- |
| Input | `src` | `[1, 128]` | `half` |
| Input | `index` | `[1, 128]` | `uint16_t` |
| Output | `dst` | `[1, 128]` | `half` |

Indices are element offsets, with `index[j] = 127 - j`. Scatter writes `dst[index[j]] = src[j]`, so the output is the reversed input. All valid indices are unique and in `[0, 127]`.

MTE2 copies source data and indices from GM to UB. After MTE2-to-Vector synchronization, the kernel invokes a SIMD VF with `asc_vf_call`. `asc_loadalign` loads one source register and one index register; `asc_scatter(dst, src, index, mask)` uses a fully enabled B16 mask to write the destination UB buffer. The destination base is 32-byte aligned.

After Vector-to-MTE3 synchronization, MTE3 copies the result to GM. `asc_sync_pipe(PIPE_ALL)` completes all pipelines before the kernel returns.

## Build and Run

### Configure Environment Variables

Configure environment variables based on the [installation method](../../../../../docs/en/quick_start.md#prepare&install) of the CANN development kit package in the current environment.

```bash
source ${install_path}/cann/set_env.sh
```

> **Note:** `${install_path}` is the CANN package installation directory. If you do not specify an installation directory, the default directory is `/usr/local/Ascend`.

### Run the Sample

Run the following commands from the sample directory.

```bash
mkdir -p build && cd build  # Create and enter the build directory.
cmake .. -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DCMAKE_ASC_RUN_MODE=npu  # Configure NPU execution mode.
make -j  # Build the project.
python3 ../scripts/gen_data.py  # Generate test input and golden data.
./demo  # Run the sample.
python3 ../scripts/verify_result.py output/output.bin output/golden.bin  # Verify the output against the golden data.
```

To use NPU simulation mode, add the `-DCMAKE_ASC_RUN_MODE=sim` parameter as follows:

> **Note:** Before switching the build mode, clear the CMake cache by running `rm CMakeCache.txt` in the build directory, then run CMake again.

```bash
cmake .. -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DCMAKE_ASC_RUN_MODE=sim  # Configure NPU simulation mode.
make -j  # Build the project.
```

### Build Options

| Option | Values | Description |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | Target NPU architecture. |
| `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | NPU execution or simulation. |

## Results

When the output matches the golden data, the verification script prints:

```bash
test pass!
```
