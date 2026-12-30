# GroupSync Example

## Overview

This example demonstrates the `GroupSync` API. It launches eight AIV cores and assigns cores 0-3 to synchronization group 0 and cores 4-7 to synchronization group 1. Each core first processes one data tile on the Vector pipeline and writes the result to a Global Memory workspace through MTE3. After its group has synchronized, the Scalar pipeline reads and accumulates the data from that group. The two groups do not wait for each other.

## Supported Products and CANN Versions

| Product | CANN Version |
| --- | --- |
| Ascend 960DT products | >= CANN 9.3.0 |

This example does not support CPU debug mode.

## Directory Structure

```text
├── group_sync
│   ├── scripts
│   │   ├── gen_data.py         // Generates input and golden data
│   │   └── verify_result.py    // Verifies the output data
│   ├── CMakeLists.txt          // Build project file
│   ├── data_utils.h            // Data input/output helpers
│   ├── group_sync.asc          // Ascend C implementation and invocation example
│   ├── README.md               // Chinese documentation
│   └── README_en.md            // English documentation
```

## Example Specifications

| Type | Name | Shape | Data Type | Format |
| --- | --- | --- | --- | --- |
| Input | `srcGm` | `[8, 1024]` | `int32_t` | ND |
| Workspace | `workGm` | `[8, 1024]` | `int32_t` | ND |
| Output | `dstGm` | `[8]` | `int32_t` | ND |
| Kernel function | `group_sync_custom` | - | - | - |

## Example Description

Each core processes a tile containing 1024 `int32_t` elements. Cores 0-7 receive tiles initially filled with values 0-7, respectively. To increase the difference in arrival times, the last core of each group repeats the same Vector computation 1024 times while the other cores perform it once. Each repetition reads the original input, so the final result is unchanged.

1. Each core moves its tile to UB through MTE2, and the Vector pipeline adds 1 to every element.
2. Each core moves the Vector result to `workGm` through MTE3. `SetFlag` and `WaitFlag` establish an MTE3-to-MTE2 dependency so that group synchronization on MTE2 follows the transfer.
3. Each core calculates its `groupID` from `blockIdx / 4` and creates a `GroupSync` object with `memNum=4`.
4. Each core calls `Sync<PIPE_MTE2>()`. Cores 0-3 wait only for group 0, while cores 4-7 wait only for group 1. The subsequent MTE2 pipeline is blocked while the core waits.
5. After its group has synchronized, each core copies the four tiles into UB through MTE2, waits for the transfer using an MTE2-to-Scalar event, and uses Scalar to accumulate and write the result.

After the Vector computation, the four tiles in group 0 are filled with 1, 2, 3, and 4, so their 4096 elements sum to 10240. The elements in group 1 sum to 26624. The expected output is:

```text
[10240, 10240, 10240, 10240, 26624, 26624, 26624, 26624]
```

## Build and Run

Run the following steps in the root directory of this example.

1. Configure environment variables according to the CANN development kit [installation instructions](../../../../../docs/en/quick_start.md#prepare&install).

   ```bash
   source ${install_path}/cann/set_env.sh
   ```

2. Build and run the example.

   ```bash
   mkdir -p build && cd build
   cmake .. -DCMAKE_ASC_ARCHITECTURES=dav-9201
   make -j
   python3 ../scripts/gen_data.py
   ./demo
   python3 ../scripts/verify_result.py output/output.bin output/golden.bin
   ```

The following result indicates that output verification succeeded:

```text
test pass!
```

## Build Options

| Option | Values | Description |
| --- | --- | --- |
| `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | NPU execution or NPU simulation; `cpu` is not supported |
| `CMAKE_ASC_ARCHITECTURES` | `dav-9201` | Ascend 960DT products |
