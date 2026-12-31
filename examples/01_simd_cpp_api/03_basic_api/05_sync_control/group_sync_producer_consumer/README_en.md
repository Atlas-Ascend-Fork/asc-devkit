# GroupSync Producer-Consumer Example

## Overview

This example uses eight Vector cores: five producers and three consumers. Each core creates two `GroupSync` objects for production completion and consumption completion, respectively.

The example exercises asymmetric arrival and waiting: producers call `Arrive` on the production-completion group while consumers call `WaitAndClear`; the roles are reversed for the consumption-completion group.

## Supported Products and CANN Versions

| Product | CANN Version |
| --- | --- |
| Ascend XXXXX and 960DT products | >= CANN 9.3.0 |

## Directory Structure

```text
├── group_sync_producer_consumer
│   ├── scripts
│   │   ├── gen_data.py                 // Generates input and golden data
│   │   └── verify_result.py            // Verifies the output data
│   ├── CMakeLists.txt                  // Build project file
│   ├── data_utils.h                    // Data input/output helpers
│   ├── group_sync_producer_consumer.asc // Ascend C implementation and invocation example
│   ├── README.md                       // Chinese documentation
│   └── README_en.md                    // English documentation
```

## Example Specifications

| Type | Name | Shape | Data Type | Format |
| --- | --- | --- | --- | --- |
| Input and workspace | `workGm` | `[800]` | `int32_t` | ND |
| Output | `output.bin` | `[720]` | `int32_t` | ND |
| Kernel function | `group_sync_producer_consumer` | - | - | - |

The first 40 input elements are 100 through 139; the remaining elements are initialized to zero. The output contains the three consumer results followed by the results read by the five producers, each consisting of repetitions of 100 through 139.

## Example Description

| Group | `groupID` | Arrivals | Waiters | IPC short register |
| --- | --- | --- | --- | --- |
| Production completion | 0 | 5 producers | 3 consumers | 13 |
| Consumption completion | 1 | 3 consumers | 5 producers | 14 |

1. Each producer copies its eight input elements to UB using MTE2, then to the GM production region using MTE3. An `MTE3_MTE2` event orders the copy before the producer's `Arrive` on MTE2.
2. Each consumer submits `WaitAndClear` and `WaitSpr` on MTE2, copies the production data to UB, and uses an `MTE2_MTE3` event before copying it to its GM result region.
3. Each consumer uses an `MTE3_MTE2` event to order its result copy before calling `Arrive` on the consumption-completion group.
4. Each producer waits for consumption completion, copies the three consumer results to UB, and writes them to its own GM result region.
5. The host writes the consumer and producer results to an output file for element-wise comparison with the golden data.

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
