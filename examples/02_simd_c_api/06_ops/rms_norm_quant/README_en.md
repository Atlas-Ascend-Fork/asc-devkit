# RmsNormQuant Scalar Quantization Example

## Overview

This example implements fused RMSNorm and scalar INT8 quantization using the Ascend C C API. Input, gamma and scale use FP16. Normalization is performed over the trailing dimensions matching gamma, followed by multiplication by scalar scale and addition of scalar INT8 zeroPoint, producing one INT8 output.

The example normalizes trailing dimensions and produces a single INT8 output using globally shared scalar quantization parameters, with parameter reuse, multicore partitioning and Ping/Pong double buffering.

## Supported Products and CANN Versions

| Product | CANN Version |
|---------|-------------|
| Ascend 950PR&950DT products | >= CANN 9.3.0 |

This sample uses the `dav-3510` architecture and supports only NPU and NPU simulation modes.

## Directory Structure

```text
rms_norm_quant
├── scripts
│   ├── gen_data.py                  # Generate inputs and reference outputs
│   └── verify_result.py             # Verify outputs
├── CMakeLists.txt                   # Build configuration
├── rms_norm_quant.asc               # Constants, VF computation, kernel and host
├── tiling.h                         # Shape checks, partitioning and UB layout
├── data_utils.h                     # Binary file utilities
├── README.md
└── README_en.md
```

## Example Description

This example independently normalizes rows of FP16 data and quantizes them to INT8. For each row, it computes the mean square, adds epsilon and computes the reciprocal square root. It then multiplies each input element by this value, the corresponding gamma element and scalar scale, adds scalar zeroPoint, and converts the result to INT8. Gamma is shared across rows; one scale and one zeroPoint apply to the entire input. Only the quantized output is returned, not rstd.

Normalization can cover the last dimension or multiple consecutive trailing dimensions. Gamma must match these dimensions exactly. For an input shaped `[batch, sequence, hidden]`, gamma shaped `[hidden]` gives one independent row per `[batch, sequence]` position; gamma shaped `[sequence, hidden]` gives one row per batch. Flatten the normalized dimensions into row length R and the remaining prefix dimensions into row count A to obtain `[A,R]`. If gamma matches the entire input shape, the entire input is processed as one row.

Row lengths from 1 to 16384 are supported, provided a complete row, parameters and workspace fit in UB. Row counts and lengths need not be multiples of the core count, batch size or vector width: the final core, batch and vector use their actual valid ranges. Each batch loads complete rows; a row is never split across cores or loaded in multiple segments. Beta addition, a second output, per-channel scale or zeroPoint, and division by scale are not supported. The computation is:

$$
v_i=\frac{1}{R}\sum_{j=0}^{R-1}x_{i,j}^{2}+\varepsilon,\qquad rstd_i=1/\sqrt{v_i}
$$

$$
q_{i,j}=((x_{i,j}\cdot rstd_i)\cdot\gamma_j)\cdot scale+zeroPoint
$$

$$
y_{i,j}=\operatorname{asc\_half2int8\_rn}
\left(\operatorname{asc\_float2half\_ro}(q_{i,j})\right)
$$

Intermediate arithmetic uses FP32. The rstd correction follows the Div/Sqrt/Newton iteration sequence, with rstd=0 for positive-infinite variance and rstd=positive infinity for zero variance. No additional `max(v,0)` is applied. Quantization operations are not fused into FMA. The casts use `asc_float2half_ro` followed by `asc_half2int8_rn`, without explicit clamp or truncation rounding.

This sample uses the default global saturation configuration (`USE_GLOBAL` with CAST saturation enabled; see [saturation strategy](../../../../docs/zh/api/SIMD-API/c_api/spr/asc_set_saturation_strategy.md) and [saturation flags](../../../../docs/zh/api/SIMD-API/c_api/spr/asc_set_saturation_flag.md)), so the `NO_SAT` instruction option of `asc_half2int8_rn` does not imply wrapping integer conversion. On `dav-3510`, device checks show finite overflow limited to `[-128,127]`, with `+Inf/-Inf/NaN` producing `127/-128/0`. The generator's `np.clip` models this conversion result; the kernel performs no extra clamp.

**Table 1** Input and output specifications

| Tensor | Direction | File | Type | Default shape | Description |
| --- | --- | --- | --- | --- | --- |
| x | Input | `input/x.bin` | half | `[13,8192]` | Runtime multidimensional shape. |
| gamma | Input | `input/gamma.bin` | half | `[8192]` | Must match trailing x dimensions. |
| scale | Input | `input/scale.bin` | half | `[1]` | Scalar scale, default 2.25. |
| zeroPoint | Input | `input/zero_point.bin` | int8_t | `[1]` | Scalar offset, default -3. |
| y | Output | `output/y.bin` | int8_t | `[13,8192]` | Same shape as x, tightly packed. |
| golden | Reference | `output/golden.bin` | int8_t | `[13,8192]` | Independent NumPy reference. |

### Multicore Partitioning and UB Layout

The FP32 vector width is V=64 and the UB block size is 32 bytes. Supported R is `1..4*V*V=16384`, subject to full-row UB capacity checks. The dimension products forming A and R are separately checked for uint32 overflow. Epsilon defaults to `1e-6` and is used directly as FP32 without an additional positivity restriction.

**Partition rows across cores.** Only A is split; R stays intact, with no cross-core reduction. By default, `coreCount` is the available hardware Vector Core count; a positive count not exceeding this limit can also be specified. Host first computes `blockFactor=ceil(A/coreCount)`, then launches `usedCores=ceil(A/blockFactor)` cores, with no empty cores. The actual count may therefore be less than requested. Core k, indexed from zero, starts at row `k*blockFactor` and processes `min(blockFactor, A-k*blockFactor)` rows. Its GM element offset is `k*blockFactor*R`. The cores cover consecutive, non-overlapping row ranges.

**Table 2** Partitioning and batch parameters

| Parameter | Calculation | Description |
| --- | --- | --- |
| blockFactor | `ceil(A/coreCount)` | Rows assigned to each non-tail core. |
| usedCores | `ceil(A/blockFactor)` | Number of launched cores. |
| blockTail | `A-(usedCores-1)*blockFactor` | Rows on the last core. |
| rAlign | `ceil(R/V)*V` | UB row stride; GM has no padding. |
| fold | `2^floor(log2(ceil(R/16)*16-1))` | Binary folding point, derived using integer arithmetic. |
| B | Derived from UB capacity and capped by per-core rows | Batch rows; the final batch uses its actual row count. |

**Process batches within each core.** All cores use the same batch capacity B. Each core processes its assigned rows in `ceil(coreRows/B)` sequential batches. Batch t starts at local row `t*B` and contains `min(B, coreRows-t*B)` rows, without adding logical rows to the final batch. Even-indexed batches use Ping and odd-indexed batches use Pong, with up to B complete rows per slot. Gamma, scale and zeroPoint are loaded once per core and reused across its batches.

**UB layout.** GM rows contain R tightly packed elements; UB rows use the aligned stride `rAlign=ceil(R/V)*V`. UB regions are consecutive in the order gamma, scale, zeroPoint, x Ping/Pong, y Ping/Pong, partial sums and rstd, with 32-byte-aligned starts. Gamma occupies `2*rAlign` bytes; scale and zeroPoint each reserve 32 bytes. The two FP16 input slots occupy `4*B*rAlign` bytes in total, and the two INT8 output slots occupy `2*B*rAlign` bytes. Partial sums and rstd are FP32 workspaces shared by successive batches, without separate Ping/Pong copies. Let `P=ceil((fold/V)/V)*V`, or zero when `R≤128`, which requires no partial sums. Partial sums occupy `4*B*P` bytes and rstd occupies `4*ceil(B/V)*V` bytes. Total usage is:

```text
usedBytes = 2*rAlign + 64 + 6*B*rAlign + 4*B*P + 4*ceil(B/V)*V
```

**Choose B from capacity.** Available capacity C is `min(248 KiB, hardwareUB-8 KiB)`. Host estimates fixed overhead `F=2*rAlign+64+4*V` and per-row overhead `D=6*rAlign+4*P+4`. The initial B is the minimum of `floor((C-F)/D)`, `blockFactor` and 65535. Host checks the exact layout above and decreases B one row at a time if necessary. If fixed overhead exceeds the limit or even one row cannot fit, processing is rejected before kernel launch. Two-dimensional DMA transfers valid data between packed GM rows and aligned UB rows. Masks handle tail columns, and UB padding is not written to GM.

For example, input `[97,8192]`, gamma `[8192]`, three requested cores and 256 KiB hardware UB give `A=97`, `R=8192` and `blockFactor=33`, launching three cores. They process rows 0–32, 33–65 and 66–96, respectively: 33, 33 and 31 rows. Here `rAlign=8192`, `fold=4096`, `P=64` and `B=4`, using 214336 bytes of UB. Each of the first two cores executes nine batches: eight batches of four rows and a final batch of one row. The last core executes eight batches: seven batches of four rows and a final batch of three rows. For the default `[13,8192]` input, if at least 13 cores are available, 13 cores each process one row in one batch.

### Reduction and Double Buffering

**Table 3** Reduction branches

| R | Path |
| --- | --- |
| 1–64 | One-vector square sum. |
| 65–128 | Square two vectors, zero tail lanes, add and reduce. |
| 129–8192 | Binary folding and partial sums, one-vector final reduction. |
| 8193–16384 | Binary folding and partial sums, two-vector final reduction. |

Template instances dispatch outside VF loops. VST/VLD barriers protect intermediate sums. Two slots per x/y buffer overlap MTE2 prefetch with computation/output. MTE3→MTE2 events protect slot reuse.

Shared constants, VF computation, the kernel and host entry point are defined in `rms_norm_quant.asc`. The self-contained `tiling.h` receives vector width and UB limits explicitly through `RmsNormQuantConfig`, without depending on main-file globals or include order.

## Build and Run

Load the CANN environment. Python 3 and NumPy are required:

```bash
source ${install_path}/cann/set_env.sh
```

`${install_path}` is the CANN installation directory: `/usr/local/Ascend` for root by default, or `${HOME}/Ascend` for non-root users.

From the example directory:

```bash
mkdir -p build && cd build
cmake ..
make -j
python3 ../scripts/gen_data.py
./demo
python3 ../scripts/verify_result.py
```

From the build directory, run the quantization-boundary regression covering all four reduction branches, unaligned tails, RINT rounding, finite overflow, Inf/NaN and zero variance. Directed cases require exact output matches:

```bash
python3 ../tests/quantization_test.py ./demo
```

Defaults are architecture `dav-3510`, NPU mode and Device 0. For simulation, use a separate build directory from the sample root:

```bash
cmake -S . -B build/sim -DCMAKE_ASC_RUN_MODE=sim
cmake --build build/sim --parallel
cd build/sim
python3 ../../scripts/gen_data.py
./demo
python3 ../../scripts/verify_result.py
```

Simulation timing is not a hardware performance measurement. Run the following dynamic-shape commands in the NPU build directory, `build`.

Runtime shape example, from the build directory:

```bash
python3 ../scripts/gen_data.py --x-shape 2,3,16,32 --gamma-shape 16,32
./demo 2,3,16,32 16,32 input output 1 1e-6
python3 ../scripts/verify_result.py
```

The interface is `demo [x_shape gamma_shape input_dir output_dir [cores [epsilon]]]`. Shapes use comma-separated dimensions. Hardware core count is queried when omitted. Input file lengths must match the shapes; the generator creates the output directory.

**Table 4** Build options

| Option | Values | Description |
| --- | --- | --- |
| `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default) | NPU architecture. |
| `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | NPU or simulation mode. |

Verification checks every INT8 output and file length. Random cases allow only quantization-boundary differences within ±`2e-6*max(1,abs(q))` of the pre-cast FP32 value, limited to `max(1,N/10000)` and reported separately. Directed cases require exact matches. Host also checks 256-byte guards on both sides of device output. Successful default verification prints:

```text
PASS: 106496 INT8 outputs; exact=106496, bounded reduction-boundary differences=0
```
