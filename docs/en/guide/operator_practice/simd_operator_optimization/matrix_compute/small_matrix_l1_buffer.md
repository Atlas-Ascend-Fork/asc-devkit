# Keeping the Smaller Cube Resident in the L1 Buffer and Transferring the Larger Cube in Multiple Rounds

<!-- md-trans-meta sourceCommit=d4f049664c6e323946afa2e633675960da60732f translatedAt=2026-12-28T12:14:12.301Z pushedAt=2026-12-29T02:20:27.160Z nl=2 -->

[Priority] High

## Optimization Principle

During cube computation, when the L1 Buffer cannot fully load the left and right cubes, the smaller cube can be kept resident in the L1 Buffer, and only the larger cube is transferred in multiple rounds, thereby reducing the number of transfers.

[Negative example]

Assume that the L1 Buffer size is 512K, the left cube and right cube sizes are 992K and 16K respectively, and the data type is half. The left and right cubes cannot be fully loaded into the L1 Buffer in a single round. The splitting strategy planned by the developer is as follows: do not split the K axis, split the left cube evenly into two blocks A1 and A2, both with the shape \[992, 256\]; split the right cube evenly into two blocks, both with the shape \[256, 16\]. The load order during computation is as follows: first load block A1 into the L1 Buffer, then load and compute B1 and B2 in sequence; then load A2 into the L1 Buffer, and load and compute B1 and B2 in sequence.

**Figure 1**  Negative example splitting strategy diagram    
<img src="../../../figures/bad_split.png" alt="Negative example splitting strategy diagram" width="600px" height="531px">

[Positive example]

Transfer the smaller right cube into the L1 Buffer in one round and keep it resident in the L1 Buffer. Continuously transfer cube A within the loop. When the number of loop iterations is 2, a total of 3 GM-to-L1 transfers are required. For the corresponding code, see [Basic API positive example](#basic_l1_resident_example) below.

## Implementation Under Different APIs

<!-- npu="950" id50 -->

> [!NOTE] Note
> The C API implementation applies only to the Ascend 950PR&950DT products.

### C API

The left cube is 1984×256, the right cube is 256×32, the inputs are both half, and the output is float. The positive example transfers the complete right cube into the L1 Buffer in one round, while the negative example repeatedly transfers it in by 16 columns in the inner loop. Each time, 992 rows of the left cube are loaded into the L1 Buffer, then transferred into the L0A Buffer in chunks of up to 128 rows for compute, with the last sub-block being 96 rows.

The caller reserves 496 KiB and 16 KiB of L1 Buffer, 64 KiB of L0A Buffer, 8 KiB of L0B Buffer, and 8 KiB of L0C Buffer respectively; the GM output is 1984×32 floats. All buffers meet the address alignment requirements of the corresponding APIs. After each sub-block is transferred out, wait for all pipelines to complete, ensuring that when the next sub-block reuses L0 and the next round reuses L1, the preceding consumers have finished.

The main APIs are [asc_copy_gm2l1_nd2nz](../../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_gm2l1_nd2nz_arch_3510.md), [asc_copy_l12l0a](../../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_l12l0a_2d_arch_3510.md), [asc_copy_l12l0b_transpose](../../../../api/SIMD-API/c_api/cube_datamove/cube_compute_load/asc_copy_l12l0b_2d_arch_3510.md), [asc_mmad](../../../../api/SIMD-API/c_api/cube_compute/mmad_compute/asc_mmad.md), and [asc_copy_l0c2gm](../../../../api/SIMD-API/c_api/cube_datamove/cube_compute_store/asc_copy_l0c2gm_arch_3510.md).

```cpp
#include "c_api/asc_simd.h"
template <bool Keep>
__aicore__ inline void StageMatrixC(__gm__ half* a, __gm__ half* b,
    __cbuf__ half* al1, __cbuf__ half* bl1, __ca__ half* al0,
    __cb__ half* bl0, __cc__ float* cl0, __gm__ float* output)
{
    constexpr auto cache = asc_load_l2_cache_mode::NORMAL_FIRST_VICTIM;
    if constexpr (Keep) {
        asc_set_gm2l1_nz_para(1, 1, 256, 0);
        asc_copy_gm2l1_nd2nz(bl1, b, 64, cache, 256, 32, 0, false);
    }
    for (uint32_t i = 0; i < 2; ++i) {
        asc_set_gm2l1_nz_para(1, 1, 992, 0);
        asc_copy_gm2l1_nd2nz(al1, a + i * 992 * 256, 512, cache, 992, 256, 0, false);
        for (uint32_t j = 0; j < 2; ++j) {
            auto tile = bl1 + (Keep ? j * 256 * 16 : 0);
            if constexpr (!Keep) {
                asc_set_gm2l1_nz_para(1, 1, 256, 0);
                asc_copy_gm2l1_nd2nz(tile, b + j * 16, 64, cache, 256, 16, 0, false);
            }
            asc_sync();
            for (uint32_t row = 0; row < 992; row += 128) {
                uint16_t rows = (992 - row < 128) ? 992 - row : 128;
                asc_copy_l12l0a(al0, al1, row / 16, 0, rows / 16, 16, 62, rows / 16);
                asc_copy_l12l0b_transpose(bl0, tile, 0, 0, 16, 1, 16, 1);
                asc_sync();
                asc_mmad(cl0, al0, bl0, rows, 256, 16,
                    asc_unit_flag_mode::DISABLE, true, false, true);
                asc_sync();
                asc_set_l0c_copy_nz_para(1, 0, 0);
                asc_copy_l0c2gm(output + (i * 992 + row) * 32 + j * 16,
                    cl0, 16, rows, 32, rows,
                    asc_store_l2_cache_mode::NORMAL_FIRST_VICTIM,
                    asc_unit_flag_mode::DISABLE, asc_quant_mode::NoQuant,
                    asc_relu_pre_mode::NONE, false, true, false, false);
                asc_sync();
            }
        }
    }
}
```

[Negative example]

```cpp
StageMatrixC<false>(a, b, al1, bl1, al0, bl0, cl0, output);
```

[Positive example]

```cpp
StageMatrixC<true>(a, b, al1, bl1, al0, bl0, cl0, output);
```

<!-- end id50 -->

### Basic API

[Negative example]

```cpp
...
public:
__aicore__ inline KernelSample()
{
    aSize = baseM * baseK;
    bSize = baseK * baseN;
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
    for (uint32_t i = 0; i < 2; i++) {
        CopyInA1(i);
        SplitA();
        for (uint32_t j = 0; j < 2; j++) {
            CopyInB1(j);
            SplitB();
            Compute(i, j);
        }
    }
    CopyOut();
}
private:
__aicore__ inline void CopyInA1(uint32_t i)
{
    LocalTensor<half> a1Local = inQueueA1.AllocTensor<half>();
    // Load the left cube a1/a2 tiling into the L1 Buffer (A1).
    Nd2NzParams dataCopyA1Params;
    dataCopyA1Params.ndNum = 1;
    dataCopyA1Params.nValue = baseM;
    dataCopyA1Params.dValue = baseK;
    dataCopyA1Params.srcNdMatrixStride = 0;
    dataCopyA1Params.srcDValue = baseK;
    dataCopyA1Params.dstNzC0Stride = baseM;
    dataCopyA1Params.dstNzNStride = 1;
    dataCopyA1Params.dstNzMatrixStride = 0;
    DataCopy(a1Local, aGM[i * baseM * baseK], dataCopyA1Params);
    inQueueA1.EnQue(a1Local);
}
__aicore__ inline void SplitA()
{
    LocalTensor<half> a1Local = inQueueA1.DeQue<half>();
    LocalTensor<half> a2Local = inQueueA2.AllocTensor<half>();
    // Transfer the left cube a1/a2 tiling from the L1 Buffer (A1) to the L0A Buffer (A2).
    LoadData2dParams loadL0AParams;
    loadL0AParams.repeatTimes = baseM * baseK * sizeof(half) / 512;
    loadL0AParams.srcStride = 1;
    loadL0AParams.dstGap = 0;
    LoadData(a2Local, a1Local, loadL0AParams);
    inQueueA2.EnQue(a2Local);
    inQueueA1.FreeTensor(a1Local);
}
__aicore__ inline void CopyInB1(uint32_t j)
{
    LocalTensor<half> b1Local = inQueueB1.AllocTensor<half>();
    // Load the right cube tiling b1/b2 into the L1 Buffer (B1).
    Nd2NzParams dataCopyB1Params;
    dataCopyB1Params.ndNum = 1;
    dataCopyB1Params.nValue = baseK;
    dataCopyB1Params.dValue = baseN;
    dataCopyB1Params.srcNdMatrixStride = 0;
    dataCopyB1Params.srcDValue = n;
    dataCopyB1Params.dstNzC0Stride = baseK;
    dataCopyB1Params.dstNzNStride = 1;
    dataCopyB1Params.dstNzMatrixStride = 0;
    DataCopy(b1Local, bGM[j * baseN], dataCopyB1Params);
    inQueueB1.EnQue(b1Local);
}
__aicore__ inline void SplitB()
{
    LocalTensor<half> b1Local = inQueueB1.DeQue<half>();
    LocalTensor<half> b2Local = inQueueB2.AllocTensor<half>();
    // Transfer the right cube tiling b1/b2 from the L1 Buffer (B1) to the L0B Buffer (B2).
    LoadData2dTransposeParams loadL0BParams;
    loadL0BParams.startIndex = 0;
    loadL0BParams.repeatTimes = baseK / nBlockSize;
    loadL0BParams.srcStride = 1;
    loadL0BParams.dstGap = 1;
    LoadDataWithTranspose(b2Local, b1Local, loadL0BParams);
    inQueueB2.EnQue(b2Local);
    inQueueB1.FreeTensor(b1Local);
}
__aicore__ inline void Compute(uint32_t i, uint32_t j)
{
    LocalTensor<half> a2Local = inQueueA2.DeQue<half>();
    LocalTensor<half> b2Local = inQueueB2.DeQue<half>();
    LocalTensor<float> c1Local = outQueueCO1.AllocTensor<float>();
    // Matrix multiplication.
    mmadParams.m = baseM;
    mmadParams.n = baseN;
    mmadParams.k = baseK;
    Mmad(c1Local[i * baseM * baseN + j * m * baseN], a2Local, b2Local, mmadParams);
    outQueueCO1.EnQue<float>(c1Local);
    inQueueA2.FreeTensor(a2Local);
    inQueueB2.FreeTensor(b2Local);
}
__aicore__ inline void CopyOut()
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

GlobalTensor<half> aGM;
GlobalTensor<half> bGM;
GlobalTensor<float> cGM;
uint16_t m = 1984, k = 256, n = 32;
uint16_t baseM = 992, baseK = 256, baseN = 16;
uint16_t aSize, bSize, cSize;
uint16_t nBlockSize = 16;
...
```

[Positive example]<a id="basic_l1_resident_example"></a>

```cpp
...
public:
__aicore__ inline KernelSample()
{
    aSize = baseM * baseK;
    bSize = baseK * n;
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
    CopyInB1();
    SplitB();
    for (uint32_t i = 0; i < 2; i++) {
        CopyInA1(i);
        SplitA();
        for (uint32_t j = 0; j < 2; j++) {
            Compute(i, j);
        }
    }
    CopyOut();
}
private:
__aicore__ inline void CopyInB1()
{
    LocalTensor<half> b1Local = inQueueB1.AllocTensor<half>();
    // Load the full right cube into B1.
    Nd2NzParams dataCopyB1Params;
    dataCopyB1Params.ndNum = 1;
    dataCopyB1Params.nValue = baseK;
    dataCopyB1Params.dValue = n;
    dataCopyB1Params.srcNdMatrixStride = 0;
    dataCopyB1Params.srcDValue = n;
    dataCopyB1Params.dstNzC0Stride = baseK;
    dataCopyB1Params.dstNzNStride = 1;
    dataCopyB1Params.dstNzMatrixStride = 0;
    DataCopy(b1Local, bGM, dataCopyB1Params);
    inQueueB1.EnQue(b1Local);
}
__aicore__ inline void SplitB()
{
    LocalTensor<half> b1Local = inQueueB1.DeQue<half>();
    LocalTensor<half> b2Local = inQueueB2.AllocTensor<half>();
    // Transfer the entire right cube from L1 Buffer (B1) to L0B Buffer (B2).
    LoadData2dTransposeParams loadL0BParams;
    loadL0BParams.startIndex = 0;
    loadL0BParams.repeatTimes = baseK / nBlockSize;
    loadL0BParams.srcStride = 1;
    loadL0BParams.dstGap = 1;
    for (int blockNum = 0; blockNum < (n / nBlockSize); blockNum++) {
        LoadDataWithTranspose(b2Local[blockNum * 16 * nBlockSize], b1Local[blockNum * baseK * nBlockSize], loadL0BParams);
    }
    inQueueB2.EnQue(b2Local);
    inQueueB1.FreeTensor(b1Local);
}
__aicore__ inline void CopyInA1(uint32_t i)
{
    LocalTensor<half> a1Local = inQueueA1.AllocTensor<half>();
    // Load the left cube a1/a2 into L1 Buffer (A1) by tiling.
    Nd2NzParams dataCopyA1Params;
    dataCopyA1Params.ndNum = 1;
    dataCopyA1Params.nValue = baseM;
    dataCopyA1Params.dValue = baseK;
    dataCopyA1Params.srcNdMatrixStride = 0;
    dataCopyA1Params.srcDValue = baseK;
    dataCopyA1Params.dstNzC0Stride = baseM;
    dataCopyA1Params.dstNzNStride = 1;
    dataCopyA1Params.dstNzMatrixStride = 0;
    DataCopy(a1Local, aGM[i * baseM * baseK], dataCopyA1Params);
    inQueueA1.EnQue(a1Local);
}
__aicore__ inline void SplitA()
{
    LocalTensor<half> a1Local = inQueueA1.DeQue<half>();
    LocalTensor<half> a2Local = inQueueA2.AllocTensor<half>();
    // Transfer the left cube a1/a2 from L1 Buffer (A1) to L0A Buffer (A2) by tiling.
    LoadData2dParams loadL0AParams;
    loadL0AParams.repeatTimes = baseM * baseK * sizeof(half) / 512;
    loadL0AParams.srcStride = 1;
    loadL0AParams.dstGap = 0;
    LoadData(a2Local, a1Local, loadL0AParams);
    inQueueA2.EnQue(a2Local);
    inQueueA1.FreeTensor(a1Local);
}
__aicore__ inline void Compute(uint32_t i, uint32_t j)
{
    LocalTensor<half> a2Local = inQueueA2.DeQue<half>();
    LocalTensor<half> b2Local = inQueueB2.DeQue<half>();
    LocalTensor<float> c1Local = outQueueCO1.AllocTensor<float>();
    // Matrix multiplication.
    mmadParams.m = baseM;
    mmadParams.n = baseN;
    mmadParams.k = baseK;
    Mmad(c1Local[i * baseM * baseN + j * m * baseN], a2Local, b2Local, mmadParams);
    outQueueCO1.EnQue<float>(c1Local);
    inQueueA2.FreeTensor(a2Local);
    inQueueB2.FreeTensor(b2Local);
}
__aicore__ inline void CopyOut()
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

GlobalTensor<half> aGM;
GlobalTensor<half> bGM;
GlobalTensor<float> cGM;
uint16_t m = 1984, k = 256, n = 32;
uint16_t baseM = 992, baseK = 256, baseN = 16;
uint16_t aSize, bSize, cSize;
uint16_t nBlockSize = 16;
...
```
