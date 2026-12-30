# MoE Gating Example

## Overview

This sample uses the Ascend C C API to route tokens in a mixture-of-experts (MoE) model. For each row of FP32 inputs, it selects six of 384 routed experts and returns their IDs in rank order with the corresponding weights.

The sample starts with the logits after the routing projection. The caller handles projection, temperature scaling, shared experts and mapping logical IDs to physical experts.

## Supported Products and CANN Versions

| Product | Target architecture | CANN version |
| --- | --- | --- |
| Ascend 950PR and 950DT series | `dav-3510` | >= CANN 9.3.0 |
| Ascend 960DT_968B7 | `dav-9201` | CANN 9.3.0 |

## Directory Structure

```text
moe_gating
├── scripts
│   ├── gen_data.py             # Generate inputs and CPU references
│   └── verify_result.py        # Compare device outputs with the references
├── tests
│   └── routing_test.py         # Run routing cases sequentially
├── CMakeLists.txt              # Build configuration
├── moe_gating.asc              # Vector functions, kernel and host code
├── tiling.h                    # Core partitioning, tile size and UB layout
├── README.md
└── README_en.md
```

## Example Description

### Routing Scores and Weights

Let T be the number of input rows, i the row index and j the expert ID. Compute the raw score p, then add the correction bias shared across rows to obtain the ranking score r.

$$
p_{i,j}=\sqrt{\ln(1+\exp(x_{i,j}))},\qquad r_{i,j}=p_{i,j}+b_j
$$

Select six distinct experts in descending order of r. Smaller IDs take precedence for equal FP32 ranking scores. Let J denote the ordered expert IDs. The weight of the expert at position k is

$$
w_{i,k}=1.5\frac{p_{i,J_{i,k}}}{\sum_{\ell=0}^{5} p_{i,J_{i,\ell}}+10^{-20}},\qquad 0\le k<6
$$

The bias affects ranking only. In the `bias` test, all logits are zero and the last six experts have biases from 1 through 6. The output IDs are `[383,382,381,380,379,378]`. All six raw scores are equal, so each weight is 0.25.

**Table 1** Input and output specifications

Paths are relative to the case directory. T is a positive integer. Tensors are contiguous in row-major order. Inputs and ranking scores must be finite.

| Tensor | Role | File | Data type | Shape | Description |
| --- | --- | --- | --- | --- | --- |
| logits | Input | `input/logits.bin` | float32 | `[T,384]` | Projected logits per token |
| bias | Input | `input/bias.bin` | float32 | `[384]` | Correction bias per expert |
| weights | Output | `output/weights.bin` | float32 | `[T,6]` | Normalized and scaled weights |
| indices | Output | `output/indices.bin` | int32 | `[T,6]` | Logical IDs from 0 to 383 |
| golden_weights | Reference | `output/golden_weights.bin` | float32 | `[T,6]` | CPU reference weights |
| golden_indices | Reference | `output/golden_indices.bin` | int32 | `[T,6]` | IDs from a stable CPU sort |

### Multicore Partitioning and UB Layout

The host groups rows in fours and launches `min(ceil(T/4), cores)` vector cores. Each core receives consecutive groups. Lower-numbered cores take one extra group when the groups do not divide evenly. The last core processes only valid rows. For example, three cores processing 13 rows receive 8, 4 and 1 rows respectively.

Each core processes up to eight rows per tile. Both outputs have a row stride of 32 bytes in the unified buffer (UB). Only six elements (24 bytes) per row per output are written to global memory (GM). The kernel reserves a static UB array of 31,104 bytes.

## Performance Optimizations

- **Stable scoring.** `log_score` computes Softplus as `max(x,0) + log(1 + exp(-abs(x)))` and compensates for rounding when adding 1. For `x <= -10`, it approximates the raw score with `exp(x/2) × (1 - exp(x)/4)` to preserve small values.
- **Register-based tree reduction.** `register_route` holds 384 ranking scores in six vectors of 64 FP32 elements. Each round merges corresponding lanes in pairs, finds the maximum score and selects the smallest matching ID. It masks out the winner before the next round. After six rounds, it gathers the original scores from UB by ID and normalizes them.
- **Bias reuse and double buffering.** Each core loads the bias once. Ping and Pong slots alternate so the next tile can be prefetched while the current tile is processed. The kernel uses `asc_sync_notify` and `asc_sync_wait` to coordinate transfers and computation, reusing a slot only after writeback completes.

## Build and Run

Load the CANN environment for the target device. Use CMake 3.16 or later and Python 3. Start in the sample directory, choose one build below and continue in the same shell. The build and manual test data are stored under `$work`.

| Option | Values | Description |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default), `dav-9201` | Target architecture |
| `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Hardware or standalone simulation, both using device 0 |

### Build Options and Simulation

**3510 standalone simulation**

```bash
work=$(mktemp -d /tmp/moe_gating.XXXXXXXX)
cmake -S . -B "$work/build" -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510
cmake --build "$work/build" -j2
demo="$work/build/demo"
```

**9201 hardware**

```bash
work=$(mktemp -d /tmp/moe_gating.XXXXXXXX)
cmake -S . -B "$work/build" -DCMAKE_ASC_RUN_MODE=npu -DCMAKE_ASC_ARCHITECTURES=dav-9201
cmake --build "$work/build" -j2
demo="$work/build/demo"
```

### Execution Result

Run `demo [tokens [cores]]` to generate inputs and verify device outputs on the host. The default is 33 rows. If the core count is omitted, partitioning uses the available vector cores. This example assigns 17 rows to one core to exercise two full tiles and a one-row tail.

```bash
(cd "$work" && "$demo" 17 1)
```

Expect `ACCURACY PASS tokens=17 blocks=1`.

### File Inputs and Verification

To retain the inputs and device results, run the following commands in order. Use a fresh case directory for each run to avoid stale outputs.

```bash
data=$(mktemp -d "$work/case.XXXXXXXX")
python3 scripts/gen_data.py --directory "$data" --tokens 17 --pattern random
(cd "$data" && "$demo" --files 17 "$data" 1)
python3 scripts/verify_result.py "$data" --tokens 17
```

- `gen_data.py` supports `random`, `ties` and `bias`. The default seed is 9201. The CPU computes raw scores in double precision, rounds them to FP32, adds the bias in FP32 and applies a stable sort to each row.
- `demo --files tokens directory [cores]` loads inputs, runs the kernel and writes both outputs. `guards=PASS` only confirms that the 32-byte guard after each output is intact.
- `verify_result.py` checks file lengths, ID range and uniqueness within each row. IDs must match the reference in order. Weights must be finite with absolute error at most `1e-6 + 1e-5 × abs(reference)`. Verification failures return a nonzero exit code.

This case prints `PASS: 17 rows, 102 device IDs and weights` on success.

### Regression Tests

For simulation, use the quick suite. It covers single-row ties, single-row bias, double-buffer reuse with 17 rows on one core and uneven partitioning of 13 rows across three cores.

```bash
python3 tests/routing_test.py "$demo" --quick
```

Expect `PASS: 4 MoE routing cases`. The full hardware suite also covers 2048, 4096 and 8192 rows.

```bash
python3 tests/routing_test.py "$demo"
```

Expect `PASS: 7 MoE routing cases`. Each case generates inputs, runs the demo and verifies the outputs in its own temporary directory under `/tmp`. The script removes the data and simulator logs after each case.
