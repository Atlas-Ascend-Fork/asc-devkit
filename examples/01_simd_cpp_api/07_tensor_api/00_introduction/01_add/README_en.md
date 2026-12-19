# Add Sample

## Overview

This sample implements vector addition with the Tensor API using GM-to-UB-to-GM data movement and register vector computation.

## Supported Products and CANN Software Versions

| Product | CANN Software Version |
|------|-------------|
| Ascend 950PR&950DT products | >= CANN 9.3.0 |

## Directory Structure

```text
├── add
│   ├── CMakeLists.txt      // Compilation project file
│   ├── add.asc             // Tensor API sample implementation & invocation sample
│   └── README.md           // Sample documentation
```

## Operator Overview

The Add operator implements element-wise addition of two vectors, with the computation formula:

$$
z_i = x_i + y_i
$$

- x: input, shape [8, 2048], data type float, data layout ND;
- y: input, shape [8, 2048], data type float, data layout ND;
- z: output, shape [8, 2048], data type float, data layout ND;

Sample running parameters: This sample uses 8 cores to complete the computation, each core processes 2048 elements (`blockLength = 2048`), with a total of 8×2048=16384 float elements.

## Operator Implementation

The Add operator's computation logic follows the three-stage pipeline structure of "load-compute-store":

1. Use `make_tensor` and `make_frame_layout` to describe the input/output Tensors on GM and UB, and `make_layout` to describe the vector layout used for register access;
2. Copy x and y from GM to UB with `make_copy(copy_gm_to_ub{})`;
3. In the `__simd_vf__` function, loop by register width (64 float elements) to execute `experimental::load`, `src0 + src1`, and `experimental::store` for element-wise addition;
4. Copy the result from UB back to GM with `make_copy(copy_ub_to_gm{})`.

**Prerequisites**:

- `make_frame_layout<nd_ext_layout_ptn>(1, blockLength)`: describes the contiguous layout used by GM/UB copies;
- `make_layout(make_shape(blockLength))`: describes the vector layout used for register access from UB;
- `make_mem_ptr<location::ub, float>(offset)`: partitions three separate UB buffers for x, y, and z by byte offset;
- `mutex<PIPE_MTE2/PIPE_V/PIPE_MTE3>`: locks and unlocks the same buffer per pipeline stage, ensuring load, compute, and store complete in order;
- `experimental::update_mask<float>(remain)`: generates the mask for valid elements based on the remaining element count and updates `remain`;
- `block_idx`: the current core index, used to calculate each core's data offset in multi-core execution.

The core code is as follows:

```cpp
template <typename Src0TensorType, typename Src1TensorType, typename DstTensorType>
__simd_vf__ inline void compute_add(
    Src0TensorType src0_tensor, Src1TensorType src1_tensor, DstTensorType dst_tensor, uint32_t length)
{
    using namespace asc::te;
    uint32_t remain = length;
    for (uint32_t offset = 0; offset < length; offset += register_lanes) {
        auto mask = experimental::update_mask<float>(remain);
        auto coord = make_coord(offset);
        auto src0 = experimental::load(src0_tensor, coord).with_mask(mask);
        auto src1 = experimental::load(src1_tensor, coord).with_mask(mask);
        auto dst = src0 + src1;
        experimental::store(dst_tensor, coord, dst);
    }
}

template <uint32_t blockLength>
__vector__ __global__ void add_custom(__gm__ float* x, __gm__ float* y, __gm__ float* z)
{
    using namespace asc::te;
    init_soc_state();

    constexpr uint32_t tensor_bytes = blockLength * sizeof(float);
    constexpr uint32_t x_offset = 0;
    constexpr uint32_t y_offset = x_offset + tensor_bytes;
    constexpr uint32_t z_offset = y_offset + tensor_bytes;

    auto copy_layout = make_frame_layout<nd_ext_layout_ptn>(1, blockLength);
    auto vector_layout = make_layout(make_shape(blockLength));

    auto x_gm = make_tensor(make_mem_ptr(x + block_idx * blockLength), copy_layout);
    auto y_gm = make_tensor(make_mem_ptr(y + block_idx * blockLength), copy_layout);
    auto z_gm = make_tensor(make_mem_ptr(z + block_idx * blockLength), copy_layout);

    auto x_mem = make_mem_ptr<location::ub, float>(x_offset);
    auto y_mem = make_mem_ptr<location::ub, float>(y_offset);
    auto z_mem = make_mem_ptr<location::ub, float>(z_offset);
    auto x_copy_ub = make_tensor(x_mem, copy_layout);
    auto y_copy_ub = make_tensor(y_mem, copy_layout);
    auto z_copy_ub = make_tensor(z_mem, copy_layout);
    auto x_ub = make_tensor(x_mem, vector_layout);
    auto y_ub = make_tensor(y_mem, vector_layout);
    auto z_ub = make_tensor(z_mem, vector_layout);

    mutex<pipe_t::PIPE_MTE2> copy_in_mutex(buffer_lock_id);
    copy_in_mutex.lock();
    auto copy_in = make_copy(copy_gm_to_ub{});
    copy(copy_in, x_copy_ub, x_gm);
    copy(copy_in, y_copy_ub, y_gm);
    copy_in_mutex.unlock();

    mutex<pipe_t::PIPE_V> compute_mutex(buffer_lock_id);
    compute_mutex.lock();
    compute_add(x_ub, y_ub, z_ub, blockLength);
    compute_mutex.unlock();

    mutex<pipe_t::PIPE_MTE3> copy_out_mutex(buffer_lock_id);
    copy_out_mutex.lock();
    auto copy_out = make_copy(copy_ub_to_gm{});
    copy(copy_out, z_gm, z_copy_ub);
    copy_out_mutex.unlock();
}
```

Invocation method: Use the kernel invocation operator `<<<numBlocks, 0, stream>>>` to call the kernel function, with `numBlocks=8` specifying 8 cores for parallel execution.

## Implementation Flow Analysis

| Stage | Data Flow/Behavior | Purpose/Reason |
|:---:|:---|:---|
| Initialization | `init_soc_state()` | Initialize AI Core hardware state, prepare for subsequent operations |
| Tensor Construction | `make_tensor`, `make_frame_layout`, `make_layout`, `make_mem_ptr` | Build layout and address descriptors for GM, UB, and register access; each core processes its own data segment by `block_idx` offset |
| UB Space Allocation | `make_mem_ptr<location::ub, float>(offset)` | Partition contiguous UB memory for x, y, and z by byte offset for transfers and vector computation |
| Load (Stage 1) | GM→UB: transfer x and y with `copy_gm_to_ub` | Transfer input data from GM to UB, since the vector computation unit can only access data on UB |
| Compute (Stage 2) | `__simd_vf__ compute_add`: `experimental::load`, `operator+`, `experimental::store` | Perform element-wise addition in registers in 64-float chunks, with the tail chunk length controlled by `update_mask` |
| Store (Stage 3) | UB→GM: transfer z with `copy_ub_to_gm` | Transfer computation results from UB to GM for subsequent use or output |
| Pipeline Sync | `mutex<PIPE_MTE2/PIPE_V/PIPE_MTE3>` | Ensure load, compute, and store complete in order to avoid read/write conflicts |

## Optimizable Directions Analysis

| No. | Optimizable Direction | Current Implementation Issue | Expected Optimization Benefit |
|------|-----------|--------------|------------|
| 1 | Multi-core dynamic allocation | Fixed use of 8 cores, not dynamically allocating based on actual available core count | Dynamically obtain available core count, fully utilize multi-core parallelism, reduce end-to-end latency |
| 2 | Increase transfer granularity | Each transfer of 2048 float elements (8KB), relatively small transfer granularity | Increase single transfer data volume, reduce transfer count, amortize startup overhead, improve bandwidth utilization |
| 3 | Dual-buffer pipeline parallelism | Load, compute, and store stages execute strictly sequentially, hardware units (MTE2/V/MTE3) cannot work simultaneously | Adopt Ping-Pong dual-buffer mechanism, enabling load, compute, and store to execute in parallel, hiding transfer latency |
| 4 | L2 Cache bypass | Add input data is read only once, but passes through L2 Cache by default, increasing Cache pollution | Set L2 Cache bypass for streaming access data, reduce unnecessary Cache overhead, improve transfer efficiency |

## Debugging Reference

For debugging interfaces in Tensor API samples, refer to the following samples in the same directory:

- [printf sample](../../01_utilities/00_printf/README_en.md): use the Tensor API `print` to print debugging information;
- [Dump sample](../../01_utilities/02_dump/README_en.md): use the Tensor API `print_tensor` to print Tensor data.

## Performance Debugging

### Introduction to the msOpProf Tool

msOpProf is a single-operator performance analysis tool with two usage modes: `msopprof` and `msopprof simulator`. It helps users identify anomalies in operator memory, code, and instructions for comprehensive operator tuning. It currently supports performance data collection and automatic parsing for different run modes (on-device or simulation) and file types (executables or operator binary `.o` files).

- On-device performance collection

    On-device performance collection directly measures the operator's execution time on the Ascend AI Processor. This method is suitable for quickly locating operator performance issues in an on-device environment.

    Run msopprof on the `demo` executable for operator tuning:

    ```text
    msopprof ./demo
    ```

    - Performance data description
      After the command completes, a folder named "OPPROF_{timestamp}_XXX" will be generated in the default directory. The performance data folder structure is as follows:

      ```bash
      ├──dump                       # Raw performance data; users do not need to inspect it
      ├──ArithmeticUtilization.csv  # Cube/Vector instruction cycle proportions
      ├──L2Cache.csv                # L2 Cache hit rate; affects MTE2. Plan data transfer logic properly to increase the hit rate
      ├──Memory.csv                 # Read/write bandwidth rates of UB, L1, and main memory
      ├──MemoryL0.csv               # Read/write bandwidth rates of L0A, L0B, and L0C
      ├──MemoryUB.csv               # Read/write bandwidth rates from Vector and Scalar to UB
      ├──OpBasicInfo.csv            # Basic operator information
      ├──PipeUtilization.csv        # Durations and proportions of computation and data transfer units
      ├──ResourceConflictRatio.csv  # Proportions of UB bank groups, bank conflicts, and resource conflicts among all instructions
      └──visualize_data.bin         # MindStudio Insight presentation file
      ```

View the detailed performance analysis results:

```bash
# View Task Duration and other metrics
cat ./OPPROF_*/PipeUtilization.csv
```

For details, refer to the operator tuning (msOpProf) content in the [msOpProf User Guide](https://gitcode.com/Ascend/msopprof/blob/master/docs/zh/user_guide/msopprof_user_guide.md).

## Compilation and Execution

Execute the following steps in the root directory of this sample to compile and execute the sample.

- Configure Environment Variables
  Configure environment variables according to the [installation method](../../../../../docs/en/quick_start.md#prepare&install) of the CANN development kit package on the current environment.

  ```bash
  source ${install_path}/cann/set_env.sh
  ```

  > **Note:** `${install_path}` is the CANN package installation directory. When the installation directory is not specified, it defaults to `/usr/local/Ascend`.

- Sample Execution

  Execute the following commands in this sample directory.

  ```bash
  mkdir -p build && cd build;      # Create and enter the build directory
  cmake -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..;make -j;    # Compile the project, default npu mode
  ./demo                           # Execute the sample
  ```

  Tensor API samples support only NPU board execution and NPU simulation; CPU debug mode is not supported.

  When using NPU simulation mode, add the `-DCMAKE_ASC_RUN_MODE=sim` parameter.

  Examples:

  ```bash
  cmake -DCMAKE_ASC_RUN_MODE=sim -DCMAKE_ASC_ARCHITECTURES=dav-3510 ..;make -j; # NPU Simulation mode
  ```

  > **Attention:** You need to clear the cmake cache before switching compilation modes. Execute `rm CMakeCache.txt` in the build directory and then run cmake again.

- Compilation Options Description

  | Option | Available Values | Description |
  |------|--------|------|
  | `CMAKE_ASC_RUN_MODE` | `npu` (default), `sim` | Run mode: NPU execution, NPU simulation |
  | `CMAKE_ASC_ARCHITECTURES` | `dav-3510` (default) | NPU architecture: dav-3510 corresponds to Ascend 950PR&950DT products |

- Execution Results
  The execution result is as follows, indicating that the accuracy comparison succeeds.

  ```bash
  test pass!
  ```
