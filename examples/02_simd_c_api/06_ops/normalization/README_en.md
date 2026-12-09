# LayerNorm Example

## Overview

This example implements FP32 LayerNorm using the Ascend C C API. It normalizes consecutive trailing dimensions, applies elementwise gamma and beta, and returns the normalized output y, mean and reciprocal standard deviation rstd.

It computes the mean first and centered variance in a second pass, with runtime multidimensional shapes, resident parameters, row-based multicore partitioning, dynamic batches and Ping/Pong double buffering.

## Supported Products and CANN Versions

| Product | CANN Version |
|---------|-------------|
| Ascend 950PR&950DT products | >= CANN 9.3.0 |

This sample uses the `dav-3510` architecture and supports only NPU and NPU simulation modes.

## Directory Structure

```text
normalization
├── scripts
│   ├── gen_data.py                  # Generate inputs and reference outputs
│   └── verify_result.py             # Verify outputs
├── CMakeLists.txt                   # Build configuration
├── layer_norm.asc                  # Constants, VF computation, kernel and host
├── tiling.h                        # Shape checks, partitioning and UB sizing
├── README.md
└── README_en.md
```

## Example Description

This example independently normalizes rows of FP32 data. It first computes each row's mean, then averages the squared differences from that mean to obtain population variance without unbiased correction. It adds epsilon and computes the reciprocal square root. Each centered input element is multiplied by this value and the corresponding gamma, then beta is added. Gamma and beta are shared across rows and both are mandatory. In addition to y, each row produces one mean and one rstd; variance is not returned.

Normalization can cover the last dimension or multiple consecutive trailing dimensions. Gamma and beta must match these dimensions exactly. For input `[batch, sequence, hidden]`, parameters shaped `[hidden]` give one independent row per `[batch, sequence]` position; parameters shaped `[sequence, hidden]` give one row per batch. Flatten the normalized dimensions into row length R and the prefix dimensions into row count A to obtain `[A,R]`. If the parameter shapes match the entire input, the input is one row and each statistics output contains one element.

Rows can contain 1 to 9504 elements. Each batch loads complete rows; no row is split across cores or loaded in segments across batches. Row counts need not be multiples of the core count or batch size, and row lengths need not match vector alignment. The final core, batch and vector use their valid ranges. All inputs and outputs use FP32. Mixed precision, missing gamma/beta and rows exceeding full-row UB capacity are not supported. Epsilon defaults to `1e-5` and must be positive and finite in FP32.

The computation is:

$$
\mu_i=\frac{1}{R}\sum_{j=0}^{R-1}x_{i,j},\qquad
v_i=\frac{1}{R}\sum_{j=0}^{R-1}(x_{i,j}-\mu_i)^2
$$

$$
rstd_i=\frac{1}{\sqrt{v_i+\varepsilon}},\qquad
y_{i,j}=((x_{i,j}-\mu_i)\cdot rstd_i)\cdot\gamma_j+\beta_j
$$

Intermediate arithmetic uses FP32. Reductions use power-of-two scaling and directly sum centered squares rather than `E[x²]-E[x]²`. The rstd calculation uses division, square root, Newton iteration and residual corrections. The affine transform uses fused multiply-add. Independent references use Torch float64 arithmetic and are stored as float32; verification accounts for FP32 error and the effect of rounded means on normalization.

**Table 1** Input and output specifications

| Tensor | Direction | File | Type | Default shape | Description |
| --- | --- | --- | --- | --- | --- |
| x | Input | `data/input/x.bin` | float32 | `[13,1000]` | Runtime multidimensional shape. |
| gamma | Input | `data/input/gamma.bin` | float32 | `[1000]` | Matches normalized trailing dimensions. |
| beta | Input | `data/input/beta.bin` | float32 | `[1000]` | Same shape as gamma. |
| y | Output | `data/output/y.bin` | float32 | `[13,1000]` | Same shape as x, tightly packed. |
| mean | Output | `data/output/mean.bin` | float32 | `[13]` | Prefix dimensions of x; A contiguous elements. |
| rstd | Output | `data/output/rstd.bin` | float32 | `[13]` | Same shape as mean. |
| golden | Reference | `data/output/golden_{y,mean,rstd}.bin` | float32 | Matches each output | Independent Torch reference. |

### Multicore Partitioning and UB Layout

**Partition rows across cores.** Only A is split; R stays intact, with no cross-core reduction. By default, `coreCount` is the available hardware Vector Core count; a positive count not exceeding this limit can also be specified. Host computes `blockFactor=ceil(A/coreCount)` and launches `usedCores=ceil(A/blockFactor)` cores. Empty cores are not launched, so the actual count can be less than requested. Core k starts at row `k*blockFactor`, processes `min(blockFactor,A-k*blockFactor)` rows, and starts at GM element offset `k*blockFactor*R`, with zero-based indexing. Row ranges are consecutive and non-overlapping.

**Process batches within each core.** All cores share batch capacity B, named `a_factor`. A core processes `ceil(coreRows/B)` sequential batches. Batch t starts at local row `t*B` and contains `min(B,coreRows-t*B)` rows. Even batches use Ping and odd batches use Pong. Gamma and beta are loaded once per core and reused across rows and batches. x/y and mean/rstd each have two slots; variance has one current-batch workspace.

**Alignment and workspace.** The FP32 vector length is `V=64`. A 32-byte UB block holds eight floats. GM rows contain R packed elements; UB row stride is `S=ceil(R/8)*8`. Statistics capacity is `T=ceil(B/8)*8`. Regions are ordered as gamma, beta, x Ping/Pong, y Ping/Pong, mean Ping/Pong, rstd Ping/Pong and variance. Gamma, beta, the x double-buffer region and the y double-buffer region are each followed by V floats of vector-access guard space.

Gamma and beta occupy `2*S` floats, the four x/y slots occupy `4*B*S`, the four mean/rstd slots plus variance occupy `5*T`, and guards occupy `4*V`. Exact usage is:

```text
usedBytes = 4 * (2*S + 4*B*S + 5*T + 4*V)
```

**Choose batch capacity.** The static UB pool is 224 KiB with another 8 KiB reserved; hardware UB must be at least 232 KiB. Host binary-searches `1..min(blockFactor,65535)` for the largest B satisfying the exact capacity check. If even B=1 does not fit, processing is rejected rather than switching to segmented reduction. Dimension products forming A and R are separately checked for uint32 overflow, and GM allocation checks total byte size. Two-dimensional DMA transfers only valid columns, masks handle vector tails, and UB padding/guards are not written to GM. Each GM output has a 64-float trailing guard checked before saving; guards are not included in output files.

For input `[97,1000]`, gamma/beta `[1000]` and three requested cores, `blockFactor=33` and `usedCores=3`. Cores process rows 0–32, 33–65 and 66–96: 33, 33 and 31 rows. Here `S=1000`, binary search gives `B=13`, `T=16` and 217344 bytes of UB usage. B=14 would require 233344 bytes, exceeding 224 KiB. Every core executes three batches: 13/13/7 rows on each of the first two cores and 13/13/5 on the last. For the default `[13,1000]` input, at least 13 available cores result in 13 launched cores, each processing one row in one batch.

### Reduction and Double Buffering

**Table 2** Reduction branches

| R | Path |
| --- | --- |
| 1–64 | One-vector mean and centered-square reduction. |
| 65–128 | Two-vector reduction with tail masks. |
| 129–9504 | Fold the tail into the largest power-of-two main segment not exceeding R, generate partial sums per 128 elements, then reduce them. |

Paths dispatch outside VF loops. Long rows use separate paired-tail, single-tail and main-only loops, producing at most 64 partial sums without a mode branch inside the loops. Partial sums temporarily reuse the current y UB region for the mean and variance in sequence. VST/VLD barriers ensure visibility before normalization replaces them with final y values. Normalization pairs rows from the first and second halves of a batch to share gamma/beta register loads; an odd final row is handled separately.

MTE2 prefetch overlaps current computation. MTE2→V ensures input readiness, V→MTE2 protects input-slot reuse, V→MTE3 ensures output readiness, and MTE3→V protects y/mean/rstd-slot reuse. Full-pipeline synchronization occurs at each core's end. Constants, VF computation, kernel and host entry point are in `layer_norm.asc`; the self-contained `tiling.h` receives explicit `LayerNormConfig` configuration.

## Build and Run

Configure CANN. Python requires NumPy and CPU-capable Torch, not torch_npu:

```bash
source ${install_path}/cann/set_env.sh
```

> **Note:** `${install_path}` is the CANN installation directory, typically `/usr/local/Ascend` for root or `${HOME}/Ascend` otherwise. The data script disables Torch device-backend autoloading by default.

From the example directory:

```bash
mkdir -p build && cd build
cmake ..
make -j
python3 ../scripts/gen_data.py
./demo
python3 ../scripts/verify_result.py
```

The default input is `[13,1000]`; all three outputs are verified. Runtime shapes require no rebuild. For the three-core batching example:

```bash
python3 ../scripts/gen_data.py --shape 97,1000 --normalized-shape 1000
./demo 97,1000 1000 1e-5 data/input/x.bin data/input/gamma.bin data/input/beta.bin data/output/y.bin data/output/mean.bin data/output/rstd.bin 3
python3 ../scripts/verify_result.py
```

Argument order is `shape normalized_shape epsilon x.bin gamma.bin beta.bin y.bin mean.bin rstd.bin [cores]`; omitting cores uses the hardware count. Shape, epsilon and paths must match generated data. The generator also accepts `--pattern`, `--seed` and `--data-dir`; the verifier accepts the corresponding data directory.

### Build Options and Simulation

| Option | Values | Description |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default) | Supported NPU architecture. |
| `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | NPU execution or simulation; CPU debugging is not supported. |

For simulation, configure a separate build directory from the sample root:

```bash
cmake -S . -B build/sim -DCMAKE_ASC_RUN_MODE=sim
cmake --build build/sim --parallel
```

Generate data, run `./demo` and verify results from `build/sim`, using `../../scripts/gen_data.py` and `../../scripts/verify_result.py`. Device 0 is used in both modes. Simulation timing is not a hardware performance measurement.

### Verification

The host checks trailing guards for y, mean and rstd. Run the verification script to check numerical accuracy; `guards=PASS` alone does not certify accuracy. All outputs must be finite. Mean uses `atol=rtol=2e-5`; rstd uses `atol=rtol=1e-4`. For y, the base `atol=rtol=1e-4` tolerance also includes a conditioning term for mean rounding, defined in `scripts/verify_result.py`. The script returns nonzero on failure.
