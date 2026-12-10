# Activation Example

## Overview

This example uses the Ascend C C API to implement bfloat16_t (BF16) SiLU, GELU, SwiGLU and GeGLU elementwise activations. Activation type and contiguous input shapes of rank 1–4 are configurable at runtime. Multiple Vector cores (AIVs) each process a separate interval, using double buffering to coordinate data transfers and vector computation.

GELU/GeGLU use the Erf formula, not the tanh approximation. SwiGLU/GeGLU accept two separate tensors of equal shape; the kernel does not split the last input dimension.

## Supported Products and CANN Versions

| Product | CANN Version |
|---------|-------------|
| Ascend 950PR&950DT products | >= CANN 9.3.0 |

This sample uses the `dav-3510` architecture and supports only NPU and NPU simulation modes.

## Directory Structure

```text
activation
├── scripts
│   ├── gen_data.py          # Optional BF16 inputs and PyTorch reference generation
│   └── verify_result.py     # Optional binary output verification
├── CMakeLists.txt           # Build configuration
├── activation.asc           # Register computation, kernel and host entry
├── tiling.h                 # Argument parsing, multicore partitioning and tiling
├── README.md
└── README_en.md
```

## Example Description

The input is flattened in contiguous storage order. Each element is processed independently, preserving output shape and order. Single-input modes name the input g. Gated modes accept gate (g) and up (u), compute the activation of g and multiply by u elementwise. Broadcasting up, noncontiguous inputs, matrix multiplication, bias and backward computation are not supported.

**Table 1** Input and output specifications

| Data | Direction | Type | Default shape | Description |
| --- | --- | --- | --- | --- |
| g / gate | Input | bfloat16_t | `[32,128]` | Used by all four activations. |
| up | Input | bfloat16_t | Same as gate | Used in computation only by SwiGLU/GeGLU. |
| output | Output | bfloat16_t | Same as gate | Elementwise result with unchanged layout. |
| Reference | Verification | double computation rounded to bfloat16_t | Same as output | Generated on host using actual BF16 inputs; not used by Device computation. |

Shapes have rank 1–4 with positive dimensions and total element count `1≤E≤INT32_MAX`. Each core requires at least 104 KiB UB: a 96 KiB static data buffer plus an 8 KiB reserve. By default, the example runs `silu`; host generates inputs, launches computation and verifies every output without input files.

### Formulas and BF16 Rounding

The mathematical formulas are:

$$
\operatorname{sigmoid}(g)=\frac{1}{1+\exp(-g)}
$$

$$
\begin{aligned}
\operatorname{SiLU}(g)&=g\cdot\operatorname{sigmoid}(g),\\
\operatorname{GELU}(g)&=\frac{g}{2}\left(1+\operatorname{erf}\left(\frac{g}{\sqrt{2}}\right)\right),\\
\operatorname{SwiGLU}(g,u)&=\operatorname{SiLU}(g)\cdot u,\\
\operatorname{GeGLU}(g,u)&=\operatorname{GELU}(g)\cdot u.
\end{aligned}
$$

BF16 inputs are converted to FP32 for computation, but rounding occurs before the final output as well. These intermediate rounding steps are part of the example's numerical behavior, so results need not be bitwise identical to all-FP32 computation with a single final conversion:

- SiLU/SwiGLU: compute sigmoid in FP32, round it to BF16 using round-to-nearest-even, expand to FP32 and multiply by g. SwiGLU then multiplies by u before final BF16 output conversion.
- GELU/GeGLU: compute `g*0.7071067811865476f`, round to BF16 and expand to FP32. Compute Erf and apply the same rounding again. Then compute `erf+1`, `g*0.5` and their product in order. GeGLU multiplies by u before final BF16 output conversion.
- Piecewise Erf: compare the input magnitude with `0x1.00c1fcp+0f` (FP32 bit pattern `0x3F8060FE`) to choose between two polynomial paths. Both are evaluated in registers; comparison masks and `asc_select` choose the result. Multiplication/addition order is preserved rather than rewritten as fused multiply-add or tanh.

Intermediate rounding uses [asc_float2bfloat16_rn](../../../../docs/en/api/SIMD-API/c_api/reg_compute/reg_convert/asc_float2bfloat16.md), followed by expansion:

```cpp
asc_float2bfloat16_rn(rounded, value, mask, ASC_POSITION_EVEN);
asc_bfloat162float(value, rounded, mask, ASC_POSITION_EVEN);
```

Built-in inputs and generation scripts cover g in `[-16,16]`, near-zero values and values around the Erf boundary, with u in `[-4,4]`. Accuracy outside these ranges and special-value semantics for NaN/Inf are not guaranteed. Verification requires finite outputs.

### Multicore Partitioning and the Last Core

**Each Vector core processes one contiguous interval.** Host queries the hardware Vector-core count. An optional positive requested count C must not exceed hardware. To avoid launching too many cores for small inputs, the example first budgets one core per 4096 elements, then rounds interval length up to a multiple of 64 elements:

```text
wanted = min(C, ceil(E / 4096))
vectors = ceil(E / 64)
block = ceil(vectors / wanted) * 64
used = ceil(E / block)
tile = min(block, 8192)
```

The kernel launches used cores. Zero-based core k handles `min(block,E-k*block)` elements starting at `k*block`. Only the last core can have fewer than block elements. Each core processes batches of tile elements, with a shorter last batch if needed. The last core's valid count is derived directly from E and its start offset, without passing a redundant last-core parameter.

For E=10001 and requested C=4, wanted=3, vectors=157, block=3392 and used=3. Cores process `[0,3392)`, `[3392,6784)` and `[6784,10001)`, containing 3392, 3392 and 3217 valid elements. All use tile=3392. The final 17 elements are controlled by a vector mask rather than scalar elementwise computation.

Each Vector Function (VF) iteration processes 64 FP32 elements. A separate remaining counter updates the valid-element mask; a partial vector writes only valid positions. Transfers between GM and UB also use valid byte counts, so host files and output shapes require no padding.

### UB Layout and Double Buffering

Data passes through Global Memory (GM), Unified Buffer (UB) and registers. The MTE2 transfer pipeline moves GM data to UB; the V vector-computation pipeline executes vector functions; MTE3 moves UB data to GM. See [Register Vector Programming (Chinese)](../../../../docs/en/guide/programming_guide/programming_model/ai_core_simd_programming/c_pointer_programming/reg_vector_computation.md) for these terms.

**gate, up and output each have two alternating buffers.** Let each buffer hold t BF16 elements, where `t=tile`; each occupies `2*t` bytes. Each core's UB layout is:

**Table 2** Per-core UB data layout

| Region | Byte offset | Combined size of two buffers | Purpose |
| --- | --- | --- | --- |
| gate | 0 | `4*t` bytes | Current and next input batches. |
| up | `4*t` | `4*t` bytes | Second input for gated modes; single-input modes reserve space without transferring up. |
| output | `8*t` | `4*t` bytes | Current and previous output batches. |

Within each region, buffer 0 starts at the region base and buffer 1 starts `2*t` bytes later. With maximum t=8192, six buffers occupy `12*8192=98304` bytes, or 96 KiB. The default shape has 4096 elements and t=4096, using the first 48 KiB of the layout; the static array still allocates 96 KiB. t depends on per-core workload and does not expand dynamically with UB capacity.

**Start the next input transfer before computing the current batch.** The first input batch is loaded into buffer 0. Batch j uses buffer `j%2` while prefetching batch j+1. With multiple batches, MTE2 can overlap the current vector computation and output transfer instead of serializing every transfer and computation.

Reuse relies on [intra-core synchronization](../../../../docs/en/api/SIMD-API/c_api/sync/intra_core_sync/asc_sync_notify.md), without synchronization between different Vector cores:

- MTE2 to V: input transfer completes before the vector function reads it.
- V to MTE3: output computation completes before transfer to GM.
- MTE3 to MTE2: before reusing a buffer index, wait for the earlier output transfer to complete so data still in use is not overwritten.

Each buffer index uses a separate event ID. `asc_sync` waits for outstanding work before kernel exit. For example, E=65537 with one core gives block=65600 and t=8192: nine batches repeatedly alternate buffers, with eight batches of 8192 elements and a final batch of one element. Single-batch inputs use the same code but have no following batch to overlap; equal performance benefits are not assumed.

## Performance Optimizations

- **Fuse the complete expression**: the exponential function, reciprocal, Erf and optional gating multiplication run in one Vector Function (VF). Intermediates remain in registers rather than repeatedly passing through GM or UB. Gated modes multiply by up immediately after activation, without a separate intermediate activation tensor.
- **Select paths at compile time**: template parameters combine GELU/SiLU and gated/non-gated behavior into four compiled paths. The VF vector loop has no runtime activation-type checks; single-input modes do not load up.
- **Partition contiguous intervals across cores**: total element count and available Vector cores determine continuous per-core intervals, budgeting approximately one core per 4096 elements. Small inputs avoid excessive core launches; large inputs use multiple cores. See “Multicore Partitioning and the Last Core” for formulas and a last-core example.
- **Prefetch with double buffering**: gate, up and output use separate pairs of alternating buffers. The next input transfer starts before current-batch computation, allowing transfers and computation to overlap for multiple batches. Compiler automatic synchronization is explicitly disabled; intra-core events control data readiness and buffer reuse. Single-batch inputs have no next batch to overlap. See “UB Layout and Double Buffering” for layout and synchronization details.
- **Adapt tile length and mask tails**: tile length depends on per-core workload, is aligned to 64 elements and is capped at 8192. Valid-element masks handle partial vectors without scalar elementwise fallback. Transfers and stores cover valid bytes only, requiring no host padding. Static UB allocation remains 96 KiB even for shorter tiles.
- **Facilitate hardware-loop generation**: VF uses a zero-based, unit-step `uint16_t` counter with at most 128 iterations (8192/64). Constants such as 1 and the ln(2) used by Erf are generated outside the loop. This organization facilitates hardware-loop generation, which must be confirmed from compiler output.

These mechanisms describe how the implementation reduces repeated computation, transfers and waiting, not measured speedup ratios.

## Build and Run

Configure CANN:

```bash
source ${install_path}/cann/set_env.sh
```

> **Note:** `${install_path}` is typically `/usr/local/Ascend` for root or `${HOME}/Ascend` otherwise.

From the example directory, without separate data generation:

```bash
mkdir -p build && cd build
cmake ..
make -j
./demo
```

The default is SiLU with shape `[32,128]` on Device 0. Arguments are `demo [activation shape [cores]]`, where activation is `silu`, `gelu`, `swiglu` or `geglu`, and shape is comma-separated. cores is optional; an explicit value must be positive and no greater than the hardware Vector-core count. Actual core usage still depends on input size.

```bash
./demo gelu 65
./demo swiglu 2,3,17,65
./demo geglu 65537 1
```

**Table 3** Build options

| Option | Values | Description |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default) | NPU architecture. |
| `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Hardware or simulation; configure simulation in a separate build directory. |

For simulation, configure a separate build directory from the sample root:

```bash
cmake -S . -B build/sim -DCMAKE_ASC_RUN_MODE=sim
cmake --build build/sim --parallel
./build/sim/demo
```

Builds use the default optimization settings and `--cce-auto-sync=off`, with synchronization explicitly arranged in code. Simulation timing is not a hardware performance measurement.

### Execution Result

Running `./demo` automatically generates inputs and reference results and verifies every output. The following execution result indicates that the precision comparison is successful. Verification failures print `test failed!` and return a nonzero exit code.

```text
test pass!
```

### Optional File Inputs

To use file inputs, run the following from the build directory in an environment with CPU PyTorch and NumPy:

```bash
python3 ../scripts/gen_data.py --activation geglu --shape 32,128 --data-dir data
./demo --files geglu 32,128 data/input/gate.bin data/input/up.bin data/output/output.bin
python3 ../scripts/verify_result.py data/output/output.bin data/output/golden.bin --shape 32,128
```

Input and output files contain contiguous BF16 data with lengths matching shape. Single-input modes also require an up file. The generator creates the required directories; `PASS` from the verification script indicates success.
