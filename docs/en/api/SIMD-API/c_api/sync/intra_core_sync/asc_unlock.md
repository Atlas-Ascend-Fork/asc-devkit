# asc_unlock

<!-- md-trans-meta sourceCommit=befbae71576b9588214875efc4a837340c8e8040 translatedAt=2026-12-08T11:17:15.766Z pushedAt=2026-12-28T11:33:30.987Z nl=2 -->

## Applicable Products

<!-- npu="950" id1 -->
- Ascend 950PR&950DT products: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 products: Not supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 products: Not supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference products: Not supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products AI Core: Not supported
<!-- end id5 -->
<!-- npu="310p" id6 -->
- Atlas inference products Vector Core: Not supported
<!-- end id6 -->
<!-- npu="910" id7 -->
- Atlas training products: Not supported
<!-- end id7 -->

## Description

The header file path is `"c_api/sync/sync.h"`.

It is used in pairs with [asc_lock](asc_lock.md) to implement synchronization between asynchronous pipeline instructions within a core. The functions of `asc_lock` and `asc_unlock` are as follows:

- `asc_lock`: Obtains the Mutex according to `mutex_id`. If the Mutex is already locked, it blocks the execution of subsequent instructions on the specified pipeline until the Mutex with the same `mutex_id` in all pipelines has been released by [asc_unlock](asc_unlock.md).
- `asc_unlock`: After the preceding instructions on the specified pipeline complete execution, releases the corresponding Mutex according to `mutex_id`.

> [!NOTE]Description
> The `asc_unlock` API must be used together with the [asc_lock](asc_lock.md) API. For the same group of `pipe`, `mutex_id`, and `mode`, `asc_lock` and `asc_unlock` must be strictly paired. For detailed constraints, refer to [asc_lock Constraints](asc_lock.md#constraints).

## Prototype

```c
__aicore__ inline void asc_unlock(pipe_t pipe, uint8_t mutex_id)
__aicore__ inline void asc_unlock(pipe_t pipe, uint8_t mutex_id, const asc_mutex_execute_mode mode)
```

## Parameters

**Table 1** Parameter description

| Parameter | Input/Output | Description |
| :---  | :--- | :--- |
| pipe | Input | Pipeline for execution of instructions.<br>The parameter type is the `pipe_t` enumeration. For the meaning of each enumeration value, refer to [Hardware Pipeline Type](../overview.md#hardware-pipeline-type).|
| mutex_id | Input | Mutex ID. Value range: [0, 31].|
| mode | Input | Optional parameter that specifies whether to block the pipeline. The default value is `ASC_LOCK_BLOCK`.<br>&bull; `ASC_LOCK_BLOCK`: The instruction waits for all preceding instructions in the pipeline corresponding to `pipe` to complete before execution.<br>&bull; `ASC_LOCK_NON_BLOCK`: The instruction waits for all preceding instructions in the pipeline corresponding to `pipe` to complete and for all `asc_unlock` instructions with the same `mutex_id` to complete execution before execution. |

The `asc_mutex_execute_mode` enumeration is defined as follows:

```c
enum asc_mutex_execute_mode {
    ASC_LOCK_BLOCK = 0,
    ASC_LOCK_NON_BLOCK = 1
};
```

## Return Value

None

## Pipeline Type

PIPE_S

## Constraints

- The `pipe` values supported by AIC and AIV are shown in the following table.

  | Core Type | Supported pipe Values |
  | :--- | :--- |
  | AIC | `PIPE_S`, `PIPE_M`, `PIPE_MTE1`, `PIPE_MTE2`, `PIPE_FIX` |
  | AIV | `PIPE_S`, `PIPE_MTE2`, `PIPE_MTE3`, `PIPE_V` |

- `mutex_id` is managed by developers. Developers need to plan `mutex_id` according to synchronization dependencies. The same group of synchronization dependencies must use the same `mutex_id`, while different synchronization dependencies are recommended to use different `mutex_id`; otherwise, the actual synchronization behavior may differ from expectations. For example, in the [double buffer sample](../../../../../../../examples/02_simd_c_api/02_features/01_reg_vector_compute/00_add_double_buffer/README.md), the ping buffer and pong buffer correspond to two independent groups of move-in, compute, and move-out pipelines, which need to use different `mutex_id` so that the synchronization relationships of the two groups of pipelines remain independent and parallel.

- `asc_lock` and `asc_unlock` must be strictly used in pairs and use the same `pipe`, `mutex_id`, and `mode`. In addition, the corresponding `asc_unlock` must always be written after `asc_lock`; otherwise, it is undefined behavior.

    ```cpp
    // Counterexample: asc_unlock is called before asc_lock, reversing the order.
    asc_unlock(PIPE_MTE2, 0);
    asc_lock(PIPE_MTE2, 0);
    ```

- For combinations of `asc_lock` and `asc_unlock` with the same `mutex_id`, regardless of whether `pipe` and `mode` are the same, they must not be nested in the code; otherwise, it is undefined behavior.

    ```cpp
    // Counterexample: asc_lock and asc_unlock are nested with the same mutex_id.
    asc_lock(PIPE_MTE2, 0);
    asc_lock(PIPE_MTE3, 0);
    asc_unlock(PIPE_MTE3, 0);
    asc_unlock(PIPE_MTE2, 0);
    ```

- When two pairs of `asc_lock` and `asc_unlock` with the same `mutex_id` and `pipe` are called consecutively, after the first `asc_lock` blocks the pipeline specified by the `pipe` parameter, the second `asc_lock` cannot block that pipeline again. In other words, two pairs of `asc_lock` and `asc_unlock` with the same `mutex_id` and `pipe` called consecutively cannot implement synchronization between different instructions within a single pipeline (specified by the `pipe` parameter). For synchronization between multiple instructions within a single pipeline, use the [asc_sync_pipe](asc_sync_pipe.md) API.

    When the destination addresses of two moves overlap in the Unified Buffer (UB), developers need to control the execution order of the two instructions on `PIPE_MTE2`. In this scenario, the following approach (two pairs of `asc_lock` and `asc_unlock` with the same `mutex_id` and `pipe` called consecutively) can only ensure that the instructions on `PIPE_V` execute only after the two instructions on `PIPE_MTE2` complete execution, but it cannot control the execution order of the two instructions on `PIPE_MTE2`. The correct approach is to insert `asc_sync_pipe(PIPE_MTE2)` between `CopyInY` and `CopyInX` (refer to the multi-line comment).

    ```cpp
    // The addresses of x and y in UB overlap (the overlapping part has x covering y). The expected order is to move in y first and then x, so the move-in order must be ensured.
    void CopyInX(__ubuf__ float* x, __gm__ float* xGm, uint32_t len, uint8_t mutexId)
    {
        asc_lock(PIPE_MTE2, mutexId);
        asc_copy_gm2ub(x, xGm, len);
        asc_unlock(PIPE_MTE2, mutexId);
    }

    void CopyInY(__ubuf__ float* y, __gm__ float* yGm, uint32_t len, uint8_t mutexId)
    {
        asc_lock(PIPE_MTE2, mutexId);
        asc_copy_gm2ub(y, yGm, len);
        asc_unlock(PIPE_MTE2, mutexId);
    }

    void Process(__ubuf__ float* z, __ubuf__ float* x, __ubuf__ float* y, uint32_t len, uint8_t mutexId)
    {
        // Move in y first, then x (the overlapping part has x covering y). An incorrect order causes precision exceptions.
        CopyInY(y, yGm, len, mutexId);

        /*
        * // asc_sync_pipe must be inserted between CopyInY and CopyInX to ensure that the next move-in executes only after the previous move-in completes.
        * asc_sync_pipe(PIPE_MTE2);
        */

        CopyInX(x, xGm, len, mutexId);
        asc_lock(PIPE_V, mutexId);
        asc_add(z, x, y, len);
        asc_unlock(PIPE_V, mutexId);
    }
    ```

## Examples

`asc_unlock` and `asc_lock` must be used in pairs. For a call example, see [asc_lock Examples](asc_lock.md#examples).
