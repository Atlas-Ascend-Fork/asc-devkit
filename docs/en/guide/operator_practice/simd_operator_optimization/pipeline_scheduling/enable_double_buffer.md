# Enabling Double Buffer

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T04:25:08.432Z pushedAt=2026-12-28T11:32:46.839Z nl=2 -->

[Priority] Medium

## Optimization Principle

[Description] The instruction queues executed on the AI Core mainly include the following types: the [Vector](../../../technical_appendix/concepts_and_terms/glossary.md#p203923211517) instruction queue V, the [Cube](../../../technical_appendix/concepts_and_terms/glossary.md#p1038918214519) instruction queue M, the [Scalar](../../../technical_appendix/concepts_and_terms/glossary.md#p1739112219516) instruction queue S, and the data movement instruction queues [Memory Transfer Engine 1 (MTE1)](../../../technical_appendix/concepts_and_terms/glossary.md#p339019220518)/[Memory Transfer Engine 2 (MTE2)](../../../technical_appendix/concepts_and_terms/glossary.md#p53901325511)/[Memory Transfer Engine 3 (MTE3)](../../../technical_appendix/concepts_and_terms/glossary.md#p183901322511). The mutual independence and parallel execution capability of different instruction queues are the cornerstone of the Double Buffer optimization mechanism.

Taking vector-only computation as an example, the CopyIn and CopyOut processes before and after vector computation use the data movement instruction queues (MTE2/MTE3), and the Compute process uses the vector instruction queue (V). Different instruction queues can be executed in parallel, which means that the CopyIn and CopyOut processes can run in parallel with the Compute process. As shown in the following figure, consider a complete data movement and computation process. The CopyIn process moves data from [Global Memory (GM)](../../../technical_appendix/concepts_and_terms/glossary.md#p1439018225112) to [Local Memory (LM)](../../../technical_appendix/concepts_and_terms/glossary.md#p193901420518). After the Vector compute unit completes the compute operation, the computation results are moved back to GM through the CopyOut process.

**Figure 1** Data movement and vector computation process    
![](../../../figures/data_vec_54.png "Data movement and vector computation process")

**Figure 2** Pipeline chart without Double Buffer enabled    
![](../../../figures/no_doublebuf_pipe.png "Pipeline chart without Double Buffer enabled")

In this process, data movement and vector computation are executed serially, and the Vector compute unit inevitably suffers from resource idle problems. Assuming that the CopyIn, Compute, and CopyOut phases each take the same time $t$, the utilization of the vector is only one third. The waiting time is too long, and the vector utilization is severely insufficient.

To reduce the vector waiting time, Double Buffer prepares two groups of buffers, Ping and Pong, for the data to be processed. As shown in the following table, at t0, MTE2 moves the input of data block 0 into Ping. At t1, MTE2 moves the input of data block 1 into Pong, while the vector uses Ping to compute data block 0. At t2, MTE2 moves the input of data block 2 into Ping, the vector uses Pong to compute data block 1, and MTE3 simultaneously moves the result of data block 0 out of Ping. In this way, data moving in, vector computation, and data moving out can be executed in parallel across data blocks, alleviating the idle problem of the Vector compute unit.

**Table 1** Three time points of Ping/Pong Double Buffer

| Execution Phase | t0 | t1 | t2 |
| --- | --- | --- | --- |
| MTE2 copy-in | Input of data block 0 to the Ping input area | Input of data block 1 to the Pong input area | Input of data block 2 to the Ping input area |
| Vector computation | None | Compute data block 0 (Ping) | Compute data block 1 (Pong) |
| MTE3 copy-out | None | None | Result of data block 0 moved out of the Ping output area |

At t2, the input area and output area in Ping are independent of each other, so moving in data block 2 and moving out data block 0 can be executed simultaneously.

In general, Double Buffer is based on the independence and parallelism of the MTE instruction queue and the vector instruction queue. It hides most of the data movement time by executing data movement and vector computation in parallel, reduces the waiting time of vector instructions, and ultimately improves the utilization efficiency of the Vector unit. The overall pipeline after enabling Double Buffer is shown in the following figure.

**Figure 3** Pipeline chart with Double Buffer enabled    
![](../../../figures/dbuf_pipe.png "Pipeline chart with Double Buffer enabled")

### Usage

In most cases, Double Buffer can effectively improve the utilization of the vector and reduce the operator execution time. However, the fact that the Double Buffer mechanism alleviates the vector idle problem does not mean that it always brings significant overall performance improvement. For example:

- When the data movement time is short while the vector computation time is long, the performance gain brought by the Double Buffer mechanism is relatively small because data movement accounts for a low proportion of the entire computation process.
- When the original data is small and the vector can complete the computation of all data at one time, pipeline overlap across data blocks cannot be formed, and the additional buffers and synchronization processing may be counterproductive.

Using Double Buffer also requires the following conditions:

- The single-core data can be divided into at least two data blocks so that adjacent data blocks can alternately use two groups of buffers.
- The [Unified Buffer (UB)](../../../technical_appendix/concepts_and_terms/glossary.md#p17392122195118) can accommodate two groups of input and output buffers as well as other temporary data required by the operator.
- The write, read, and reuse order of the same buffer can be correctly managed through the synchronization mechanism of the corresponding programming method.
- The buffer addresses and data movement lengths meet the alignment requirements of the target product and the movement API, and the tail block is processed according to the actual data length.

Therefore, the use of Double Buffer requires comprehensive consideration of factors such as vector computing power, data volume, UB capacity, the number of data blocks, and the ratio of data movement time to computation time.

[Negative example]

When only one group of buffers is used, data move-in, computation, and move-out are completed serially in the same group space before the next data block is processed, and movement and computation cannot overlap across data blocks.

[Positive example]

Two groups of buffers, Ping and Pong, are used to process data blocks alternately. Synchronization ensures the read/write and reuse order of each buffer, so that the move-in, computation, and move-out of different data blocks can overlap.

## Implementation Under Different APIs

The following sections apply the buffer arrangement and read/write dependencies described above to different APIs. Each section describes the product scope and resource management mode respectively.

<!-- npu="950" id1 -->

> [!NOTE] Note
> The C API implementation applies only to the Ascend 950PR & 950DT products.

### C API: Pointer-Based Programming Mode

When the pointer-based C language programming method is used, Double Buffer is not a single switch. You need to manually allocate two groups of UB buffers, Ping and Pong, in the kernel, alternately select a buffer based on the data block sequence number, and use the [asc_lock](../../../../api/SIMD-API/c_api/sync/intra_core_sync/asc_lock.md) and [asc_unlock](../../../../api/SIMD-API/c_api/sync/intra_core_sync/asc_unlock.md) APIs to constrain the read, write, and reuse of the same buffer.

The following directly excerpts the `fused_compute_vf`, `add_baseline`, and `add_double_buffer` functions from the [fused vector computation double buffer sample source code](../../../../../../examples/02_simd_c_api/02_features/01_reg_vector_compute/00_add_double_buffer/add_double_buffer.asc). The function names, parameters, computation, and pipeline scheduling are all consistent with the example. This section applies to the Ascend 950PR&950DT products. For the header files, compile-time constants, and Host startup code, see the [example description](../../../../../../examples/02_simd_c_api/02_features/01_reg_vector_compute/00_add_double_buffer/README_en.md). The code here must be used together with the complete example.

The example first computes `t0 = x + y`, and then performs the fused recurrence `ti+1 = ti * x + y`. The single-buffer baseline and the double-buffer version use the same `fused_compute_vf`, and only the buffer arrangement and synchronization scheduling are changed. `MAX_DATA_COPY_LENGTH` determines the single buffer capacity, `DATA_COPY_LENGTH` determines the movement volume per round, and `current_length` processes the tail block. The constant definitions and computation specifications are subject to the sample source code.

```cpp
__simd_vf__ inline void fused_compute_vf(
    __ubuf__ half* z_local, __ubuf__ half* x_local, __ubuf__ half* y_local, uint32_t element_count)
{
    constexpr uint32_t elements_per_vf = VF_LENGTH / sizeof(half);
    const uint16_t repeat_times = static_cast<uint16_t>((element_count + elements_per_vf - 1) / elements_per_vf);
    vector_half x_reg;
    vector_half y_reg;
    vector_half z_reg;
    vector_half temp_reg;
    vector_bool mask;
    // Each iteration processes one vector width, and the last data block smaller than the vector width is processed through Mask.
    for (uint16_t i = 0; i < repeat_times; ++i) {
        mask = asc_update_mask_b16(element_count);
        asc_loadalign(x_reg, x_local + i * elements_per_vf);
        asc_loadalign(y_reg, y_local + i * elements_per_vf);
        // t0 = x + y.
        asc_add(z_reg, x_reg, y_reg, mask);
        // ti+1 = ti * x + y; intermediate results are kept in registers, without increasing GM and UB movement volume.
        for (uint32_t fused_idx = 0; fused_idx < FUSED_ITERATIONS; ++fused_idx) {
            asc_mul(temp_reg, z_reg, x_reg, mask);
            asc_add(z_reg, temp_reg, y_reg, mask);
        }
        asc_storealign(z_local + i * elements_per_vf, z_reg, mask);
    }
}

```

[Negative example]

Reuse a group of input and output space, and use the same Mutex to cascade input load-in, computation, and move-out.

```cpp
__vector__ __global__ void add_baseline(__gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z)
{
    asc_init();

    // Allocate consecutive cube rows to each core.
    int64_t core_idx = block_idx;
    constexpr int64_t base_core_m = TOTAL_M / SPLIT_M;
    constexpr int64_t remainder_m = TOTAL_M % SPLIT_M;
    int64_t single_core_m;
    int64_t start_m;
    if (core_idx < remainder_m) {
        single_core_m = base_core_m + 1;
        start_m = core_idx * single_core_m;
    } else {
        single_core_m = base_core_m;
        start_m = remainder_m * (base_core_m + 1) + (core_idx - remainder_m) * base_core_m;
    }
    int64_t total_elements_per_core = single_core_m * TOTAL_N;

    // Offset the GM pointer to the first row handled by the current core.
    __gm__ half* x_gm = reinterpret_cast<__gm__ half*>(x) + start_m * TOTAL_N;
    __gm__ half* y_gm = reinterpret_cast<__gm__ half*>(y) + start_m * TOTAL_N;
    __gm__ half* z_gm = reinterpret_cast<__gm__ half*>(z) + start_m * TOTAL_N;

    // In the baseline scenario, statically allocate in UB and reuse a group of consecutively arranged x/y/z Buffers.
    __ubuf__ half ub_buffer[MAX_DATA_COPY_LENGTH * BASELINE_BUFFER_NUM];
    __ubuf__ half* x_local = ub_buffer;
    __ubuf__ half* y_local = x_local + MAX_DATA_COPY_LENGTH;
    __ubuf__ half* z_local = y_local + MAX_DATA_COPY_LENGTH;

    // Round up to compute the number of data blocks, and the last iteration processes the tail block.
    uint32_t total_blocks = static_cast<uint32_t>((total_elements_per_core + DATA_COPY_LENGTH - 1) / DATA_COPY_LENGTH);
    // All data blocks reuse the same group of UB Buffers, therefore use one Mutex to cascade MTE2, Vector, and MTE3.
    constexpr uint8_t mutex_id = 0;

    for (uint32_t loop_idx = 0; loop_idx < total_blocks; ++loop_idx) {
        uint32_t start_element = loop_idx * DATA_COPY_LENGTH;
        int64_t remain_elements = total_elements_per_core - start_element;
        uint32_t current_length =
            remain_elements > DATA_COPY_LENGTH ? DATA_COPY_LENGTH : static_cast<uint32_t>(remain_elements);
        // Use one consecutive Burst movement, without setting Padding and inter-block Stride; unaligned tail blocks are automatically padded by hardware.
        uint32_t burst_length = current_length * sizeof(half);
        uint64_t gm_stride = 0;
        uint32_t ub_stride = 0;

        // Move the current x/y data block from GM into UB through the MTE2 pipeline.
        asc_lock(PIPE_MTE2, mutex_id);
        asc_copy_gm2ub_align(
            x_local, x_gm + start_element, BURST_NUM, burst_length, 0, 0, false, LOAD_L2_CACHE_MODE, gm_stride,
            ub_stride);
        asc_copy_gm2ub_align(
            y_local, y_gm + start_element, BURST_NUM, burst_length, 0, 0, false, LOAD_L2_CACHE_MODE, gm_stride,
            ub_stride);
        asc_unlock(PIPE_MTE2, mutex_id);

        // Wait for the input data to be ready, then execute the fusion computation through the Vector pipeline.
        asc_lock(PIPE_V, mutex_id);
        asc_vf_call<fused_compute_vf>(z_local, x_local, y_local, current_length);
        asc_unlock(PIPE_V, mutex_id);

        // Wait for the computation result to be ready, then move the z data block from UB back to GM through the MTE3 pipeline.
        asc_lock(PIPE_MTE3, mutex_id);
        asc_copy_ub2gm_align(
            z_gm + start_element, z_local, BURST_NUM, burst_length, STORE_L2_CACHE_MODE, gm_stride, ub_stride);
        asc_unlock(PIPE_MTE3, mutex_id);
    }
    // Wait for the last round of asynchronous move-in, computation, and move-out to all complete.
    asc_sync_pipe(PIPE_ALL);
}
```

[Positive example]

Allocate two groups of Ping and Pong space, and use the input and output Mutexes respectively to manage reuse.

```cpp
__vector__ __global__ void add_double_buffer(__gm__ uint8_t* x, __gm__ uint8_t* y, __gm__ uint8_t* z)
{
    asc_init();

    // Allocate consecutive cube rows to each core.
    int64_t core_idx = block_idx;
    constexpr int64_t base_core_m = TOTAL_M / SPLIT_M;
    constexpr int64_t remainder_m = TOTAL_M % SPLIT_M;
    int64_t single_core_m;
    int64_t start_m;
    if (core_idx < remainder_m) {
        single_core_m = base_core_m + 1;
        start_m = core_idx * single_core_m;
    } else {
        single_core_m = base_core_m;
        start_m = remainder_m * (base_core_m + 1) + (core_idx - remainder_m) * base_core_m;
    }
    int64_t total_elements_per_core = single_core_m * TOTAL_N;

    // Offset the GM pointer to the first row handled by the current core.
    __gm__ half* x_gm = reinterpret_cast<__gm__ half*>(x) + start_m * TOTAL_N;
    __gm__ half* y_gm = reinterpret_cast<__gm__ half*>(y) + start_m * TOTAL_N;
    __gm__ half* z_gm = reinterpret_cast<__gm__ half*>(z) + start_m * TOTAL_N;

    // Statically allocate two independent groups of x/y/z Buffers in UB for Ping/Pong alternate reuse.
    __ubuf__ half ub_buffer[MAX_DATA_COPY_LENGTH * DOUBLE_BUFFER_NUM];
    __ubuf__ half* x_ping = ub_buffer;
    __ubuf__ half* y_ping = x_ping + MAX_DATA_COPY_LENGTH;
    __ubuf__ half* z_ping = y_ping + MAX_DATA_COPY_LENGTH;
    __ubuf__ half* x_pong = z_ping + MAX_DATA_COPY_LENGTH;
    __ubuf__ half* y_pong = x_pong + MAX_DATA_COPY_LENGTH;
    __ubuf__ half* z_pong = y_pong + MAX_DATA_COPY_LENGTH;

    // Round up to compute the number of data blocks, and the last iteration processes the tail block.
    uint32_t total_blocks = static_cast<uint32_t>((total_elements_per_core + DATA_COPY_LENGTH - 1) / DATA_COPY_LENGTH);

    for (uint32_t loop_idx = 0; loop_idx < total_blocks; ++loop_idx) {
        uint32_t start_element = loop_idx * DATA_COPY_LENGTH;
        int64_t remain_elements = total_elements_per_core - start_element;
        uint32_t current_length =
            remain_elements > DATA_COPY_LENGTH ? DATA_COPY_LENGTH : static_cast<uint32_t>(remain_elements);

        // ID 0/1 respectively protect the x/y of Ping/Pong, and the output Mutex ID is located after the input Mutex ID.
        uint8_t input_mutex_id = static_cast<uint8_t>(loop_idx & 1);
        uint8_t output_mutex_id = static_cast<uint8_t>(input_mutex_id + DOUBLE_BUFFER_GROUP_NUM);
        // Even rounds use the Ping Buffer, and odd rounds use the Pong Buffer.
        __ubuf__ half* x_local = (loop_idx & 1) == 0 ? x_ping : x_pong;
        __ubuf__ half* y_local = (loop_idx & 1) == 0 ? y_ping : y_pong;
        __ubuf__ half* z_local = (loop_idx & 1) == 0 ? z_ping : z_pong;
        // Use one consecutive Burst movement, without setting Padding and inter-block Stride; unaligned tail blocks are automatically padded by hardware.
        uint32_t burst_length = current_length * sizeof(half);
        uint64_t gm_stride = 0;
        uint32_t ub_stride = 0;

        // Move in x/y, and the input Mutex ensures that the corresponding Buffer can be reused only after the previous round of Vector read completes.
        asc_lock(PIPE_MTE2, input_mutex_id);
        asc_copy_gm2ub_align(
            x_local, x_gm + start_element, BURST_NUM, burst_length, 0, 0, false, LOAD_L2_CACHE_MODE, gm_stride,
            ub_stride);
        asc_copy_gm2ub_align(
            y_local, y_gm + start_element, BURST_NUM, burst_length, 0, 0, false, LOAD_L2_CACHE_MODE, gm_stride,
            ub_stride);
        asc_unlock(PIPE_MTE2, input_mutex_id);

        // Wait for the x/y data to be ready and the z Buffer to be writable, then compute the current data block.
        asc_lock(PIPE_V, input_mutex_id);
        asc_lock(PIPE_V, output_mutex_id);
        asc_vf_call<fused_compute_vf>(z_local, x_local, y_local, current_length);
        asc_unlock(PIPE_V, input_mutex_id);
        asc_unlock(PIPE_V, output_mutex_id);

        // Move out z independently, while MTE2 can simultaneously move x/y back into the same group of Buffers.
        asc_lock(PIPE_MTE3, output_mutex_id);
        asc_copy_ub2gm_align(
            z_gm + start_element, z_local, BURST_NUM, burst_length, STORE_L2_CACHE_MODE, gm_stride, ub_stride);
        asc_unlock(PIPE_MTE3, output_mutex_id);
    }

    // Wait for all unfinished pipeline operations to end before the Kernel exits.
    asc_sync_pipe(PIPE_ALL);
}
```

When using this method, note the following:

- Input Mutex IDs 0/1 protect the `x/y` of Ping/Pong respectively, and output Mutex IDs 2/3 protect the `z` of Ping/Pong respectively.
- Before loading in the same-group input again, MTE2 waits for the previous Vector read to complete; before computing the same-group output again, Vector waits for the previous MTE3 move-out to complete.
- Input and output use independent sub-buffers, so same-group input load-in and output move-out can overlap; the buffer capacity, movement length, and tail block processing use the constants and configuration in the example.
- Before the Kernel exits, `asc_sync_pipe(PIPE_ALL)` is used to wait for all pipeline operations to complete.

<!-- end id1 -->

### Basic API: Programming Mode Based on TPipe/TQue

When `TPipe/TQue` is used to manage resources, call `InitBuffer` in the `Init` function of the operator class to initialize the queues and set the number of memory blocks to control whether Double Buffer is enabled. When the `num` parameter is set to **1**, each queue is allocated one memory block and Double Buffer is not enabled. When it is set to **2**, each queue is allocated two memory blocks and Double Buffer is enabled.

[Negative example]

When the `num` parameter of `InitBuffer` is set to **1**, both the input and output queues are allocated only one memory block, and data copy-in, computation, and data copy-out cannot overlap across data blocks.

```cpp
__aicore__ inline void Init(__gm__ uint8_t* src0Gm, __gm__ uint8_t* src1Gm, __gm__ uint8_t* dstGm)
{
    src0Global.SetGlobalBuffer((__gm__ half*)src0Gm);
    src1Global.SetGlobalBuffer((__gm__ half*)src1Gm);
    dstGlobal.SetGlobalBuffer((__gm__ half*)dstGm);
    // Double Buffer is not enabled. The occupied physical space is 1 * sizeSrc0 * sizeof(half).
    // After the three InitBuffer calls are executed, the total space is:
    // 1 * (sizeSrc0 * sizeof(half) + sizeSrc1 * sizeof(half) + sizeDst0 * sizeof(half)).
    pipe.InitBuffer(inQueueSrc0, 1, sizeSrc0 * sizeof(half));
    pipe.InitBuffer(inQueueSrc1, 1, sizeSrc1 * sizeof(half));
    pipe.InitBuffer(outQueueDst, 1, sizeDst0 * sizeof(half));
}

__aicore__ inline void Process()
{
    // round * 2 loops are required to process all the data.
    for (uint32_t index = 0; index < round * 2; ++index) {
        CopyIn(index);
        Compute();
        CopyOut(index);
    }
}
```

[Positive example]

When initializing the input and output queues in the `Init` function, set the `num` parameter of `InitBuffer` to **2**. The `Process` function calls `CopyIn`, `Compute`, and `CopyOut` in the order of the data blocks. The queues manage buffer reuse and pipeline synchronization based on the enqueue, dequeue, and release order of the memory blocks.

```cpp
__aicore__ inline void Init(__gm__ uint8_t* src0Gm, __gm__ uint8_t* src1Gm, __gm__ uint8_t* dstGm)
{
    src0Global.SetGlobalBuffer((__gm__ half*)src0Gm);
    src1Global.SetGlobalBuffer((__gm__ half*)src1Gm);
    dstGlobal.SetGlobalBuffer((__gm__ half*)dstGm);
    // The value 2 in InitBuffer indicates that Double Buffer is enabled. The occupied physical space is 2 * sizeSrc0 * sizeof(half).
    // After the three InitBuffer calls are executed, the total space is:
    // 2 * (sizeSrc0 * sizeof(half) + sizeSrc1 * sizeof(half) + sizeDst0 * sizeof(half)).
    pipe.InitBuffer(inQueueSrc0, 2, sizeSrc0 * sizeof(half));
    pipe.InitBuffer(inQueueSrc1, 2, sizeSrc1 * sizeof(half));
    pipe.InitBuffer(outQueueDst, 2, sizeDst0 * sizeof(half));
}

__aicore__ inline void Process()
{
    // The prerequisite for enabling Double Buffer is that the number of loop iterations is greater than or equal to 2.
    for (uint32_t index = 0; index < round; ++index) {
        CopyIn(index);
        Compute();
        CopyOut(index);
    }
}
```

When using this method, note the following:

- `InitBuffer` should be called in the `Init` function of the operator class. Its three parameters represent the queue, the number of memory blocks, and the size of a single memory block in bytes, respectively.
- After Double Buffer is enabled, the UB space occupied by the input and output queues doubles. You need to recompute the length of a single data block and the number of loop iterations.
- The number of loop iterations in `Process` depends on the tiling result. The `round` above is used only to show the code positions before and after enabling Double Buffer, and cannot be used as a fixed computation method for all operators.
- If the tail block does not meet the Double Buffer splitting conditions of the main block, process the tail block separately.

For the complete tiling, queue initialization, and main/tail block processing methods, see [Double Buffer Scenario](../../simd_operator_impl/vector_programming_basic_api/double_buffer_scenario.md).
