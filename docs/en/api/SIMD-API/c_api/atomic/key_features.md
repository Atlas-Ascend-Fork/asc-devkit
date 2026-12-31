# Key Features

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T06:44:16.994Z pushedAt=2026-12-28T11:33:30.508Z nl=2 -->

Deterministic computation refers to a computation process that always produces exactly consistent output results under the same input conditions, regardless of changes in the number of executions or the execution environment. Deterministic computation provides assurance for system stability and experimental verifiability.

The following describes the APIs that appear in the subsequent descriptions:

- For atomic accumulation of the floating-point type, this document uses `asc_set_atomic_add_float()` as an example. For more atomic operation types, refer to [asc_set_atomic_add](datamove_atomic/asc_set_atomic_add.md).
- For atomic maximum and atomic minimum, this document uses `asc_set_atomic_max_float()` and `asc_set_atomic_min_float()` as examples. For more atomic operation types, refer to [asc_set_atomic_max](datamove_atomic/asc_set_atomic_max.md) and [asc_set_atomic_min](datamove_atomic/asc_set_atomic_min.md).
- For the APIs that move data to GM in AIV and AIC, this document uses `asc_copy_ub2gm()` and `asc_copy_l0c2gm()` as examples respectively. For more movement APIs, refer to [Vector Data Movement](../vector_datamove/vector_datamove.md) and [Matrix Computation Movement](../cube_datamove/cube_datamove.md).

## Deterministic Computation Overview

To introduce the problem of non-deterministic computation in atomic operation scenarios, the following common deterministic computation scenario is constructed: first, GM initialization is completed through a single group of floating-point data movement; then, the atomic accumulation operation is started; finally, through multiple data movements, multiple groups of floating-point data are accumulated on GM. The specific pseudocode is as follows:

```text
1. Move data0 to GM;    // Data movement, overwriting the original random value in GM. The expected GM data is data0.
2. asc_set_atomic_add_float();         // Enable atomic accumulation. Subsequent movements from Unified Buffer (UB)/L0C Buffer/L1 Buffer to GM all perform atomic accumulation.
3. Move data1 to GM;    // Data movement with accompanying atomic operation. The expected GM data is data0 + data1.
4. Move data2 to GM;    // Data movement with accompanying atomic operation. The expected GM data is data0 + data1 + data2.
5. Move data3 to GM;    // Data movement with accompanying atomic operation. The expected GM data is data0 + data1 + data2 + data3.
```

As shown in Figure 1, the developer's expected result is that the instruction issue order strictly corresponds to the actual instruction execution order. No matter how many times this code segment is executed, the final GM data is always data0 + data1 + data2 + data3, with completely consistent results, thereby achieving deterministic computation.

**Figure 1**  Deterministic computation scenario, GM data change process
![](../../../figures/deterministic_computation_gm_data_change_process.png "Deterministic computation scenario, GM data change process")

However, in reality, if the developer does not intervene, the execution order of these instructions may change each time the program runs, ultimately causing the GM data to be inconsistent with the expected result. The following lists two possible instruction execution orders and their corresponding execution flows.

## Non-deterministic Computation, Result 1

**Figure 2**  Non-deterministic computation scenario 1, GM data change process
![](../../../figures/non_deterministic_computation_1_gm_data_change_process.png "Non-deterministic computation scenario 1, GM data change process")

As shown in Figure 2, the instruction execution flow in this scenario is as follows:

1. Initial state, GM data is: random value;
2. Move data0 to GM, GM data is initialized to: data0;
3. Execute `asc_set_atomic_add_float()` to enable atomic accumulation for subsequent movement instructions. GM data is: data0;
4. The three movement instructions with accompanying atomic operation are out of order. The actual execution order is "move data2 → move data3 → move data1", and the final GM data is: data0 + data2 + data3 + data1.

**Cause 1 of non-deterministic computation:**

The movement instructions with accompanying atomic operation are out of order. Because floating-point addition does not satisfy associativity, that is, \(a+b\)+c!=a+\(b+c\), the final GM data data0 + data2 + data3 + data1 deviates from the expected data0 + data1 + data2 + data3.

The following three prerequisites must be met for the out-of-order movement instructions with accompanying atomic operation to cause a deviation in the final result:

- The atomic operation type is atomic accumulation (maximum and minimum operations satisfy associativity).
- The atomic operation data type is floating-point (integer addition satisfies associativity).
- The number of movement instructions with accompanying atomic operation reaches 3 or more (floating-point addition satisfies commutativity but not associativity).

## Non-deterministic Computation, Result 2

**Figure 3**  Non-deterministic computation scenario 2, GM data change process
![](../../../figures/non_deterministic_computation_2_gm_data_change_process.png "Non-deterministic computation scenario 2, GM data change process")

As shown in Figure 3, the instruction execution flow in this scenario is as follows:

1. Initial state, GM data is: random value;
2. Execute `asc_set_atomic_add_float()` to enable atomic accumulation for subsequent movement instructions. GM data is: random value;
3. Execute two movement instructions with accompanying atomic operation in sequence. The execution order is "move data1 → move data2", and GM data is: random value + data1 + data2;
4. Move data0 to GM. The accumulated result on GM is overwritten by data0, and GM data is: data0;
5. Finally execute the movement of data3. The final GM data is: data0 + data3.

**Cause 2 of non-deterministic computation:**

Out-of-order execution between the ordinary movement instruction before enabling atomic accumulation and the movement instruction with atomic operation enabled causes the data on GM that has completed the atomic operation to be incorrectly overwritten by data0, thereby producing a non-deterministic computation result.

This type of out-of-order execution causing result deviation does not require any prerequisites. The developer does not need to distinguish the atomic operation type or the atomic operation data type, nor consider whether the number of movement instructions with accompanying atomic operation reaches 3 or more.

## Deterministic Computation Implementation Solution

Based on the two root causes of non-deterministic computation, the following also describes the solution for implementing deterministic computation from these two aspects. The core idea is to insert appropriate synchronization between instructions so that the related instructions execute in the expected deterministic order each time the program runs, ultimately ensuring that the output result is the same each time the program is executed. Specifically, it includes the following two aspects:

- Insert synchronization between the movement instruction before enabling atomic accumulation and the instruction for enabling atomic operation

    As shown in the following pseudocode, inserting synchronization between instructions 1 and 2 ensures that the initial value of GM meets expectations before the atomic operation starts.

- Synchronization between multiple movement instructions after enabling the atomic accumulation operation

    Inserting synchronization between instructions 3 and 4, and between 4 and 5, ensures that the order of floating-point accumulation meets expectations.

    >[!CAUTION]Note
    >The synchronization between the instruction for enabling atomic operation and the subsequent movement instructions is guaranteed by hardware.

```text
// The entire atomic accumulation is executed in the same core, controlling the execution order of the five instructions as "1→2→3→4→5".
1. Move data0 to GM;    // Data movement, overwriting the original random value in GM. The expected GM data is data0.
Intra-core synchronization
2. asc_set_atomic_add_float();         // Enable atomic accumulation. Subsequent movements from UB/L0C Buffer/L1 Buffer to GM all perform atomic accumulation.
// No synchronization needs to be inserted between instructions 2 and 3.
3. Move data1 to GM;    // Data movement after enabling atomic accumulation. The expected GM data is data0 + data1.
Intra-core synchronization
4. Move data2 to GM;    // Data movement after enabling atomic accumulation. The expected GM data is data0 + data1 + data2.
Intra-core synchronization
5. Move data3 to GM;    // Data movement after enabling atomic accumulation. The expected GM data is data0 + data1 + data2 + data3.
```

As shown in the following pseudocode, in a pure Vector operator, when the above instructions are all executed on different AIV cores, the above intra-core synchronization needs to be replaced with inter-core synchronization.

```text
// The entire atomic accumulation is executed on four different cores, controlling the execution order of the four cores as "core 0 → core 1 → core 2 → core 3".
if (block_idx == 0) {
   Move data0 to GM;
   Inter-core synchronization
} else if (block_idx == 1) {
   Inter-core synchronization
   asc_set_atomic_add_float();
   Move data1 to GM;
   Inter-core synchronization
} else if (block_idx == 2) {
   Inter-core synchronization
   asc_set_atomic_add_float();
   Move data2 to GM;
   Inter-core synchronization
} else if (block_idx == 3) {
   Inter-core synchronization
   asc_set_atomic_add_float();
   Move data3 to GM;
}
```

The following describes how to implement intra-core synchronization based on hardware synchronization instructions, and how to implement inter-core synchronization based on a software synchronization scheme.

## Intra-Core Synchronization

The pipeline types of the movement instructions and the instruction for enabling atomic operation are shown in the following table. When the above instructions are executed in the same core, the developer inserts [asc_sync_pipe](../sync/intra_core_sync/asc_sync_pipe.md) or [asc_sync_notify](../sync/intra_core_sync/asc_sync_notify.md) and [asc_sync_wait](../sync/intra_core_sync/asc_sync_wait.md) as needed.

**Table 1** Pipeline types of instructions related to atomic operation deterministic computation

| Instruction Name | Pipeline Type |
| --- | --- |
| asc_copy_ub2gm | PIPE_MTE3 |
| asc_copy_l0c2gm | PIPE_FIX |
| asc_set_atomic_add_float()/asc_set_atomic_max_float()/asc_set_atomic_min_float() | PIPE_S |

## Inter-Core Synchronization

Because no hardware synchronization API is currently provided for controlling the execution order between different cores, inter-core synchronization in deterministic computation scenarios must be implemented through software emulation: inter-core synchronization is implemented through semaphores in GM. First, synchronization between a pair of cores (AIV or AIC) is established, and then it is extended to synchronization between multiple cores.

The following figure shows how two cores perform inter-core synchronization through semaphores in GM:

- After the previous core completes data movement or enables the atomic operation, it writes the value 1 to the semaphore in the inter-core shared GM through the Scalar unit, indicating that its task is complete. Intra-core synchronization also needs to be inserted in the previous core:
  - When there are multiple movement instructions in the previous core, intra-core synchronization 1 needs to be inserted between them.
  - Before the Scalar unit writes data to GM, it must be ensured that all preceding movement instructions have finished execution. Therefore, intra-core synchronization 2 also needs to be inserted between them.

- Before executing the movement task, the current core continuously reads the value of the semaphore through the Scalar unit. If the semaphore is not equal to 1, the current core enters a blocking wait state. When the semaphore is detected to be equal to 1, the current core is unblocked and starts executing its own data movement or atomic operation. To ensure that the current core does not execute the movement instruction before the semaphore equals 1, intra-core synchronization 3 needs to be inserted before the movement instruction.

**Figure 4**  Software synchronization scheme flowchart between a pair of cores    
![](../../../figures/software_synchronization_between_two_cores_flowchart_c_api.png "Software synchronization flowchart between two cores")

The Scalar unit accesses the semaphore on GM in two access modes:

- Access through DCache

    When the developer reads and writes GM through `x_gm[i]` (where `x_gm` is a `__gm__` type pointer), the [asc_dcci](../cache_ctrl/asc_dcci.md) API must be manually called to ensure data consistency between multiple cores.

- Access without going through DCache

    Use [asc_store_dev](../scalar_compute/scalar_store/asc_store_dev.md) and its corresponding DCache-bypassing read capability to directly access GM. This mode ensures data consistency between multiple cores without additional operations.

As shown in Figure 4, the inter-core synchronization scheme also needs to be used in conjunction with intra-core synchronization. The functions of the three intra-core synchronizations are described as follows:

- Intra-core synchronization 1 (optional): When multiple data movement instructions exist in a core, this synchronization ensures that each movement operation is executed strictly in order.
- Intra-core synchronization 2 (required): Only after all tasks of the previous core finish execution is the Scalar unit allowed to write 1 to the global memory semaphore.
- Intra-core synchronization 3 (required): After the Scalar unit detects that the semaphore is updated to 1, the current core starts the subsequent task execution.
