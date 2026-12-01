# squeeze Example

## Overview
This example calls `SqueezeAndStoreUnalignInit` to clear the AR register, then uses `SqueezeAndStoreUnalign` to select elements from a vector register and store them contiguously in the Unified Buffer (UB). After the final iteration, `SqueezeAndStoreUnalignFinalize` writes any remaining buffered data to UB.

## Supported Products and CANN Versions

| Product | CANN Version |
|---------|-------------|
| Ascend 950PR&950DT products | >= CANN 9.3.0 |

## Directory Structure
```
├── squeeze
│   ├── scripts
│   │   ├── gen_data.py                // Input data and ground truth generation script
│   ├── CMakeLists.txt                 // Build configuration file
│   ├── data_utils.h                   // Data read/write functions
│   ├── squeeze.asc                    // Ascend C example implementation & invocation example
│   └── README.md                      // Example description
```

## Example Description
- The example uses `MaskPattern::M4` to select elements at indices that are multiples of 4 in `xReg`. It packs the selected elements into `yReg` in order and sets the remaining elements to zero.
- Each call to `SqueezeAndStoreUnalign` appends the selected elements to the UB output and adds their byte count to the AR register. In `POST_MODE_UPDATE` mode, the next store address is the `yAddr` base address plus the accumulated byte offset in AR.
- Call `SqueezeAndStoreUnalignInit` once before the loop to clear the AR register. A residual byte offset can cause incorrect output.
- Example specifications:
  <table>
  <tr><td rowspan="1" align="center">Example Type (OpType)</td><td colspan="3" align="center">AIV Example</td></tr>
  <tr><td rowspan="2" align="center">Example Input</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td></tr>
  <tr><td align="center">x</td><td align="center">[1, 256]</td><td align="center">float</td></tr>
  <tr><td rowspan="1" align="center">Example Output</td><td align="center">y</td><td align="center">[1, 64]</td><td align="center">float</td></tr>
  <tr><td rowspan="1" align="center">Kernel Function Name</td><td colspan="4" align="center">squeeze</td></tr>
  </table>
- The input is a `float` vector of shape `[1, 256]`. Each of the four iterations processes 64 elements and calls `SqueezeAndStoreUnalign` once to append 16 elements. Each call advances the AR offset by 64 bytes, for a total of 64 output elements.
- After all four iterations, `SqueezeAndStoreUnalignFinalize` writes any remaining data buffered in `ureg` to UB.
- The host launches the `squeeze` kernel using the `<<<>>>` syntax.

## Build and Run
Run the following steps in the root directory of this example to build and run it.
- Configure environment variables
  Configure environment variables based on the [installation method](../../../../../docs/en/quick_start.md#prepare&install) of the CANN development kit on the current environment.
  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **Note:** `${install_path}` is the CANN package installation directory. When no installation directory is specified, the default installation path is `/usr/local/Ascend`.

- Run the example

  Run the following commands in the example directory.
  ```bash
  mkdir -p build && cd build;                                               # Create and enter the build directory
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..;make -j;                      # Build the project (default npu mode)
  python3 ../scripts/gen_data.py                                            # Generate test input data
  ./demo                                                                    # Run the compiled executable to execute the example
  ```

  To use CPU debug or NPU simulation mode, add the `-DCMAKE_ASC_RUN_MODE=cpu` or `-DCMAKE_ASC_RUN_MODE=sim` parameter.

  Examples:
  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=cpu -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..;make -j; # CPU debug mode
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..;make -j; # NPU simulation mode
  ```

  > **Notice:** Clear the cmake cache before switching build modes. Run `rm CMakeCache.txt` in the build directory and re-run cmake.

- Build option description

  | Option | Values | Description |
  |--------|--------|-------------|
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `cpu`, `sim` | Run mode: NPU execution, CPU debug, NPU simulation |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | NPU architecture: dav-3510 corresponds to Ascend 950PR&950DT products |

- Execution result

  The following execution result indicates that the precision comparison is successful.
  ```bash
  test pass!
  ```
