# SIMT assert Function Implementation Example

## Overview

This example demonstrates how to use the `assert()` and `ascendc_assert()` interfaces in the SIMT programming model for on-board functional debugging.

`assert()` checks a condition expected to hold (for example, the input shape does not exceed the upper limit). When the condition fails, it prints the standard assert header and then traps to terminate the kernel. `ascendc_assert()` supports the message form: when the assertion condition fails, it prints the standard assert header followed by a user-defined formatted message (printf-style format string with variadic arguments), which helps locate problems with business context.

## Supported Products and CANN Versions

| Products | CANN Versions |
|---|---|
| Ascend 950PR&950DT products | \>= CANN 9.2.0 |

## Directory Structure

```text
├── 01_assert
│   ├── CMakeLists.txt         // CMake build file
│   ├── assert.asc             // Ascend C operator implementation with assert invocation example
│   └── README.md
```

## Operator Description

- Operator Function:

  This example demonstrates in detail the practice of using the `assert()` and `ascendc_assert()` interfaces in SIMT implementation functions to debug assertions during operator execution: `assert()` checks that the input `in_shape` does not exceed the upper limit `MAX_SHAPE` (96), and `ascendc_assert()` checks that `in_shape` is not less than the lower limit `MIN_SHAPE` (64) and demonstrates the message form (with format string and arguments).


- Operator Implementation:

  ```cpp
  namespace {
  // Valid lower and upper bounds of the checked input length, used to demonstrate assert printing of assert and ascendc_assert.
  constexpr uint32_t MAX_SHAPE = 96;
  constexpr uint32_t MIN_SHAPE = 64;
  } // namespace

  __global__ void simt_assert(float* input, uint32_t in_shape)
  {
      if (threadIdx.x < 1) {
          printf("[SIMT] %s\n", "trap check start!");
          // To demonstrate the message-less assert output with the default in_shape=128 (> MAX_SHAPE),
          // assert the upper-bound condition expected to hold.
          assert(in_shape <= MAX_SHAPE);
          printf("[SIMT] %s\n", "trap check 1!");
          printf("[SIMT] %s\n", "trap check 2!");
          // Message form: when the condition fails, prints the assert header followed by the user-defined
          // message (with formatted arguments), then traps to terminate the kernel; prints nothing on success.
          ascendc_assert(in_shape >= MIN_SHAPE, "in_shape %u must be >= %u\n", in_shape, MIN_SHAPE);
          printf("[SIMT] %s\n", "trap check 3!");
          // Only demonstrates how to pass formatted arguments: input is non-null in normal allocation,
          // so this assert never triggers.
          ascendc_assert(input != nullptr, "input tensor of thread %u is nullptr\n", threadIdx.x);
          printf("[SIMT] %s\n", "trap check 4!");
      }
  }
  ```

## Build and Run

Run the following steps in the root directory of this example to build and execute the operator.

- Configure Environment Variables  
  Configure environment variables based on the [installation method](../../../../docs/en/quick_start.md#prepare&install) of the CANN development kit in the current environment.

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **Note:** `${install_path}` is the CANN package installation directory. When no installation directory is specified, the default installation path is `/usr/local/Ascend`.

- Run the Example

  Run the following commands in this example directory.

  ```bash
  mkdir -p build && cd build;   # Create and enter the build directory
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;   # Build the project
  ./demo                        # Run the example
  ```

  The example controls `in_shape` via a command-line argument to demonstrate different assert paths:

  - Without arguments (default `in_shape=128`): the `assert()` condition fails and triggers (message-less form, prints the assertion text only); the `ascendc_assert()` calls are never reached.
  - `./demo 32` (`in_shape=32 < MIN_SHAPE`): the `assert()` condition holds and does not trigger; the `ascendc_assert()` condition fails and triggers the message-form assert, which prints the assert header and the user-defined message, then traps.
  - `./demo 64` to `./demo 96` (`MIN_SHAPE <= in_shape <= MAX_SHAPE`): both assert conditions hold, no assert is printed, and the kernel completes normally.

  When using NPU simulation mode, add the `-DCMAKE_ASC_RUN_MODE=sim` parameter.

  Example:

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..; make -j;   # NPU simulation mode
  ```

  > **Note:** Clear the cmake cache before switching build modes. Execute `rm CMakeCache.txt` in the build directory, then run cmake again.

  Build Options Description

  | Option | Values | Description |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Run mode: NPU execution, NPU simulation |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` | NPU architecture: this example only supports dav-3510 (Ascend 950PR&950DT products) |

  The default run produces the following output, indicating that the function works correctly (each of the 2 blocks has 1 thread executing, producing assert print; after `assert()` traps, the kernel is terminated, so the following `trap check 1!` etc. are not printed):

  ```text
  [SIMT] trap check start!
  [SIMT] trap check start!
  [ASSERT] xxx/assert.asc:39: void simt_assert(float *, uint32_t): Assertion `in_shape <= MAX_SHAPE' failed.
  [ASSERT] xxx/assert.asc:39: void simt_assert(float *, uint32_t): Assertion `in_shape <= MAX_SHAPE' failed.
  ```

  Passing an argument smaller than 64 (e.g. `./demo 32`) triggers the message-form assert, which prints the assert header followed by the user-defined message (the trailing `in_shape 32 must be >= 64`):

  ```text
  [SIMT] trap check start!
  [SIMT] trap check start!
  [SIMT] trap check 1!
  [SIMT] trap check 1!
  [SIMT] trap check 2!
  [SIMT] trap check 2!
  [ASSERT] xxx/assert.asc:44: void simt_assert(float *, uint32_t): Assertion `in_shape >= MIN_SHAPE' failed. in_shape 32 must be >= 64
  [ASSERT] xxx/assert.asc:44: void simt_assert(float *, uint32_t): Assertion `in_shape >= MIN_SHAPE' failed. in_shape 32 must be >= 64
  ```

  Passing an argument between 64 and 96 (e.g. `./demo 80`): both assert conditions hold, no assert is printed, and the kernel completes normally:

  ```text
  [SIMT] trap check start!
  [SIMT] trap check start!
  [SIMT] trap check 1!
  [SIMT] trap check 1!
  [SIMT] trap check 2!
  [SIMT] trap check 2!
  [SIMT] trap check 3!
  [SIMT] trap check 3!
  [SIMT] trap check 4!
  [SIMT] trap check 4!
  ```
