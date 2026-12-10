# Vector Multi-Core Tiling Strategy Sample

## Overview

This sample adds two one-dimensional tensors (`z = x + y`) to demonstrate Host-side multi-core and intra-core Tiling. The Host computes partition parameters, selects a Tiling structure, and launches the corresponding `add_custom` template kernel. The Device uses Ascend C C API to compute the result.

The sample uses eight logical Vector blocks and a main tile of 3200 `half` elements. A 32-byte DataBlock contains 16 `half` elements. All four input lengths are DataBlock aligned.

## Supported Products and CANN Versions

| Product | CANN version |
| --- | --- |
| Ascend 950PR&950DT series | > CANN 9.3.0 |

## Directory Structure

```text
00_vector_tiling_strategy/
├── scripts/
│   ├── gen_data.py                // Generate inputs and golden data
│   └── verify_result.py           // Verify output data
├── CMakeLists.txt                 // Build configuration
├── data_utils.h                   // Input/output file utilities
├── vector_tiling_strategy.asc     // Implementation and entry point
├── README.md                      // Chinese documentation
└── README_en.md                   // English documentation
```

## Scenario Details

Inputs `x`, `y` and output `z` use ND format and `half` elements. `SCENARIO_NUM` selects one of four data lengths at compile time. All lengths below count `half` elements.

<a name="scenario0-main-tile-only"></a>

### Scenario 0: Main Tiles Only

| Item | Name | Shape | Data type |
| --- | --- | --- | --- |
| Input | `x` | `[1, 256000]` | `half` |
| Input | `y` | `[1, 256000]` | `half` |
| Output | `z` | `[1, 256000]` | `half` |

Each of the eight cores processes 32000 elements: ten main tiles with no tail tile.

<a name="scenario1-main-tile-tail-block"></a>

### Scenario 1: Equal Tail Tiles

| Item | Name | Shape | Data type |
| --- | --- | --- | --- |
| Input | `x` | `[1, 260096]` | `half` |
| Input | `y` | `[1, 260096]` | `half` |
| Output | `z` | `[1, 260096]` | `half` |

Each of the eight cores processes 32512 elements: ten main tiles and a 512-element tail tile.

<a name="scenario2-main-tile-tail-core"></a>

### Scenario 2: Tail Cores

| Item | Name | Shape | Data type |
| --- | --- | --- | --- |
| Input | `x` | `[1, 256064]` | `half` |
| Input | `y` | `[1, 256064]` | `half` |
| Output | `z` | `[1, 256064]` | `half` |

The first four cores each process 32016 elements: ten main tiles and a 16-element tail tile. The last four cores each process 32000 elements: ten main tiles with no tail tile.

<a name="scenario3-tail-block-tail-core"></a>

### Scenario 3: Tail Cores and Tail Tiles

| Item | Name | Shape | Data type |
| --- | --- | --- | --- |
| Input | `x` | `[1, 258112]` | `half` |
| Input | `y` | `[1, 258112]` | `half` |
| Output | `z` | `[1, 258112]` | `half` |

The first four cores each process 32272 elements: ten main tiles and a 272-element tail tile. The last four cores each process 32256 elements: ten main tiles and a 256-element tail tile.

## Host-Side Tiling Calculation

The Host takes `totalLength` and derives the main tile count, tail tile lengths, and core partitions in the following order.

1. Align the total length to a DataBlock.

   ```cpp
   totalLengthAligned = AlignUp(totalLength, alignNum);
   ```

2. Distribute an equal number of main tiles to all cores. If `mainTileRemainder` is zero, construct `MainTileOnlyTiling` for scenario 0.

   ```cpp
   mainTileNum = totalLengthAligned / (numBlocks * mainTileLength);
   mainTileRemainder = totalLengthAligned % (numBlocks * mainTileLength);
   ```

3. Distribute as many equal DataBlock-sized tails as possible to all cores.

   ```cpp
   tailBlockNumEachCore = mainTileRemainder / (numBlocks * alignNum);
   remainingTailLength = mainTileRemainder % (numBlocks * alignNum);
   baseLastTileLength = tailBlockNumEachCore * alignNum;
   baseLength = mainTileNum * mainTileLength + baseLastTileLength;
   ```

4. If `remainingTailLength` is zero, every core processes `baseLength` elements. Construct `MainTileWithTailBlockTiling` for scenario 1.

5. Assign the final DataBlocks to the first `formerNum` cores, each processing one more DataBlock than the remaining cores.

   ```cpp
   formerNum = remainingTailLength / alignNum;
   formerLength = baseLength + alignNum;
   tailLength = baseLength;
   ```

6. Select the structure according to whether a base tail tile exists. If `tailBlockNumEachCore` is zero, construct `MainTileWithTailCoreTiling` for scenario 2; otherwise construct `TailBlockAndTailCoreTiling` for scenario 3. If the first cores' tail reaches a full main tile, merge it into the main tile count and set that tail length to zero.

The Host passes the selected structure to the corresponding `add_custom` template instance. In equal partitions, core `b` starts at `b * blockLength`; otherwise the first cores start at `b * formerLength`, and the remaining cores start at `formerNum * formerLength + (b - formerNum) * tailLength`. Offsets count elements. The Device uses the Tiling parameters to locate each core's data and processes its main tiles followed by any tail tile.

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
SCENARIO_NUM=0  # Set the scenario number.
mkdir -p build && cd build  # Create and enter the build directory.
cmake .. -DCMAKE_ASC_ARCHITECTURES=dav-3510 -DCMAKE_ASC_RUN_MODE=npu -DSCENARIO_NUM=${SCENARIO_NUM}  # Configure NPU execution mode.
make -j  # Build the project.
python3 ../scripts/gen_data.py -scenarioNum=${SCENARIO_NUM}  # Generate test input and golden data.
./demo  # Run the sample.
python3 ../scripts/verify_result.py output/output.bin output/golden.bin -scenarioNum=${SCENARIO_NUM}  # Verify the output against the golden data.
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
| `SCENARIO_NUM` | `0`, `1`, `2`, `3` | Scenario compiled into the executable; defaults to `0`. |

## Results

When the output matches the golden data, the verification script prints:

```bash
test pass!
```
