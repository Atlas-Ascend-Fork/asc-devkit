# Efficiently Accumulating Matrix Multiplication Results by Temporarily Storing Data in the L0C Buffer

<!-- md-trans-meta sourceCommit=21fb54d4cc5173ff743e58a5b090d754a3f8fd15 translatedAt=2026-12-07T04:16:26.426Z pushedAt=2026-12-28T11:32:46.830Z nl=2 -->

[Priority] High

> [!NOTE] Note
> The optimization suggestions described in this document do not depend on a specific API. For ease of understanding, the "Optimization Principle" section uses the APIs and terminology of the Basic API for description. For the specific implementation under different APIs, see [Implementation Under Different APIs](#different_api_implementations).

## Optimization Principle

[Description] When accumulating cube multiplication results in operator implementation (for example, the accumulation of A1 \* B1 + A2 \* B2... results), you can stage the result of the previous cube multiplication in the L0C Buffer (CO1) and call the Mmad API to implement cube multiplication result accumulation. Compared with moving the result of each cube multiplication from the L0C Buffer (CO1) to GM and then to the Unified Buffer (UB) for accumulation, this approach reduces the number of data transfers and improves memory usage efficiency.

**Figure 1**  Negative example data stream diagram    
<img src="../../../figures/bad_flow_80.png" alt="negative example data stream diagram-80" width="920px" height="264px">

**Figure 2**  Positive example data stream diagram    
<img src="../../../figures/good_dataflow_81.png" alt="positive example data stream diagram-81" width="920px" height="181px">

[Negative example]

Before optimization, the process of accumulating the results of two cube multiplications is as follows:

- Move the result of the previous cube multiplication from the L0C Buffer (CO1) to the workspace, and then from the workspace to the UB;
- For the next cube multiplication, repeat the preceding steps to move the result to the UB;
- Add the results of the two cube multiplications in the UB.

When *n* subcube multiplications need to be accumulated, *n* additional L0C Buffer (CO1)-\>workspace, workspace-\>UB transfers and n additional Add operations are required respectively.

[Positive example]

Through this optimization, when the operator accumulates matrix multiplication results, the result of the previous matrix multiplication can be temporarily stored in the L0C Buffer, and the initial value for accumulation of each matrix multiplication can be controlled through the `cmatrixInitVal` and `cmatrixSource` parameters of the Mmad API:

- When Mmad is called for the first time, set `cmatrixInitVal` to `true` to set the initial value of matrix C to 0, and compute `C = A1 × B1`. The result is retained in the L0C Buffer.
- When Mmad is called for the second time, set `cmatrixInitVal` to `false` and `cmatrixSource` to `false`, indicating that matrix C is not cleared to zero and the existing result in the L0C Buffer is used as the initial value of matrix C, and compute `C = C + A2 × B2`.

In this way, `C = A1 × B1 + A2 × B2` can be obtained in the L0C Buffer by calling the Mmad API only twice, without moving the results of the two matrix multiplications to the UB and then executing the Add operation.

## Implementation Under Different APIs<a id="different_api_implementations"></a>

<!-- npu="950" id20 -->

> [!NOTE] Note
> The C API implementation applies only to Ascend 950PR&950DT products.

### C API

Use the c_matrix_init_val of [asc_mmad](../../../../api/SIMD-API/c_api/cube_compute/mmad_compute/asc_mmad.md) to control whether to clear to zero. For the second computation, select the L0C Buffer as the source of the initial value.

The four inputs are all 32×32 half cubes, and each input needs 2048 bytes of L1 Buffer and L0A or L0B Buffer respectively. The L0C Buffer and each GM result need 4096 bytes. In the negative example, the three UB arrays in the Vector stage each reserve 1024 floats, which satisfies the complete VL read/write range and the 32-byte address alignment requirement. LoadAccumulateInputsC and AccumulateC are executed in the Cube kernel function, and FinishAccumulateC is executed in a separate Vector kernel function. The Host must ensure that the Vector kernel function is started only after the Cube kernel function completes. For example, the two kernel functions can be issued in sequence in the same Stream, or events can be used to establish a dependency across Streams. Intra-core synchronization cannot replace the dependency between the Cube and Vector kernel functions.

```cpp
#include "c_api/asc_simd.h"
__aicore__ inline void LoadAccumulateInputsC(__gm__ half* a1Gm, __gm__ half* b1Gm,
    __gm__ half* a2Gm, __gm__ half* b2Gm, __cbuf__ half* a1L1, __cbuf__ half* b1L1,
    __cbuf__ half* a2L1, __cbuf__ half* b2L1, __ca__ half* a1, __cb__ half* b1,
    __ca__ half* a2, __cb__ half* b2)
{
    constexpr auto cache = asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM;
    asc_set_gm2l1_nz_para(1, 1, 32, 0);
    asc_copy_gm2l1_nd2nz(a1L1, a1Gm, 64, cache, 32, 32, 0, false);
    asc_copy_gm2l1_nd2nz(b1L1, b1Gm, 64, cache, 32, 32, 0, false);
    asc_copy_gm2l1_nd2nz(a2L1, a2Gm, 64, cache, 32, 32, 0, false);
    asc_copy_gm2l1_nd2nz(b2L1, b2Gm, 64, cache, 32, 32, 0, false);
    asc_sync_notify(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_MTE1, EVENT_ID0);
    asc_copy_l12l0a(a1, a1L1, 0, 0, 2, 2, 2, 2);
    asc_copy_l12l0b_transpose(b1, b1L1, 0, 0, 2, 2, 2, 2);
    asc_copy_l12l0a(a2, a2L1, 0, 0, 2, 2, 2, 2);
    asc_copy_l12l0b_transpose(b2, b2L1, 0, 0, 2, 2, 2, 2);
    asc_sync_notify(PIPE_MTE1, PIPE_M, EVENT_ID0);
    asc_sync_wait(PIPE_MTE1, PIPE_M, EVENT_ID0);
}

__aicore__ inline void StoreMatrixC(__gm__ float* dst, __cc__ float* src, uint16_t m, uint16_t n)
{
    asc_set_l0c_copy_nz_para(1, 0, 0);
    asc_copy_l0c2gm(dst, src, n, m, n, m,
        asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM, asc_unit_flag_mode::DISABLE,
        asc_quant_mode::NoQuant, asc_relu_pre_mode::NONE, false, true, false, false);
}

__simd_vf__ inline void AddMatrixResultsC(__ubuf__ float* src0, __ubuf__ float* src1, __ubuf__ float* dst)
{
    uint32_t remaining = 64;
    auto mask = asc_update_mask_b32(remaining);
    for (uint16_t row = 0; row < 16; ++row) {
        vector_float x, y, z;
        asc_loadalign(x, src0 + row * 64);
        asc_loadalign(y, src1 + row * 64);
        asc_add(z, x, y, mask);
        asc_storealign(dst + row * 64, z, mask);
    }
}

__aicore__ inline void FinishAccumulateC(__gm__ float* first, __gm__ float* second,
    __gm__ float* output, __ubuf__ float* firstUb, __ubuf__ float* secondUb, __ubuf__ float* outputUb)
{
    asc_copy_gm2ub_align(firstUb, first, 32 * 32 * sizeof(float));
    asc_copy_gm2ub_align(secondUb, second, 32 * 32 * sizeof(float));
    asc_sync_notify(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_sync_wait(PIPE_MTE2, PIPE_V, EVENT_ID0);
    asc_vf_call<AddMatrixResultsC>(firstUb, secondUb, outputUb);
    asc_sync_notify(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_sync_wait(PIPE_V, PIPE_MTE3, EVENT_ID0);
    asc_copy_ub2gm_align(output, outputUb, 32 * 32 * sizeof(float));
    asc_sync();
}
template <bool KeepL0C>
__aicore__ inline void AccumulateC(__ca__ half* a1, __cb__ half* b1,
    __ca__ half* a2, __cb__ half* b2, __cc__ float* c,
    __gm__ float* first, __gm__ float* second)
{
    constexpr uint16_t m = 32, n = 32, k = 32;
    asc_mmad(c, a1, b1, m, k, n, asc_unit_flag_mode::DISABLE, true, false, true);
    asc_sync_pipe(PIPE_M);
    if constexpr (!KeepL0C) {
        asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
        asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);
        StoreMatrixC(first, c, m, n);
        asc_sync_notify(PIPE_FIX, PIPE_M, EVENT_ID0);
        asc_sync_wait(PIPE_FIX, PIPE_M, EVENT_ID0);
    }
    asc_mmad(c, a2, b2, m, k, n, asc_unit_flag_mode::DISABLE, true, false, !KeepL0C);
    asc_sync_notify(PIPE_M, PIPE_FIX, EVENT_ID0);
    asc_sync_wait(PIPE_M, PIPE_FIX, EVENT_ID0);
    StoreMatrixC(second, c, m, n);
    asc_sync(); // Wait until the move-out is complete before the caller can reuse the L0C Buffer.
}
```

[Negative example]

```cpp
LoadAccumulateInputsC(a1Gm, b1Gm, a2Gm, b2Gm, a1L1, b1L1, a2L1, b2L1, a1, b1, a2, b2);
AccumulateC<false>(a1, b1, a2, b2, c, first, second);
// The Cube kernel function ends. After the Host confirms its completion, call it in the Vector kernel function:
FinishAccumulateC(first, second, output, firstUb, secondUb, outputUb);
```

[Positive example]

```cpp
LoadAccumulateInputsC(a1Gm, b1Gm, a2Gm, b2Gm, a1L1, b1L1, a2L1, b2L1, a1, b1, a2, b2);
AccumulateC<true>(a1, b1, a2, b2, c, first, second);
```

In the negative example, the four input cubes are moved from GM into the L1 Buffer and L0A/L0B Buffer in sequence, the results of two matrix multiplications are moved to first and second respectively, and then moved into the UB on the Vector side to be added and written back to GM. In the positive example, the same input movement is used, the second matrix multiplication directly accumulates the first result in the L0C Buffer, and the result is then moved back to GM.

<!-- end id20 -->

### Basic API

[Negative example]

```cpp
...
// This example is for illustration only, incomplete code, and some synchronization control code is omitted.
public:
    __aicore__ inline KernelSample()
    {
        aSize = m * k;
        bSize = k * n;
        cSize = m * n;
    }
    __aicore__ inline void Init(__gm__ uint8_t *a, __gm__ uint8_t *b, __gm__ uint8_t *c)
    {
        aGM.SetGlobalBuffer((__gm__ half *)a);
        bGM.SetGlobalBuffer((__gm__ half *)b);
        cGM.SetGlobalBuffer((__gm__ float *)c);
        pipe.InitBuffer(inQueueA1, 1, aSize * sizeof(half));
        pipe.InitBuffer(inQueueA2, 1, aSize * sizeof(half));
        pipe.InitBuffer(inQueueB1, 1, bSize * sizeof(half));
        pipe.InitBuffer(inQueueB2, 2, bSize * sizeof(half));
        pipe.InitBuffer(outQueueCO1, 1, cSize * sizeof(float));
        pipe.InitBuffer(inQueueSrc0, 1, cSize * sizeof(float));
        pipe.InitBuffer(inQueueSrc1, 1, cSize * sizeof(float));
        pipe.InitBuffer(outQueueDst, 1, cSize * sizeof(float));

    }
    __aicore__ inline void Process()
    {
        // First matrix multiplication computation.
        CopyIn();
        SplitA();
        SplitB();
        Compute();
        // Move out the result of the first matrix multiplication.
        CopyOut();
        // Move the result of the first matrix multiplication to UB.
        CopyIn1();
        // Second matrix multiplication computation.
        Compute1();
        // Move out the result of the first matrix multiplication.
        CopyOut1();
        // Move the result of the second matrix multiplication to UB.
        CopyIn1();
        // Accumulate the results of two matrix multiplications.
        Compute2();
        CopyOut2();
    }
private:
    __aicore__ inline void CopyIn()
    {
        LocalTensor<half> a1Local = inQueueA1.AllocTensor<half>();
        LocalTensor<half> b1Local = inQueueB1.AllocTensor<half>();

        Nd2NzParams dataCopyA1Params;
        dataCopyA1Params.ndNum = 1;
        dataCopyA1Params.nValue = m;
        dataCopyA1Params.dValue = k;
        dataCopyA1Params.srcNdMatrixStride = 0;
        dataCopyA1Params.srcDValue = k;
        dataCopyA1Params.dstNzC0Stride = m;
        dataCopyA1Params.dstNzNStride = 1;
        dataCopyA1Params.dstNzMatrixStride = 0;
        DataCopy(a1Local, aGM, dataCopyA1Params);

        Nd2NzParams dataCopyB1Params;
        dataCopyB1Params.ndNum = 1;
        dataCopyB1Params.nValue = k;
        dataCopyB1Params.dValue = n;
        dataCopyB1Params.srcNdMatrixStride = 0;
        dataCopyB1Params.srcDValue = n;
        dataCopyB1Params.dstNzC0Stride = k;
        dataCopyB1Params.dstNzNStride = 1;
        dataCopyB1Params.dstNzMatrixStride = 0;
        DataCopy(b1Local, bGM, dataCopyB1Params);

        inQueueA1.EnQue<half>(a1Local);
        inQueueB1.EnQue<half>(b1Local);
    }
    __aicore__ inline void SplitA()
    {
        ...
    }
    __aicore__ inline void SplitB()
    {
        ...
    }
    __aicore__ inline void Compute()
    {
        LocalTensor<half> a2Local = inQueueA2.DeQue<half>();
        LocalTensor<half> b2Local = inQueueB2.DeQue<half>();
        LocalTensor<float> c1Local = outQueueCO1.AllocTensor<float>();
        MmadParams mmadParams;
        mmadParams.m = m;
        mmadParams.n = n;
        mmadParams.k = k;
        // Matrix multiplication.
        Mmad(c1Local, a2Local, b2Local, mmadParams);
        outQueueCO1.EnQue<float>(c1Local);
        inQueueA2.EnQue<half>(a2Local);
        inQueueB2.EnQue<half>(b2Local);
    }
    __aicore__ inline void CopyOut()
    {
        LocalTensor<float> c1Local = outQueueCO1.DeQue<float>();
        __gm__ uint8_t* usrWorkspace = AscendC::GetUserWorkspace(workspace);
        xGm.SetGlobalBuffer((__gm__ float *)(usrWorkspace));
        FixpipeParamsV220 fixpipeParams;
        fixpipeParams.nSize = n;
        fixpipeParams.mSize = m;
        fixpipeParams.srcStride = m;
        fixpipeParams.dstStride = n;
        fixpipeParams.ndNum = 1;
        fixpipeParams.srcNdStride = 0;
        fixpipeParams.dstNdStride = 0;
        // Move the computation result of matrix multiplication from L0C Buffer (CO1) to workspace.
        Fixpipe(xGm, c1Local, fixpipeParams);
        outQueueCO1.EnQue<float>(c1Local);
    }
    __aicore__ inline void CopyIn1()
    {
        LocalTensor<float> src0Local = inQueueSrc0.AllocTensor<float>();
        // Move the computation result of matrix multiplication from workspace to UB.
        DataCopy(src0Local, xGm, cSize);
        inQueueSrc0.EnQue<float>(src0Local);
    }
    __aicore__ inline void Compute1()
    {
        LocalTensor<half> a2Local = inQueueA2.DeQue<half>();
        LocalTensor<half> b2Local = inQueueB2.DeQue<half>();
        LocalTensor<float> c1Local = outQueueCO1.DeQue<float>();
        MmadParams mmadParams;
        mmadParams.m = m;
        mmadParams.n = n;
        mmadParams.k = k;
        // Matrix multiplication.
        Mmad(c1Local, a2Local, b2Local, mmadParams);
        outQueueCO1.EnQue<float>(c1Local);
        inQueueA2.FreeTensor(a2Local);
        inQueueB2.FreeTensor(b2Local);
    }
    __aicore__ inline void CopyOut1()
    {
        LocalTensor<float> c1Local = outQueueCO1.DeQue<float>();
        FixpipeParamsV220 fixpipeParams;
        fixpipeParams.nSize = n;
        fixpipeParams.mSize = m;
        fixpipeParams.srcStride = m;
        fixpipeParams.dstStride = n;
        fixpipeParams.ndNum = 1;
        fixpipeParams.srcNdStride = 0;
        fixpipeParams.dstNdStride = 0;
        // Move the computation result of matrix multiplication from L0C Buffer (CO1) to workspace.
        Fixpipe(xGm, c1Local, fixpipeParams);
        outQueueCO1.FreeTensor(c1Local);
    }
    __aicore__ inline void CopyIn2()
    {
        PipeBarrier<PIPE_ALL>();
        LocalTensor<float> src1Local = inQueueSrc1.AllocTensor<float>();
        // Move the computation result of matrix multiplication from workspace to UB.
        DataCopy(src1Local, xGm, cSize);
        inQueueSrc1.EnQue<float>(src1Local);
    }
    __aicore__ inline void Compute2()
    {
        LocalTensor<float> src0Local = inQueueSrc0.DeQue<float>();
        LocalTensor<float> src1Local = inQueueSrc1.DeQue<float>();
        LocalTensor<float> dstLocal = outQueueDst.AllocTensor<float>();
        // Add the results of two matrix multiplications.
        Add(dstLocal, src0Local, src1Local, cSize);
        outQueueDst.EnQue<float>(dstLocal);
        inQueueSrc0.FreeTensor(src0Local);
        inQueueSrc1.FreeTensor(src1Local);
    }
    __aicore__ inline void CopyOut2()
    {
        ...
    }
private:
    TPipe pipe;
    TQue<TPosition::A1, 1> inQueueA1;
    TQue<TPosition::A2, 1> inQueueA2;
    TQue<TPosition::B1, 1> inQueueB1;
    TQue<TPosition::B2, 1> inQueueB2;
    TQue<TPosition::CO1, 1> outQueueCO1;
    TQue<TPosition::VECIN, 1> inQueueSrc0;
    TQue<TPosition::VECIN, 1> inQueueSrc1;
    TQue<TPosition::VECOUT, 1> outQueueDst;

    GlobalTensor<half> aGM;
    GlobalTensor<half> bGM;
    GlobalTensor<float> cGM;
    uint16_t m = 32, k = 32, n = 32;
    uint16_t aSize, bSize, cSize;
...
```

[Positive example]

```cpp
...
// This example is for illustration only, incomplete code, and some synchronization control code is omitted.
public:
    __aicore__ inline KernelSample()
    {
        aSize = m * k;
        bSize = k * n;
        cSize = m * n;
    }
    __aicore__ inline void Init(__gm__ uint8_t *a, __gm__ uint8_t *b, __gm__ uint8_t *c)
    {
        aGM.SetGlobalBuffer((__gm__ half *)a);
        bGM.SetGlobalBuffer((__gm__ half *)b);
        cGM.SetGlobalBuffer((__gm__ float *)c);
        pipe.InitBuffer(inQueueA1, 1, aSize * sizeof(half));
        pipe.InitBuffer(inQueueA2, 1, aSize * sizeof(half));
        pipe.InitBuffer(inQueueB1, 1, bSize * sizeof(half));
        pipe.InitBuffer(inQueueB2, 2, bSize * sizeof(half));
        pipe.InitBuffer(outQueueCO1, 1, cSize * sizeof(float));
    }
    __aicore__ inline void Process()
    {
        CopyIn();
        SplitA();
        SplitB();
        Compute();
        CopyOut();
    }
private:
    __aicore__ inline void CopyIn()
    {
        LocalTensor<half> a1Local = inQueueA1.AllocTensor<half>();
        LocalTensor<half> b1Local = inQueueB1.AllocTensor<half>();

        Nd2NzParams dataCopyA1Params;
        dataCopyA1Params.ndNum = 1;
        dataCopyA1Params.nValue = m;
        dataCopyA1Params.dValue = k;
        dataCopyA1Params.srcNdMatrixStride = 0;
        dataCopyA1Params.srcDValue = k;
        dataCopyA1Params.dstNzC0Stride = m;
        dataCopyA1Params.dstNzNStride = 1;
        dataCopyA1Params.dstNzMatrixStride = 0;
        DataCopy(a1Local, aGM, dataCopyA1Params);

        Nd2NzParams dataCopyB1Params;
        dataCopyB1Params.ndNum = 1;
        dataCopyB1Params.nValue = k;
        dataCopyB1Params.dValue = n;
        dataCopyB1Params.srcNdMatrixStride = 0;
        dataCopyB1Params.srcDValue = n;
        dataCopyB1Params.dstNzC0Stride = k;
        dataCopyB1Params.dstNzNStride = 1;
        dataCopyB1Params.dstNzMatrixStride = 0;
        DataCopy(b1Local, bGM, dataCopyB1Params);

        inQueueA1.EnQue(a1Local);
        inQueueB1.EnQue(b1Local);
    }
    __aicore__ inline void SplitA()
    {
        ...
    }
    __aicore__ inline void SplitB()
    {
        ...
    }
    __aicore__ inline void Compute()
    {
        LocalTensor<half> a2Local = inQueueA2.DeQue<half>();
        LocalTensor<half> b2Local = inQueueB2.DeQue<half>();
        LocalTensor<float> c1Local = outQueueCO1.AllocTensor<float>();
        MmadParams mmadParams;
        mmadParams.m = m;
        mmadParams.n = n;
        mmadParams.k = k;
        // First matrix multiplication.
        Mmad(c1Local, a2Local, b2Local, mmadParams);
        PipeBarrier<PIPE_M>();
        // Second matrix multiplication accumulates the result of the first matrix multiplication.
        mmadParams.cmatrixInitVal = false;
        Mmad(c1Local, a2Local, b2Local, c1Local, mmadParams);
        outQueueCO1.EnQue<float>(c1Local);
        inQueueA2.FreeTensor(a2Local);
        inQueueB2.FreeTensor(b2Local);
    }
    __aicore__ inline void CopyOut()
    {
        LocalTensor<float> c1Local = outQueueCO1.DeQue<float>();
        FixpipeParamsV220 fixpipeParams;
        fixpipeParams.nSize = n;
        fixpipeParams.mSize = m;
        fixpipeParams.srcStride = m;
        fixpipeParams.dstStride = n;

        fixpipeParams.ndNum = 1;
        fixpipeParams.srcNdStride = 0;
        fixpipeParams.dstNdStride = 0;
        Fixpipe(cGM, c1Local, fixpipeParams);
        outQueueCO1.FreeTensor(c1Local);
    }
private:
    TPipe pipe;
    TQue<TPosition::A1, 1> inQueueA1;
    TQue<TPosition::A2, 1> inQueueA2;
    TQue<TPosition::B1, 1> inQueueB1;
    TQue<TPosition::B2, 1> inQueueB2;
    TQue<TPosition::CO1, 1> outQueueCO1;

    GlobalTensor<half> aGM;
    GlobalTensor<half> bGM;
    GlobalTensor<dst_T> cGM;
    uint16_t m = 32, k = 32, n = 32;
    uint16_t aSize, bSize, cSize;
```
