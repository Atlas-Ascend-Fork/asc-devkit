# Implement Continuous Vector Computation via Unified Buffer Fusion

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T04:25:42.336Z pushedAt=2026-12-28T11:32:46.840Z nl=2 -->

[Priority] High

> [!NOTE] Note
> The optimization suggestions described in this document do not depend on a specific API. The Exp and Abs in "Optimization Principle" and the VECIN/VECOUT in the figures are used to illustrate the computation and resource flow under the Basic API. For the specific implementation under different APIs, see [Implementation Under Different APIs](#different_api_implementations).

## Optimization Principle

[Description] When an operator implementation involves multiple vector computations and the output of a preceding computation serves as the input of the next computation, the output of the preceding computation can be temporarily stored in the Unified Buffer (UB) and directly used as the input of the next computation, eliminating the need to move the output of the preceding computation from the UB to the Global Memory (GM) and then back from the GM to the UB. This UB fusion approach reduces the number of data transfers, enables continuous vector computation, and improves memory usage efficiency. The data flow diagram comparison is as follows:

**Figure 1**  Data stream graph comparison    
<img src="../../../figures/flow_compare.png" alt="data stream graph comparison" width="920px" height="300px">

[Negative example]

The computation logic of this operator is to perform an Exp computation followed by an Abs computation. During the computation, the source operands are first moved from the GM to the UB for the Exp computation. After the Exp computation is complete, the Exp results are moved from the UB to the GM. The Exp results are then moved from the GM back to the UB as the input of the Abs computation. After the Abs computation is complete, the destination operand results are moved from the UB to the GM. The entire process involves four data transfers between the GM and the UB. When *n* vector computations are required, a total of 2*n* data transfers between the GM and the UB are needed.

[Positive example]

With the UB fusion approach, when continuous vector computations are performed on the UB, the result of a preceding computation can be directly used as the input of the next computation, and the computation continues on the UB without intermediate data transfers. Only the source operands need to be moved to the UB at the beginning of the computation, and the final results need to be moved from the UB to the GM after all computations are complete, resulting in a total of two data transfers.

## Implementation Under Different APIs<a id="different_api_implementations"></a>

<!-- npu="950" id1 -->

> [!NOTE] Note
> The C API implementation applies only to the Ascend 950PR&950DT products.

### C API

Use GM and UB pointers to move data, and compute via the registers [asc_exp](../../../../api/SIMD-API/c_api/reg_compute/reg_arith/asc_exp.md) and [asc_abs](../../../../api/SIMD-API/c_api/reg_compute/reg_arith/asc_abs.md) supported by 950. The common implementation also writes the Exp result to UB, which is then read by Abs.

```cpp
#include "c_api/asc_simd.h"

template <bool IsExp>
__simd_vf__ inline void UnaryC(__ubuf__ float* src, __ubuf__ float* dst)
{
    uint32_t remaining = 1024;
    for (uint32_t i = 0; i < 1024; i += 64) {
        vector_bool mask = asc_update_mask_b32(remaining);
        vector_float value, result;
        asc_loadalign(value, src + i);
        if constexpr (IsExp) {
            asc_exp(result, value, mask);
        } else {
            asc_abs(result, value, mask);
        }
        asc_storealign(dst + i, result, mask);
    }
}

template <bool Fused>
__aicore__ inline void ExpAbsC(__gm__ float* src, __gm__ float* dst)
{
    constexpr uint32_t length = 1024;
    __ubuf__ float input[length], intermediate[length], output[length];
    asc_copy_gm2ub_align(input, src, length * sizeof(float));
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_vf_call<UnaryC<true>>(input, intermediate);
    if constexpr (Fused) {
        // After the Exp result is written to UB, Abs reads the UB result directly.
        asc_vf_call<UnaryC<false>>(intermediate, output);
    } else {
        asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
        asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
        asc_copy_ub2gm_align(dst, intermediate, length * sizeof(float));
        asc_sync_notify(PIPE_MTE3, PIPE_MTE2, EVENT_ID0);
        asc_sync_wait(PIPE_MTE3, PIPE_MTE2, EVENT_ID0);
        asc_copy_gm2ub_align(input, dst, length * sizeof(float));
        asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
        asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
        asc_vf_call<UnaryC<false>>(input, output);
    }
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm_align(dst, output, length * sizeof(float));
    asc_sync_pipe(PIPE_ALL);
}
```

[Negative example]

When `Fused=false`, the Exp result is written back to GM and then moved into UB to execute Abs.

```cpp
// Called by a device function, src and dst point to respectively 1024 floats of GM input and output.
ExpAbsC<false>(src, dst);
```

[Positive example]

When `Fused=true`, the Exp result is retained in UB and read directly by Abs.

```cpp
ExpAbsC<true>(src, dst);
```

When using this method, note the following:

- `src` and `dst` point to the GM input and output of 1024 floats respectively; `input`, `intermediate`, and `output` in UB each hold 1024 floats, and each buffer satisfies the interface alignment requirement and does not overlap with the others.
- asc_exp and asc_abs use register overloading and are called via VF; the move length is passed in bytes.
- Dependencies among move in, computation, and move out are guaranteed by events, and the execution order between continuous VFs on 950 is guaranteed by hardware.

<!-- end id1 -->

### Basic API

TPipe/TQue are used to manage the UB space and move dependencies, and Exp and Abs are called for computation. The following retains the KernelSample class from the original example, using the `kernel_operator.h` and `AscendC` namespaces.

[Negative example]

After the Exp result is written back to GM, it is moved into UB again to execute Abs.

```cpp
class KernelSample {
public:
    __aicore__ inline KernelSample() {}
    __aicore__ inline void Init(__gm__ uint8_t* src0Gm, __gm__ uint8_t* dstGm)
    {
        src0Global.SetGlobalBuffer((__gm__ float*)src0Gm);
        dstGlobal.SetGlobalBuffer((__gm__ float*)dstGm);
        pipe.InitBuffer(inQueueSrc0, 1, 1024 * sizeof(float));
        pipe.InitBuffer(outQueueDst, 1, 1024 * sizeof(float));
    }
    __aicore__ inline void Process()
    {
        CopyIn();
        Compute();
        CopyOut();
        CopyIn1();
        Compute1();
        CopyOut1();
    }

private:
    __aicore__ inline void CopyIn()
    {
        LocalTensor<float> src0Local = inQueueSrc0.AllocTensor<float>();
        DataCopy(src0Local, src0Global, 1024);
        inQueueSrc0.EnQue(src0Local);
    }
    __aicore__ inline void Compute()
    {
        LocalTensor<float> src0Local = inQueueSrc0.DeQue<float>();
        LocalTensor<float> dstLocal = outQueueDst.AllocTensor<float>();
        Exp(dstLocal, src0Local, 1024);
        outQueueDst.EnQue<float>(dstLocal);
        inQueueSrc0.FreeTensor(src0Local);
    }
    __aicore__ inline void CopyOut()
    {
        LocalTensor<float> dstLocal = outQueueDst.DeQue<float>();
        DataCopy(dstGlobal, dstLocal, 1024);
        outQueueDst.FreeTensor(dstLocal);
    }
    __aicore__ inline void CopyIn1()
    {
        LocalTensor<float> src0Local = inQueueSrc0.AllocTensor<float>();
        DataCopy(src0Local, dstGlobal, 1024);
        inQueueSrc0.EnQue(src0Local);
    }
    __aicore__ inline void Compute1()
    {
        LocalTensor<float> src0Local = inQueueSrc0.DeQue<float>();
        LocalTensor<float> dstLocal = outQueueDst.AllocTensor<float>();
        Abs(dstLocal, src0Local, 1024);
        outQueueDst.EnQue<float>(dstLocal);
        inQueueSrc0.FreeTensor(src0Local);
    }
    __aicore__ inline void CopyOut1()
    {
        LocalTensor<float> dstLocal = outQueueDst.DeQue<float>();
        DataCopy(dstGlobal, dstLocal, 1024);
        outQueueDst.FreeTensor(dstLocal);
    }

private:
    TPipe pipe;
    TQue<TPosition::VECIN, 1> inQueueSrc0;
    TQue<TPosition::VECOUT, 1> outQueueDst;
    GlobalTensor<float> src0Global, dstGlobal;
};
```

[Positive example]

Exp and Abs are executed continuously in Compute, and the Exp result is retained in UB.

```cpp
class KernelSample {
public:
    __aicore__ inline KernelSample() {}
    __aicore__ inline void Init(__gm__ uint8_t* src0Gm, __gm__ uint8_t* dstGm)
    {
        src0Global.SetGlobalBuffer((__gm__ float*)src0Gm);
        dstGlobal.SetGlobalBuffer((__gm__ float*)dstGm);
        pipe.InitBuffer(inQueueSrc0, 1, 1024 * sizeof(float));
        pipe.InitBuffer(outQueueDst, 1, 1024 * sizeof(float));
    }
    __aicore__ inline void Process()
    {
        CopyIn();
        Compute();
        CopyOut();
    }

private:
    __aicore__ inline void CopyIn()
    {
        LocalTensor<float> src0Local = inQueueSrc0.AllocTensor<float>();
        DataCopy(src0Local, src0Global, 1024);
        inQueueSrc0.EnQue(src0Local);
    }
    __aicore__ inline void Compute()
    {
        LocalTensor<float> src0Local = inQueueSrc0.DeQue<float>();
        LocalTensor<float> dstLocal = outQueueDst.AllocTensor<float>();
        Exp(dstLocal, src0Local, 1024);
        Abs(dstLocal, dstLocal, 1024);
        outQueueDst.EnQue<float>(dstLocal);
        inQueueSrc0.FreeTensor(src0Local);
    }
    __aicore__ inline void CopyOut()
    {
        LocalTensor<float> dstLocal = outQueueDst.DeQue<float>();
        DataCopy(dstGlobal, dstLocal, 1024);
        outQueueDst.FreeTensor(dstLocal);
    }

private:
    TPipe pipe;
    TQue<TPosition::VECIN, 1> inQueueSrc0;
    TQue<TPosition::VECOUT, 1> outQueueDst;
    GlobalTensor<float> src0Global, dstGlobal;
};
```

When using this method, note the following:

- Both the input and output are 1024 floats, and the queue space and LocalTensor should satisfy the compute and move requirements.
- The data dependencies of moving in and moving out are managed via the queue.
- Continuous compute maintains the order of Exp followed by Abs from the original example, and Abs reads and updates the Exp result in UB in place.
