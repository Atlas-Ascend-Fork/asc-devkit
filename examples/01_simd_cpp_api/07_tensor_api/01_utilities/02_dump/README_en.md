# Dump API Description

## Overview

This example introduces the Tensor API `print` and `print_tensor` interfaces for visualizing tensor data at the GM, L1, and L0C locations in the kernel function.

## Supported Products and CANN Software Versions

| Product | CANN Software Version |
|---------|----------------------|
| Ascend 950PR&950DT products | >= CANN 9.3.0 |

## Directory Structure

```text
├── 02_dump
│   ├── scripts
│   │   ├── gen_data.py         // Script for generating input data and ground truth data
│   │   └── verify_result.py    // Script for verifying output data against ground truth data
│   ├── CMakeLists.txt          // Build project file
│   ├── data_utils.h            // Data read/write functions
│   ├── dump.asc                // Ascend C example implementation & invocation example
│   └── README.md               // Example description document
```

## Example Description

- Example features:

  Implement matrix multiplication using the static Tensor programming mode to demonstrate the basic usage of the Tensor API `print` for titles and `print_tensor` for printing GM/L1/L0C tensor elements in logical coordinate order.
  On Ascend 950PR&950DT (`dav-3510`), `print_tensor` supports GM, UB, L1, L0C, and BiasTable locations; L1/L0C data is read through the internal debug bus.

  The matrix multiplication formula is:

  ```text
  C = A * B
  ```

- Example specifications:

  The example parameters are: M = 256, N = 256, K = 64. The shape information is shown in the following table:
  <table>
  <tr><td rowspan="1" align="center">Example Type (OpType)</td><td colspan="4" align="center">Matmul</td></tr>
  <tr><td rowspan="3" align="center">Example Input</td><td align="center">name</td><td align="center">shape</td><td align="center">data type</td><td align="center">format</td></tr>
  <tr><td align="center">a</td><td align="center">[M, K]</td><td align="center">half</td><td align="center">ND</td></tr>
  <tr><td align="center">b</td><td align="center">[K, N]</td><td align="center">half</td><td align="center">ND</td></tr>
  <tr><td rowspan="1" align="center">Example Output</td><td align="center">c</td><td align="center">[M, N]</td><td align="center">half</td><td align="center">ND</td></tr>
  <tr><td rowspan="1" align="center">Kernel Function Name</td><td colspan="4" align="center">mmad_custom</td></tr>
  </table>

- Tensor API usage:

  | API | Function | Example |
  |-----|----------|---------|
  | `print` | Prints formatted titles or debug information | `print((__gm__ const char*)"========== Matrix A in GM ==========\n");` |
  | `print_tensor` | Prints element data in Tensor logical coordinate order, optionally with the Tensor description | `print_tensor(gm_a_view, false);` |

  Parameter description:
  - `tensor`: A Tensor created with `make_tensor`; the example uses `make_mem_ptr` and `make_layout(make_shape(32))` to build GM, L1, and L0C views
  - `print_type`: Whether to print the Tensor pointer width, address, and Layout description; when set to `false`, only element data is printed

- Invocation implementation

  Use the kernel launch syntax <<<>>> to call the kernel function.

## Build and Run

Run the following steps in the root directory of this example to build and run the example.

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
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..;make -j;                      # Build the project
  python3 ../scripts/gen_data.py                                            # Generate test input data
  ./demo                                                                    # Run the compiled executable to execute the example
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin   # Verify the output result to confirm algorithm correctness
  ```

- Build options

  | Option | Values | Description |
  |--------|--------|-------------|
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default) | NPU architecture: dav-3510 corresponds to Ascend 950PR&950DT products |

- Execution result
  The final execution result is as follows, indicating successful accuracy comparison.

  ```bash
  test pass!
  ```
