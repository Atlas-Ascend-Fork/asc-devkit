# reg_load_store_unalign Sample

## Overview

This sample uses Ascend C C API to demonstrate unaligned data movement between UB and vector registers, with a single-core copy scenario and a multi-core reduction scenario.

## Supported Products and CANN Versions

| Product | CANN version |
| --- | --- |
| Ascend 950PR&950DT series | > CANN 9.3.0 |

## Directory Structure

```text
reg_load_store_unalign/
├── scripts/
│   └── gen_data.py                // Generate inputs and golden data
├── CMakeLists.txt                 // Build configuration
├── data_utils.h                   // Input/output file utilities
├── reg_load_store_unalign.asc     // Implementation and entry point
├── README.md                      // Chinese documentation
└── README_en.md                   // English documentation
```

## Scenario Details

The kernel is named `reg_load_store_unalign`. Inputs are copied from GM to UB. The kernel invokes a SIMD VF with `asc_vf_call` to load, process, and store data, then copies results from UB to GM. MTE2-to-Vector and Vector-to-MTE3 synchronization orders the transfers and computation; `asc_sync_pipe(PIPE_ALL)` completes the pipelines before the kernel returns.

### Scenario 1: Single-Core Unaligned Copy

| Item | Name | Shape | Data type |
| --- | --- | --- | --- |
| Input | `src` | `[1, 1024]` | `float` |
| Output | `dst` | `[1, 1024]` | `float` |

A single core clears the destination UB buffer to zero. Both UB pointers are offset by one `float` (4 bytes), making them non-32-byte-aligned. `asc_loadunalign_pre` initializes the load state; two rounds of `asc_loadunalign_postupdate` and `asc_storeunalign_postupdate` copy 64 elements per round. `asc_storeunalign_post_postupdate` completes the store.

Only `dst[1:129]` is filled from `src[1:129]`; `dst[0]` and `dst[129:]` remain zero.

### Scenario 2: Multi-Core Unaligned Load and Reduction

| Item | Name | Shape | Data type |
| --- | --- | --- | --- |
| Input | `src` | `[14, 255]` | `uint16_t` |
| Output | `dst` | `[14, 16]` | `uint16_t` |

Four cores process 4, 4, 4, and 2 rows, respectively, with GM offsets derived from `block_idx`. Rows are tightly packed in UB with a 510-byte stride, so subsequent rows in a core have non-32-byte-aligned starting addresses.

Each row is processed in two rounds with 128 and 127 valid elements. `asc_update_mask_b16` masks the invalid tail element. `asc_reduce_max_datablock` produces eight consecutive maxima per round; the unaligned store writes eight results per round. At the end of each row, `asc_storeunalign_post_postupdate` completes the store and writes the remaining buffered data to UB. Each row produces 16 results (32 bytes), taking the maximum over groups of 16 input elements; the last group has 15 valid elements.

Each core allocates 1152 `uint16_t` elements for input UB, clears the buffer, and completes Vector-to-MTE2 synchronization before copying its valid rows. Full vector loads stay within this initialized allocation; the mask excludes elements beyond each row. Each core writes only its own output rows.

## Build and Run

### Configure Environment Variables

Configure environment variables based on the [installation method](../../../../../docs/en/quick_start.md#prepare&install) of the CANN development kit package in the current environment.

```bash
source ${install_path}/cann/set_env.sh
```

> **Note:** `${install_path}` is the CANN package installation directory. If you do not specify an installation directory, the default directory is `/usr/local/Ascend`.

### Run the Sample

The data generator requires NumPy.

Run the following commands from the sample directory.

```bash
SCENARIO_NUM=1  # Set the scenario number.
mkdir -p build && cd build  # Create and enter the build directory.
cmake .. -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DCMAKE_ASC_RUN_MODE=npu -DSCENARIO_NUM=${SCENARIO_NUM}  # Configure NPU execution mode.
make -j  # Build the project.
python3 ../scripts/gen_data.py -scenarioNum=${SCENARIO_NUM}  # Generate test input and golden data.
./demo  # Run the sample and verify the output.
```

To use NPU simulation mode, add the `-DCMAKE_ASC_RUN_MODE=sim` parameter as follows:

> **Note:** Before switching the build mode, clear the CMake cache by running `rm CMakeCache.txt` in the build directory, then run CMake again.

```bash
cmake .. -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DCMAKE_ASC_RUN_MODE=sim -DSCENARIO_NUM=${SCENARIO_NUM}  # Configure NPU simulation mode.
make -j  # Build the project.
```

### Build Options

| Option | Values | Description |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | Target NPU architecture. |
| `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | NPU execution or simulation. |
| `SCENARIO_NUM` | `1`, `2` | Scenario compiled into the executable; defaults to `1`. |

## Results

The executable verifies the output on the Host. When the result matches the golden data, it prints:

```bash
test pass!
```
