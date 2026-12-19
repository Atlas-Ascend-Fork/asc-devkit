# GELU Based on Tensor API

## Overview

This sample implements an approximate GELU computation using the Tensor API register vector interfaces. The input shape is [256, 32] (8192 `float` elements). It uses 2 Vector cores, each processing 4096 elements.

The implementation uses the tanh approximation:

$$
\mathrm{GELU}(x) \approx \frac{x}{1 + e^{-1.595769x - 0.07135481x^3}}
$$

## Products and CANN Version

| Product | CANN Version |
|------|-------------|
| Ascend 950PR&950DT products | >= CANN 9.3.0 |

## Directory Structure

```text
├── gelu
│   ├── CMakeLists.txt      // Build project
│   ├── gelu.asc            // Tensor API implementation and invocation
│   ├── data_utils.h        // Data read/write helpers
│   ├── scripts             // Data generation and verification scripts
│   │   ├── gen_data.py
│   │   └── verify_result.py
│   └── README.md           // Sample documentation
```

## Implementation

1. Build input/output tensors on GM and UB with `make_tensor` and `make_frame_layout`.
2. Move the current core's input into UB with `copy_gm_to_ub`.
3. In a `__simd_vf__` function:
   - update the active-lane mask with `experimental::update_mask<float>`;
   - load from UB with `experimental::load`;
   - compute GELU with `operator*`, `operator+`, `operator/`, and `experimental::exp`;
   - store the result back to UB with `experimental::store`.
4. Write the result back to GM with `copy_ub_to_gm`.

## Build and Run

Run the following steps in the sample root directory.

- Configure environment variables

  Configure environment variables according to the CANN [installation method](../../../../../../docs/en/quick_start.md#prepare&install).

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

- Run the sample

  ```bash
  mkdir -p build && cd build;
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..;make -j;
  python3 ../scripts/gen_data.py
  ./demo
  python3 ../scripts/verify_result.py output/output.bin output/golden.bin
  ```

  For NPU simulation mode, add `-DCMAKE_ASC_RUN_MODE=sim`.

- Build options

  | Option | Values | Description |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Run mode: NPU or NPU simulation |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default) | NPU architecture: dav-3510 for Ascend 950PR&950DT products |

- Result

  On success, `output/output.bin` is produced.
